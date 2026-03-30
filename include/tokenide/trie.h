#pragma once
#include <cstddef>
#include <memory>
#include <optional>
#include <unordered_map>
#include <vector>

namespace tokenide {

/// Generic trie (prefix tree) used for longest-match tokenization.
/// TKey is the element type (char for string->bytes, uint8_t for bytes->string).
/// TData is the stored payload at terminal nodes.
template <typename TKey, typename TData>
class Trie {
public:
    struct Node {
        std::unordered_map<TKey, std::unique_ptr<Node>> children;
        std::optional<TData> data;
        bool is_terminal = false;
    };

    Trie() : root_(std::make_unique<Node>()) {}

    /// Insert a key sequence with associated data
    void insert(const std::vector<TKey>& keys, const TData& data) {
        Node* node = root_.get();
        for (const auto& k : keys) {
            auto it = node->children.find(k);
            if (it == node->children.end()) {
                node->children[k] = std::make_unique<Node>();
            }
            node = node->children[k].get();
        }
        node->is_terminal = true;
        node->data = data;
    }

    /// Insert using a raw array/string
    void insert(const TKey* keys, size_t len, const TData& data) {
        insert(std::vector<TKey>(keys, keys + len), data);
    }

    /// Find the longest matching subsequence starting at position `start` in `input`.
    /// Returns the length of the match and the associated data.
    /// If no match, returns {0, nullopt}.
    struct MatchResult {
        size_t length = 0;
        std::optional<TData> data;
        explicit operator bool() const { return length > 0; }
    };

    MatchResult longest_match(const TKey* input, size_t input_len, size_t start = 0) const {
        MatchResult best{};
        const Node* node = root_.get();

        for (size_t i = start; i < input_len; ++i) {
            auto it = node->children.find(input[i]);
            if (it == node->children.end()) break;
            node = it->second.get();
            if (node->is_terminal) {
                best.length = i - start + 1;
                best.data = node->data;
            }
        }
        return best;
    }

    MatchResult longest_match(const std::vector<TKey>& input, size_t start = 0) const {
        return longest_match(input.data(), input.size(), start);
    }

    /// Exact lookup
    std::optional<TData> find(const std::vector<TKey>& keys) const {
        const Node* node = root_.get();
        for (const auto& k : keys) {
            auto it = node->children.find(k);
            if (it == node->children.end()) return std::nullopt;
            node = it->second.get();
        }
        return node->is_terminal ? node->data : std::nullopt;
    }

    const Node* root() const { return root_.get(); }

private:
    std::unique_ptr<Node> root_;
};

} // namespace tokenide
