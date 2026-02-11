# Tests CMakeLists.txt

if(NOT BUILD_TESTS)
    return()
endif()

# Unit tests
add_subdirectory(unit)

# Integration tests will be added here in later phases
# add_subdirectory(integration)
