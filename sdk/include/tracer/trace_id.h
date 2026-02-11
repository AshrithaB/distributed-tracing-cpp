#ifndef TRACER_TRACE_ID_H
#define TRACER_TRACE_ID_H

#include <array>
#include <cstdint>
#include <optional>
#include <string>

namespace tracing {

// TraceId represents a 128-bit trace identifier
class TraceId {
 public:
  // Generate a new random trace ID
  static TraceId Generate();

  // Create from hex string (32 characters)
  static std::optional<TraceId> FromHex(const std::string& hex);

  // Create from bytes (16 bytes)
  static TraceId FromBytes(const std::array<uint8_t, 16>& bytes);

  // Default constructor (creates invalid/zero ID)
  TraceId();

  // Convert to hex string (32 characters)
  std::string ToHex() const;

  // Get raw bytes
  const std::array<uint8_t, 16>& ToBytes() const;

  // Check if valid (non-zero)
  bool IsValid() const;

  // Comparison operators
  bool operator==(const TraceId& other) const;
  bool operator!=(const TraceId& other) const;

 private:
  explicit TraceId(const std::array<uint8_t, 16>& id);
  std::array<uint8_t, 16> id_;
};

// SpanId represents a 64-bit span identifier
class SpanId {
 public:
  // Generate a new random span ID
  static SpanId Generate();

  // Create from hex string (16 characters)
  static std::optional<SpanId> FromHex(const std::string& hex);

  // Create from bytes (8 bytes)
  static SpanId FromBytes(const std::array<uint8_t, 8>& bytes);

  // Create from uint64_t value
  static SpanId FromValue(uint64_t value);

  // Default constructor (creates invalid/zero ID)
  SpanId();

  // Convert to hex string (16 characters)
  std::string ToHex() const;

  // Get raw bytes
  std::array<uint8_t, 8> ToBytes() const;

  // Get uint64_t value
  uint64_t Value() const;

  // Check if valid (non-zero)
  bool IsValid() const;

  // Comparison operators
  bool operator==(const SpanId& other) const;
  bool operator!=(const SpanId& other) const;

 private:
  explicit SpanId(uint64_t id);
  uint64_t id_;
};

}  // namespace tracing

#endif  // TRACER_TRACE_ID_H
