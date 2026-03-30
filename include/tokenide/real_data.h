#pragma once
#include <cstdint>
#include <string>

namespace tokenide {

/// TI's 9-byte BCD floating-point number format.
/// Format: 1 byte flags (sign in bit 7), 1 byte exponent (biased by 0x80),
/// 7 bytes packed BCD mantissa (14 digits, 2 per byte).
class RealData {
public:
    RealData();

    /// Construct from raw 9-byte TI format
    explicit RealData(const uint8_t bytes[9]);

    /// Construct from a double value
    explicit RealData(double value);

    /// Convert to double
    double to_double() const;

    /// Convert to string representation
    std::string to_string() const;

    /// Parse from string
    static RealData from_string(const std::string& str);

    /// Get the raw 9-byte representation
    const uint8_t* raw() const { return bytes_; }

    /// Set from raw 9-byte representation
    void set_raw(const uint8_t bytes[9]);

    /// Check if negative
    bool is_negative() const { return (bytes_[0] & 0x80) != 0; }

    /// Get exponent (unbiased)
    int exponent() const { return static_cast<int>(bytes_[1]) - 0x80; }

private:
    uint8_t bytes_[9]{};
};

} // namespace tokenide
