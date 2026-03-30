#include "tokenide/var8x.h"
#include "tokenide/hex_helper.h"
#include <algorithm>
#include <cstring>
#include <fstream>
#include <iostream>

namespace tokenide {

// Signature strings for each calculator type
static const char* const SIGNATURES[] = {
    "**TI83F*", // TI83Plus
    "**TI83**", // TI83
    "**TI82**", // TI82
    "**TI73**", // TI73
    "**TI85**", // TI85
    "**TI86**", // TI86
};

static const uint8_t FIXED_SIG[] = {0x1A, 0x0A, 0x00};

const char* calc_signature(CalcType type) {
    int idx = static_cast<int>(type);
    if (idx >= 0 && idx < 6) return SIGNATURES[idx];
    return SIGNATURES[0];
}

std::string calc_extension(CalcType calc, VarType var) {
    switch (calc) {
    case CalcType::TI83Plus:
        switch (var) {
        case VarType::Program:
        case VarType::ProtectedProg: return ".8xp";
        case VarType::AppVar:        return ".8xv";
        case VarType::Picture:       return ".8xi";
        case VarType::RealList:      return ".8xl";
        case VarType::Image:         return ".8ca";
        default:                     return ".8xg";
        }
    case CalcType::TI83:
        return ".83p";
    case CalcType::TI82:
        return ".82p";
    case CalcType::TI73:
        return ".73p";
    case CalcType::TI85:
        return ".85p";
    case CalcType::TI86:
        return ".86p";
    default:
        return ".8xp";
    }
}

CalcType detect_calc_type(const uint8_t* header) {
    for (int i = 0; i < 6; ++i) {
        if (std::memcmp(header, SIGNATURES[i], 8) == 0) {
            return static_cast<CalcType>(i);
        }
    }
    return CalcType::Unknown;
}

Var8x::Var8x() = default;

Var8x::Var8x(CalcType calc_type, VarType var_type)
    : calc_type_(calc_type), var_type_(var_type) {}

bool Var8x::read_file(const std::string& path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file) {
        std::cerr << "Cannot open file: " << path << std::endl;
        return false;
    }

    auto size = file.tellg();
    file.seekg(0);
    std::vector<uint8_t> buf(static_cast<size_t>(size));
    file.read(reinterpret_cast<char*>(buf.data()), size);
    if (!file) {
        std::cerr << "Failed to read file: " << path << std::endl;
        return false;
    }

    return read_buffer(buf.data(), buf.size());
}

bool Var8x::read_buffer(const uint8_t* data, size_t len) {
    // Minimum header size: 8 (sig) + 3 (fixed) + 42 (comment) + 2 (data len) = 55
    if (len < 57) {
        std::cerr << "File too small for TI variable" << std::endl;
        return false;
    }

    // Read signature
    calc_type_ = detect_calc_type(data);
    if (calc_type_ == CalcType::Unknown) {
        std::cerr << "Unknown calculator signature" << std::endl;
        return false;
    }

    // Verify fixed signature bytes
    if (std::memcmp(data + 8, FIXED_SIG, 3) != 0) {
        std::cerr << "Invalid fixed signature bytes" << std::endl;
        return false;
    }

    // Read comment (42 bytes at offset 11)
    comment_.assign(reinterpret_cast<const char*>(data + 11), 42);
    // Trim trailing nulls
    auto pos = comment_.find('\0');
    if (pos != std::string::npos) comment_.resize(pos);

    // Data section length (offset 53, little-endian 16-bit)
    uint16_t data_section_len = data[53] | (data[54] << 8);

    // Variable entry header starts at offset 55
    size_t offset = 55;
    if (offset + 4 > len) return false;

    // Skip the meta length (2 bytes) — it's the length of the rest of the entry header
    uint16_t meta_len = data[offset] | (data[offset + 1] << 8);
    offset += 2;

    // Data length field
    if (offset + 2 > len) return false;
    uint16_t var_data_len = data[offset] | (data[offset + 1] << 8);
    offset += 2;

    // Variable type
    if (offset >= len) return false;
    var_type_ = static_cast<VarType>(data[offset]);
    offset += 1;

    // Variable name (8 bytes for most types)
    int name_len = 8;
    if (calc_type_ == CalcType::TI85 || calc_type_ == CalcType::TI86) {
        // TI-85/86 have variable-length names preceded by a length byte
        if (offset >= len) return false;
        name_len = data[offset];
        offset += 1;
    }
    if (offset + name_len > len) return false;
    name_.assign(reinterpret_cast<const char*>(data + offset), name_len);
    pos = name_.find('\0');
    if (pos != std::string::npos) name_.resize(pos);
    offset += name_len;

    // For TI-83+/84+ format: version byte and archive flag
    if (calc_type_ == CalcType::TI83Plus) {
        if (offset + 2 > len) return false;
        version_ = data[offset];
        archived_ = (data[offset + 1] & 0x80) != 0;
        offset += 2;
    }

    // Second data length field
    if (offset + 2 > len) return false;
    uint16_t var_data_len2 = data[offset] | (data[offset + 1] << 8);
    offset += 2;

    // Read the actual variable data
    if (offset + var_data_len2 > len) return false;
    return on_read(data + offset, var_data_len2);
}

