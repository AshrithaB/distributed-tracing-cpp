#pragma once

#include <string>
#include <optional>
#include <cstdint>

namespace tracing {
namespace query_service {

// Page token for pagination
struct PageToken {
    std::string last_trace_id;  // 16 bytes (binary)
    int64_t last_start_time;    // milliseconds since epoch

    // Encode token to base64 string
    std::string Encode() const;

    // Decode token from base64 string
    static std::optional<PageToken> Decode(const std::string& token_str);
};

}  // namespace query_service
}  // namespace tracing
