#ifndef TRACER_SPAN_H
#define TRACER_SPAN_H

#include <chrono>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "span.pb.h"
#include "tracer/span_context.h"

namespace tracing {

// Forward declarations
class Tracer;
class ScopeManager;

// Span represents a single operation within a trace
class Span {
 public:
  // RAII scope for automatic span finishing
  class Scope {
   public:
    explicit Scope(Span* span);
    ~Scope();

    // Non-copyable, non-movable
    Scope(const Scope&) = delete;
    Scope& operator=(const Scope&) = delete;

   private:
    Span* span_;
  };

  // Fluent API for setting tags
  Span& SetTag(const std::string& key, const std::string& value);
  Span& SetTag(const std::string& key, int64_t value);
  Span& SetTag(const std::string& key, double value);
  Span& SetTag(const std::string& key, bool value);

  // Log a message
  Span& Log(const std::string& message);

  // Log with structured fields
  Span& LogFields(const std::string& message,
                  const std::vector<std::pair<std::string, std::string>>& fields);

  // Set span kind
  Span& SetKind(tracing::proto::SpanKind kind);

  // Set status
  Span& SetStatus(tracing::proto::StatusCode status);

  // Set operation name
  Span& SetOperationName(const std::string& name);

  // Finish the span (records duration, sends to reporter)
  void Finish();

  // Finish with explicit end time
  void Finish(std::chrono::system_clock::time_point end_time);

  // Get span context for propagation
  const SpanContext& Context() const;

  // Check if span is sampled
  bool IsSampled() const;

  // Set sampling decision
  void SetSampled(bool sampled);

  // Get the protobuf span representation
  const tracing::proto::Span& GetProtoSpan() const;

  // Constructor (should only be called by Tracer)
  Span(const SpanContext& context, const std::string& operation_name,
       const std::string& service_name,
       tracing::proto::SpanKind kind = tracing::proto::SPAN_KIND_INTERNAL,
       Tracer* tracer = nullptr);

 private:
  friend class Tracer;
  friend class ScopeManager;

  // Set parent span for scope management
  void SetParentSpan(Span* parent);

  // Thread-safety mutex
  mutable std::mutex mutex_;

  // Span context
  SpanContext context_;

  // Proto span for storage
  tracing::proto::Span proto_span_;

  // Start time
  std::chrono::system_clock::time_point start_time_;

  // Finished flag
  bool finished_;

  // Service name
  std::string service_name_;

  // Parent span (for active span management)
  Span* parent_span_;

  // Tracer that created this span (for reporting)
  Tracer* tracer_;
};

}  // namespace tracing

#endif  // TRACER_SPAN_H
