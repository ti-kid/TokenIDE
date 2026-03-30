#include "tokenide/real_data.h"
#include <cmath>
#include <cstring>
#include <sstream>
#include <iomanip>

namespace tokenide {

RealData::RealData() {
    std::memset(bytes_, 0, 9);
}

RealData::RealData(const uint8_t bytes[9]) {
    std::memcpy(bytes_, bytes, 9);
}

RealData::RealData(double value) {
    std::memset(bytes_, 0, 9);

    if (value == 0.0) return;

    // Set sign
    if (value < 0) {
        bytes_[0] = 0x80;
        value = -value;
    }

    // Get exponent (base 10)
    int exp10 = static_cast<int>(std::floor(std::log10(value)));
    bytes_[1] = static_cast<uint8_t>(exp10 + 0x80);

    // Normalize mantissa to [1, 10)
    double mantissa = value / std::pow(10.0, exp10);

    // Pack 14 BCD digits into 7 bytes
    for (int i = 0; i < 7; ++i) {
        int hi = static_cast<int>(mantissa) % 10;
        mantissa = (mantissa - hi) * 10;
        int lo = static_cast<int>(mantissa) % 10;
        mantissa = (mantissa - lo) * 10;
        bytes_[2 + i] = static_cast<uint8_t>((hi << 4) | lo);
    }
}

double RealData::to_double() const {
    double mantissa = 0.0;
    double place = 1.0;

    for (int i = 0; i < 7; ++i) {
        int hi = (bytes_[2 + i] >> 4) & 0x0F;
        int lo = bytes_[2 + i] & 0x0F;
        mantissa += hi * place;
        place *= 0.1;
        mantissa += lo * place;
        place *= 0.1;
    }

    int exp10 = static_cast<int>(bytes_[1]) - 0x80;
    double result = mantissa * std::pow(10.0, exp10);

    if (bytes_[0] & 0x80) result = -result;
    return result;
}

std::string RealData::to_string() const {
    double val = to_double();
    std::ostringstream oss;
    oss << std::setprecision(14) << val;
    return oss.str();
}

RealData RealData::from_string(const std::string& str) {
    double val = std::stod(str);
    return RealData(val);
}

void RealData::set_raw(const uint8_t bytes[9]) {
    std::memcpy(bytes_, bytes, 9);
}

} // namespace tokenide
