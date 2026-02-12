#pragma once

#include "span.pb.h"
#include <atomic>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <optional>
#include <vector>

namespace tracing {
namespace collector {

// Lock-free SPSC (Single Producer Single Consumer) ring buffer for spans
// Thread-safe for one producer thread and one consumer thread
class SpanBuffer {
public:
    explicit SpanBuffer(size_t capacity);
    ~SpanBuffer();

    // Try to push a span (returns false if buffer is full)
    bool TryPush(const proto::Span& span);

    // Try to pop a span (returns nullopt if buffer is empty)
    std::optional<proto::Span> TryPop();

    // Try to pop multiple spans (returns number of spans popped)
    size_t TryPopBatch(std::vector<proto::Span>& out, size_t max_count);

    // Get current size (approximate, for monitoring)
    size_t Size() const;

    // Get capacity
    size_t Capacity() const { return capacity_; }

    // Check if empty
    bool IsEmpty() const;

    // Check if full
    bool IsFull() const;

private:
    size_t capacity_;
    std::unique_ptr<proto::Span[]> buffer_;
    std::atomic<size_t> head_{0};
    std::atomic<size_t> tail_{0};
};

// Multi-producer, multi-consumer span buffer using mutex
// Slower than SpanBuffer but supports multiple threads
class ConcurrentSpanBuffer {
public:
    explicit ConcurrentSpanBuffer(size_t capacity);

    // Push spans (returns number of spans accepted)
    size_t Push(const std::vector<proto::Span>& spans);

    // Pop batch of spans
    size_t PopBatch(std::vector<proto::Span>& out, size_t max_count);

    // Get current size
    size_t Size() const;

    // Get dropped count
    uint64_t GetDroppedCount() const { return dropped_count_.load(); }

private:
    size_t capacity_;
    std::vector<proto::Span> buffer_;
    mutable std::mutex mutex_;
    std::condition_variable cv_;
    std::atomic<uint64_t> dropped_count_{0};
};

}  // namespace collector
}  // namespace tracing
