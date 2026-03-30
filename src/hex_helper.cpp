#include "tokenide/hex_helper.h"
#include <algorithm>
#include <cctype>
#include <sstream>
#include <stdexcept>

namespace tokenide {
namespace hex {

static int hex_digit(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}

std::vector<uint8_t> to_bytes(const std::string& hex_str) {
    std::vector<uint8_t> result;
    std::string clean;
    for (char c : hex_str) {
        if (c == '$' || c == ' ' || c == ':') continue;
        clean += c;
    }
    if (clean.size() % 2 != 0) {
        clean = "0" + clean;
    }
    result.reserve(clean.size() / 2);
    for (size_t i = 0; i < clean.size(); i += 2) {
        int hi = hex_digit(clean[i]);
        int lo = hex_digit(clean[i + 1]);
        if (hi < 0 || lo < 0) {
            throw std::invalid_argument("Invalid hex character in: " + hex_str);
        }
        result.push_back(static_cast<uint8_t>((hi << 4) | lo));
    }
    return result;
}

static const char hex_chars[] = "0123456789ABCDEF";

std::string to_hex(const std::vector<uint8_t>& bytes) {
    return to_hex(bytes.data(), bytes.size());
}

std::string to_hex(const uint8_t* data, size_t len) {
    std::string result;
    result.reserve(len * 2);
    for (size_t i = 0; i < len; ++i) {
        result += hex_chars[(data[i] >> 4) & 0x0F];
        result += hex_chars[data[i] & 0x0F];
    }
    return result;
}

std::string byte_to_hex(uint8_t byte) {
    std::string result(2, '0');
    result[0] = hex_chars[(byte >> 4) & 0x0F];
    result[1] = hex_chars[byte & 0x0F];
    return result;
}

uint8_t parse_hex_byte(const std::string& str) {
    std::string s = str;
    if (!s.empty() && s[0] == '$') s = s.substr(1);
    if (s.size() > 2) throw std::invalid_argument("Not a single byte: " + str);
    auto bytes = to_bytes(s);
    if (bytes.empty()) throw std::invalid_argument("Empty hex string: " + str);
    return bytes[0];
}

bool is_hex(const std::string& str) {
    if (str.empty()) return false;
    for (char c : str) {
        if (c == '$' || c == ' ') continue;
        if (hex_digit(c) < 0) return false;
    }
    return true;
}

uint16_t checksum(const uint8_t* data, size_t len) {
    uint16_t sum = 0;
    for (size_t i = 0; i < len; ++i) {
        sum += data[i];
    }
    return sum;
}

uint16_t checksum(const std::vector<uint8_t>& data) {
    return checksum(data.data(), data.size());
}

} // namespace hex
} // namespace tokenide
