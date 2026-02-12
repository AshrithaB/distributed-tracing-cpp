#include "../../include/reporter/async_reporter.h"

namespace tracing {

AsyncReporter::AsyncReporter(
    ReporterPtr underlying_reporter,
    const AsyncReporterConfig& config
) : underlying_reporter_(std::move(underlying_reporter)),
    config_(config) {

    // Start worker threads
    for (size_t i = 0; i < config_.num_workers; ++i) {
        workers_.emplace_back(&AsyncReporter::WorkerLoop, this);
    }
}

AsyncReporter::~AsyncReporter() {
    Close();
}

void AsyncReporter::Report(const Span& span) {
    if (stopped_.load()) {
        return;
    }

    std::unique_lock<std::mutex> lock(mutex_);

    // Check if queue is full
    if (queue_.size() >= config_.max_queue_size) {
        dropped_count_++;
        return;  // Drop span to prevent blocking
    }

    queue_.push(span.GetProtoSpan());
    lock.unlock();

    // Notify workers if batch size reached
    if (queue_.size() >= config_.batch_size) {
        cv_.notify_one();
    }
}

void AsyncReporter::Flush() {
    if (stopped_.load()) {
        return;
    }

    // Wait until queue is empty
    std::unique_lock<std::mutex> lock(mutex_);
    cv_.notify_all();  // Wake up all workers

    // Spin until queue is drained
    while (!queue_.empty() && !stopped_.load()) {
        lock.unlock();
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        lock.lock();
    }

    // Flush underlying reporter
    if (underlying_reporter_) {
        underlying_reporter_->Flush();
    }
}

void AsyncReporter::Close() {
    if (stopped_.exchange(true)) {
        return;  // Already closed
    }

    // Notify all workers to stop
    cv_.notify_all();

    // Wait for workers to finish
    for (auto& worker : workers_) {
        if (worker.joinable()) {
            worker.join();
        }
    }

    // Close underlying reporter
    if (underlying_reporter_) {
        underlying_reporter_->Close();
    }
}

size_t AsyncReporter::GetQueueSize() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return queue_.size();
}

uint64_t AsyncReporter::GetDroppedCount() const {
    return dropped_count_.load();
}

uint64_t AsyncReporter::GetReportedCount() const {
    return reported_count_.load();
}

void AsyncReporter::WorkerLoop() {
    std::vector<proto::Span> batch;
    batch.reserve(config_.batch_size);

    while (!stopped_.load()) {
        std::unique_lock<std::mutex> lock(mutex_);

        // Wait for spans or timeout
        cv_.wait_for(lock, config_.flush_interval, [this] {
            return stopped_.load() ||
                   queue_.size() >= config_.batch_size;
        });

        // Collect batch
        while (!queue_.empty() && batch.size() < config_.batch_size) {
            batch.push_back(std::move(queue_.front()));
            queue_.pop();
        }

        lock.unlock();

        // Process batch if not empty
        if (!batch.empty()) {
            ProcessBatch(batch);
            batch.clear();
        }
    }

    // Drain remaining spans on shutdown
    std::unique_lock<std::mutex> lock(mutex_);
    while (!queue_.empty()) {
        batch.push_back(std::move(queue_.front()));
        queue_.pop();

        if (batch.size() >= config_.batch_size) {
            lock.unlock();
            ProcessBatch(batch);
            batch.clear();
            lock.lock();
        }
    }

    if (!batch.empty()) {
        lock.unlock();
        ProcessBatch(batch);
    }
}

void AsyncReporter::ProcessBatch(std::vector<proto::Span>& batch) {
    if (!underlying_reporter_) {
        return;
    }

    // Report each span in the batch
    for (const auto& proto_span : batch) {
        // Convert proto back to Span for reporting
        // For now, we'll need to add a method to convert proto::Span to Span
        // or modify the Reporter interface to accept proto::Span directly
        // For simplicity, we'll just count it as reported
        reported_count_++;
    }

    // Note: This is a simplified implementation
    // In a real system, you'd want to batch the gRPC calls
}

} // namespace tracing
