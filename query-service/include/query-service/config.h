#pragma once

#include <chrono>
#include <string>

namespace tracing {
namespace query_service {

// Query service configuration
struct QueryServiceConfig {
    // HTTP server configuration
    std::string http_address = "0.0.0.0:16686";
    int http_threads = 4;

    // Cassandra configuration
    std::string cassandra_hosts = "cassandra";  // Docker service name
    std::string cassandra_keyspace = "tracing";
    int cassandra_port = 9042;
    int cassandra_pool_size = 4;
    std::chrono::milliseconds cassandra_timeout{10000};  // 10s query timeout

    // Query configuration
    int default_limit = 20;  // Default number of traces in search results
    int max_limit = 100;     // Maximum allowed limit
    std::chrono::hours default_lookback{1};  // Default lookback period

    // Service metadata
    std::string version = "0.1.0";
};

// Load configuration from YAML file (optional)
// Returns default config if file is empty/invalid
QueryServiceConfig LoadConfig(const std::string& config_file = "");

}  // namespace query_service
}  // namespace tracing
