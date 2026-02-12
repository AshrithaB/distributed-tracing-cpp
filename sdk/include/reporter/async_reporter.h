#pragma once

#include "reporter.h"
#include "../tracer/span.h"
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <queue>
#include <thread>

namespace tracing {

// Configuration for AsyncReporter
struct AsyncReporterConfig {
    size_t max_queue_size = 10000;      // Max spans in queue
    size_t batch_size = 100;             // Send batch when this many spans accumulated
    std::chrono::milliseconds flush_interval{1000};  // Or after this timeout
    size_t num_workers = 1;              // Number of worker threads
};

// Async reporter with batching and background workers
class AsyncReporter : public Reporter {
public:
    explicit AsyncReporter(
        ReporterPtr underlying_reporter,
        const AsyncReporterConfig& config = AsyncReporterConfig{}
    );

    ~AsyncReporter() override;

    void Report(const Span& span) override;
    void Flush() override;
    void Close() override;

    // Metrics
    size_t GetQueueSize() const;
    uint64_t GetDroppedCount() const;
    uint64_t GetReportedCount() const;

private:
    void WorkerLoop();
    void ProcessBatch(std::vector<proto::Span>& batch);

    ReporterPtr underlying_reporter_;
    AsyncReporterConfig config_;

    std::queue<proto::Span> queue_;
    mutable std::mutex mutex_;
    std::condition_variable cv_;

    std::vector<std::thread> workers_;
    std::atomic<bool> stopped_{false};

    std::atomic<uint64_t> dropped_count_{0};
    std::atomic<uint64_t> reported_count_{0};
};

} // namespace tracing
