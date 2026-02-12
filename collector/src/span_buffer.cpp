#include "collector/span_buffer.h"
#include <algorithm>

namespace tracing {
namespace collector {

// SpanBuffer (Lock-free SPSC)
SpanBuffer::SpanBuffer(size_t capacity)
    : capacity_(capacity),
      buffer_(std::make_unique<proto::Span[]>(capacity)) {
}

SpanBuffer::~SpanBuffer() = default;

bool SpanBuffer::TryPush(const proto::Span& span) {
    size_t current_tail = tail_.load(std::memory_order_relaxed);
    size_t next_tail = (current_tail + 1) % capacity_;

    if (next_tail == head_.load(std::memory_order_acquire)) {
        return false;  // Buffer full
    }

    buffer_[current_tail] = span;
    tail_.store(next_tail, std::memory_order_release);
    return true;
}

std::optional<proto::Span> SpanBuffer::TryPop() {
    size_t current_head = head_.load(std::memory_order_relaxed);

    if (current_head == tail_.load(std::memory_order_acquire)) {
        return std::nullopt;  // Buffer empty
    }

    proto::Span span = std::move(buffer_[current_head]);
    head_.store((current_head + 1) % capacity_, std::memory_order_release);
    return span;
}

size_t SpanBuffer::TryPopBatch(std::vector<proto::Span>& out, size_t max_count) {
    size_t count = 0;
    while (count < max_count) {
        auto span = TryPop();
        if (!span) {
            break;
        }
        out.push_back(std::move(*span));
        count++;
    }
    return count;
}

size_t SpanBuffer::Size() const {
    size_t h = head_.load(std::memory_order_relaxed);
    size_t t = tail_.load(std::memory_order_relaxed);
    return (t >= h) ? (t - h) : (capacity_ - h + t);
}

bool SpanBuffer::IsEmpty() const {
    return head_.load(std::memory_order_relaxed) == tail_.load(std::memory_order_relaxed);
}

bool SpanBuffer::IsFull() const {
    size_t current_tail = tail_.load(std::memory_order_relaxed);
    size_t next_tail = (current_tail + 1) % capacity_;
    return next_tail == head_.load(std::memory_order_relaxed);
}

// ConcurrentSpanBuffer (MPMC with mutex)
ConcurrentSpanBuffer::ConcurrentSpanBuffer(size_t capacity)
    : capacity_(capacity) {
    buffer_.reserve(capacity);
}

size_t ConcurrentSpanBuffer::Push(const std::vector<proto::Span>& spans) {
    std::unique_lock<std::mutex> lock(mutex_);

    size_t accepted = 0;
    for (const auto& span : spans) {
        if (buffer_.size() < capacity_) {
            buffer_.push_back(span);
            accepted++;
        } else {
            dropped_count_++;
        }
    }

    if (accepted > 0) {
        lock.unlock();
        cv_.notify_one();
    }

    return accepted;
}

size_t ConcurrentSpanBuffer::PopBatch(std::vector<proto::Span>& out, size_t max_count) {
    std::unique_lock<std::mutex> lock(mutex_);

    // Wait for data if buffer is empty
    cv_.wait(lock, [this] { return !buffer_.empty(); });

    size_t count = std::min(max_count, buffer_.size());
    out.insert(out.end(),
               std::make_move_iterator(buffer_.begin()),
               std::make_move_iterator(buffer_.begin() + count));

    buffer_.erase(buffer_.begin(), buffer_.begin() + count);

    return count;
}

size_t ConcurrentSpanBuffer::Size() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return buffer_.size();
}

}  // namespace collector
}  // namespace tracing
