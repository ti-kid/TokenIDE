#include "tokenide/real_list.h"
#include <cstring>

namespace tokenide {

RealList8x::RealList8x() : Var8x(CalcType::TI83Plus, VarType::RealList) {}

void RealList8x::set_elements(const std::vector<RealData>& elems) {
    elements_ = elems;
}

void RealList8x::add(const RealData& val) {
    elements_.push_back(val);
}

void RealList8x::add(double val) {
    elements_.emplace_back(val);
}

bool RealList8x::on_read(const uint8_t* var_data, size_t var_len) {
    if (var_len < 2) return false;
    uint16_t count = var_data[0] | (var_data[1] << 8);
    size_t expected = 2 + count * 9;
    if (var_len < expected) return false;

    elements_.clear();
    elements_.reserve(count);
    for (uint16_t i = 0; i < count; ++i) {
        elements_.emplace_back(var_data + 2 + i * 9);
    }
    return true;
}

std::vector<uint8_t> RealList8x::on_write() const {
    std::vector<uint8_t> result;
    uint16_t count = static_cast<uint16_t>(elements_.size());
    result.push_back(count & 0xFF);
    result.push_back((count >> 8) & 0xFF);
    for (const auto& elem : elements_) {
        result.insert(result.end(), elem.raw(), elem.raw() + 9);
    }
    return result;
}

} // namespace tokenide
