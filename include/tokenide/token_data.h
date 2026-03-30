#pragma once
#include "trie.h"
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace tokenide {

/// Style information for a token type
struct TokenStyle {
    std::string name;
    uint32_t foreground = 0x000000;  // RGB
    uint32_t background = 0xFFFFFF;  // RGB
    bool bold = false;
    bool italic = false;
    bool underline = false;
};

/// A single token dictionary entry
struct TokenEntry {
    std::string name;                    // Display string (e.g., "Disp ")
    std::string group;                   // Group name (e.g., "I/O")
    std::string comment;                 // Documentation comment
    std::string site;                    // URL for online docs
    std::string style_name;             // Reference to a TokenStyle
    std::vector<uint8_t> bytes;          // Byte sequence for this token
    std::vector<std::string> alts;       // Alternative string representations
    bool string_starter = false;         // Token starts a string literal
    bool string_terminator = false;      // Token ends a string literal
    std::string indent_group;            // Indentation group (e.g., "For", "If")
    bool indent_group_terminator = false;

    // Child tokens (for multi-byte token trees)
    std::map<uint8_t, std::shared_ptr<TokenEntry>> children;
};

/// Group metadata
struct TokenGroup {
    std::string name;
    std::string comment;
    std::string site;
};

/// Result of tokenization: byte data + per-line token info for highlighting
struct TokenizeResult {
    std::vector<uint8_t> bytes;
    std::vector<std::vector<const TokenEntry*>> lines; // tokens per line
    bool success = true;
    std::string error;
};

/// Result of detokenization
struct DetokenizeResult {
    std::string text;
    bool success = true;
    std::string error;
};

/// Core tokenization engine. Loads token definitions from XML and performs
/// bidirectional conversion between text and TI calculator byte sequences.
class TokenData {
public:
    TokenData();
    ~TokenData();

    /// Load token definitions from an XML file.
    /// Supports parent XML inheritance via the parentXml attribute.
    bool load(const std::string& xml_path);

    /// Tokenize text to bytes
    TokenizeResult tokenize(const std::string& text) const;

    /// Detokenize bytes to text
    DetokenizeResult detokenize(const std::vector<uint8_t>& bytes) const;
    DetokenizeResult detokenize(const uint8_t* data, size_t len) const;

    /// Get all groups
    const std::vector<TokenGroup>& groups() const { return groups_; }

    /// Get all styles
    const std::unordered_map<std::string, TokenStyle>& styles() const { return styles_; }

    /// Get the root token entries (first-byte lookup)
    const std::map<uint8_t, std::shared_ptr<TokenEntry>>& tokens() const { return token_tree_; }

    /// Get the comment string token (e.g., for TI-BASIC it's the " character)
    const std::string& comment_string() const { return comment_string_; }

    /// Get the directive string (for preprocessor lines)
    const std::string& directive_string() const { return directive_string_; }

    /// Whether to trim leading whitespace on each line
    bool trim_start() const { return trim_start_; }
    void set_trim_start(bool v) { trim_start_ = v; }

private:
    bool parse_xml(const std::string& xml_path);
    void parse_token_element(void* xml_node, std::vector<uint8_t> parent_bytes);
    void build_tries();

    // Bidirectional tries
    Trie<char, std::string> string_to_bytes_trie_;        // text -> hex string
    Trie<uint8_t, const TokenEntry*> bytes_to_string_trie_; // bytes -> token entry

    // Token tree (byte -> entry, with children for multi-byte)
    std::map<uint8_t, std::shared_ptr<TokenEntry>> token_tree_;

    // All token entries (flat list for ownership)
    std::vector<std::shared_ptr<TokenEntry>> all_entries_;

    std::vector<TokenGroup> groups_;
    std::unordered_map<std::string, TokenStyle> styles_;
    std::string comment_string_;
    std::string directive_string_;
    bool trim_start_ = false;
    std::string base_dir_; // directory of loaded XML for resolving parent paths
};

} // namespace tokenide
