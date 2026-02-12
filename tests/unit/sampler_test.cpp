#include <gtest/gtest.h>
#include <unordered_set>
#include <thread>
#include <chrono>

#include "sampler/const_sampler.h"
#include "sampler/probabilistic_sampler.h"
#include "sampler/rate_limiting_sampler.h"
#include "tracer/trace_id.h"

using namespace tracing;

class SamplerTest : public ::testing::Test {};

// Test ConstSampler - Always
TEST_F(SamplerTest, ConstSampler_AlwaysSample) {
    auto sampler = ConstSampler::AlwaysSample();

    EXPECT_EQ("ConstSampler(always)", sampler->Description());

    for (int i = 0; i < 100; ++i) {
        auto trace_id = TraceId::Generate();
        auto result = sampler->ShouldSample(trace_id, "test-op");
        EXPECT_TRUE(result.sampled);
        EXPECT_EQ("always", result.reason);
    }
}

// Test ConstSampler - Never
TEST_F(SamplerTest, ConstSampler_NeverSample) {
    auto sampler = ConstSampler::NeverSample();

    EXPECT_EQ("ConstSampler(never)", sampler->Description());

    for (int i = 0; i < 100; ++i) {
        auto trace_id = TraceId::Generate();
        auto result = sampler->ShouldSample(trace_id, "test-op");
        EXPECT_FALSE(result.sampled);
        EXPECT_EQ("never", result.reason);
    }
}

// Test ProbabilisticSampler - 50% rate
TEST_F(SamplerTest, ProbabilisticSampler_FiftyPercent) {
    ProbabilisticSampler sampler(0.5);

    EXPECT_EQ(0.5, sampler.GetSamplingRate());
    EXPECT_EQ("ProbabilisticSampler(rate=0.5)", sampler.Description());

    int sampled_count = 0;
    const int num_traces = 10000;

    for (int i = 0; i < num_traces; ++i) {
        auto trace_id = TraceId::Generate();
        auto result = sampler.ShouldSample(trace_id, "test-op");
        if (result.sampled) {
            sampled_count++;
        }
    }

    // Should be approximately 50% (allow 5% margin)
    double actual_rate = static_cast<double>(sampled_count) / num_traces;
    EXPECT_NEAR(0.5, actual_rate, 0.05);
}

// Test ProbabilisticSampler - 10% rate
TEST_F(SamplerTest, ProbabilisticSampler_TenPercent) {
    ProbabilisticSampler sampler(0.1);

    EXPECT_EQ(0.1, sampler.GetSamplingRate());

    int sampled_count = 0;
    const int num_traces = 10000;

    for (int i = 0; i < num_traces; ++i) {
        auto trace_id = TraceId::Generate();
        auto result = sampler.ShouldSample(trace_id, "test-op");
        if (result.sampled) {
            sampled_count++;
        }
    }

    // Should be approximately 10% (allow 3% margin)
    double actual_rate = static_cast<double>(sampled_count) / num_traces;
    EXPECT_NEAR(0.1, actual_rate, 0.03);
}

// Test ProbabilisticSampler - 100% rate
TEST_F(SamplerTest, ProbabilisticSampler_AlwaysSample) {
    ProbabilisticSampler sampler(1.0);

    for (int i = 0; i < 1000; ++i) {
        auto trace_id = TraceId::Generate();
        auto result = sampler.ShouldSample(trace_id, "test-op");
        EXPECT_TRUE(result.sampled);
    }
}

// Test ProbabilisticSampler - 0% rate
TEST_F(SamplerTest, ProbabilisticSampler_NeverSample) {
    ProbabilisticSampler sampler(0.0);

    for (int i = 0; i < 1000; ++i) {
        auto trace_id = TraceId::Generate();
        auto result = sampler.ShouldSample(trace_id, "test-op");
        EXPECT_FALSE(result.sampled);
    }
}

