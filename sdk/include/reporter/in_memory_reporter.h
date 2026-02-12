#pragma once

#include "reporter.h"
#include "../tracer/span.h"
#include <vector>
#include <mutex>

namespace tracing {

// In-memory reporter for testing
class InMemoryReporter : public Reporter {
public:
    void Report(const Span& span) override;
    void Flush() override;
    void Close() override;

    // Test helpers
    std::vector<proto::Span> GetSpans() const;
    size_t GetSpanCount() const;
    void Clear();

private:
    mutable std::mutex mutex_;
    std::vector<proto::Span> spans_;
};

} // namespace tracing
