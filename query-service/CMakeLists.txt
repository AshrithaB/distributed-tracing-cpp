# Query Service
add_executable(query-service
    main.cpp
    src/config.cpp
    src/cassandra_reader.cpp
    src/trace_builder.cpp
    src/json_serializer.cpp
    src/query_handlers.cpp
    src/metrics.cpp
    src/pagination.cpp
)

target_include_directories(query-service PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${PROTO_INCLUDE_DIR}
    /usr/local/include  # cpp-httplib location
)

target_link_libraries(query-service
    tracing_proto
    ${CASSANDRA_LIBRARY}
    nlohmann_json::nlohmann_json
    Threads::Threads
)

# Set C++17 standard
set_target_properties(query-service PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
)

# Set compiler warnings
include(CompilerWarnings)
set_project_warnings(query-service)
