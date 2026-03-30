#include "tokenide/bit_stream.h"

namespace tokenide {

BitStream::BitStream() = default;

BitStream::BitStream(const std::vector<uint8_t>& data) : data_(data) {}

void BitStream::write_bits(uint32_t value, int count) {
    for (int i = count - 1; i >= 0; --i) {
        size_t byte_idx = write_pos_ / 8;
        int bit_idx = 7 - static_cast<int>(write_pos_ % 8);

        if (byte_idx >= data_.size()) {
            data_.push_back(0);
        }

        if ((value >> i) & 1) {
            data_[byte_idx] |= (1 << bit_idx);
        }
        ++write_pos_;
    }
}

uint32_t BitStream::read_bits(int count) {
    uint32_t value = 0;
    for (int i = count - 1; i >= 0; --i) {
        size_t byte_idx = read_pos_ / 8;
        int bit_idx = 7 - static_cast<int>(read_pos_ % 8);

        if (byte_idx < data_.size()) {
            if ((data_[byte_idx] >> bit_idx) & 1) {
                value |= (1u << i);
            }
        }
        ++read_pos_;
    }
    return value;
}

bool BitStream::has_bits(int count) const {
    return (read_pos_ + count) <= (data_.size() * 8);
}

} // namespace tokenide
