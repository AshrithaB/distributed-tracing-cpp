#pragma once

#include "sampler.h"
#include <atomic>
#include <chrono>
#include <mutex>

namespace tracing {

// Rate-limiting sampler - allows max N traces per second
class RateLimitingSampler : public Sampler {
public:
    // max_traces_per_second: maximum number of traces to sample per second
    explicit RateLimitingSampler(double max_traces_per_second);

    SamplingResult ShouldSample(
        const TraceId& trace_id,
        const std::string& operation_name
    ) override;

    std::string Description() const override;

    double GetMaxTracesPerSecond() const { return max_traces_per_second_; }

private:
    double max_traces_per_second_;
    double credits_per_second_;
    double max_balance_;

    mutable std::mutex mutex_;
    double balance_;
    std::chrono::steady_clock::time_point last_tick_;

    void UpdateBalance();
};

} // namespace tracing
