#include "tracer/tracer.h"

namespace tracing {

Tracer::Tracer(const TracerConfig& config)
    : config_(config), scope_manager_(std::make_unique<ScopeManager>()) {}

Tracer::~Tracer() = default;

std::unique_ptr<Span> Tracer::StartSpan(const std::string& operation_name) {
  return StartSpan(operation_name, tracing::proto::SPAN_KIND_INTERNAL);
}

std::unique_ptr<Span> Tracer::StartSpan(const std::string& operation_name,
                                        tracing::proto::SpanKind kind) {
  // Generate new trace ID and span ID for root span
  TraceId trace_id = TraceId::Generate();
  SpanId span_id = SpanId::Generate();
  SpanContext context(trace_id, span_id, true);  // TODO: Use sampler in Phase 4

  auto span = std::make_unique<Span>(context, operation_name, config_.service_name, kind);

  // Activate span in scope
  scope_manager_->Activate(span.get());

  return span;
}

std::unique_ptr<Span> Tracer::StartSpan(const std::string& operation_name,
                                        const SpanContext& parent) {
  return StartSpan(operation_name, parent, tracing::proto::SPAN_KIND_INTERNAL);
}

std::unique_ptr<Span> Tracer::StartSpan(const std::string& operation_name,
                                        const SpanContext& parent,
                                        tracing::proto::SpanKind kind) {
  // Generate new span ID, but inherit trace ID from parent
  SpanId span_id = SpanId::Generate();
  SpanContext context(parent.GetTraceId(), span_id, parent.IsSampled());

  auto span = std::make_unique<Span>(context, operation_name, config_.service_name, kind);

  // Set parent span ID in the proto span
  auto parent_span_id = parent.GetSpanId().ToBytes();
  auto& proto_span = const_cast<tracing::proto::Span&>(span->GetProtoSpan());
  proto_span.set_parent_span_id(parent_span_id.data(), parent_span_id.size());

  // Activate span in scope
  scope_manager_->Activate(span.get());

  return span;
}

Span* Tracer::ActiveSpan() {
  return scope_manager_->Active();
}

const TracerConfig& Tracer::Config() const {
  return config_;
}

}  // namespace tracing
