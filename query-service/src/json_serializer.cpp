#include "query-service/json_serializer.h"
#include <iomanip>
#include <sstream>
#include <ctime>

namespace tracing {
namespace query_service {

nlohmann::json JsonSerializer::SerializeTrace(const proto::GetTraceResponse& trace) {
    nlohmann::json j;

    j["trace_id"] = BytesToHex(trace.trace_id());
    j["duration_us"] = trace.duration_us();
    j["error_count"] = trace.error_count();

    // Services array
    j["services"] = nlohmann::json::array();
    for (const auto& service : trace.services()) {
        j["services"].push_back(service);
    }

    // Spans array
    j["spans"] = nlohmann::json::array();
    for (const auto& span : trace.spans()) {
        j["spans"].push_back(SerializeSpan(span));
    }

    return j;
}

nlohmann::json JsonSerializer::SerializeSearchResults(
    const proto::SearchTracesResponse& results) {

    nlohmann::json j;

    j["total_count"] = results.total_count();

    if (!results.next_page_token().empty()) {
        j["next_page_token"] = results.next_page_token();
    }

    // Traces array
    j["traces"] = nlohmann::json::array();
    for (const auto& trace_result : results.traces()) {
        nlohmann::json trace_json;

        trace_json["trace_id"] = BytesToHex(trace_result.trace_id());
        trace_json["start_time"] = TimestampToRFC3339(trace_result.start_time());
        trace_json["duration_us"] = trace_result.duration_us();
        trace_json["span_count"] = trace_result.span_count();
        trace_json["error_count"] = trace_result.error_count();

        // Services array
        trace_json["services"] = nlohmann::json::array();
        for (const auto& service : trace_result.services()) {
            trace_json["services"].push_back(service);
        }

        j["traces"].push_back(trace_json);
    }

    return j;
}

nlohmann::json JsonSerializer::SerializeServices(const std::vector<std::string>& services) {
    nlohmann::json j;
    j["services"] = nlohmann::json::array();

    for (const auto& service : services) {
        j["services"].push_back(service);
    }

    return j;
}

nlohmann::json JsonSerializer::SerializeOperations(
    const std::vector<std::string>& operations) {

    nlohmann::json j;
    j["operations"] = nlohmann::json::array();

    for (const auto& operation : operations) {
        j["operations"].push_back(operation);
    }

    return j;
}

nlohmann::json JsonSerializer::SerializeError(const std::string& error, int code) {
    nlohmann::json j;
    j["error"] = error;
    j["code"] = code;
    return j;
}

nlohmann::json JsonSerializer::SerializeHealth(bool healthy) {
    nlohmann::json j;
    j["status"] = healthy ? "healthy" : "unhealthy";
    return j;
}

nlohmann::json JsonSerializer::SerializeSpan(const proto::Span& span) {
    nlohmann::json j;

    j["trace_id"] = BytesToHex(span.trace_id());
    j["span_id"] = BytesToHex(span.span_id());

    if (!span.parent_span_id().empty()) {
        j["parent_span_id"] = BytesToHex(span.parent_span_id());
    }

    j["service_name"] = span.service_name();
    j["operation_name"] = span.operation_name();
    j["start_time"] = TimestampToRFC3339(span.start_time());
    j["duration_us"] = span.duration_us();
    j["kind"] = SpanKindToString(span.kind());
    j["status"] = StatusCodeToString(span.status());

    // Tags array
    if (span.tags_size() > 0) {
        j["tags"] = nlohmann::json::array();
        for (const auto& tag : span.tags()) {
            j["tags"].push_back(SerializeKeyValue(tag));
        }
    }

    // Logs array
    if (span.logs_size() > 0) {
        j["logs"] = nlohmann::json::array();
        for (const auto& log : span.logs()) {
            nlohmann::json log_json;
            log_json["timestamp"] = TimestampToRFC3339(log.timestamp());

            log_json["fields"] = nlohmann::json::array();
            for (const auto& field : log.fields()) {
                log_json["fields"].push_back(SerializeKeyValue(field));
            }

            j["logs"].push_back(log_json);
        }
    }

    return j;
}

nlohmann::json JsonSerializer::SerializeKeyValue(const proto::KeyValue& kv) {
    nlohmann::json j;
    j["key"] = kv.key();

    // Handle different value types
    switch (kv.value_case()) {
        case proto::KeyValue::kStringValue:
            j["value"] = kv.string_value();
            j["type"] = "string";
            break;
        case proto::KeyValue::kIntValue:
            j["value"] = kv.int_value();
            j["type"] = "int";
            break;
        case proto::KeyValue::kDoubleValue:
            j["value"] = kv.double_value();
            j["type"] = "double";
            break;
        case proto::KeyValue::kBoolValue:
            j["value"] = kv.bool_value();
            j["type"] = "bool";
            break;
        default:
            j["value"] = nullptr;
            j["type"] = "unknown";
            break;
    }

    return j;
}

std::string JsonSerializer::BytesToHex(const std::string& bytes) {
    std::ostringstream oss;
    oss << std::hex << std::setfill('0');

    for (unsigned char byte : bytes) {
        oss << std::setw(2) << static_cast<int>(byte);
    }

    return oss.str();
}

std::string JsonSerializer::TimestampToRFC3339(const google::protobuf::Timestamp& ts) {
    // Convert to time_t for seconds
    std::time_t seconds = ts.seconds();
    std::tm* tm_utc = std::gmtime(&seconds);

    // Format as RFC 3339 with microsecond precision
    char buffer[128];
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%dT%H:%M:%S", tm_utc);

    // Add microseconds
    int micros = ts.nanos() / 1000;
    std::ostringstream oss;
    oss << buffer << "." << std::setfill('0') << std::setw(6) << micros << "Z";

    return oss.str();
}

std::string JsonSerializer::SpanKindToString(proto::SpanKind kind) {
    switch (kind) {
        case proto::SPAN_KIND_INTERNAL:
            return "INTERNAL";
        case proto::SPAN_KIND_SERVER:
            return "SERVER";
        case proto::SPAN_KIND_CLIENT:
            return "CLIENT";
        case proto::SPAN_KIND_PRODUCER:
            return "PRODUCER";
        case proto::SPAN_KIND_CONSUMER:
            return "CONSUMER";
        default:
            return "UNSPECIFIED";
    }
}

std::string JsonSerializer::StatusCodeToString(proto::StatusCode status) {
    switch (status) {
        case proto::STATUS_CODE_UNSET:
            return "UNSET";
        case proto::STATUS_CODE_OK:
            return "OK";
        case proto::STATUS_CODE_ERROR:
            return "ERROR";
        default:
            return "UNKNOWN";
    }
}

}  // namespace query_service
}  // namespace tracing
