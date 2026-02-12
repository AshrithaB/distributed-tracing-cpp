#include "../../include/sampler/const_sampler.h"

namespace tracing {

SamplingResult ConstSampler::ShouldSample(
    const TraceId& trace_id,
    const std::string& operation_name
) {
    return SamplingResult{
        decision_,
        decision_ ? "always" : "never"
    };
}

std::string ConstSampler::Description() const {
    return decision_ ? "ConstSampler(always)" : "ConstSampler(never)";
}

} // namespace tracing
