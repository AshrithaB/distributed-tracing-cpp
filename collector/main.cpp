#include "collector/config.h"
#include "collector/collector_service.h"
#include "collector/span_buffer.h"
#include "collector/batch_writer.h"
#include "collector/metrics.h"

#include <grpcpp/grpcpp.h>
#include <httplib.h>
#include <iostream>
#include <csignal>
#include <atomic>

using namespace tracing::collector;

std::atomic<bool> shutdown_requested{false};

void SignalHandler(int signal) {
    std::cout << "\nShutdown signal received (" << signal << ")" << std::endl;
    shutdown_requested.store(true);
}

int main(int argc, char** argv) {
    // Setup signal handlers
    std::signal(SIGINT, SignalHandler);
    std::signal(SIGTERM, SignalHandler);

    std::cout << "=== Distributed Tracing Collector ===" << std::endl;

    // Load configuration
    CollectorConfig config;
    if (argc > 1) {
        config = LoadConfig(argv[1]);
    } else {
        std::cout << "No config file specified, using defaults" << std::endl;
    }

    // Create shared components
    auto buffer = std::make_shared<ConcurrentSpanBuffer>(config.buffer_size);
    auto metrics = std::make_shared<Metrics>();

    // Create gRPC service
    CollectorServiceImpl service(buffer, metrics, config);

    // Build gRPC server
    grpc::ServerBuilder builder;
    builder.AddListeningPort(config.grpc_address, grpc::InsecureServerCredentials());
    builder.RegisterService(&service);
    builder.SetMaxReceiveMessageSize(10 * 1024 * 1024);  // 10MB

    std::unique_ptr<grpc::Server> server(builder.BuildAndStart());
    if (!server) {
        std::cerr << "Failed to start gRPC server" << std::endl;
        return 1;
    }

    std::cout << "gRPC server listening on " << config.grpc_address << std::endl;

    // Start batch writer threads
    BatchWriter batch_writer(buffer, metrics, config);
    if (!batch_writer.Start()) {
        std::cerr << "Failed to start batch writer" << std::endl;
        server->Shutdown();
        return 1;
    }

    // Start HTTP server for metrics and health
    httplib::Server http_server;

    // Metrics endpoint
    http_server.Get("/metrics", [&metrics](const httplib::Request&, httplib::Response& res) {
        res.set_content(metrics->ExportPrometheus(), "text/plain");
    });

    // Health endpoint
    http_server.Get("/health", [&config](const httplib::Request&, httplib::Response& res) {
        res.set_content(
            "{\"status\":\"healthy\",\"version\":\"" + config.version + "\"}",
            "application/json"
        );
    });

    // Start HTTP server in a separate thread
    std::thread http_thread([&http_server, &config]() {
        std::cout << "HTTP server listening on " << config.http_address << std::endl;

        // Parse address
        size_t colon_pos = config.http_address.find(':');
        std::string host = config.http_address.substr(0, colon_pos);
        int port = std::stoi(config.http_address.substr(colon_pos + 1));

        http_server.listen(host.c_str(), port);
    });

    std::cout << "\nCollector is running. Press Ctrl+C to stop.\n" << std::endl;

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

    batch_writer.Stop();
    server->Shutdown();

    std::cout << "Collector stopped" << std::endl;
    return 0;
}
