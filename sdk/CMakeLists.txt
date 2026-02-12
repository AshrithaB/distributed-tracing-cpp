# SDK Library

# Tracer SDK sources
set(SDK_SOURCES
    src/tracer/trace_id.cpp
    src/tracer/span_context.cpp
    src/tracer/propagation.cpp
    src/tracer/span.cpp
    src/tracer/scope_manager.cpp
    src/tracer/tracer.cpp
    src/reporter/in_memory_reporter.cpp
    src/reporter/async_reporter.cpp
    src/sampler/const_sampler.cpp
    src/sampler/probabilistic_sampler.cpp
    src/sampler/rate_limiting_sampler.cpp
)

# Create SDK library
add_library(tracer_sdk STATIC ${SDK_SOURCES})

target_include_directories(tracer_sdk PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${PROTO_INCLUDE_DIR}
)

target_link_libraries(tracer_sdk PUBLIC
    tracing_proto
    Threads::Threads
)

# Set compiler warnings
include(CompilerWarnings)
set_project_warnings(tracer_sdk)