bool Var8x::on_read(const uint8_t* var_data, size_t var_len) {
    data_.assign(var_data, var_data + var_len);
    return true;
}

std::vector<uint8_t> Var8x::on_write() const {
    return data_;
}

bool Var8x::write_file(const std::string& path) const {
    auto buf = write_buffer();
    if (buf.empty()) return false;

    std::ofstream file(path, std::ios::binary);
    if (!file) {
        std::cerr << "Cannot create file: " << path << std::endl;
        return false;
    }

    file.write(reinterpret_cast<const char*>(buf.data()), buf.size());
    return file.good();
}

std::vector<uint8_t> Var8x::write_buffer() const {
    std::vector<uint8_t> buf;
    auto var_data = on_write();

    // Signature (8 bytes)
    const char* sig = calc_signature(calc_type_);
    buf.insert(buf.end(), sig, sig + 8);

    // Fixed signature (3 bytes)
    buf.insert(buf.end(), FIXED_SIG, FIXED_SIG + 3);

    // Comment (42 bytes, null-padded)
    {
        std::string padded = comment_;
        padded.resize(42, '\0');
        buf.insert(buf.end(), padded.begin(), padded.end());
    }

    // We'll fill in data section length later
    size_t data_section_len_offset = buf.size();
    buf.push_back(0);
    buf.push_back(0);

    size_t data_section_start = buf.size();

    // Variable entry: meta length
    // Calculate meta length: everything from data_len to second data_len (exclusive of meta_len field itself)
    bool is_85_86 = (calc_type_ == CalcType::TI85 || calc_type_ == CalcType::TI86);
    bool is_8x = (calc_type_ == CalcType::TI83Plus);

    size_t entry_header_len = 2 + 1 + 8; // data_len + type + name
    if (is_85_86) entry_header_len = 2 + 1 + 1 + name_.size(); // data_len + type + name_len + name
    if (is_8x) entry_header_len += 2; // version + flags
    entry_header_len += 2; // second data length

    uint16_t meta = static_cast<uint16_t>(entry_header_len);
    buf.push_back(meta & 0xFF);
    buf.push_back((meta >> 8) & 0xFF);

    // Data length
    uint16_t dl = static_cast<uint16_t>(var_data.size());
    buf.push_back(dl & 0xFF);
    buf.push_back((dl >> 8) & 0xFF);

    // Variable type
    buf.push_back(static_cast<uint8_t>(var_type_));

    // Variable name
    if (is_85_86) {
        buf.push_back(static_cast<uint8_t>(name_.size()));
        buf.insert(buf.end(), name_.begin(), name_.end());
    } else {
        std::string padded_name = name_;
        padded_name.resize(8, '\0');
        buf.insert(buf.end(), padded_name.begin(), padded_name.end());
    }

    // Version and archive flag (TI-83+ only)
    if (is_8x) {
        buf.push_back(version_);
        buf.push_back(archived_ ? 0x80 : 0x00);
    }

    // Second data length
    buf.push_back(dl & 0xFF);
    buf.push_back((dl >> 8) & 0xFF);

    // Variable data
    buf.insert(buf.end(), var_data.begin(), var_data.end());

    // Fill in data section length
    uint16_t data_section_len = static_cast<uint16_t>(buf.size() - data_section_start);
    buf[data_section_len_offset] = data_section_len & 0xFF;
    buf[data_section_len_offset + 1] = (data_section_len >> 8) & 0xFF;

    // Checksum (sum of all bytes in the data section)
    uint16_t cs = hex::checksum(buf.data() + data_section_start,
                                 buf.size() - data_section_start);
    buf.push_back(cs & 0xFF);
    buf.push_back((cs >> 8) & 0xFF);

    return buf;
}

} // namespace tokenide
