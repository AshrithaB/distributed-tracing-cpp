#pragma once

#include "span.pb.h"
#include "query.pb.h"
#include <vector>
#include <map>
#include <string>
#include <set>

namespace tracing {
namespace query_service {

// Helper class to build trace responses from span lists
class TraceBuilder {
public:
    // Build a complete trace response from a list of spans
    // All spans must have the same trace_id
    proto::GetTraceResponse BuildTrace(const std::vector<proto::Span>& spans);

    // Build search results from a list of spans
    // Groups spans by trace_id and creates summary metadata
    proto::SearchTracesResponse BuildSearchResults(
        const std::vector<proto::Span>& spans,
        const std::string& next_page_token = "");

private:
    // Calculate trace duration from spans
    uint64_t CalculateDuration(const std::vector<proto::Span>& spans);

    // Extract unique service names from spans
    std::vector<std::string> ExtractServices(const std::vector<proto::Span>& spans);

    // Count spans with error status
    uint32_t CountErrors(const std::vector<proto::Span>& spans);

    // Get earliest start time from spans
    google::protobuf::Timestamp GetEarliestStartTime(const std::vector<proto::Span>& spans);
};

}  // namespace query_service
}  // namespace tracing
