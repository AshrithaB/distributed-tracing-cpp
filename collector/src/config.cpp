#include "collector/config.h"
#include <fstream>
#include <iostream>

namespace tracing {
namespace collector {

CollectorConfig LoadConfig(const std::string& config_file) {
    // For now, return default config
    // TODO: Implement YAML parsing with yaml-cpp library
    CollectorConfig config;

    std::cout << "Using default configuration (YAML parsing not yet implemented)" << std::endl;
    std::cout << "  gRPC: " << config.grpc_address << std::endl;
    std::cout << "  HTTP: " << config.http_address << std::endl;
    std::cout << "  Cassandra: " << config.cassandra_hosts << ":" << config.cassandra_port << std::endl;

    return config;
}

}  // namespace collector
}  // namespace tracing
