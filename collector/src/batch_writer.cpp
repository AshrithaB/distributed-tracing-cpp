#include "collector/batch_writer.h"
#include <iostream>

namespace tracing {
namespace collector {

BatchWriter::BatchWriter(
    std::shared_ptr<ConcurrentSpanBuffer> buffer,
    std::shared_ptr<Metrics> metrics,
    const CollectorConfig& config
) : buffer_(buffer),
    metrics_(metrics),
    config_(config) {
}

BatchWriter::~BatchWriter() {
    Stop();
}

bool BatchWriter::Start() {
    if (running_.load()) {
        return false;  // Already running
    }

    running_.store(true);

    // Start worker threads
    for (int i = 0; i < config_.num_writers; ++i) {
        workers_.emplace_back(&BatchWriter::WriterLoop, this);
    }

    std::cout << "Started " << config_.num_writers << " batch writer threads" << std::endl;
    return true;
}

void BatchWriter::Stop() {
    if (!running_.exchange(false)) {
        return;  // Already stopped
    }

    // Wait for workers to finish
    for (auto& worker : workers_) {
        if (worker.joinable()) {
            worker.join();
        }
    }

    workers_.clear();
    std::cout << "Stopped batch writer threads" << std::endl;
}

void BatchWriter::WriterLoop() {
    // Create Cassandra writer for this thread
    CassandraWriter writer(config_);

    if (!writer.Initialize()) {
        std::cerr << "Failed to initialize Cassandra writer" << std::endl;
        return;
    }

    std::vector<proto::Span> batch;
    batch.reserve(config_.batch_size);

    while (running_.load()) {
        batch.clear();

        // Pop batch from buffer (blocks if empty)
        size_t count = buffer_->PopBatch(batch, config_.batch_size);

        if (count == 0) {
            // Buffer might be shutting down
            if (!running_.load()) {
                break;
            }
            continue;
        }

        // Write batch to Cassandra
        bool success = writer.WriteBatch(batch);

        if (success) {
            metrics_->IncrementSpansWritten(count);
        } else {
            metrics_->IncrementWriteErrors(1);
            std::cerr << "Failed to write batch of " << count << " spans" << std::endl;
        }

        // Update buffer size metric
        metrics_->SetBufferSize(buffer_->Size());
    }

    writer.Close();
}

}  // namespace collector
}  // namespace tracing
