#ifndef TRACER_SPAN_CONTEXT_H
#define TRACER_SPAN_CONTEXT_H

#include "tracer/trace_id.h"

namespace tracing {

// SpanContext represents the propagation context for distributed tracing
class SpanContext {
 public:
  // Create an invalid context
  SpanContext();

  // Create a context with trace ID and span ID
  SpanContext(const TraceId& trace_id, const SpanId& span_id, bool sampled = true);

  // Get trace ID
  const TraceId& GetTraceId() const;

  // Get span ID
  const SpanId& GetSpanId() const;

  // Check if this span is sampled
  bool IsSampled() const;

  // Set sampling decision
  void SetSampled(bool sampled);

  // Check if context is valid
  bool IsValid() const;

 private:
  TraceId trace_id_;
  SpanId span_id_;
  bool sampled_;
};

}  // namespace tracing

#endif  // TRACER_SPAN_CONTEXT_H
