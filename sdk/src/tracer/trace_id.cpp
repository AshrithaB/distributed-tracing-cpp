#include "tracer/trace_id.h"

#include <iomanip>
#include <random>
#include <sstream>

namespace tracing {

namespace {

// Thread-local random number generator for ID generation
thread_local std::random_device rd;
thread_local std::mt19937_64 gen(rd());
thread_local std::uniform_int_distribution<uint64_t> dist;

// Convert byte to hex string
std::string ByteToHex(uint8_t byte) {
  std::ostringstream oss;
  oss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(byte);
  return oss.str();
}

// Convert hex char to value
int HexCharToInt(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

}  // namespace

// TraceId implementation

TraceId::TraceId() : id_{} {}

TraceId::TraceId(const std::array<uint8_t, 16>& id) : id_(id) {}

TraceId TraceId::Generate() {
  std::array<uint8_t, 16> bytes;
  // Generate 16 random bytes using two 64-bit random numbers
  uint64_t high = dist(gen);
  uint64_t low = dist(gen);

  // Copy high 8 bytes
  for (size_t i = 0; i < 8; ++i) {
    bytes[i] = static_cast<uint8_t>((high >> (56 - i * 8)) & 0xFF);
  }
  // Copy low 8 bytes
  for (size_t i = 0; i < 8; ++i) {
    bytes[8 + i] = static_cast<uint8_t>((low >> (56 - i * 8)) & 0xFF);
  }

  return TraceId(bytes);
}

std::optional<TraceId> TraceId::FromHex(const std::string& hex) {
  if (hex.length() != 32) {
    return std::nullopt;
  }

  std::array<uint8_t, 16> bytes;
  for (size_t i = 0; i < 16; ++i) {
    int high = HexCharToInt(hex[i * 2]);
    int low = HexCharToInt(hex[i * 2 + 1]);
    if (high < 0 || low < 0) {
      return std::nullopt;
    }
    bytes[i] = static_cast<uint8_t>((high << 4) | low);
  }

  return TraceId(bytes);
}

TraceId TraceId::FromBytes(const std::array<uint8_t, 16>& bytes) {
  return TraceId(bytes);
}

std::string TraceId::ToHex() const {
  std::ostringstream oss;
  for (uint8_t byte : id_) {
    oss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(byte);
  }
  return oss.str();
}

const std::array<uint8_t, 16>& TraceId::ToBytes() const {
  return id_;
}

bool TraceId::IsValid() const {
  for (uint8_t byte : id_) {
    if (byte != 0) return true;
  }
  return false;
}

bool TraceId::operator==(const TraceId& other) const {
  return id_ == other.id_;
}

bool TraceId::operator!=(const TraceId& other) const {
  return !(*this == other);
}

// SpanId implementation

SpanId::SpanId() : id_(0) {}

SpanId::SpanId(uint64_t id) : id_(id) {}

SpanId SpanId::Generate() {
  return SpanId(dist(gen));
}

std::optional<SpanId> SpanId::FromHex(const std::string& hex) {
  if (hex.length() != 16) {
    return std::nullopt;
  }

  uint64_t value = 0;
  for (size_t i = 0; i < 16; ++i) {
    int digit = HexCharToInt(hex[i]);
    if (digit < 0) {
      return std::nullopt;
    }
    value = (value << 4) | static_cast<uint64_t>(digit);
  }

  return SpanId(value);
}

SpanId SpanId::FromBytes(const std::array<uint8_t, 8>& bytes) {
  uint64_t value = 0;
  for (size_t i = 0; i < 8; ++i) {
    value = (value << 8) | static_cast<uint64_t>(bytes[i]);
  }
  return SpanId(value);
}

SpanId SpanId::FromValue(uint64_t value) {
  return SpanId(value);
}

std::string SpanId::ToHex() const {
  std::ostringstream oss;
  oss << std::hex << std::setw(16) << std::setfill('0') << id_;
  return oss.str();
}

std::array<uint8_t, 8> SpanId::ToBytes() const {
  std::array<uint8_t, 8> bytes;
  for (size_t i = 0; i < 8; ++i) {
    bytes[i] = static_cast<uint8_t>((id_ >> (56 - i * 8)) & 0xFF);
  }
  return bytes;
}

uint64_t SpanId::Value() const {
  return id_;
}

bool SpanId::IsValid() const {
  return id_ != 0;
}

bool SpanId::operator==(const SpanId& other) const {
  return id_ == other.id_;
}

bool SpanId::operator!=(const SpanId& other) const {
  return !(*this == other);
}

}  // namespace tracing
