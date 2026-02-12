#pragma once

#include "config.h"
#include "span_buffer.h"
#include "cassandra_writer.h"
#include "metrics.h"
#include <atomic>
#include <memory>
#include <thread>
#include <vector>

namespace tracing {
namespace collector {

// Background batch writer that reads from buffer and writes to Cassandra
class BatchWriter {
public:
    BatchWriter(
        std::shared_ptr<ConcurrentSpanBuffer> buffer,
        std::shared_ptr<Metrics> metrics,
        const CollectorConfig& config
    );

    ~BatchWriter();

    // Start writer threads
    bool Start();

    // Stop writer threads
    void Stop();

    // Check if running
    bool IsRunning() const { return running_.load(); }

private:
    void WriterLoop();

    std::shared_ptr<ConcurrentSpanBuffer> buffer_;
    std::shared_ptr<Metrics> metrics_;
    CollectorConfig config_;

    std::vector<std::thread> workers_;
    std::atomic<bool> running_{false};
};

}  // namespace collector
}  // namespace tracing
