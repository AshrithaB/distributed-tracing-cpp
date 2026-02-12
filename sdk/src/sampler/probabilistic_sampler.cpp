#include "../../include/sampler/probabilistic_sampler.h"
#include <sstream>
#include <cmath>

namespace tracing {

ProbabilisticSampler::ProbabilisticSampler(double sampling_rate)
    : sampling_rate_(std::max(0.0, std::min(1.0, sampling_rate))) {

    // Calculate threshold for fast comparison
    // We use the lower 64 bits of the trace ID for sampling decision
    threshold_ = static_cast<uint64_t>(sampling_rate_ * static_cast<double>(UINT64_MAX));
}

SamplingResult ProbabilisticSampler::ShouldSample(
    const TraceId& trace_id,
    const std::string& operation_name
) {
    // Use deterministic sampling based on trace ID
    // This ensures all spans in a trace have the same sampling decision
    const auto& bytes = trace_id.ToBytes();

    // Extract lower 64 bits as a uint64_t
    uint64_t value = 0;
    for (size_t i = 8; i < 16 && i < bytes.size(); ++i) {
        value = (value << 8) | bytes[i];
    }

    bool sampled = value <= threshold_;

    std::ostringstream reason;
    reason << "probabilistic(" << sampling_rate_ << ")";

    return SamplingResult{sampled, reason.str()};
}

std::string ProbabilisticSampler::Description() const {
    std::ostringstream oss;
    oss << "ProbabilisticSampler(rate=" << sampling_rate_ << ")";
    return oss.str();
}

} // namespace tracing
