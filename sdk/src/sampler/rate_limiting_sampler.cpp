#include "../../include/sampler/rate_limiting_sampler.h"
#include <sstream>
#include <algorithm>

namespace tracing {

RateLimitingSampler::RateLimitingSampler(double max_traces_per_second)
    : max_traces_per_second_(std::max(0.0, max_traces_per_second)),
      credits_per_second_(max_traces_per_second_),
      max_balance_(max_traces_per_second_ > 0.0 ? std::max(1.0, max_traces_per_second_) : 0.0),
      balance_(max_balance_),
      last_tick_(std::chrono::steady_clock::now()) {
}

SamplingResult RateLimitingSampler::ShouldSample(
    const TraceId& trace_id,
    const std::string& operation_name
) {
    std::lock_guard<std::mutex> lock(mutex_);

    UpdateBalance();

    // Try to consume 1 credit
    if (balance_ >= 1.0) {
        balance_ -= 1.0;
        return SamplingResult{
            true,
            "rate_limit_ok"
        };
    }

    return SamplingResult{
        false,
        "rate_limit_exceeded"
    };
}

std::string RateLimitingSampler::Description() const {
    std::ostringstream oss;
    oss << "RateLimitingSampler(max=" << max_traces_per_second_ << "/sec)";
    return oss.str();
}

void RateLimitingSampler::UpdateBalance() {
    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::duration<double>>(
        now - last_tick_
    ).count();

    last_tick_ = now;

    // Add credits based on elapsed time
    balance_ = std::min(
        max_balance_,
        balance_ + elapsed * credits_per_second_
    );
}

} // namespace tracing
