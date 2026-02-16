#include "query-service/trace_builder.h"
#include <algorithm>
#include <iostream>
#include <map>

namespace tracing {
namespace query_service {

proto::GetTraceResponse TraceBuilder::BuildTrace(const std::vector<proto::Span>& spans) {
    proto::GetTraceResponse response;

    if (spans.empty()) {
        return response;
    }

    // Validate all spans have same trace_id
    const std::string& trace_id = spans[0].trace_id();
    for (const auto& span : spans) {
        if (span.trace_id() != trace_id) {
            std::cerr << "Warning: Mixed trace IDs in span list" << std::endl;
        }
    }

    // Set trace_id
    response.set_trace_id(trace_id);

    // Copy all spans
    for (const auto& span : spans) {
        *response.add_spans() = span;
    }

    // Calculate metadata
    response.set_duration_us(CalculateDuration(spans));
    response.set_error_count(CountErrors(spans));

    // Extract services
    auto services = ExtractServices(spans);
    for (const auto& service : services) {
        response.add_services(service);
    }

    return response;
}

proto::SearchTracesResponse TraceBuilder::BuildSearchResults(
    const std::vector<proto::Span>& spans,
    const std::string& next_page_token) {

    proto::SearchTracesResponse response;

    if (spans.empty()) {
        return response;
    }

    // Group spans by trace_id
    std::map<std::string, std::vector<proto::Span>> traces_map;
    for (const auto& span : spans) {
        traces_map[span.trace_id()].push_back(span);
    }

    // Build search result for each trace
    for (const auto& [trace_id, trace_spans] : traces_map) {
        proto::TraceSearchResult result;

        result.set_trace_id(trace_id);
        result.set_span_count(trace_spans.size());
        result.set_duration_us(CalculateDuration(trace_spans));
        result.set_error_count(CountErrors(trace_spans));

        // Set start time
        *result.mutable_start_time() = GetEarliestStartTime(trace_spans);

        // Extract services
        auto services = ExtractServices(trace_spans);
        for (const auto& service : services) {
            result.add_services(service);
        }

        *response.add_traces() = result;
    }

    // Set total count
    response.set_total_count(response.traces_size());

    // Set pagination token if provided
    if (!next_page_token.empty()) {
        response.set_next_page_token(next_page_token);
    }

    return response;
}

uint64_t TraceBuilder::CalculateDuration(const std::vector<proto::Span>& spans) {
    if (spans.empty()) {
        return 0;
    }

    // Convert timestamps to microseconds
    int64_t min_start = std::numeric_limits<int64_t>::max();
    int64_t max_end = std::numeric_limits<int64_t>::min();

    for (const auto& span : spans) {
        // Calculate start time in microseconds
        int64_t start_us = span.start_time().seconds() * 1000000LL +
                          span.start_time().nanos() / 1000;

        // Calculate end time in microseconds
        int64_t end_us = start_us + span.duration_us();

        min_start = std::min(min_start, start_us);
        max_end = std::max(max_end, end_us);
    }

    return static_cast<uint64_t>(max_end - min_start);
}

std::vector<std::string> TraceBuilder::ExtractServices(const std::vector<proto::Span>& spans) {
    std::set<std::string> unique_services;

    for (const auto& span : spans) {
        unique_services.insert(span.service_name());
    }

    return std::vector<std::string>(unique_services.begin(), unique_services.end());
}

uint32_t TraceBuilder::CountErrors(const std::vector<proto::Span>& spans) {
    uint32_t error_count = 0;

    for (const auto& span : spans) {
        if (span.status() == proto::STATUS_CODE_ERROR) {
            error_count++;
        }
    }

    return error_count;
}

google::protobuf::Timestamp TraceBuilder::GetEarliestStartTime(
    const std::vector<proto::Span>& spans) {

    google::protobuf::Timestamp earliest;

    if (spans.empty()) {
        return earliest;
    }

    earliest = spans[0].start_time();

    for (const auto& span : spans) {
        const auto& ts = span.start_time();
        if (ts.seconds() < earliest.seconds() ||
            (ts.seconds() == earliest.seconds() && ts.nanos() < earliest.nanos())) {
            earliest = ts;
        }
    }

    return earliest;
}

}  // namespace query_service
}  // namespace tracing
