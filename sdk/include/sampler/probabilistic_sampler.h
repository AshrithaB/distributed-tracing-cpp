#pragma once

#include "sampler.h"
#include <random>

namespace tracing {

// Probabilistic sampler - samples X% of traces
class ProbabilisticSampler : public Sampler {
public:
    // sampling_rate: 0.0 (never) to 1.0 (always)
    explicit ProbabilisticSampler(double sampling_rate);

    SamplingResult ShouldSample(
        const TraceId& trace_id,
        const std::string& operation_name
    ) override;

    std::string Description() const override;

    double GetSamplingRate() const { return sampling_rate_; }

private:
    double sampling_rate_;
    uint64_t threshold_;  // Derived from sampling_rate for fast comparison
};

} // namespace tracing
