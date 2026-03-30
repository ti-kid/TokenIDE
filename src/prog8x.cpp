#include "tokenide/prog8x.h"
#include <iostream>

namespace tokenide {

Prog8x::Prog8x() : Var8x(CalcType::TI83Plus, VarType::Program) {}

Prog8x::Prog8x(CalcType calc_type) : Var8x(calc_type, VarType::Program) {}

bool Prog8x::is_asm() const {
    return data_.size() >= 2 && data_[0] == 0xBB && data_[1] == 0x6D;
}

bool Prog8x::tokenize_from(const TokenData& tokens, const std::string& source) {
    auto result = tokens.tokenize(source);
    if (!result.success) {
        std::cerr << "Tokenization error: " << result.error << std::endl;
        return false;
    }
    data_ = std::move(result.bytes);
    return true;
}

std::string Prog8x::detokenize_with(const TokenData& tokens) const {
    auto result = tokens.detokenize(data_);
    return result.text;
}

// AppVar8x
AppVar8x::AppVar8x() : Var8x(CalcType::TI83Plus, VarType::AppVar) {}
AppVar8x::AppVar8x(CalcType calc_type) : Var8x(calc_type, VarType::AppVar) {}

} // namespace tokenide
