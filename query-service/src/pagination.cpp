#include "query-service/pagination.h"
#include <sstream>
#include <iomanip>
#include <cstring>

namespace tracing {
namespace query_service {

// Simple base64 encoding table
static const char base64_chars[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
    "abcdefghijklmnopqrstuvwxyz"
    "0123456789+/";

// Helper to encode binary data to base64
static std::string Base64Encode(const unsigned char* data, size_t len) {
    std::string result;
    int i = 0;
    int j = 0;
    unsigned char array_3[3];
    unsigned char array_4[4];

    while (len--) {
        array_3[i++] = *(data++);
        if (i == 3) {
            array_4[0] = (array_3[0] & 0xfc) >> 2;
            array_4[1] = ((array_3[0] & 0x03) << 4) + ((array_3[1] & 0xf0) >> 4);
            array_4[2] = ((array_3[1] & 0x0f) << 2) + ((array_3[2] & 0xc0) >> 6);
            array_4[3] = array_3[2] & 0x3f;

            for (i = 0; i < 4; i++) {
                result += base64_chars[array_4[i]];
            }
            i = 0;
        }
    }

    if (i) {
        for (j = i; j < 3; j++) {
            array_3[j] = '\0';
        }

        array_4[0] = (array_3[0] & 0xfc) >> 2;
        array_4[1] = ((array_3[0] & 0x03) << 4) + ((array_3[1] & 0xf0) >> 4);
        array_4[2] = ((array_3[1] & 0x0f) << 2) + ((array_3[2] & 0xc0) >> 6);

        for (j = 0; j < i + 1; j++) {
            result += base64_chars[array_4[j]];
        }

        while (i++ < 3) {
            result += '=';
        }
    }

    return result;
}

// Helper to decode base64 to binary data
static std::string Base64Decode(const std::string& encoded) {
    int in_len = encoded.size();
    int i = 0;
    int j = 0;
    int in_ = 0;
    unsigned char array_4[4], array_3[3];
    std::string result;

    while (in_len-- && (encoded[in_] != '=')) {
        if (!isalnum(encoded[in_]) && encoded[in_] != '+' && encoded[in_] != '/') {
            return "";
        }

        array_4[i++] = encoded[in_];
        in_++;

        if (i == 4) {
            for (i = 0; i < 4; i++) {
                const char* pos = strchr(base64_chars, array_4[i]);
                if (pos) {
                    array_4[i] = pos - base64_chars;
                }
            }

            array_3[0] = (array_4[0] << 2) + ((array_4[1] & 0x30) >> 4);
            array_3[1] = ((array_4[1] & 0xf) << 4) + ((array_4[2] & 0x3c) >> 2);
            array_3[2] = ((array_4[2] & 0x3) << 6) + array_4[3];

            for (i = 0; i < 3; i++) {
                result += array_3[i];
            }
            i = 0;
        }
    }

    if (i) {
        for (j = i; j < 4; j++) {
            array_4[j] = 0;
        }

        for (j = 0; j < 4; j++) {
            const char* pos = strchr(base64_chars, array_4[j]);
            if (pos) {
                array_4[j] = pos - base64_chars;
            }
        }

        array_3[0] = (array_4[0] << 2) + ((array_4[1] & 0x30) >> 4);
        array_3[1] = ((array_4[1] & 0xf) << 4) + ((array_4[2] & 0x3c) >> 2);

        for (j = 0; j < i - 1; j++) {
            result += array_3[j];
        }
    }

    return result;
}

std::string PageToken::Encode() const {
    // Serialize: trace_id (16 bytes) + timestamp (8 bytes)
    std::string binary_data;
    binary_data.reserve(24);

    // Append trace_id
    binary_data.append(last_trace_id);

    // Append timestamp (big-endian)
    int64_t timestamp_be = last_start_time;
    for (int i = 7; i >= 0; i--) {
        binary_data.push_back(static_cast<char>((timestamp_be >> (i * 8)) & 0xFF));
    }

    // Base64 encode
    return Base64Encode(reinterpret_cast<const unsigned char*>(binary_data.data()),
                       binary_data.size());
}

std::optional<PageToken> PageToken::Decode(const std::string& token_str) {
    if (token_str.empty()) {
        return std::nullopt;
    }

    // Base64 decode
    std::string binary_data = Base64Decode(token_str);

    // Validate size (16 bytes trace_id + 8 bytes timestamp)
    if (binary_data.size() != 24) {
        return std::nullopt;
    }

    PageToken token;

    // Extract trace_id (first 16 bytes)
    token.last_trace_id = binary_data.substr(0, 16);

    // Extract timestamp (last 8 bytes, big-endian)
    int64_t timestamp_be = 0;
    for (int i = 0; i < 8; i++) {
        timestamp_be = (timestamp_be << 8) | static_cast<unsigned char>(binary_data[16 + i]);
    }
    token.last_start_time = timestamp_be;

    return token;
}

}  // namespace query_service
}  // namespace tracing
