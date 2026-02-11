#include <gtest/gtest.h>

#include "tracer/propagation.h"

using namespace tracing;

TEST(W3CPropagatorTest, InjectExtract) {
  W3CPropagator propagator;

  // Create a context
  TraceId trace_id = TraceId::Generate();
  SpanId span_id = SpanId::Generate();
  SpanContext context(trace_id, span_id, true);

  // Inject into headers
  HeaderCarrier headers;
  propagator.Inject(context, headers);

  // Verify traceparent header exists
  ASSERT_EQ(headers.count("traceparent"), 1);

  std::string traceparent = headers["traceparent"];
  EXPECT_EQ(traceparent.length(), 55);
  EXPECT_EQ(traceparent.substr(0, 3), "00-");  // Version

  // Extract from headers
  auto extracted = propagator.Extract(headers);
  ASSERT_TRUE(extracted.has_value());

  EXPECT_EQ(extracted->GetTraceId(), trace_id);
  EXPECT_EQ(extracted->GetSpanId(), span_id);
  EXPECT_EQ(extracted->IsSampled(), true);
}

TEST(W3CPropagatorTest, SampledFlag) {
  W3CPropagator propagator;

  // Test sampled = true
  {
    SpanContext context(TraceId::Generate(), SpanId::Generate(), true);
    HeaderCarrier headers;
    propagator.Inject(context, headers);

    std::string traceparent = headers["traceparent"];
    EXPECT_EQ(traceparent.substr(53, 2), "01");  // Sampled flag

    auto extracted = propagator.Extract(headers);
    ASSERT_TRUE(extracted.has_value());
    EXPECT_TRUE(extracted->IsSampled());
  }

  // Test sampled = false
  {
    SpanContext context(TraceId::Generate(), SpanId::Generate(), false);
    HeaderCarrier headers;
    propagator.Inject(context, headers);

    std::string traceparent = headers["traceparent"];
    EXPECT_EQ(traceparent.substr(53, 2), "00");  // Not sampled

    auto extracted = propagator.Extract(headers);
    ASSERT_TRUE(extracted.has_value());
    EXPECT_FALSE(extracted->IsSampled());
  }
}

TEST(W3CPropagatorTest, RoundTrip) {
  W3CPropagator propagator;

  // Test multiple round trips
  for (int i = 0; i < 100; ++i) {
    TraceId trace_id = TraceId::Generate();
    SpanId span_id = SpanId::Generate();
    bool sampled = (i % 2 == 0);
    SpanContext context(trace_id, span_id, sampled);

    HeaderCarrier headers;
    propagator.Inject(context, headers);

    auto extracted = propagator.Extract(headers);
    ASSERT_TRUE(extracted.has_value());

    EXPECT_EQ(extracted->GetTraceId(), trace_id);
    EXPECT_EQ(extracted->GetSpanId(), span_id);
    EXPECT_EQ(extracted->IsSampled(), sampled);
  }
}

TEST(W3CPropagatorTest, InvalidContext) {
  W3CPropagator propagator;

  // Invalid context should not inject
  SpanContext invalid_context;
  HeaderCarrier headers;
  propagator.Inject(invalid_context, headers);

  EXPECT_EQ(headers.count("traceparent"), 0);
}

TEST(W3CPropagatorTest, MissingHeader) {
  W3CPropagator propagator;

  HeaderCarrier headers;
  auto extracted = propagator.Extract(headers);

  EXPECT_FALSE(extracted.has_value());
}

TEST(W3CPropagatorTest, InvalidHeaderFormat) {
  W3CPropagator propagator;

  // Too short
  {
    HeaderCarrier headers;
    headers["traceparent"] = "00-abc";
    EXPECT_FALSE(propagator.Extract(headers).has_value());
  }

  // Wrong version
  {
    HeaderCarrier headers;
    headers["traceparent"] = "01-0af7651916cd43dd8448eb211c80319c-b7ad6b7169203331-01";
    EXPECT_FALSE(propagator.Extract(headers).has_value());
  }

  // Invalid trace ID
  {
    HeaderCarrier headers;
    headers["traceparent"] = "00-ZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZ-b7ad6b7169203331-01";
    EXPECT_FALSE(propagator.Extract(headers).has_value());
  }

  // Invalid span ID
  {
    HeaderCarrier headers;
    headers["traceparent"] = "00-0af7651916cd43dd8448eb211c80319c-ZZZZZZZZZZZZZZZZ-01";
    EXPECT_FALSE(propagator.Extract(headers).has_value());
  }
}

TEST(W3CPropagatorTest, SpecExample) {
  // Test with the example from W3C spec
  W3CPropagator propagator;

  HeaderCarrier headers;
  headers["traceparent"] = "00-0af7651916cd43dd8448eb211c80319c-b7ad6b7169203331-01";

  auto extracted = propagator.Extract(headers);
  ASSERT_TRUE(extracted.has_value());

  EXPECT_EQ(extracted->GetTraceId().ToHex(), "0af7651916cd43dd8448eb211c80319c");
  EXPECT_EQ(extracted->GetSpanId().ToHex(), "b7ad6b7169203331");
  EXPECT_TRUE(extracted->IsSampled());
}
