#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <iosfwd>
#include <string>
#include <vector>

class HuffmanCompressor {
public:
    // Compresses any byte-oriented file into the project's HUF1 format.
    bool compress(const std::string& inputPath,
                  const std::string& outputPath);

    // Restores a file previously produced by compress().
    bool decompress(const std::string& inputPath,
                    const std::string& outputPath);

private:
    struct Node {
        unsigned char symbol;
        std::uint64_t frequency;
        int minSymbol;
        Node* left;
        Node* right;

        Node(unsigned char value, std::uint64_t count);
        Node(Node* leftChild, Node* rightChild);
        bool isLeaf() const;
    };

    struct Compare {
        bool operator()(const Node* a, const Node* b) const;
    };

    std::array<std::uint64_t, 256> frequencies_{};
    std::array<std::string, 256> codes_{};
    std::vector<std::unique_ptr<Node>> nodes_;
    Node* root_ = nullptr;

    Node* makeLeaf(unsigned char symbol, std::uint64_t frequency);
    Node* makeParent(Node* left, Node* right);
    void buildTree();
    void generateCodes(const Node* node, const std::string& prefix);
    void reset();

    static bool readWholeFile(const std::string& path,
                              std::vector<unsigned char>& data);
    static bool writeUint64(std::ostream& out, std::uint64_t value);
    static bool readUint64(std::istream& in, std::uint64_t& value);
    static std::uintmax_t fileSize(const std::string& path);
};
