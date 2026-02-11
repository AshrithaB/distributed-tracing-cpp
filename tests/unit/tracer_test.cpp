#include <gtest/gtest.h>

#include "tracer/tracer.h"

using namespace tracing;

TEST(TracerTest, CreateTracer) {
  TracerConfig config;
  config.service_name = "test-service";

  Tracer tracer(config);

  EXPECT_EQ(tracer.Config().service_name, "test-service");
}

TEST(TracerTest, StartRootSpan) {
  TracerConfig config;
  config.service_name = "test-service";
  Tracer tracer(config);

  auto span = tracer.StartSpan("root_operation");

  ASSERT_NE(span, nullptr);
  EXPECT_TRUE(span->Context().IsValid());
  EXPECT_TRUE(span->Context().GetTraceId().IsValid());
  EXPECT_TRUE(span->Context().GetSpanId().IsValid());
}

TEST(TracerTest, StartChildSpan) {
  TracerConfig config;
  config.service_name = "test-service";
  Tracer tracer(config);

  // Create parent span
  auto parent = tracer.StartSpan("parent_operation");
  auto parent_context = parent->Context();

  // Create child span
  auto child = tracer.StartSpan("child_operation", parent_context);

  // Child should have same trace ID but different span ID
  EXPECT_EQ(child->Context().GetTraceId(), parent_context.GetTraceId());
  EXPECT_NE(child->Context().GetSpanId(), parent_context.GetSpanId());

  // Verify parent span ID is set
  child->Finish();
  const auto& child_proto = child->GetProtoSpan();
  EXPECT_EQ(child_proto.parent_span_id().size(), 8);  // 64-bit span ID
}

TEST(TracerTest, MultipleRootSpans) {
  TracerConfig config;
  Tracer tracer(config);

  auto span1 = tracer.StartSpan("operation1");
  auto span2 = tracer.StartSpan("operation2");

  // Different root spans should have different trace IDs
  EXPECT_NE(span1->Context().GetTraceId(), span2->Context().GetTraceId());
}

TEST(TracerTest, SpanWithKind) {
  TracerConfig config;
  Tracer tracer(config);

  auto span = tracer.StartSpan("http_request", tracing::proto::SPAN_KIND_SERVER);
  span->Finish();

  const auto& proto = span->GetProtoSpan();
  EXPECT_EQ(proto.kind(), tracing::proto::SPAN_KIND_SERVER);
}

TEST(TracerTest, ServiceName) {
  TracerConfig config;
  config.service_name = "my-service";
  Tracer tracer(config);

  auto span = tracer.StartSpan("operation");
  span->Finish();

  const auto& proto = span->GetProtoSpan();
  EXPECT_EQ(proto.service_name(), "my-service");
}

TEST(TracerTest, ActiveSpan) {
  TracerConfig config;
  Tracer tracer(config);

  auto span = tracer.StartSpan("operation");
  // Span should be active after creation
  EXPECT_EQ(tracer.ActiveSpan(), span.get());

  span->Finish();

  // Note: Active span deactivation will be fully implemented in Phase 4
  // with reporter integration. For now, we verify basic activation works.
}

TEST(TracerTest, ChildSpanInheritsContext) {
  TracerConfig config;
  Tracer tracer(config);

  auto parent = tracer.StartSpan("parent");
  parent->SetSampled(false);  // Disable sampling

  auto child = tracer.StartSpan("child", parent->Context());

  // Child should inherit sampling decision
  EXPECT_FALSE(child->IsSampled());
}

TEST(TracerTest, TraceHierarchy) {
  TracerConfig config;
  config.service_name = "test-service";
  Tracer tracer(config);

  // Create a 3-level hierarchy
  auto root = tracer.StartSpan("root");
  auto child1 = tracer.StartSpan("child1", root->Context());
  auto child2 = tracer.StartSpan("child2", child1->Context());

  TraceId trace_id = root->Context().GetTraceId();

  // All spans should have the same trace ID
  EXPECT_EQ(child1->Context().GetTraceId(), trace_id);
  EXPECT_EQ(child2->Context().GetTraceId(), trace_id);

  // All spans should have different span IDs
  EXPECT_NE(root->Context().GetSpanId(), child1->Context().GetSpanId());
  EXPECT_NE(root->Context().GetSpanId(), child2->Context().GetSpanId());
  EXPECT_NE(child1->Context().GetSpanId(), child2->Context().GetSpanId());
}
