#include <gtest/gtest.h>

// Placeholder test to verify testing infrastructure is working
TEST(PlaceholderTest, BasicAssertion) {
  EXPECT_EQ(1 + 1, 2);
  EXPECT_TRUE(true);
}

TEST(PlaceholderTest, StringComparison) {
  std::string hello = "Hello, World!";
  EXPECT_EQ(hello, "Hello, World!");
  EXPECT_NE(hello, "Goodbye");
}

int main(int argc, char** argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
