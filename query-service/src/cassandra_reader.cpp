#include "query-service/cassandra_reader.h"
#include <iostream>
#include <sstream>
#include <iomanip>
#include <set>

namespace tracing {
namespace query_service {

CassandraReader::CassandraReader(const QueryServiceConfig& config)
    : config_(config) {
}

CassandraReader::~CassandraReader() {
    Close();
}

bool CassandraReader::Initialize() {
    // Create cluster
    cluster_ = cass_cluster_new();
    if (!cluster_) {
        std::cerr << "Failed to create Cassandra cluster" << std::endl;
        return false;
    }

    // Set contact points
    cass_cluster_set_contact_points(cluster_, config_.cassandra_hosts.c_str());
    cass_cluster_set_port(cluster_, config_.cassandra_port);
    cass_cluster_set_request_timeout(cluster_, config_.cassandra_timeout.count());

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

bool CassandraReader::PrepareStatements() {
    // Prepare get trace query
    const char* get_trace_query =
        "SELECT trace_id, span_id, parent_span_id, service_name, operation_name, "
        "start_time, duration_us, kind, status "
        "FROM spans WHERE trace_id = ? ORDER BY start_time ASC";

    CassFuture* prepare_future = cass_session_prepare(session_, get_trace_query);
    CassError rc = cass_future_error_code(prepare_future);

    if (rc != CASS_OK) {
        std::cerr << "Failed to prepare get_trace statement: "
                  << cass_error_desc(rc) << std::endl;
        cass_future_free(prepare_future);
        return false;
    }

    stmt_get_trace_ = cass_future_get_prepared(prepare_future);
    cass_future_free(prepare_future);

    // Prepare search by service query
    const char* search_service_query =
        "SELECT trace_id, span_id, parent_span_id, service_name, operation_name, "
        "start_time, duration_us, kind, status "
        "FROM spans WHERE service_name = ? LIMIT ?";

    prepare_future = cass_session_prepare(session_, search_service_query);
    rc = cass_future_error_code(prepare_future);

    if (rc != CASS_OK) {
        std::cerr << "Failed to prepare search_service statement: "
                  << cass_error_desc(rc) << std::endl;
        cass_future_free(prepare_future);
        return false;
    }

    stmt_search_service_ = cass_future_get_prepared(prepare_future);
    cass_future_free(prepare_future);

    // Prepare search by service and operation query
    const char* search_service_operation_query =
        "SELECT trace_id, span_id, parent_span_id, service_name, operation_name, "
        "start_time, duration_us, kind, status "
        "FROM spans WHERE service_name = ? AND operation_name = ? LIMIT ? ALLOW FILTERING";

    prepare_future = cass_session_prepare(session_, search_service_operation_query);
    rc = cass_future_error_code(prepare_future);

    if (rc != CASS_OK) {
        std::cerr << "Failed to prepare search_service_operation statement: "
                  << cass_error_desc(rc) << std::endl;
        cass_future_free(prepare_future);
        return false;
    }

    stmt_search_service_operation_ = cass_future_get_prepared(prepare_future);
    cass_future_free(prepare_future);

    // Prepare get operations query
    const char* get_operations_query =
        "SELECT operation_name FROM service_operations WHERE service_name = ?";

    prepare_future = cass_session_prepare(session_, get_operations_query);
    rc = cass_future_error_code(prepare_future);

    if (rc != CASS_OK) {
        std::cerr << "Failed to prepare get_operations statement: "
                  << cass_error_desc(rc) << std::endl;
        cass_future_free(prepare_future);
        return false;
    }

    stmt_get_operations_ = cass_future_get_prepared(prepare_future);
    cass_future_free(prepare_future);

    std::cout << "Prepared all query statements successfully" << std::endl;
    return true;
}

proto::Span CassandraReader::RowToSpan(const CassRow* row) {
    proto::Span span;

    // Extract trace_id (blob)
    const cass_byte_t* trace_id_data;
    size_t trace_id_size;
    cass_value_get_bytes(cass_row_get_column(row, 0), &trace_id_data, &trace_id_size);
    span.set_trace_id(trace_id_data, trace_id_size);

    // Extract span_id (blob)
    const cass_byte_t* span_id_data;
    size_t span_id_size;
    cass_value_get_bytes(cass_row_get_column(row, 1), &span_id_data, &span_id_size);
    span.set_span_id(span_id_data, span_id_size);

    // Extract parent_span_id (blob) - may be null
    const CassValue* parent_value = cass_row_get_column(row, 2);
    if (!cass_value_is_null(parent_value)) {
        const cass_byte_t* parent_span_id_data;
        size_t parent_span_id_size;
        cass_value_get_bytes(parent_value, &parent_span_id_data, &parent_span_id_size);
        span.set_parent_span_id(parent_span_id_data, parent_span_id_size);
    }

    // Extract service_name (text)
    const char* service_name;
    size_t service_name_length;
    cass_value_get_string(cass_row_get_column(row, 3), &service_name, &service_name_length);
    span.set_service_name(service_name, service_name_length);

    // Extract operation_name (text)
    const char* operation_name;
    size_t operation_name_length;
    cass_value_get_string(cass_row_get_column(row, 4), &operation_name, &operation_name_length);
    span.set_operation_name(operation_name, operation_name_length);

    // Extract start_time (bigint - milliseconds)
    int64_t start_time_ms;
    cass_value_get_int64(cass_row_get_column(row, 5), &start_time_ms);
    MillisToTimestamp(start_time_ms, span.mutable_start_time());

    // Extract duration_us (bigint)
    int64_t duration_us;
    cass_value_get_int64(cass_row_get_column(row, 6), &duration_us);
    span.set_duration_us(duration_us);

    // Extract kind (int)
    int32_t kind;
    cass_value_get_int32(cass_row_get_column(row, 7), &kind);
    span.set_kind(static_cast<proto::SpanKind>(kind));

    // Extract status (int)
    int32_t status;
    cass_value_get_int32(cass_row_get_column(row, 8), &status);
    span.set_status(static_cast<proto::StatusCode>(status));

    return span;
}

void CassandraReader::MillisToTimestamp(int64_t millis,
                                       google::protobuf::Timestamp* timestamp) {
    timestamp->set_seconds(millis / 1000);
    timestamp->set_nanos((millis % 1000) * 1000000);
}

std::vector<proto::Span> CassandraReader::GetTraceById(const std::string& trace_id) {
    std::vector<proto::Span> spans;

    if (!connected_ || !stmt_get_trace_) {
        std::cerr << "Not connected to Cassandra" << std::endl;
        return spans;
    }

    // Bind parameters
    CassStatement* statement = cass_prepared_bind(stmt_get_trace_);
    cass_statement_bind_bytes(statement, 0,
        reinterpret_cast<const cass_byte_t*>(trace_id.data()),
        trace_id.size());

    // Execute query
    CassFuture* query_future = cass_session_execute(session_, statement);
    CassError rc = cass_future_error_code(query_future);

    if (rc != CASS_OK) {
        std::cerr << "Failed to execute get_trace query: "
                  << cass_error_desc(rc) << std::endl;
        cass_future_free(query_future);
        cass_statement_free(statement);
        return spans;
    }

    // Process results
    const CassResult* result = cass_future_get_result(query_future);
    CassIterator* iterator = cass_iterator_from_result(result);

    while (cass_iterator_next(iterator)) {
        const CassRow* row = cass_iterator_get_row(iterator);
        spans.push_back(RowToSpan(row));
    }

    cass_iterator_free(iterator);
    cass_result_free(result);
    cass_future_free(query_future);
    cass_statement_free(statement);

    return spans;
}

QueryResult CassandraReader::SearchByService(const std::string& service_name,
                                            int64_t start_time_ms,
                                            int64_t end_time_ms,
                                            int limit) {
    QueryResult query_result;

    if (!connected_ || !stmt_search_service_) {
        std::cerr << "Not connected to Cassandra" << std::endl;
        return query_result;
    }

    // Bind parameters
    CassStatement* statement = cass_prepared_bind(stmt_search_service_);
    cass_statement_bind_string(statement, 0, service_name.c_str());
    cass_statement_bind_int32(statement, 1, limit);

    // Execute query
    CassFuture* query_future = cass_session_execute(session_, statement);
    CassError rc = cass_future_error_code(query_future);

    if (rc != CASS_OK) {
        std::cerr << "Failed to execute search_service query: "
                  << cass_error_desc(rc) << std::endl;
        cass_future_free(query_future);
        cass_statement_free(statement);
        return query_result;
    }

    // Process results
    const CassResult* result = cass_future_get_result(query_future);
    CassIterator* iterator = cass_iterator_from_result(result);

    while (cass_iterator_next(iterator)) {
        const CassRow* row = cass_iterator_get_row(iterator);
        proto::Span span = RowToSpan(row);

        // Filter by time range
        int64_t span_time_ms = span.start_time().seconds() * 1000 +
                              span.start_time().nanos() / 1000000;
        if (span_time_ms >= start_time_ms && span_time_ms <= end_time_ms) {
            query_result.spans.push_back(span);
        }
    }

    cass_iterator_free(iterator);
    cass_result_free(result);
    cass_future_free(query_future);
    cass_statement_free(statement);

    return query_result;
}

QueryResult CassandraReader::SearchByOperation(const std::string& service_name,
                                              const std::string& operation_name,
                                              int64_t start_time_ms,
                                              int64_t end_time_ms,
                                              int limit) {
    QueryResult query_result;

    if (!connected_ || !stmt_search_service_operation_) {
        std::cerr << "Not connected to Cassandra" << std::endl;
        return query_result;
    }

    // Bind parameters
    CassStatement* statement = cass_prepared_bind(stmt_search_service_operation_);
    cass_statement_bind_string(statement, 0, service_name.c_str());
    cass_statement_bind_string(statement, 1, operation_name.c_str());
    cass_statement_bind_int32(statement, 2, limit);

    // Execute query
    CassFuture* query_future = cass_session_execute(session_, statement);
    CassError rc = cass_future_error_code(query_future);

    if (rc != CASS_OK) {
        std::cerr << "Failed to execute search_service_operation query: "
                  << cass_error_desc(rc) << std::endl;
        cass_future_free(query_future);
        cass_statement_free(statement);
        return query_result;
    }

    // Process results
    const CassResult* result = cass_future_get_result(query_future);
    CassIterator* iterator = cass_iterator_from_result(result);

    while (cass_iterator_next(iterator)) {
        const CassRow* row = cass_iterator_get_row(iterator);
        proto::Span span = RowToSpan(row);

        // Filter by time range
        int64_t span_time_ms = span.start_time().seconds() * 1000 +
                              span.start_time().nanos() / 1000000;
        if (span_time_ms >= start_time_ms && span_time_ms <= end_time_ms) {
            query_result.spans.push_back(span);
        }
    }

    cass_iterator_free(iterator);
    cass_result_free(result);
    cass_future_free(query_future);
    cass_statement_free(statement);

    return query_result;
}

std::vector<std::string> CassandraReader::GetServices() {
    std::vector<std::string> services;

    if (!connected_) {
        std::cerr << "Not connected to Cassandra" << std::endl;
        return services;
    }

    // Query service_operations table for distinct services
    const char* query = "SELECT DISTINCT service_name FROM service_operations";
    CassStatement* statement = cass_statement_new(query, 0);

    CassFuture* query_future = cass_session_execute(session_, statement);
    CassError rc = cass_future_error_code(query_future);

    if (rc != CASS_OK) {
        std::cerr << "Failed to execute get_services query: "
                  << cass_error_desc(rc) << std::endl;
        cass_future_free(query_future);
        cass_statement_free(statement);
        return services;
    }

    // Process results
    const CassResult* result = cass_future_get_result(query_future);
    CassIterator* iterator = cass_iterator_from_result(result);

    // Use a set to ensure uniqueness
    std::set<std::string> unique_services;

    while (cass_iterator_next(iterator)) {
        const CassRow* row = cass_iterator_get_row(iterator);
        const char* service_name;
        size_t service_name_length;
        cass_value_get_string(cass_row_get_column(row, 0),
                            &service_name, &service_name_length);
        unique_services.insert(std::string(service_name, service_name_length));
    }

    // Convert set to vector
    services.assign(unique_services.begin(), unique_services.end());

    cass_iterator_free(iterator);
    cass_result_free(result);
    cass_future_free(query_future);
    cass_statement_free(statement);

    return services;
}

std::vector<std::string> CassandraReader::GetOperations(const std::string& service_name) {
    std::vector<std::string> operations;

    if (!connected_ || !stmt_get_operations_) {
        std::cerr << "Not connected to Cassandra" << std::endl;
        return operations;
    }

    // Bind parameters
    CassStatement* statement = cass_prepared_bind(stmt_get_operations_);
    cass_statement_bind_string(statement, 0, service_name.c_str());

    // Execute query
    CassFuture* query_future = cass_session_execute(session_, statement);
    CassError rc = cass_future_error_code(query_future);

    if (rc != CASS_OK) {
        std::cerr << "Failed to execute get_operations query: "
                  << cass_error_desc(rc) << std::endl;
        cass_future_free(query_future);
        cass_statement_free(statement);
        return operations;
    }

    // Process results
    const CassResult* result = cass_future_get_result(query_future);
    CassIterator* iterator = cass_iterator_from_result(result);

    while (cass_iterator_next(iterator)) {
        const CassRow* row = cass_iterator_get_row(iterator);
        const char* operation_name;
        size_t operation_name_length;
        cass_value_get_string(cass_row_get_column(row, 0),
                            &operation_name, &operation_name_length);
        operations.push_back(std::string(operation_name, operation_name_length));
    }

    cass_iterator_free(iterator);
    cass_result_free(result);
    cass_future_free(query_future);
    cass_statement_free(statement);

    return operations;
}

void CassandraReader::Close() {
    if (stmt_get_operations_) {
        cass_prepared_free(stmt_get_operations_);
        stmt_get_operations_ = nullptr;
    }

    if (stmt_search_service_operation_) {
        cass_prepared_free(stmt_search_service_operation_);
        stmt_search_service_operation_ = nullptr;
    }

    if (stmt_search_service_) {
        cass_prepared_free(stmt_search_service_);
        stmt_search_service_ = nullptr;
    }

    if (stmt_get_trace_) {
        cass_prepared_free(stmt_get_trace_);
        stmt_get_trace_ = nullptr;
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

}  // namespace query_service
}  // namespace tracing
