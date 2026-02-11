#include "tracer/span_context.h"

namespace tracing {

SpanContext::SpanContext() : trace_id_(), span_id_(), sampled_(false) {}

SpanContext::SpanContext(const TraceId& trace_id, const SpanId& span_id, bool sampled)
    : trace_id_(trace_id), span_id_(span_id), sampled_(sampled) {}

const TraceId& SpanContext::GetTraceId() const {
  return trace_id_;
}

const SpanId& SpanContext::GetSpanId() const {
  return span_id_;
}

bool SpanContext::IsSampled() const {
  return sampled_;
}

void SpanContext::SetSampled(bool sampled) {
  sampled_ = sampled;
}

bool SpanContext::IsValid() const {
  return trace_id_.IsValid() && span_id_.IsValid();
}

}  // namespace tracing
