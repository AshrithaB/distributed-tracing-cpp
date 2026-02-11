#include <gtest/gtest.h>

#include <set>
#include <unordered_set>

#include "tracer/trace_id.h"

using namespace tracing;

TEST(TraceIdTest, Generate) {
  TraceId id = TraceId::Generate();
  EXPECT_TRUE(id.IsValid());
}

TEST(TraceIdTest, GenerateUnique) {
  // Generate 10000 IDs and ensure they're all unique
  std::set<std::string> ids;
  for (int i = 0; i < 10000; ++i) {
    TraceId id = TraceId::Generate();
    EXPECT_TRUE(id.IsValid());
    ids.insert(id.ToHex());
  }
  EXPECT_EQ(ids.size(), 10000);
}

TEST(TraceIdTest, HexConversion) {
  TraceId id = TraceId::Generate();
  std::string hex = id.ToHex();

  EXPECT_EQ(hex.length(), 32);

  auto parsed = TraceId::FromHex(hex);
  ASSERT_TRUE(parsed.has_value());
  EXPECT_EQ(parsed->ToHex(), hex);
}

TEST(TraceIdTest, InvalidHex) {
  // Too short
  EXPECT_FALSE(TraceId::FromHex("abc").has_value());

  // Too long
  EXPECT_FALSE(TraceId::FromHex("0123456789abcdef0123456789abcdef0").has_value());

  // Invalid characters
  EXPECT_FALSE(TraceId::FromHex("0123456789abcdefghij0123456789ab").has_value());
}

TEST(TraceIdTest, BytesConversion) {
  TraceId id = TraceId::Generate();
  auto bytes = id.ToBytes();

  TraceId id2 = TraceId::FromBytes(bytes);
  EXPECT_EQ(id, id2);
}

TEST(TraceIdTest, DefaultConstructor) {
  TraceId id;
  EXPECT_FALSE(id.IsValid());
}

TEST(TraceIdTest, Comparison) {
  TraceId id1 = TraceId::Generate();
  TraceId id2 = TraceId::Generate();

  EXPECT_EQ(id1, id1);
  EXPECT_NE(id1, id2);
}

// SpanId tests

TEST(SpanIdTest, Generate) {
  SpanId id = SpanId::Generate();
  EXPECT_TRUE(id.IsValid());
  EXPECT_NE(id.Value(), 0);
}

TEST(SpanIdTest, GenerateUnique) {
  // Generate 10000 IDs and ensure they're all unique
  std::unordered_set<uint64_t> ids;
  for (int i = 0; i < 10000; ++i) {
    SpanId id = SpanId::Generate();
    EXPECT_TRUE(id.IsValid());
    ids.insert(id.Value());
  }
  EXPECT_EQ(ids.size(), 10000);
}

TEST(SpanIdTest, HexConversion) {
  SpanId id = SpanId::Generate();
  std::string hex = id.ToHex();

  EXPECT_EQ(hex.length(), 16);

  auto parsed = SpanId::FromHex(hex);
  ASSERT_TRUE(parsed.has_value());
  EXPECT_EQ(parsed->ToHex(), hex);
}

TEST(SpanIdTest, InvalidHex) {
  // Too short
  EXPECT_FALSE(SpanId::FromHex("abc").has_value());

  // Too long
  EXPECT_FALSE(SpanId::FromHex("0123456789abcdef0").has_value());

  // Invalid characters
  EXPECT_FALSE(SpanId::FromHex("0123456789abcdeg").has_value());
}

TEST(SpanIdTest, ValueConversion) {
  uint64_t value = 0x123456789abcdef0;
  SpanId id = SpanId::FromValue(value);

  EXPECT_EQ(id.Value(), value);
}

TEST(SpanIdTest, BytesConversion) {
  SpanId id = SpanId::Generate();
  auto bytes = id.ToBytes();

  SpanId id2 = SpanId::FromBytes(bytes);
  EXPECT_EQ(id, id2);
}

TEST(SpanIdTest, DefaultConstructor) {
  SpanId id;
  EXPECT_FALSE(id.IsValid());
  EXPECT_EQ(id.Value(), 0);
}

TEST(SpanIdTest, Comparison) {
  SpanId id1 = SpanId::Generate();
  SpanId id2 = SpanId::Generate();

  EXPECT_EQ(id1, id1);
  EXPECT_NE(id1, id2);
}
