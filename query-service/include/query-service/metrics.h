#pragma once

#include <atomic>
#include <chrono>
#include <string>

namespace tracing {
namespace query_service {

// Prometheus-style metrics for the query service
class QueryMetrics {
public:
    QueryMetrics();

    // Increment counters
    void IncrementGetTraceRequests();
    void IncrementSearchRequests();
    void IncrementGetServicesRequests();
    void IncrementGetOperationsRequests();
    void IncrementErrors();

    // Track successful queries
    void IncrementSuccessfulQueries();

    // Export metrics in Prometheus text format
    std::string ExportPrometheus() const;

    // Get individual metrics
    uint64_t GetGetTraceRequests() const { return get_trace_requests_.load(); }
    uint64_t GetSearchRequests() const { return search_requests_.load(); }
    uint64_t GetGetServicesRequests() const { return get_services_requests_.load(); }
    uint64_t GetGetOperationsRequests() const { return get_operations_requests_.load(); }
    uint64_t GetErrors() const { return errors_.load(); }
    uint64_t GetSuccessfulQueries() const { return successful_queries_.load(); }

private:
    std::atomic<uint64_t> get_trace_requests_{0};
    std::atomic<uint64_t> search_requests_{0};
    std::atomic<uint64_t> get_services_requests_{0};
    std::atomic<uint64_t> get_operations_requests_{0};
    std::atomic<uint64_t> errors_{0};
    std::atomic<uint64_t> successful_queries_{0};

    std::chrono::steady_clock::time_point start_time_;
};

}  // namespace query_service
}  // namespace tracing
