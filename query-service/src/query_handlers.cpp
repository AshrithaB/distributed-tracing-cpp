#include "query-service/query_handlers.h"
#include <iostream>
#include <chrono>
#include <sstream>
#include <iomanip>

namespace tracing {
namespace query_service {

QueryHandlers::QueryHandlers(std::shared_ptr<CassandraReader> reader,
                            const QueryServiceConfig& config,
                            std::shared_ptr<QueryMetrics> metrics)
    : reader_(reader), config_(config), metrics_(metrics) {
}

void QueryHandlers::RegisterHandlers(httplib::Server& server) {
    // GET /api/traces/:trace_id
    server.Get(R"(/api/traces/([0-9a-fA-F]{32}))", [this](const httplib::Request& req, httplib::Response& res) {
        HandleGetTrace(req, res);
    });

    // GET /api/traces (search)
    server.Get("/api/traces", [this](const httplib::Request& req, httplib::Response& res) {
        HandleSearchTraces(req, res);
    });

    // GET /api/services
    server.Get("/api/services", [this](const httplib::Request& req, httplib::Response& res) {
        HandleGetServices(req, res);
    });

    // GET /api/operations
    server.Get("/api/operations", [this](const httplib::Request& req, httplib::Response& res) {
        HandleGetOperations(req, res);
    });

    // GET /health
    server.Get("/health", [this](const httplib::Request& req, httplib::Response& res) {
        HandleHealth(req, res);
    });

    std::cout << "Registered all HTTP handlers" << std::endl;
}

void QueryHandlers::HandleGetTrace(const httplib::Request& req, httplib::Response& res) {
    if (metrics_) metrics_->IncrementGetTraceRequests();

    // Extract trace_id from matches
    std::string trace_id_hex = req.matches[1];

    // Validate format
    if (!IsValidHex(trace_id_hex) || trace_id_hex.length() != 32) {
        if (metrics_) metrics_->IncrementErrors();
        auto error_json = JsonSerializer::SerializeError("Invalid trace_id format", 400);
        res.status = 400;
        res.set_content(error_json.dump(), "application/json");
        return;
    }

    // Convert hex to bytes
    std::string trace_id_bytes = HexToBytes(trace_id_hex);

    // Query Cassandra
    auto spans = reader_->GetTraceById(trace_id_bytes);

    if (spans.empty()) {
        if (metrics_) metrics_->IncrementErrors();
        auto error_json = JsonSerializer::SerializeError("Trace not found", 404);
        res.status = 404;
        res.set_content(error_json.dump(), "application/json");
        return;
    }

    // Build trace response
    auto trace_response = trace_builder_.BuildTrace(spans);

    // Serialize to JSON
    auto json = JsonSerializer::SerializeTrace(trace_response);

    res.status = 200;
    res.set_content(json.dump(), "application/json");
    if (metrics_) metrics_->IncrementSuccessfulQueries();
}

void QueryHandlers::HandleSearchTraces(const httplib::Request& req, httplib::Response& res) {
    if (metrics_) metrics_->IncrementSearchRequests();

    // Get query parameters
    std::string service_name = req.get_param_value("service");
    std::string operation_name = req.get_param_value("operation");
    std::string start_time_str = req.get_param_value("start");
    std::string end_time_str = req.get_param_value("end");
    std::string limit_str = req.get_param_value("limit");

    // Validate required parameters
    if (service_name.empty()) {
        if (metrics_) metrics_->IncrementErrors();
        auto error_json = JsonSerializer::SerializeError("Missing required parameter: service", 400);
        res.status = 400;
        res.set_content(error_json.dump(), "application/json");
        return;
    }

    // Parse limit
    int limit = config_.default_limit;
    if (!limit_str.empty()) {
        try {
            limit = std::stoi(limit_str);
            if (limit <= 0 || limit > config_.max_limit) {
                limit = config_.default_limit;
            }
        } catch (...) {
            limit = config_.default_limit;
        }
    }

    // Parse timestamps (default to last hour if not specified)
    auto now_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();

    auto lookback_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        config_.default_lookback).count();

    int64_t end_time_ms = ParseTimestamp(end_time_str, now_ms);
    int64_t start_time_ms = ParseTimestamp(start_time_str, end_time_ms - lookback_ms);

    // Query Cassandra
    QueryResult query_result;
    if (operation_name.empty()) {
        query_result = reader_->SearchByService(service_name, start_time_ms, end_time_ms, limit);
    } else {
        query_result = reader_->SearchByOperation(service_name, operation_name,
                                                  start_time_ms, end_time_ms, limit);
    }

    // Build search response
    auto search_response = trace_builder_.BuildSearchResults(query_result.spans);

    // Serialize to JSON
    auto json = JsonSerializer::SerializeSearchResults(search_response);

    res.status = 200;
    res.set_content(json.dump(), "application/json");
    if (metrics_) metrics_->IncrementSuccessfulQueries();
}

void QueryHandlers::HandleGetServices(const httplib::Request& req, httplib::Response& res) {
    if (metrics_) metrics_->IncrementGetServicesRequests();

    // Query Cassandra
    auto services = reader_->GetServices();

    // Serialize to JSON
    auto json = JsonSerializer::SerializeServices(services);

    res.status = 200;
    res.set_content(json.dump(), "application/json");
    if (metrics_) metrics_->IncrementSuccessfulQueries();
}

void QueryHandlers::HandleGetOperations(const httplib::Request& req, httplib::Response& res) {
    if (metrics_) metrics_->IncrementGetOperationsRequests();

    // Get query parameter
    std::string service_name = req.get_param_value("service");

    if (service_name.empty()) {
        if (metrics_) metrics_->IncrementErrors();
        auto error_json = JsonSerializer::SerializeError("Missing required parameter: service", 400);
        res.status = 400;
        res.set_content(error_json.dump(), "application/json");
        return;
    }

    // Query Cassandra
    auto operations = reader_->GetOperations(service_name);

    // Serialize to JSON
    auto json = JsonSerializer::SerializeOperations(operations);

    res.status = 200;
    res.set_content(json.dump(), "application/json");
    if (metrics_) metrics_->IncrementSuccessfulQueries();
}

void QueryHandlers::HandleHealth(const httplib::Request& req, httplib::Response& res) {
    bool healthy = reader_->IsConnected();

    auto json = JsonSerializer::SerializeHealth(healthy);

    res.status = healthy ? 200 : 503;
    res.set_content(json.dump(), "application/json");
}

std::string QueryHandlers::HexToBytes(const std::string& hex) {
    std::string bytes;
    bytes.reserve(hex.length() / 2);

    for (size_t i = 0; i < hex.length(); i += 2) {
        std::string byte_str = hex.substr(i, 2);
        char byte = static_cast<char>(std::stoi(byte_str, nullptr, 16));
        bytes.push_back(byte);
    }

    return bytes;
}

bool QueryHandlers::IsValidHex(const std::string& hex) {
    for (char c : hex) {
        if (!std::isxdigit(c)) {
            return false;
        }
    }
    return true;
}

int64_t QueryHandlers::ParseTimestamp(const std::string& ts_str, int64_t default_value) {
    if (ts_str.empty()) {
        return default_value;
    }

    try {
        // Expect milliseconds since epoch
        return std::stoll(ts_str);
    } catch (...) {
        return default_value;
    }
}

}  // namespace query_service
}  // namespace tracing
