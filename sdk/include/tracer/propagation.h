#ifndef TRACER_PROPAGATION_H
#define TRACER_PROPAGATION_H

#include <map>
#include <optional>
#include <string>

#include "tracer/span_context.h"

namespace tracing {

// HeaderCarrier represents HTTP headers for propagation
using HeaderCarrier = std::map<std::string, std::string>;

// W3C Trace Context propagator
// Format: traceparent: 00-<trace-id>-<span-id>-<flags>
// See: https://www.w3.org/TR/trace-context/
class W3CPropagator {
 public:
  // Header name for trace parent
  static constexpr const char* kTraceParentHeader = "traceparent";
  static constexpr const char* kTraceStateHeader = "tracestate";

  // Inject span context into headers
  void Inject(const SpanContext& context, HeaderCarrier& headers) const;

  // Extract span context from headers
  std::optional<SpanContext> Extract(const HeaderCarrier& headers) const;

 private:
  // Parse traceparent header value
  std::optional<SpanContext> ParseTraceParent(const std::string& value) const;

  // Format traceparent header value
  std::string FormatTraceParent(const SpanContext& context) const;
};

}  // namespace tracing

#endif  // TRACER_PROPAGATION_H
