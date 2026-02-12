#include "collector/cassandra_writer.h"
#include <iostream>
#include <sstream>

namespace tracing {
namespace collector {

CassandraWriter::CassandraWriter(const CollectorConfig& config)
    : config_(config) {
}

CassandraWriter::~CassandraWriter() {
    Close();
}

bool CassandraWriter::Initialize() {
    // Create cluster
    cluster_ = cass_cluster_new();
    if (!cluster_) {
        std::cerr << "Failed to create Cassandra cluster" << std::endl;
        return false;
    }

    // Set contact points
    cass_cluster_set_contact_points(cluster_, config_.cassandra_hosts.c_str());
    cass_cluster_set_port(cluster_, config_.cassandra_port);

    // Create session
    session_ = cass_session_new();
    if (!session_) {
        std::cerr << "Failed to create Cassandra session" << std::endl;
        cass_cluster_free(cluster_);
        cluster_ = nullptr;
        return false;
    }

    // Connect
    CassFuture* connect_future = cass_session_connect(session_, cluster_);
    CassError rc = cass_future_error_code(connect_future);
    cass_future_free(connect_future);

    if (rc != CASS_OK) {
        std::cerr << "Failed to connect to Cassandra: "
                  << cass_error_desc(rc) << std::endl;
        cass_session_free(session_);
        cass_cluster_free(cluster_);
        session_ = nullptr;
        cluster_ = nullptr;
        return false;
    }

    std::cout << "Connected to Cassandra at " << config_.cassandra_hosts
              << ":" << config_.cassandra_port << std::endl;

    // Use keyspace
    std::string use_keyspace = "USE " + config_.cassandra_keyspace;
    CassStatement* use_stmt = cass_statement_new(use_keyspace.c_str(), 0);
    CassFuture* use_future = cass_session_execute(session_, use_stmt);
    rc = cass_future_error_code(use_future);
    cass_future_free(use_future);
    cass_statement_free(use_stmt);

    if (rc != CASS_OK) {
        std::cerr << "Failed to use keyspace " << config_.cassandra_keyspace
                  << ": " << cass_error_desc(rc) << std::endl;
        Close();
        return false;
    }

    std::cout << "Using keyspace: " << config_.cassandra_keyspace << std::endl;

    // Prepare statements
    if (!PrepareStatements()) {
        Close();
        return false;
    }

    connected_ = true;
    return true;
}

bool CassandraWriter::PrepareStatements() {
    const char* insert_query =
        "INSERT INTO spans ("
        "trace_id, span_id, parent_span_id, service_name, operation_name, "
        "start_time, duration_us, kind, status"
        ") VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)";

    CassFuture* prepare_future = cass_session_prepare(session_, insert_query);
    CassError rc = cass_future_error_code(prepare_future);

    if (rc != CASS_OK) {
        std::cerr << "Failed to prepare statement: " << cass_error_desc(rc) << std::endl;
        cass_future_free(prepare_future);
        return false;
    }

    prepared_statement_ = cass_future_get_prepared(prepare_future);
    cass_future_free(prepare_future);

    std::cout << "Prepared statements successfully" << std::endl;
    return true;
}

bool CassandraWriter::WriteBatch(const std::vector<proto::Span>& spans) {
    if (!connected_ || !prepared_statement_) {
        return false;
    }

    // Create batch
    CassBatch* batch = cass_batch_new(CASS_BATCH_TYPE_UNLOGGED);

    for (const auto& span : spans) {
        CassStatement* statement = cass_prepared_bind(prepared_statement_);

        // Bind values
        cass_statement_bind_bytes(statement, 0,
            reinterpret_cast<const cass_byte_t*>(span.trace_id().data()),
            span.trace_id().size());

        cass_statement_bind_bytes(statement, 1,
            reinterpret_cast<const cass_byte_t*>(span.span_id().data()),
            span.span_id().size());

        cass_statement_bind_bytes(statement, 2,
            reinterpret_cast<const cass_byte_t*>(span.parent_span_id().data()),
            span.parent_span_id().size());

        cass_statement_bind_string(statement, 3, span.service_name().c_str());
        cass_statement_bind_string(statement, 4, span.operation_name().c_str());

        // Bind timestamp
        BindTimestamp(statement, 5, span.start_time());

        cass_statement_bind_int64(statement, 6, span.duration_us());
        cass_statement_bind_int32(statement, 7, static_cast<int32_t>(span.kind()));
        cass_statement_bind_int32(statement, 8, static_cast<int32_t>(span.status()));

        cass_batch_add_statement(batch, statement);
        cass_statement_free(statement);
    }

    // Execute batch
    CassFuture* batch_future = cass_session_execute_batch(session_, batch);
    CassError rc = cass_future_error_code(batch_future);
    cass_future_free(batch_future);
    cass_batch_free(batch);

    if (rc != CASS_OK) {
        std::cerr << "Failed to write batch: " << cass_error_desc(rc) << std::endl;
        return false;
    }

    return true;
}

void CassandraWriter::BindTimestamp(CassStatement* statement, size_t index,
                                   const google::protobuf::Timestamp& timestamp) {
    // Convert protobuf timestamp to milliseconds since epoch
    int64_t millis = timestamp.seconds() * 1000 + timestamp.nanos() / 1000000;
    cass_statement_bind_int64(statement, index, millis);
}

void CassandraWriter::Close() {
    if (prepared_statement_) {
        cass_prepared_free(prepared_statement_);
        prepared_statement_ = nullptr;
    }

    if (session_) {
        CassFuture* close_future = cass_session_close(session_);
        cass_future_wait(close_future);
        cass_future_free(close_future);
        cass_session_free(session_);
        session_ = nullptr;
    }

    if (cluster_) {
        cass_cluster_free(cluster_);
        cluster_ = nullptr;
    }

    connected_ = false;
}

}  // namespace collector
}  // namespace tracing
