#pragma once
#include <string>
#include <unordered_map>
#include <vector>

namespace tokenide {

/// Simple preprocessor supporting #define, #ifdef, #ifndef, #else, #endif, #undefine.
/// Processes source text and returns the result after macro substitution and
/// conditional compilation.
class Preprocessor {
public:
    Preprocessor();

    /// Process source text, applying preprocessor directives
    std::string process(const std::string& source) const;

    /// Set initial defines (before processing)
    void define(const std::string& name, const std::string& value = "1");
    void undefine(const std::string& name);

    /// Check if a name is defined
    bool is_defined(const std::string& name) const;

    /// Get all current defines
    const std::unordered_map<std::string, std::string>& defines() const { return defines_; }

    struct Error {
        int line;
        std::string message;
    };

    /// Get errors from last process() call
    const std::vector<Error>& errors() const { return errors_; }

private:
    std::unordered_map<std::string, std::string> defines_;
    mutable std::vector<Error> errors_;
};

} // namespace tokenide
