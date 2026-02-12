#include "../../include/reporter/in_memory_reporter.h"

namespace tracing {

void InMemoryReporter::Report(const Span& span) {
    std::lock_guard<std::mutex> lock(mutex_);
    spans_.push_back(span.GetProtoSpan());
}

void InMemoryReporter::Flush() {
    // No-op for in-memory reporter
}

void InMemoryReporter::Close() {
    // No-op for in-memory reporter
}

std::vector<proto::Span> InMemoryReporter::GetSpans() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return spans_;
}

size_t InMemoryReporter::GetSpanCount() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return spans_.size();
}

void InMemoryReporter::Clear() {
    std::lock_guard<std::mutex> lock(mutex_);
    spans_.clear();
}

} // namespace tracing
