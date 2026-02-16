#pragma once

#include "span.pb.h"
#include "query.pb.h"
#include <nlohmann/json.hpp>
#include <string>

namespace tracing {
namespace query_service {

// JSON serialization utilities for protobuf messages
class JsonSerializer {
public:
    // Serialize trace response to JSON
    static nlohmann::json SerializeTrace(const proto::GetTraceResponse& trace);

    // Serialize search results to JSON
    static nlohmann::json SerializeSearchResults(const proto::SearchTracesResponse& results);

    // Serialize services list to JSON
    static nlohmann::json SerializeServices(const std::vector<std::string>& services);

    // Serialize operations list to JSON
    static nlohmann::json SerializeOperations(const std::vector<std::string>& operations);

    // Serialize error response to JSON
    static nlohmann::json SerializeError(const std::string& error, int code = 500);

    // Serialize health check response to JSON
    static nlohmann::json SerializeHealth(bool healthy = true);

private:
    // Convert binary data to hex string
    static std::string BytesToHex(const std::string& bytes);

    // Convert protobuf Timestamp to RFC 3339 string
    static std::string TimestampToRFC3339(const google::protobuf::Timestamp& ts);

    // Convert SpanKind enum to string
    static std::string SpanKindToString(proto::SpanKind kind);

    // Convert StatusCode enum to string
    static std::string StatusCodeToString(proto::StatusCode status);

    // Serialize a single span to JSON
    static nlohmann::json SerializeSpan(const proto::Span& span);

    // Serialize KeyValue proto to JSON
    static nlohmann::json SerializeKeyValue(const proto::KeyValue& kv);
};

}  // namespace query_service
}  // namespace tracing
