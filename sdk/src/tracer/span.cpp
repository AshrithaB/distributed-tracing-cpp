#include "tracer/span.h"
#include "tracer/tracer.h"

#include <google/protobuf/timestamp.pb.h>

#include <cstring>

namespace tracing {

// Span implementation

Span::Span(const SpanContext& context, const std::string& operation_name,
           const std::string& service_name, tracing::proto::SpanKind kind,
           Tracer* tracer)
    : context_(context),
      start_time_(std::chrono::system_clock::now()),
      finished_(false),
      service_name_(service_name),
      parent_span_(nullptr),
      tracer_(tracer) {
  proto_span_.set_operation_name(operation_name);
  proto_span_.set_service_name(service_name);
  proto_span_.set_kind(kind);
  proto_span_.set_status(tracing::proto::STATUS_CODE_UNSET);

  // Set trace ID and span ID
  auto trace_id_bytes = context.GetTraceId().ToBytes();
  proto_span_.set_trace_id(trace_id_bytes.data(), trace_id_bytes.size());

  auto span_id_bytes = context.GetSpanId().ToBytes();
  proto_span_.set_span_id(span_id_bytes.data(), span_id_bytes.size());
}

void Span::SetParentSpan(Span* parent) {
  parent_span_ = parent;

  if (parent) {
    // Set parent span ID
    auto parent_span_id = parent->Context().GetSpanId().ToBytes();
    proto_span_.set_parent_span_id(parent_span_id.data(), parent_span_id.size());
  }
}

Span& Span::SetTag(const std::string& key, const std::string& value) {
  std::lock_guard<std::mutex> lock(mutex_);

  auto* tag = proto_span_.add_tags();
  tag->set_key(key);
  tag->set_string_value(value);

  return *this;
}

Span& Span::SetTag(const std::string& key, int64_t value) {
  std::lock_guard<std::mutex> lock(mutex_);

  auto* tag = proto_span_.add_tags();
  tag->set_key(key);
  tag->set_int_value(value);

  return *this;
}

Span& Span::SetTag(const std::string& key, double value) {
  std::lock_guard<std::mutex> lock(mutex_);

  auto* tag = proto_span_.add_tags();
  tag->set_key(key);
  tag->set_double_value(value);

  return *this;
}

Span& Span::SetTag(const std::string& key, bool value) {
  std::lock_guard<std::mutex> lock(mutex_);

  auto* tag = proto_span_.add_tags();
  tag->set_key(key);
  tag->set_bool_value(value);

  return *this;
}

Span& Span::Log(const std::string& message) {
  std::lock_guard<std::mutex> lock(mutex_);

  auto* log = proto_span_.add_logs();
  auto* timestamp = log->mutable_timestamp();

  auto now = std::chrono::system_clock::now();
  auto seconds = std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch());
  auto nanos =
      std::chrono::duration_cast<std::chrono::nanoseconds>(now.time_since_epoch() - seconds);

  timestamp->set_seconds(seconds.count());
  timestamp->set_nanos(static_cast<int32_t>(nanos.count()));

  log->set_message(message);

  return *this;
}

Span& Span::LogFields(const std::string& message,
                      const std::vector<std::pair<std::string, std::string>>& fields) {
  std::lock_guard<std::mutex> lock(mutex_);

  auto* log = proto_span_.add_logs();
  auto* timestamp = log->mutable_timestamp();

  auto now = std::chrono::system_clock::now();
  auto seconds = std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch());
  auto nanos =
      std::chrono::duration_cast<std::chrono::nanoseconds>(now.time_since_epoch() - seconds);

  timestamp->set_seconds(seconds.count());
  timestamp->set_nanos(static_cast<int32_t>(nanos.count()));

  log->set_message(message);

  for (const auto& field : fields) {
    auto* kv = log->add_fields();
    kv->set_key(field.first);
    kv->set_string_value(field.second);
  }

  return *this;
}

Span& Span::SetKind(tracing::proto::SpanKind kind) {
  std::lock_guard<std::mutex> lock(mutex_);
  proto_span_.set_kind(kind);
  return *this;
}

Span& Span::SetStatus(tracing::proto::StatusCode status) {
  std::lock_guard<std::mutex> lock(mutex_);
  proto_span_.set_status(status);
  return *this;
}

Span& Span::SetOperationName(const std::string& name) {
  std::lock_guard<std::mutex> lock(mutex_);
  proto_span_.set_operation_name(name);
  return *this;
}

void Span::Finish() {
  Finish(std::chrono::system_clock::now());
}

void Span::Finish(std::chrono::system_clock::time_point end_time) {
  {
    std::lock_guard<std::mutex> lock(mutex_);

    if (finished_) {
      return;  // Already finished
    }

    finished_ = true;

    // Calculate duration
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time_);
    proto_span_.set_duration_us(static_cast<uint64_t>(duration.count()));

    // Set start time
    auto* start_timestamp = proto_span_.mutable_start_time();
    auto seconds = std::chrono::duration_cast<std::chrono::seconds>(start_time_.time_since_epoch());
    auto nanos = std::chrono::duration_cast<std::chrono::nanoseconds>(start_time_.time_since_epoch() -
                                                                       seconds);

    start_timestamp->set_seconds(seconds.count());
    start_timestamp->set_nanos(static_cast<int32_t>(nanos.count()));
  }  // Release lock before reporting

  // Send to reporter if available (outside the lock to avoid deadlock)
  if (tracer_ && context_.IsSampled()) {
    tracer_->ReportSpan(*this);
  }
}

const SpanContext& Span::Context() const {
  return context_;
}

bool Span::IsSampled() const {
  return context_.IsSampled();
}

void Span::SetSampled(bool sampled) {
  context_.SetSampled(sampled);
}

const tracing::proto::Span& Span::GetProtoSpan() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return proto_span_;
}

// Span::Scope implementation

Span::Scope::Scope(Span* span) : span_(span) {
  // Span is already activated by Tracer
}

Span::Scope::~Scope() {
  if (span_) {
    span_->Finish();  // Finish() is idempotent, safe to call multiple times
  }
}

}  // namespace tracing
