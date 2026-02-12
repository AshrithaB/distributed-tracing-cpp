#pragma once

#include "../tracer/trace_id.h"
#include <string>

namespace tracing {

// Sampling decision
struct SamplingResult {
    bool sampled;
    std::string reason;
};

// Sampler interface - decides whether to trace a request
class Sampler {
public:
    virtual ~Sampler() = default;

    // Make sampling decision for a trace
    virtual SamplingResult ShouldSample(
        const TraceId& trace_id,
        const std::string& operation_name
    ) = 0;

    // Description of the sampler
    virtual std::string Description() const = 0;
};

} // namespace tracing