// Test ProbabilisticSampler - Deterministic (same trace ID)
TEST_F(SamplerTest, ProbabilisticSampler_Deterministic) {
    ProbabilisticSampler sampler(0.5);

    auto trace_id = TraceId::Generate();

    // Same trace ID should always give same result
    auto result1 = sampler.ShouldSample(trace_id, "op1");
    auto result2 = sampler.ShouldSample(trace_id, "op2");
    auto result3 = sampler.ShouldSample(trace_id, "op3");

    EXPECT_EQ(result1.sampled, result2.sampled);
    EXPECT_EQ(result2.sampled, result3.sampled);
}

// Test RateLimitingSampler - Basic
TEST_F(SamplerTest, RateLimitingSampler_Basic) {
    RateLimitingSampler sampler(10.0);  // 10 traces per second

    EXPECT_EQ(10.0, sampler.GetMaxTracesPerSecond());
    EXPECT_EQ("RateLimitingSampler(max=10/sec)", sampler.Description());

    int sampled_count = 0;

    // Try to sample 20 times immediately
    for (int i = 0; i < 20; ++i) {
        auto trace_id = TraceId::Generate();
        auto result = sampler.ShouldSample(trace_id, "test-op");
        if (result.sampled) {
            sampled_count++;
        }
    }

    // Should sample approximately 10 (the initial budget)
    EXPECT_LE(sampled_count, 11);  // Allow 1 extra due to timing
    EXPECT_GE(sampled_count, 9);   // Allow 1 less due to timing
}

// Test RateLimitingSampler - Over time
TEST_F(SamplerTest, RateLimitingSampler_OverTime) {
    RateLimitingSampler sampler(10.0);  // 10 traces per second (lower rate for more predictable test)

    int sampled_count = 0;
    auto start = std::chrono::steady_clock::now();

    // Sample for 500ms
    while (true) {
        auto now = std::chrono::steady_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
            now - start
        ).count();

        if (elapsed >= 500) {
            break;
        }

        auto trace_id = TraceId::Generate();
        auto result = sampler.ShouldSample(trace_id, "test-op");
        if (result.sampled) {
            sampled_count++;
        }

        // Small sleep to avoid busy loop consuming all credits instantly
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    // In 0.5 seconds at 10/sec, we should get approximately 5 samples + initial balance (~10)
    // Allow wide margin due to timing variations
    EXPECT_GE(sampled_count, 3);
    EXPECT_LE(sampled_count, 17);
}

// Test RateLimitingSampler - Burst then wait
TEST_F(SamplerTest, RateLimitingSampler_BurstAndRefill) {
    RateLimitingSampler sampler(10.0);  // 10 traces per second

    int first_burst = 0;

    // First burst - should get ~10
    for (int i = 0; i < 20; ++i) {
        auto trace_id = TraceId::Generate();
        auto result = sampler.ShouldSample(trace_id, "test-op");
        if (result.sampled) {
            first_burst++;
        }
    }

    EXPECT_LE(first_burst, 11);
    EXPECT_GE(first_burst, 9);

    // Wait 200ms (should refill ~2 credits at 10/sec)
    std::this_thread::sleep_for(std::chrono::milliseconds(200));

    int second_burst = 0;
    for (int i = 0; i < 10; ++i) {
        auto trace_id = TraceId::Generate();
        auto result = sampler.ShouldSample(trace_id, "test-op");
        if (result.sampled) {
            second_burst++;
        }
    }

    // Should get approximately 2 more samples (allow margin)
    EXPECT_GE(second_burst, 1);
    EXPECT_LE(second_burst, 3);
}

// Test RateLimitingSampler - Zero rate
TEST_F(SamplerTest, RateLimitingSampler_ZeroRate) {
    RateLimitingSampler sampler(0.0);

    // Should never sample
    for (int i = 0; i < 100; ++i) {
        auto trace_id = TraceId::Generate();
        auto result = sampler.ShouldSample(trace_id, "test-op");
        EXPECT_FALSE(result.sampled);
        EXPECT_EQ("rate_limit_exceeded", result.reason);
    }
}
