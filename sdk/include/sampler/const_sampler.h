#pragma once

#include "sampler.h"
#include <memory>

namespace tracing {

// Sampler that always returns the same decision
class ConstSampler : public Sampler {
public:
    explicit ConstSampler(bool decision) : decision_(decision) {}

    SamplingResult ShouldSample(
        const TraceId& trace_id,
        const std::string& operation_name
    ) override;

    std::string Description() const override;

    // Factory methods
    static std::shared_ptr<ConstSampler> AlwaysSample() {
        return std::make_shared<ConstSampler>(true);
    }

    static std::shared_ptr<ConstSampler> NeverSample() {
        return std::make_shared<ConstSampler>(false);
    }

private:
    bool decision_;
};

} // namespace tracing
