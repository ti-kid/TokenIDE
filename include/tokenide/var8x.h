#pragma once
#include <cstdint>
#include <fstream>
#include <string>
#include <vector>

namespace tokenide {

/// Calculator type identifiers
enum class CalcType {
    TI83Plus,  // TI-83+/84+ ("**TI83F*")
    TI83,      // TI-83 ("**TI83**")
    TI82,      // TI-82 ("**TI82**")
    TI73,      // TI-73 ("**TI73**")
    TI85,      // TI-85 ("**TI85**")
    TI86,      // TI-86 ("**TI86**")
    Unknown
};

/// Variable type identifiers
enum class VarType : uint8_t {
    RealNumber    = 0x00,
    RealList      = 0x01,
    Matrix        = 0x02,
    Equation      = 0x03,
    String        = 0x04,
    Program       = 0x05,
    ProtectedProg = 0x06,
    Picture       = 0x07,
    GDB           = 0x08,
    Complex       = 0x0C,
    ComplexList   = 0x0D,
    WindowSettings= 0x0F,
    AppVar        = 0x15,
    Group         = 0x17,
    Image         = 0x1A,
    Unknown       = 0xFF
};

/// Get the file signature string for a calculator type
const char* calc_signature(CalcType type);

/// Get the file extension for a calc type + var type combination
std::string calc_extension(CalcType calc, VarType var);

/// Detect calculator type from file signature bytes
CalcType detect_calc_type(const uint8_t* header);

/// Base class for all TI calculator variable files.
/// Handles the common binary header format.
class Var8x {
public:
    Var8x();
    Var8x(CalcType calc_type, VarType var_type);
    virtual ~Var8x() = default;

    /// Read from a file
    bool read_file(const std::string& path);

    /// Write to a file
    bool write_file(const std::string& path) const;

    /// Read from a byte buffer
    bool read_buffer(const uint8_t* data, size_t len);

    /// Write to a byte buffer
    std::vector<uint8_t> write_buffer() const;

    // Accessors
    CalcType calc_type() const { return calc_type_; }
    void set_calc_type(CalcType t) { calc_type_ = t; }

    VarType var_type() const { return var_type_; }
    void set_var_type(VarType t) { var_type_ = t; }

    const std::string& comment() const { return comment_; }
    void set_comment(const std::string& c) { comment_ = c; }

    const std::string& name() const { return name_; }
    void set_name(const std::string& n) { name_ = n; }

    bool archived() const { return archived_; }
    void set_archived(bool a) { archived_ = a; }

    uint8_t version() const { return version_; }
    void set_version(uint8_t v) { version_ = v; }

    const std::vector<uint8_t>& data() const { return data_; }
    std::vector<uint8_t>& data() { return data_; }
    void set_data(const std::vector<uint8_t>& d) { data_ = d; }
    void set_data(std::vector<uint8_t>&& d) { data_ = std::move(d); }

    size_t data_size() const { return data_.size(); }

protected:
    virtual bool on_read(const uint8_t* var_data, size_t var_len);
    virtual std::vector<uint8_t> on_write() const;

    CalcType calc_type_ = CalcType::TI83Plus;
    VarType var_type_ = VarType::Program;
    std::string comment_;
    std::string name_;
    bool archived_ = false;
    uint8_t version_ = 0;
    std::vector<uint8_t> data_;
};

} // namespace tokenide
