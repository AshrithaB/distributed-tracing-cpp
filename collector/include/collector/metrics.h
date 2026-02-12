#pragma once

#include <atomic>
#include <chrono>
#include <string>

namespace tracing {
namespace collector {

// Prometheus-style metrics for the collector
class Metrics {
public:
    Metrics();

    // Increment counters
    void IncrementSpansReceived(uint64_t count = 1);
    void IncrementSpansAccepted(uint64_t count = 1);
    void IncrementSpansDropped(uint64_t count = 1);
    void IncrementSpansWritten(uint64_t count = 1);
    void IncrementWriteErrors(uint64_t count = 1);

    // Update buffer size
    void SetBufferSize(uint64_t size);

    // Export metrics in Prometheus text format
    std::string ExportPrometheus() const;

    // Get individual metrics
    uint64_t GetSpansReceived() const { return spans_received_.load(); }
    uint64_t GetSpansAccepted() const { return spans_accepted_.load(); }
    uint64_t GetSpansDropped() const { return spans_dropped_.load(); }
    uint64_t GetSpansWritten() const { return spans_written_.load(); }
    uint64_t GetWriteErrors() const { return write_errors_.load(); }
    uint64_t GetBufferSize() const { return buffer_size_.load(); }

private:
    std::atomic<uint64_t> spans_received_{0};
    std::atomic<uint64_t> spans_accepted_{0};
    std::atomic<uint64_t> spans_dropped_{0};
    std::atomic<uint64_t> spans_written_{0};
    std::atomic<uint64_t> write_errors_{0};
    std::atomic<uint64_t> buffer_size_{0};

    std::chrono::steady_clock::time_point start_time_;
};

}  // namespace collector
}  // namespace tracing
