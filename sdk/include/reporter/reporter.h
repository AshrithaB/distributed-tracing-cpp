#pragma once

#include "../tracer/span.h"
#include <memory>

namespace tracing {

// Reporter interface for sending finished spans
class Reporter {
public:
    virtual ~Reporter() = default;

    // Report a finished span (non-blocking)
    virtual void Report(const Span& span) = 0;

    // Flush any buffered spans (blocking)
    virtual void Flush() = 0;

    // Close the reporter and release resources
    virtual void Close() = 0;
};

using ReporterPtr = std::shared_ptr<Reporter>;

} // namespace tracing
