#include "tracer/propagation.h"

#include <sstream>

namespace tracing {

void W3CPropagator::Inject(const SpanContext& context, HeaderCarrier& headers) const {
  if (!context.IsValid()) {
    return;
  }

  headers[kTraceParentHeader] = FormatTraceParent(context);
}

std::optional<SpanContext> W3CPropagator::Extract(const HeaderCarrier& headers) const {
  auto it = headers.find(kTraceParentHeader);
  if (it == headers.end()) {
    return std::nullopt;
  }

  return ParseTraceParent(it->second);
}

std::optional<SpanContext> W3CPropagator::ParseTraceParent(const std::string& value) const {
  // Format: 00-<trace-id>-<span-id>-<flags>
  // Example: 00-0af7651916cd43dd8448eb211c80319c-b7ad6b7169203331-01

  if (value.length() != 55) {  // "00-" + 32 + "-" + 16 + "-" + 2
    return std::nullopt;
  }

  // Check version
  if (value.substr(0, 2) != "00") {
    return std::nullopt;
  }

  // Check delimiters
  if (value[2] != '-' || value[35] != '-' || value[52] != '-') {
    return std::nullopt;
  }

  // Extract trace ID (32 hex chars)
  std::string trace_id_hex = value.substr(3, 32);
  auto trace_id = TraceId::FromHex(trace_id_hex);
  if (!trace_id) {
    return std::nullopt;
  }

  // Extract span ID (16 hex chars)
  std::string span_id_hex = value.substr(36, 16);
  auto span_id = SpanId::FromHex(span_id_hex);
  if (!span_id) {
    return std::nullopt;
  }

  // Extract flags (2 hex chars)
  std::string flags_hex = value.substr(53, 2);
  int flags = 0;
  try {
    flags = std::stoi(flags_hex, nullptr, 16);
  } catch (...) {
    return std::nullopt;
  }

  // Bit 0 of flags indicates sampled
  bool sampled = (flags & 0x01) != 0;

  return SpanContext(*trace_id, *span_id, sampled);
}

std::string W3CPropagator::FormatTraceParent(const SpanContext& context) const {
  std::ostringstream oss;

  // Version
  oss << "00-";

  // Trace ID (32 hex chars)
  oss << context.GetTraceId().ToHex() << "-";

  // Span ID (16 hex chars)
  oss << context.GetSpanId().ToHex() << "-";

  // Flags (2 hex chars)
  uint8_t flags = context.IsSampled() ? 0x01 : 0x00;
  oss << (flags < 16 ? "0" : "") << std::hex << static_cast<int>(flags);

  return oss.str();
}

}  // namespace tracing
