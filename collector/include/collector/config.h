#pragma once

#include <chrono>
#include <string>

namespace tracing {
namespace collector {

// Collector configuration
struct CollectorConfig {
    // gRPC server configuration
    std::string grpc_address = "0.0.0.0:14250";
    int grpc_max_threads = 10;

    // HTTP metrics/health configuration
    std::string http_address = "0.0.0.0:9090";

    // Buffer configuration
    size_t buffer_size = 100000;  // Max spans in buffer

    // Cassandra configuration
    std::string cassandra_hosts = "127.0.0.1";
    std::string cassandra_keyspace = "tracing";
    int cassandra_port = 9042;
    int cassandra_pool_size = 4;

    // Batch writer configuration
    size_t batch_size = 1000;  // Spans per batch
    std::chrono::milliseconds flush_interval{5000};  // Flush every 5s
    int num_writers = 4;  // Number of writer threads

    // Service metadata
    std::string version = "0.1.0";
};

// Load configuration from YAML file
CollectorConfig LoadConfig(const std::string& config_file);

}  // namespace collector
}  // namespace tracing
