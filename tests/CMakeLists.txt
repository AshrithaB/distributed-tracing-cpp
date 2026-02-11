# Tests CMakeLists.txt

if(NOT BUILD_TESTS)
    return()
endif()

# Unit tests will be added here in later phases
# add_subdirectory(unit)

# Integration tests will be added here in later phases
# add_subdirectory(integration)

# Placeholder test to verify testing infrastructure
add_executable(placeholder_test placeholder_test.cpp)
target_link_libraries(placeholder_test
    GTest::GTest
    GTest::Main
    Threads::Threads
)

add_test(NAME PlaceholderTest COMMAND placeholder_test)
