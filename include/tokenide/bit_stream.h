#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

namespace tokenide {

/// Bit-level read/write stream for variable bit-depth sprite data.
class BitStream {
public:
    BitStream();
    explicit BitStream(const std::vector<uint8_t>& data);

    /// Write `count` bits from `value` (MSB first)
    void write_bits(uint32_t value, int count);

    /// Read `count` bits, returns value (MSB first)
    uint32_t read_bits(int count);

    /// Get the underlying byte data
    const std::vector<uint8_t>& data() const { return data_; }

    /// Reset read position
    void reset_read() { read_pos_ = 0; }

    /// Check if more bits available
    bool has_bits(int count) const;

    /// Total bits written
    size_t bits_written() const { return write_pos_; }

private:
    std::vector<uint8_t> data_;
    size_t read_pos_ = 0;  // bit position
    size_t write_pos_ = 0; // bit position
};

} // namespace tokenide
