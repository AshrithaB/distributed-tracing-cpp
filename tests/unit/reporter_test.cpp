#include <gtest/gtest.h>
#include <thread>
#include <vector>

#include "reporter/in_memory_reporter.h"
#include "reporter/async_reporter.h"
#include "tracer/tracer.h"

using namespace tracing;

class ReporterTest : public ::testing::Test {
protected:
    void SetUp() override {
        config_.service_name = "test-service";
    }

    TracerConfig config_;
};

// Test InMemoryReporter basic functionality
TEST_F(ReporterTest, InMemoryReporter_BasicUsage) {
    auto reporter = std::make_shared<InMemoryReporter>();
    config_.reporter = reporter;

    Tracer tracer(config_);

    // Create and finish a span
    auto span = tracer.StartSpan("test-operation");
    span->SetTag("key", "value");
    span->Finish();

    // Verify span was reported
    EXPECT_EQ(1, reporter->GetSpanCount());

    auto spans = reporter->GetSpans();
    ASSERT_EQ(1, spans.size());
    EXPECT_EQ("test-operation", spans[0].operation_name());
    EXPECT_EQ("test-service", spans[0].service_name());
}

// Test InMemoryReporter with multiple spans
TEST_F(ReporterTest, InMemoryReporter_MultipleSpans) {
    auto reporter = std::make_shared<InMemoryReporter>();
    config_.reporter = reporter;

    Tracer tracer(config_);

    // Create multiple spans
    for (int i = 0; i < 10; ++i) {
        auto span = tracer.StartSpan("operation-" + std::to_string(i));
        span->Finish();
    }

    EXPECT_EQ(10, reporter->GetSpanCount());
}

// Test InMemoryReporter Clear
TEST_F(ReporterTest, InMemoryReporter_Clear) {
    auto reporter = std::make_shared<InMemoryReporter>();
    config_.reporter = reporter;

    Tracer tracer(config_);

    auto span = tracer.StartSpan("test");
    span->Finish();

    EXPECT_EQ(1, reporter->GetSpanCount());

    reporter->Clear();
    EXPECT_EQ(0, reporter->GetSpanCount());
}

// Test AsyncReporter basic batching
TEST_F(ReporterTest, AsyncReporter_Batching) {
    auto underlying = std::make_shared<InMemoryReporter>();

    AsyncReporterConfig async_config;
    async_config.batch_size = 10;
    async_config.flush_interval = std::chrono::milliseconds(100);

    auto reporter = std::make_shared<AsyncReporter>(underlying, async_config);
    config_.reporter = reporter;

    Tracer tracer(config_);

    // Create 25 spans (should trigger 2 batches of 10, plus remaining 5)
    for (int i = 0; i < 25; ++i) {
        auto span = tracer.StartSpan("operation-" + std::to_string(i));
        span->Finish();
    }

    // Flush to ensure all spans are processed
    reporter->Flush();

    EXPECT_EQ(25, reporter->GetReportedCount());
    EXPECT_EQ(0, reporter->GetDroppedCount());
}

// Test AsyncReporter queue overflow
TEST_F(ReporterTest, AsyncReporter_QueueOverflow) {
    auto underlying = std::make_shared<InMemoryReporter>();

    AsyncReporterConfig async_config;
    async_config.max_queue_size = 100;
    async_config.batch_size = 1000;  // Large batch size to prevent processing
    async_config.flush_interval = std::chrono::seconds(10);  // Long interval

    auto reporter = std::make_shared<AsyncReporter>(underlying, async_config);
    config_.reporter = reporter;

    Tracer tracer(config_);

    // Create more spans than queue can hold
    for (int i = 0; i < 150; ++i) {
        auto span = tracer.StartSpan("operation-" + std::to_string(i));
        span->Finish();
    }

    // Some spans should be dropped
    EXPECT_GT(reporter->GetDroppedCount(), 0);

    reporter->Close();
}

// Test AsyncReporter flush
TEST_F(ReporterTest, AsyncReporter_Flush) {
    auto underlying = std::make_shared<InMemoryReporter>();

    AsyncReporterConfig async_config;
    async_config.batch_size = 1000;  // Large batch
    async_config.flush_interval = std::chrono::seconds(10);  // Long interval

    auto reporter = std::make_shared<AsyncReporter>(underlying, async_config);
    config_.reporter = reporter;

    Tracer tracer(config_);

    // Create spans
    for (int i = 0; i < 50; ++i) {
        auto span = tracer.StartSpan("operation-" + std::to_string(i));
        span->Finish();
    }

    // Before flush, queue might not be empty
    EXPECT_GT(reporter->GetQueueSize(), 0);

    // Flush should process all spans
    reporter->Flush();

    EXPECT_EQ(0, reporter->GetQueueSize());
    EXPECT_EQ(50, reporter->GetReportedCount());
}

// Test AsyncReporter with time-based flush
TEST_F(ReporterTest, AsyncReporter_TimeBasedFlush) {
    auto underlying = std::make_shared<InMemoryReporter>();

    AsyncReporterConfig async_config;
    async_config.batch_size = 1000;  // Large batch size
    async_config.flush_interval = std::chrono::milliseconds(200);  // Short interval

    auto reporter = std::make_shared<AsyncReporter>(underlying, async_config);
    config_.reporter = reporter;

    Tracer tracer(config_);

    // Create a few spans (less than batch size)
    for (int i = 0; i < 5; ++i) {
        auto span = tracer.StartSpan("operation-" + std::to_string(i));
        span->Finish();
    }

    // Wait for time-based flush
    std::this_thread::sleep_for(std::chrono::milliseconds(300));

    // Spans should be processed due to timeout
    EXPECT_GT(reporter->GetReportedCount(), 0);
}

// Test AsyncReporter concurrent reporting
TEST_F(ReporterTest, AsyncReporter_ConcurrentReporting) {
    auto underlying = std::make_shared<InMemoryReporter>();

    AsyncReporterConfig async_config;
    async_config.batch_size = 50;
    async_config.num_workers = 4;

    auto reporter = std::make_shared<AsyncReporter>(underlying, async_config);
    config_.reporter = reporter;

    Tracer tracer(config_);

    // Create spans from multiple threads
    std::vector<std::thread> threads;
    for (int t = 0; t < 10; ++t) {
        threads.emplace_back([&tracer, t]() {
            for (int i = 0; i < 100; ++i) {
                auto span = tracer.StartSpan(
                    "operation-" + std::to_string(t) + "-" + std::to_string(i)
                );
                span->SetTag("thread", static_cast<int64_t>(t));
                span->Finish();
            }
        });
    }

    // Wait for all threads
    for (auto& thread : threads) {
        thread.join();
    }

    // Flush and verify
    reporter->Flush();

    EXPECT_EQ(1000, reporter->GetReportedCount());
    EXPECT_EQ(0, reporter->GetDroppedCount());
}
