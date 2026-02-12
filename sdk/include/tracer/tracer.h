#ifndef TRACER_TRACER_H
#define TRACER_TRACER_H

#include <memory>
#include <string>

#include "span.pb.h"
#include "tracer/scope_manager.h"
#include "tracer/span.h"
#include "tracer/span_context.h"
#include "tracer/tracer_config.h"

namespace tracing {

// Tracer is the main entry point for creating and managing spans
class Tracer {
 public:
  // Create a tracer with configuration
  explicit Tracer(const TracerConfig& config);

  // Destructor
  ~Tracer();

  // Start a new root span (no parent)
  std::unique_ptr<Span> StartSpan(const std::string& operation_name);

  // Start a new root span with specific kind
  std::unique_ptr<Span> StartSpan(const std::string& operation_name,
                                  tracing::proto::SpanKind kind);

  // Start a child span with explicit parent context
  std::unique_ptr<Span> StartSpan(const std::string& operation_name, const SpanContext& parent);

  // Start a child span with explicit parent context and kind
  std::unique_ptr<Span> StartSpan(const std::string& operation_name, const SpanContext& parent,
                                  tracing::proto::SpanKind kind);

  // Get the currently active span (thread-local)
  Span* ActiveSpan();

  // Get tracer configuration
  const TracerConfig& Config() const;

 private:
  friend class Span;  // Allow Span to call ReportSpan()

  // Configuration
  TracerConfig config_;

  // Scope manager for thread-local active span tracking
  std::unique_ptr<ScopeManager> scope_manager_;

  // Report a finished span
  void ReportSpan(const Span& span);
};

}  // namespace tracing

#endif  // TRACER_TRACER_H
