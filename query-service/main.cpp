#include "query-service/config.h"
#include "query-service/cassandra_reader.h"
#include "query-service/query_handlers.h"
#include "query-service/metrics.h"

#include <httplib.h>
#include <iostream>
#include <csignal>
#include <atomic>
#include <thread>

using namespace tracing::query_service;

std::atomic<bool> shutdown_requested{false};

void SignalHandler(int signal) {
    std::cout << "\nShutdown signal received (" << signal << ")" << std::endl;
    shutdown_requested.store(true);
}

int main(int argc, char** argv) {
    // Setup signal handlers
    std::signal(SIGINT, SignalHandler);
    std::signal(SIGTERM, SignalHandler);

    std::cout << "=== Distributed Tracing Query Service ===" << std::endl;

    // Load configuration
    QueryServiceConfig config;
    if (argc > 1) {
        config = LoadConfig(argv[1]);
    } else {
        config = LoadConfig();
    }

    // Initialize Cassandra reader
    auto reader = std::make_shared<CassandraReader>(config);
    if (!reader->Initialize()) {
        std::cerr << "Failed to initialize Cassandra reader" << std::endl;
        return 1;
    }

    // Create metrics
    auto metrics = std::make_shared<QueryMetrics>();

    // Create query handlers
    QueryHandlers handlers(reader, config, metrics);

    // Create HTTP server
    httplib::Server http_server;

    // Register query API handlers
    handlers.RegisterHandlers(http_server);

    // Metrics endpoint
    http_server.Get("/metrics", [&metrics](const httplib::Request&, httplib::Response& res) {
        res.set_content(metrics->ExportPrometheus(), "text/plain");
    });

    // Parse address
    size_t colon_pos = config.http_address.find(':');
    std::string host = config.http_address.substr(0, colon_pos);
    int port = std::stoi(config.http_address.substr(colon_pos + 1));

    // Start HTTP server in a separate thread
    std::thread http_thread([&http_server, &host, port]() {
        std::cout << "HTTP server listening on " << host << ":" << port << std::endl;
        http_server.listen(host.c_str(), port);
    });

    std::cout << "\nQuery Service is running. Press Ctrl+C to stop.\n" << std::endl;

    // Wait for shutdown signal
    while (!shutdown_requested.load()) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    std::cout << "Shutting down..." << std::endl;

    // Graceful shutdown
    http_server.stop();
    if (http_thread.joinable()) {
        http_thread.join();
    }

    reader->Close();

    std::cout << "Query Service stopped" << std::endl;
    return 0;
}
