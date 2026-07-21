#pragma once

#include "cassandra_reader.h"
#include "trace_builder.h"
#include "json_serializer.h"
#include "config.h"
#include "metrics.h"
#include <httplib.h>
#include <memory>
#include <string>

namespace tracing {
namespace query_service {

// HTTP request handlers for the query service
class QueryHandlers {
public:
    QueryHandlers(std::shared_ptr<CassandraReader> reader,
                 const QueryServiceConfig& config,
                 std::shared_ptr<QueryMetrics> metrics = nullptr);

    // Register all handlers with the HTTP server
    void RegisterHandlers(httplib::Server& server);

private:
    std::shared_ptr<CassandraReader> reader_;
    QueryServiceConfig config_;
    std::shared_ptr<QueryMetrics> metrics_;
    TraceBuilder trace_builder_;

    // Handler methods
    void HandleGetTrace(const httplib::Request& req, httplib::Response& res);
    void HandleSearchTraces(const httplib::Request& req, httplib::Response& res);
    void HandleGetServices(const httplib::Request& req, httplib::Response& res);
    void HandleGetOperations(const httplib::Request& req, httplib::Response& res);
    void HandleHealth(const httplib::Request& req, httplib::Response& res);

    // Helper methods
    std::string HexToBytes(const std::string& hex);
    bool IsValidHex(const std::string& hex);
    int64_t ParseTimestamp(const std::string& ts_str, int64_t default_value);
};

}  // namespace query_service
}  // namespace tracing
