#include "query-service/metrics.h"
#include <sstream>

namespace tracing {
namespace query_service {

QueryMetrics::QueryMetrics()
    : start_time_(std::chrono::steady_clock::now()) {
}

void QueryMetrics::IncrementGetTraceRequests() {
    get_trace_requests_.fetch_add(1);
}

void QueryMetrics::IncrementSearchRequests() {
    search_requests_.fetch_add(1);
}

void QueryMetrics::IncrementGetServicesRequests() {
    get_services_requests_.fetch_add(1);
}

void QueryMetrics::IncrementGetOperationsRequests() {
    get_operations_requests_.fetch_add(1);
}

void QueryMetrics::IncrementErrors() {
    errors_.fetch_add(1);
}

void QueryMetrics::IncrementSuccessfulQueries() {
    successful_queries_.fetch_add(1);
}

std::string QueryMetrics::ExportPrometheus() const {
    std::ostringstream oss;

    // Uptime
    auto now = std::chrono::steady_clock::now();
    auto uptime_seconds = std::chrono::duration_cast<std::chrono::seconds>(
        now - start_time_
    ).count();

    oss << "# HELP query_service_uptime_seconds Service uptime in seconds\n";
    oss << "# TYPE query_service_uptime_seconds counter\n";
    oss << "query_service_uptime_seconds " << uptime_seconds << "\n\n";

    oss << "# HELP query_service_get_trace_requests_total Total get trace requests\n";
    oss << "# TYPE query_service_get_trace_requests_total counter\n";
    oss << "query_service_get_trace_requests_total " << get_trace_requests_.load() << "\n\n";

    oss << "# HELP query_service_search_requests_total Total search requests\n";
    oss << "# TYPE query_service_search_requests_total counter\n";
    oss << "query_service_search_requests_total " << search_requests_.load() << "\n\n";

    oss << "# HELP query_service_get_services_requests_total Total get services requests\n";
    oss << "# TYPE query_service_get_services_requests_total counter\n";
    oss << "query_service_get_services_requests_total " << get_services_requests_.load() << "\n\n";

    oss << "# HELP query_service_get_operations_requests_total Total get operations requests\n";
    oss << "# TYPE query_service_get_operations_requests_total counter\n";
    oss << "query_service_get_operations_requests_total " << get_operations_requests_.load() << "\n\n";

    oss << "# HELP query_service_errors_total Total errors\n";
    oss << "# TYPE query_service_errors_total counter\n";
    oss << "query_service_errors_total " << errors_.load() << "\n\n";

    oss << "# HELP query_service_successful_queries_total Total successful queries\n";
    oss << "# TYPE query_service_successful_queries_total counter\n";
    oss << "query_service_successful_queries_total " << successful_queries_.load() << "\n\n";

    return oss.str();
}

}  // namespace query_service
}  // namespace tracing
