#pragma once
#include "token_data.h"
#include "var8x.h"
#include <string>

namespace tokenide {

/// TI program file (.8xp, .83p, .82p, .73p, .85p)
class Prog8x : public Var8x {
public:
    Prog8x();
    Prog8x(CalcType calc_type);

    /// Whether the program is edit-locked
    bool locked() const { return var_type_ == VarType::ProtectedProg; }
    void set_locked(bool l) {
        var_type_ = l ? VarType::ProtectedProg : VarType::Program;
    }

    /// Whether this is an assembly program (starts with BB 6D)
    bool is_asm() const;

    /// Get/set the tokenized program data
    const std::vector<uint8_t>& program_data() const { return data_; }
    void set_program_data(const std::vector<uint8_t>& d) { data_ = d; }

    /// Tokenize source text and store as program data
    bool tokenize_from(const TokenData& tokens, const std::string& source);

    /// Detokenize program data to source text
    std::string detokenize_with(const TokenData& tokens) const;
};

/// TI AppVar file (.8xv)
class AppVar8x : public Var8x {
public:
    AppVar8x();
    AppVar8x(CalcType calc_type);
};

} // namespace tokenide
