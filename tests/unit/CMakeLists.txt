# Unit tests

# Test for trace ID generation
add_executable(trace_id_test trace_id_test.cpp)
target_link_libraries(trace_id_test
    tracer_sdk
    GTest::GTest
    GTest::Main
    Threads::Threads
)
add_test(NAME TraceIdTest COMMAND trace_id_test)

# Test for W3C propagation
add_executable(propagation_test propagation_test.cpp)
target_link_libraries(propagation_test
    tracer_sdk
    GTest::GTest
    GTest::Main
    Threads::Threads
)
add_test(NAME PropagationTest COMMAND propagation_test)

# Test for Span
add_executable(span_test span_test.cpp)
target_link_libraries(span_test
    tracer_sdk
    GTest::GTest
    GTest::Main
    Threads::Threads
)
add_test(NAME SpanTest COMMAND span_test)

# Test for Tracer
add_executable(tracer_test tracer_test.cpp)
target_link_libraries(tracer_test
    tracer_sdk
    GTest::GTest
    GTest::Main
    Threads::Threads
)
add_test(NAME TracerTest COMMAND tracer_test)
