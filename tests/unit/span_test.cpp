#include <gtest/gtest.h>

#include <thread>

#include "tracer/span.h"
#include "tracer/tracer.h"

using namespace tracing;

TEST(SpanTest, CreateSpan) {
  TracerConfig config;
  config.service_name = "test-service";
  Tracer tracer(config);

  auto span = tracer.StartSpan("test_operation");

  ASSERT_NE(span, nullptr);
  EXPECT_TRUE(span->Context().IsValid());
  EXPECT_TRUE(span->IsSampled());
}

TEST(SpanTest, SetTags) {
  TracerConfig config;
  config.service_name = "test-service";
  Tracer tracer(config);

  auto span = tracer.StartSpan("test_operation");

  // Test fluent API
  span->SetTag("string_tag", "value")
      .SetTag("int_tag", static_cast<int64_t>(42))
      .SetTag("double_tag", 3.14)
      .SetTag("bool_tag", true);

  span->Finish();

  // Verify proto span
  const auto& proto = span->GetProtoSpan();
  EXPECT_EQ(proto.tags_size(), 4);
}

TEST(SpanTest, SetStatus) {
  TracerConfig config;
  Tracer tracer(config);

  auto span = tracer.StartSpan("test_operation");
  span->SetStatus(tracing::proto::STATUS_CODE_ERROR);
  span->Finish();

  const auto& proto = span->GetProtoSpan();
  EXPECT_EQ(proto.status(), tracing::proto::STATUS_CODE_ERROR);
}

TEST(SpanTest, SetKind) {
  TracerConfig config;
  Tracer tracer(config);

  auto span = tracer.StartSpan("test_operation", tracing::proto::SPAN_KIND_CLIENT);
  span->Finish();

  const auto& proto = span->GetProtoSpan();
  EXPECT_EQ(proto.kind(), tracing::proto::SPAN_KIND_CLIENT);
}

TEST(SpanTest, Log) {
  TracerConfig config;
  Tracer tracer(config);

  auto span = tracer.StartSpan("test_operation");
  span->Log("Test log message");
  span->Finish();

  const auto& proto = span->GetProtoSpan();
  ASSERT_EQ(proto.logs_size(), 1);
  EXPECT_EQ(proto.logs(0).message(), "Test log message");
}

TEST(SpanTest, LogFields) {
  TracerConfig config;
  Tracer tracer(config);

  auto span = tracer.StartSpan("test_operation");

  std::vector<std::pair<std::string, std::string>> fields = {{"field1", "value1"},
                                                               {"field2", "value2"}};

  span->LogFields("Event occurred", fields);
  span->Finish();

  const auto& proto = span->GetProtoSpan();
  ASSERT_EQ(proto.logs_size(), 1);
  EXPECT_EQ(proto.logs(0).message(), "Event occurred");
  EXPECT_EQ(proto.logs(0).fields_size(), 2);
}

TEST(SpanTest, Duration) {
  TracerConfig config;
  Tracer tracer(config);

  auto span = tracer.StartSpan("test_operation");

  // Sleep for a bit
  std::this_thread::sleep_for(std::chrono::milliseconds(10));

  span->Finish();

  const auto& proto = span->GetProtoSpan();
  EXPECT_GT(proto.duration_us(), 0);
  EXPECT_GT(proto.duration_us(), 10000);  // At least 10ms
}

TEST(SpanTest, FinishOnce) {
  TracerConfig config;
  Tracer tracer(config);

  auto span = tracer.StartSpan("test_operation");
  span->Finish();

  auto duration1 = span->GetProtoSpan().duration_us();

  // Finish again should be no-op
  std::this_thread::sleep_for(std::chrono::milliseconds(10));
  span->Finish();

  auto duration2 = span->GetProtoSpan().duration_us();
  EXPECT_EQ(duration1, duration2);  // Duration should not change
}

TEST(SpanTest, ThreadSafety) {
  TracerConfig config;
  Tracer tracer(config);

  auto span = tracer.StartSpan("test_operation");

  // Concurrently add tags from multiple threads
  std::vector<std::thread> threads;
  for (int i = 0; i < 10; ++i) {
    threads.emplace_back([&span, i]() {
      for (int j = 0; j < 100; ++j) {
        span->SetTag("tag_" + std::to_string(i * 100 + j), "value");
      }
    });
  }

  for (auto& thread : threads) {
    thread.join();
  }

  span->Finish();

  const auto& proto = span->GetProtoSpan();
  EXPECT_EQ(proto.tags_size(), 1000);
}

TEST(SpanTest, RAIIScope) {
  TracerConfig config;
  Tracer tracer(config);

  auto span = tracer.StartSpan("test_operation");

  {
    Span::Scope scope(span.get());
    // Span should be finished when scope exits
  }

  // Verify span was finished
  const auto& proto = span->GetProtoSpan();
  EXPECT_GT(proto.duration_us(), 0);
}

TEST(SpanTest, SetOperationName) {
  TracerConfig config;
  Tracer tracer(config);

  auto span = tracer.StartSpan("initial_name");
  span->SetOperationName("updated_name");
  span->Finish();

  const auto& proto = span->GetProtoSpan();
  EXPECT_EQ(proto.operation_name(), "updated_name");
}
