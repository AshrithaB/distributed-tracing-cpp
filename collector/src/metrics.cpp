#include "collector/metrics.h"
#include <sstream>

namespace tracing {
namespace collector {

Metrics::Metrics()
    : start_time_(std::chrono::steady_clock::now()) {
}

void Metrics::IncrementSpansReceived(uint64_t count) {
    spans_received_.fetch_add(count);
}

void Metrics::IncrementSpansAccepted(uint64_t count) {
    spans_accepted_.fetch_add(count);
}

void Metrics::IncrementSpansDropped(uint64_t count) {
    spans_dropped_.fetch_add(count);
}

void Metrics::IncrementSpansWritten(uint64_t count) {
    spans_written_.fetch_add(count);
}

void Metrics::IncrementWriteErrors(uint64_t count) {
    write_errors_.fetch_add(count);
}

void Metrics::SetBufferSize(uint64_t size) {
    buffer_size_.store(size);
}

std::string Metrics::ExportPrometheus() const {
    std::ostringstream oss;

    // Uptime
    auto now = std::chrono::steady_clock::now();
    auto uptime_seconds = std::chrono::duration_cast<std::chrono::seconds>(
        now - start_time_
    ).count();

    oss << "# HELP collector_uptime_seconds Service uptime in seconds\n";
    oss << "# TYPE collector_uptime_seconds counter\n";
    oss << "collector_uptime_seconds " << uptime_seconds << "\n\n";

    oss << "# HELP collector_spans_received_total Total spans received\n";
    oss << "# TYPE collector_spans_received_total counter\n";
    oss << "collector_spans_received_total " << spans_received_.load() << "\n\n";

    oss << "# HELP collector_spans_accepted_total Total spans accepted\n";
    oss << "# TYPE collector_spans_accepted_total counter\n";
    oss << "collector_spans_accepted_total " << spans_accepted_.load() << "\n\n";

    oss << "# HELP collector_spans_dropped_total Total spans dropped\n";
    oss << "# TYPE collector_spans_dropped_total counter\n";
    oss << "collector_spans_dropped_total " << spans_dropped_.load() << "\n\n";

    oss << "# HELP collector_spans_written_total Total spans written to storage\n";
    oss << "# TYPE collector_spans_written_total counter\n";
    oss << "collector_spans_written_total " << spans_written_.load() << "\n\n";

    oss << "# HELP collector_write_errors_total Total write errors\n";
    oss << "# TYPE collector_write_errors_total counter\n";
    oss << "collector_write_errors_total " << write_errors_.load() << "\n\n";

    oss << "# HELP collector_buffer_size Current buffer size\n";
    oss << "# TYPE collector_buffer_size gauge\n";
    oss << "collector_buffer_size " << buffer_size_.load() << "\n\n";

    return oss.str();
}

}  // namespace collector
}  // namespace tracing
