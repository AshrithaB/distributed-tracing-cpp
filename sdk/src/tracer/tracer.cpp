#include "tracer/tracer.h"
#include "reporter/reporter.h"
#include "sampler/sampler.h"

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

  // Make sampling decision
  bool sampled = true;
  if (config_.sampler) {
    auto result = config_.sampler->ShouldSample(trace_id, operation_name);
    sampled = result.sampled;
  }

  SpanContext context(trace_id, span_id, sampled);

  auto span = std::make_unique<Span>(context, operation_name, config_.service_name, kind, this);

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
  // Generate new span ID, but inherit trace ID and sampling decision from parent
  SpanId span_id = SpanId::Generate();
  SpanContext context(parent.GetTraceId(), span_id, parent.IsSampled());

  auto span = std::make_unique<Span>(context, operation_name, config_.service_name, kind, this);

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

void Tracer::ReportSpan(const Span& span) {
  if (config_.reporter) {
    config_.reporter->Report(span);
  }
}

}  // namespace tracing
