#include "tokenide/token_data.h"
#include "tokenide/hex_helper.h"
#include <pugixml.hpp>
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <sstream>

namespace fs = std::filesystem;

namespace tokenide {

TokenData::TokenData() = default;
TokenData::~TokenData() = default;

bool TokenData::load(const std::string& xml_path) {
    base_dir_ = fs::path(xml_path).parent_path().string();
    if (base_dir_.empty()) base_dir_ = ".";

    token_tree_.clear();
    all_entries_.clear();
    groups_.clear();
    styles_.clear();
    comment_string_.clear();
    directive_string_.clear();

    if (!parse_xml(xml_path)) return false;
    build_tries();
    return true;
}

bool TokenData::parse_xml(const std::string& xml_path) {
    pugi::xml_document doc;
    pugi::xml_parse_result result = doc.load_file(xml_path.c_str());
    if (!result) {
        std::cerr << "Failed to parse XML: " << xml_path << ": " << result.description() << std::endl;
        return false;
    }

    auto tokens_node = doc.child("Tokens");
    if (!tokens_node) {
        // Try with namespace prefix
        tokens_node = doc.first_child();
        if (!tokens_node) {
            std::cerr << "No root Tokens element in: " << xml_path << std::endl;
            return false;
        }
    }

    // Handle parent XML inheritance
    auto parent_attr = tokens_node.attribute("parentXml");
    if (parent_attr) {
        std::string parent_path = (fs::path(base_dir_) / parent_attr.value()).string();
        if (!parse_xml(parent_path)) {
            std::cerr << "Failed to load parent XML: " << parent_path << std::endl;
            return false;
        }
    }

    // Parse groups
    auto groups_node = tokens_node.child("Groups");
    if (groups_node) {
        for (auto group : groups_node.children("Group")) {
            TokenGroup g;
            g.name = group.attribute("name").as_string();
            g.comment = group.attribute("comment").as_string();
            g.site = group.attribute("site").as_string();
            // Only add if not already present (from parent)
            bool found = false;
            for (auto& existing : groups_) {
                if (existing.name == g.name) { found = true; break; }
            }
            if (!found) groups_.push_back(std::move(g));
        }
    }

    // Parse styles
    auto styles_node = tokens_node.child("Styles");
    if (styles_node) {
        // Get comment/directive strings from the Styles element attributes
        auto cs = styles_node.attribute("commentString");
        if (cs) comment_string_ = cs.value();
        auto ds = styles_node.attribute("directiveString");
        if (ds) directive_string_ = ds.value();

        for (auto style : styles_node.children("Style")) {
            TokenStyle s;
            s.name = style.attribute("name").as_string();

            auto parse_color = [](const char* str) -> uint32_t {
                if (!str || !*str) return 0x000000;
                std::string s = str;
                if (s[0] == '#') s = s.substr(1);
                try {
                    return std::stoul(s, nullptr, 16);
                } catch (...) {
                    return 0x000000;
                }
            };

            s.foreground = parse_color(style.attribute("foreground").as_string());
            s.background = parse_color(style.attribute("background").as_string());
            s.bold = style.attribute("bold").as_bool(false);
            s.italic = style.attribute("italic").as_bool(false);
            s.underline = style.attribute("underline").as_bool(false);
            styles_[s.name] = std::move(s);
        }
    }

    // Parse tokens
    for (auto token : tokens_node.children("Token")) {
        parse_token_element(reinterpret_cast<void*>(&token), {});
    }

    return true;
}

void TokenData::parse_token_element(void* xml_node_ptr, std::vector<uint8_t> parent_bytes) {
    auto& node = *reinterpret_cast<pugi::xml_node*>(xml_node_ptr);

    auto byte_attr = node.attribute("byte");
    if (!byte_attr) return;

    std::string byte_str = byte_attr.value();
    uint8_t byte_val = hex::parse_hex_byte(byte_str);

    std::vector<uint8_t> full_bytes = parent_bytes;
    full_bytes.push_back(byte_val);

    auto entry = std::make_shared<TokenEntry>();
    entry->bytes = full_bytes;
    entry->name = node.attribute("string").as_string();
    entry->group = node.attribute("group").as_string();
    entry->comment = node.attribute("comment").as_string();
    entry->site = node.attribute("site").as_string();
    entry->style_name = node.attribute("style").as_string();
    entry->string_starter = node.attribute("stringStarter").as_bool(false);
    entry->string_terminator = node.attribute("stringTerminator").as_bool(false);
    entry->indent_group = node.attribute("indentGroup").as_string();
    entry->indent_group_terminator = node.attribute("indentGroupTerminator").as_bool(false);

    // Parse alternative representations
    for (auto alt : node.children("Alt")) {
        auto alt_str = alt.attribute("string");
        if (alt_str) {
            entry->alts.push_back(alt_str.value());
        }
    }

    // Register in the token tree
    auto* tree = &token_tree_;
    for (size_t i = 0; i < full_bytes.size() - 1; ++i) {
        auto it = tree->find(full_bytes[i]);
        if (it == tree->end()) {
            auto placeholder = std::make_shared<TokenEntry>();
            placeholder->bytes = std::vector<uint8_t>(full_bytes.begin(), full_bytes.begin() + i + 1);
            (*tree)[full_bytes[i]] = placeholder;
            all_entries_.push_back(placeholder);
        }
        tree = &(*tree)[full_bytes[i]]->children;
    }

    // Check if entry already exists (from parent XML) and update it
    auto existing = tree->find(full_bytes.back());
    if (existing != tree->end()) {
        // Merge: keep children from existing, update everything else
        entry->children = existing->second->children;
        existing->second = entry;
    } else {
        (*tree)[full_bytes.back()] = entry;
    }

    all_entries_.push_back(entry);

    // Parse child tokens (multi-byte sequences)
    for (auto child : node.children("Token")) {
        parse_token_element(reinterpret_cast<void*>(&child), full_bytes);
    }
}

void TokenData::build_tries() {
    // Clear tries
    string_to_bytes_trie_ = Trie<char, std::string>();
    bytes_to_string_trie_ = Trie<uint8_t, const TokenEntry*>();

    for (auto& entry : all_entries_) {
        if (entry->name.empty()) continue;

        // bytes -> string trie
        bytes_to_string_trie_.insert(entry->bytes, entry.get());

        // string -> bytes trie (name and all alternates)
        std::string hex_str = hex::to_hex(entry->bytes);

        std::vector<char> name_chars(entry->name.begin(), entry->name.end());
        string_to_bytes_trie_.insert(name_chars, hex_str);

        for (const auto& alt : entry->alts) {
            std::vector<char> alt_chars(alt.begin(), alt.end());
            string_to_bytes_trie_.insert(alt_chars, hex_str);
        }
    }
}

TokenizeResult TokenData::tokenize(const std::string& text) const {
    TokenizeResult result;
    result.lines.emplace_back(); // first line

    std::string input = text;
    size_t i = 0;
    bool line_start = true;

    while (i < input.size()) {
        // Handle newlines
        if (input[i] == '\r') {
            ++i;
            continue;
        }
        if (input[i] == '\n') {
            result.bytes.push_back(0x3F); // TI newline token
            result.lines.emplace_back();
            ++i;
            line_start = true;
            continue;
        }

        // Trim leading whitespace if enabled
        if (trim_start_ && line_start && (input[i] == ' ' || input[i] == '\t')) {
            ++i;
            continue;
        }
        line_start = false;

        // Handle escape character
        if (input[i] == '\\' && i + 1 < input.size()) {
            // Next char is literal
            ++i;
            // Just output the next character as-is (as a single byte)
            result.bytes.push_back(static_cast<uint8_t>(input[i]));
            ++i;
            continue;
        }

        // Try longest match in string->bytes trie
        auto match = string_to_bytes_trie_.longest_match(
            input.data(), input.size(), i);

        if (match) {
            // Convert hex string to bytes and append
            auto bytes = hex::to_bytes(match.data.value());
            result.bytes.insert(result.bytes.end(), bytes.begin(), bytes.end());

            // Look up the token entry for syntax highlighting
            auto entry_match = bytes_to_string_trie_.find(bytes);
            if (entry_match) {
                result.lines.back().push_back(*entry_match);
            }

            i += match.length;
        } else {
            // Unknown character — output as literal byte
            result.bytes.push_back(static_cast<uint8_t>(input[i]));
            ++i;
        }
    }

    return result;
}

DetokenizeResult TokenData::detokenize(const std::vector<uint8_t>& bytes) const {
    return detokenize(bytes.data(), bytes.size());
}

DetokenizeResult TokenData::detokenize(const uint8_t* data, size_t len) const {
    DetokenizeResult result;
    std::string& text = result.text;

    size_t i = 0;
    while (i < len) {
        // TI newline token
        if (data[i] == 0x3F) {
            text += '\n';
            ++i;
            continue;
        }

        auto match = bytes_to_string_trie_.longest_match(data, len, i);
        if (match) {
            text += (*match.data)->name;
            i += match.length;
        } else {
            // Unknown byte
            text += "{UNKNOWN TOKEN [";
            text += hex::byte_to_hex(data[i]);
            text += "]}";
            ++i;
        }
    }

    return result;
}

} // namespace tokenide
