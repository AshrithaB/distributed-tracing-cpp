#pragma once

#include "span.pb.h"
#include "config.h"
#include <cassandra.h>
#include <memory>
#include <string>
#include <vector>

namespace tracing {
namespace query_service {

// Query result structure
struct QueryResult {
    std::vector<proto::Span> spans;
    bool has_more{false};
    std::string next_page_token;
};

// Cassandra reader for querying spans
class CassandraReader {
public:
    explicit CassandraReader(const QueryServiceConfig& config);
    ~CassandraReader();

    // Initialize connection to Cassandra
    bool Initialize();

    // Close connection
    void Close();

    // Check if connected
    bool IsConnected() const { return connected_; }

    // Query methods
    std::vector<proto::Span> GetTraceById(const std::string& trace_id);

    QueryResult SearchByService(const std::string& service_name,
                               int64_t start_time_ms,
                               int64_t end_time_ms,
                               int limit);

    QueryResult SearchByOperation(const std::string& service_name,
                                 const std::string& operation_name,
                                 int64_t start_time_ms,
                                 int64_t end_time_ms,
                                 int limit);

    std::vector<std::string> GetServices();

    std::vector<std::string> GetOperations(const std::string& service_name);

private:
    QueryServiceConfig config_;
    CassCluster* cluster_{nullptr};
    CassSession* session_{nullptr};

    // Prepared statements
    const CassPrepared* stmt_get_trace_{nullptr};
    const CassPrepared* stmt_search_service_{nullptr};
    const CassPrepared* stmt_search_service_operation_{nullptr};
    const CassPrepared* stmt_get_operations_{nullptr};

    bool connected_{false};

    // Prepare all query statements
    bool PrepareStatements();

    // Helper to convert Cassandra row to Span proto
    proto::Span RowToSpan(const CassRow* row);

    // Helper to convert milliseconds to protobuf Timestamp
    void MillisToTimestamp(int64_t millis, google::protobuf::Timestamp* timestamp);
};

}  // namespace query_service
}  // namespace tracing
