# Collector Service

# Collector sources
set(COLLECTOR_SOURCES
    src/config.cpp
    src/metrics.cpp
    src/span_buffer.cpp
    src/cassandra_writer.cpp
    src/collector_service.cpp
    src/batch_writer.cpp
)

# Collector executable
add_executable(collector
    main.cpp
    ${COLLECTOR_SOURCES}
)

target_include_directories(collector PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${PROTO_INCLUDE_DIR}
    /usr/local/include
)

target_link_libraries(collector
    tracing_proto
    ${GRPC_LIBRARIES}
    grpc++
    ${CASSANDRA_LIBRARY}
    Threads::Threads
)

# Set compiler warnings
include(CompilerWarnings)
set_project_warnings(collector)
