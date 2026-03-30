#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace tokenide {

/// Hex string <-> byte array conversion utilities
namespace hex {

/// Convert a hex string like "BB6D" to a byte vector {0xBB, 0x6D}
std::vector<uint8_t> to_bytes(const std::string& hex_str);

/// Convert a byte vector to a hex string
std::string to_hex(const std::vector<uint8_t>& bytes);
std::string to_hex(const uint8_t* data, size_t len);

/// Convert a single byte to a two-character hex string
std::string byte_to_hex(uint8_t byte);

/// Parse a hex string like "$BB" or "BB" to a byte value
uint8_t parse_hex_byte(const std::string& str);

/// Check if a string is a valid hex string
bool is_hex(const std::string& str);

/// Compute a 16-bit checksum (sum of all bytes, lower 16 bits)
uint16_t checksum(const uint8_t* data, size_t len);
uint16_t checksum(const std::vector<uint8_t>& data);

} // namespace hex
} // namespace tokenide
