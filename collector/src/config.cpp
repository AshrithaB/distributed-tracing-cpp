#include "collector/config.h"
#include <cstdlib>
#include <fstream>
#include <iostream>

namespace tracing {
namespace collector {

CollectorConfig LoadConfig(const std::string& config_file) {
    // For now, return default config
    // TODO: Implement YAML parsing with yaml-cpp library
    CollectorConfig config;

    // Environment overrides (needed until YAML parsing lands — in Docker the
    // Cassandra host is the compose service name, not 127.0.0.1)
    if (const char* hosts = std::getenv("CASSANDRA_HOSTS")) {
        config.cassandra_hosts = hosts;
    }
    if (const char* port = std::getenv("CASSANDRA_PORT")) {
        config.cassandra_port = std::atoi(port);
    }

    std::cout << "Using default configuration (YAML parsing not yet implemented)" << std::endl;
    std::cout << "  gRPC: " << config.grpc_address << std::endl;
    std::cout << "  HTTP: " << config.http_address << std::endl;
    std::cout << "  Cassandra: " << config.cassandra_hosts << ":" << config.cassandra_port << std::endl;

    return config;
}

}  // namespace collector
}  // namespace tracing
