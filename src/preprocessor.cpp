#include "tokenide/preprocessor.h"
#include <algorithm>
#include <sstream>

namespace tokenide {

Preprocessor::Preprocessor() = default;

void Preprocessor::define(const std::string& name, const std::string& value) {
    defines_[name] = value;
}

void Preprocessor::undefine(const std::string& name) {
    defines_.erase(name);
}

bool Preprocessor::is_defined(const std::string& name) const {
    return defines_.find(name) != defines_.end();
}

// Trim leading/trailing whitespace
static std::string trim(const std::string& s) {
    auto start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    auto end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

// Split a string by the first whitespace
static std::pair<std::string, std::string> split_first(const std::string& s) {
    auto pos = s.find_first_of(" \t");
    if (pos == std::string::npos) return {s, ""};
    return {s.substr(0, pos), trim(s.substr(pos + 1))};
}

std::string Preprocessor::process(const std::string& source) const {
    errors_.clear();

    // Make a mutable copy of defines
    std::unordered_map<std::string, std::string> defs = defines_;

    std::istringstream stream(source);
    std::ostringstream output;
    std::string line;
    int line_num = 0;

    // Stack for conditional compilation
    // Each entry: {is_active, has_been_true}
    struct CondState {
        bool active;       // Current branch is being output
        bool has_been_true; // Any branch in this if/elif chain was true
    };
    std::vector<CondState> cond_stack;

    auto is_active = [&]() -> bool {
        for (const auto& cs : cond_stack) {
            if (!cs.active) return false;
        }
        return true;
    };

    while (std::getline(stream, line)) {
        ++line_num;
        std::string trimmed = trim(line);

        // Check for preprocessor directives
        if (!trimmed.empty() && trimmed[0] == '#') {
            auto [directive, rest] = split_first(trimmed.substr(1));

            if (directive == "define") {
                if (is_active()) {
                    auto [name, value] = split_first(rest);
                    if (name.empty()) {
                        errors_.push_back({line_num, "#define requires a name"});
                    } else {
                        defs[name] = value.empty() ? "1" : value;
                    }
                }
            } else if (directive == "undefine") {
                if (is_active()) {
                    std::string name = trim(rest);
                    defs.erase(name);
                }
            } else if (directive == "ifdef") {
                std::string name = trim(rest);
                bool defined = defs.find(name) != defs.end();
                bool active_now = is_active() && defined;
                cond_stack.push_back({active_now, active_now});
            } else if (directive == "ifndef") {
                std::string name = trim(rest);
                bool defined = defs.find(name) != defs.end();
                bool active_now = is_active() && !defined;
                cond_stack.push_back({active_now, active_now});
            } else if (directive == "elseifdef") {
                if (cond_stack.empty()) {
                    errors_.push_back({line_num, "#elseifdef without #ifdef/#ifndef"});
                } else {
                    auto& top = cond_stack.back();
                    if (top.has_been_true) {
                        top.active = false;
                    } else {
                        std::string name = trim(rest);
                        bool defined = defs.find(name) != defs.end();
                        // Check parent conditions
                        bool parent_active = true;
                        for (size_t i = 0; i + 1 < cond_stack.size(); ++i) {
                            if (!cond_stack[i].active) { parent_active = false; break; }
                        }
                        top.active = parent_active && defined;
                        if (top.active) top.has_been_true = true;
                    }
                }
            } else if (directive == "elseifndef") {
                if (cond_stack.empty()) {
                    errors_.push_back({line_num, "#elseifndef without #ifdef/#ifndef"});
                } else {
                    auto& top = cond_stack.back();
                    if (top.has_been_true) {
                        top.active = false;
                    } else {
                        std::string name = trim(rest);
                        bool defined = defs.find(name) != defs.end();
                        bool parent_active = true;
                        for (size_t i = 0; i + 1 < cond_stack.size(); ++i) {
                            if (!cond_stack[i].active) { parent_active = false; break; }
                        }
                        top.active = parent_active && !defined;
                        if (top.active) top.has_been_true = true;
                    }
                }
            } else if (directive == "else") {
                if (cond_stack.empty()) {
                    errors_.push_back({line_num, "#else without #ifdef/#ifndef"});
                } else {
                    auto& top = cond_stack.back();
                    if (top.has_been_true) {
                        top.active = false;
                    } else {
                        bool parent_active = true;
                        for (size_t i = 0; i + 1 < cond_stack.size(); ++i) {
                            if (!cond_stack[i].active) { parent_active = false; break; }
                        }
                        top.active = parent_active;
                        if (top.active) top.has_been_true = true;
                    }
                }
            } else if (directive == "endif") {
                if (cond_stack.empty()) {
                    errors_.push_back({line_num, "#endif without #ifdef/#ifndef"});
                } else {
                    cond_stack.pop_back();
                }
            } else {
                errors_.push_back({line_num, "Unknown directive: #" + directive});
            }
            continue; // Don't output directive lines
        }

        // If we're in an inactive conditional block, skip this line
        if (!is_active()) continue;

        // Apply macro substitutions
        std::string result = line;
        for (const auto& [name, value] : defs) {
            size_t pos = 0;
            while ((pos = result.find(name, pos)) != std::string::npos) {
                result.replace(pos, name.size(), value);
                pos += value.size();
            }
        }

        output << result << "\n";
    }

    if (!cond_stack.empty()) {
        errors_.push_back({line_num, "Unterminated #ifdef/#ifndef"});
    }

    std::string out = output.str();
    // Remove trailing newline
    if (!out.empty() && out.back() == '\n') out.pop_back();
    return out;
}

} // namespace tokenide
