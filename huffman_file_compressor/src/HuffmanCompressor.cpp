#include "HuffmanCompressor.h"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <limits>
#include <queue>
#include <string>

namespace {
constexpr char MAGIC[4] = {'H', 'U', 'F', '1'};
constexpr std::size_t HEADER_SIZE = 4 + 8 + (256 * 8);

class BitWriter {
public:
    explicit BitWriter(std::ostream& output) : output_(output) {}

    void writeBit(unsigned int bit) {
        buffer_ = static_cast<unsigned char>((buffer_ << 1) | (bit & 1U));
        ++bitsUsed_;

        if (bitsUsed_ == 8) {
            output_.put(static_cast<char>(buffer_));
            buffer_ = 0;
            bitsUsed_ = 0;
        }
    }

    void writeCode(const std::string& code) {
        for (char bit : code) {
            writeBit(bit == '1' ? 1U : 0U);
        }
    }

    void flush() {
        if (bitsUsed_ != 0) {
            buffer_ = static_cast<unsigned char>(buffer_ << (8 - bitsUsed_));
            output_.put(static_cast<char>(buffer_));
            buffer_ = 0;
            bitsUsed_ = 0;
        }
    }

private:
    std::ostream& output_;
    unsigned char buffer_ = 0;
    int bitsUsed_ = 0;
};

class BitReader {
public:
    explicit BitReader(std::istream& input) : input_(input) {}

    bool readBit(unsigned int& bit) {
        if (bitsRemaining_ == 0) {
            char next = 0;
            if (!input_.get(next)) {
                return false;
            }
            buffer_ = static_cast<unsigned char>(next);
            bitsRemaining_ = 8;
        }

        bit = (buffer_ >> (bitsRemaining_ - 1)) & 1U;
        --bitsRemaining_;
        return true;
    }

private:
    std::istream& input_;
    unsigned char buffer_ = 0;
    int bitsRemaining_ = 0;
};
} // namespace

HuffmanCompressor::Node::Node(unsigned char value, std::uint64_t count)
    : symbol(value), frequency(count), minSymbol(value),
      left(nullptr), right(nullptr) {}

HuffmanCompressor::Node::Node(Node* leftChild, Node* rightChild)
    : symbol(0),
      frequency(leftChild->frequency + rightChild->frequency),
      minSymbol(std::min(leftChild->minSymbol, rightChild->minSymbol)),
      left(leftChild),
      right(rightChild) {}

bool HuffmanCompressor::Node::isLeaf() const {
    return left == nullptr && right == nullptr;
}

bool HuffmanCompressor::Compare::operator()(const Node* a, const Node* b) const {
    if (a->frequency != b->frequency) {
        return a->frequency > b->frequency; // min-heap behavior
    }
    return a->minSymbol > b->minSymbol; // deterministic tie-breaking
}

HuffmanCompressor::Node* HuffmanCompressor::makeLeaf(
    unsigned char symbol, std::uint64_t frequency) {
    nodes_.push_back(std::make_unique<Node>(symbol, frequency));
    return nodes_.back().get();
}

HuffmanCompressor::Node* HuffmanCompressor::makeParent(Node* left, Node* right) {
    nodes_.push_back(std::make_unique<Node>(left, right));
    return nodes_.back().get();
}

void HuffmanCompressor::reset() {
    frequencies_.fill(0);
    codes_.fill("");
    nodes_.clear();
    root_ = nullptr;
}

void HuffmanCompressor::buildTree() {
    nodes_.clear();
    root_ = nullptr;

    std::priority_queue<Node*, std::vector<Node*>, Compare> queue;

    for (int value = 0; value < 256; ++value) {
        if (frequencies_[value] != 0) {
            queue.push(makeLeaf(static_cast<unsigned char>(value),
                                frequencies_[value]));
        }
    }

    if (queue.empty()) {
        return;
    }

    while (queue.size() > 1) {
        Node* first = queue.top();
        queue.pop();

        Node* second = queue.top();
        queue.pop();

        queue.push(makeParent(first, second));
    }

    root_ = queue.top();
}

void HuffmanCompressor::generateCodes(const Node* node,
                                      const std::string& prefix) {
    if (node == nullptr) {
        return;
    }

    if (node->isLeaf()) {
        // A one-symbol file still needs one logical bit per input symbol.
        codes_[node->symbol] = prefix.empty() ? "0" : prefix;
        return;
    }

    generateCodes(node->left, prefix + "0");
    generateCodes(node->right, prefix + "1");
}

bool HuffmanCompressor::readWholeFile(
    const std::string& path, std::vector<unsigned char>& data) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        std::cerr << "Error: cannot open input file: " << path << '\n';
        return false;
    }

    char byte = 0;
    while (input.get(byte)) {
        data.push_back(static_cast<unsigned char>(byte));
    }

    if (!input.eof()) {
        std::cerr << "Error: failed while reading input file.\n";
        return false;
    }

    return true;
}

bool HuffmanCompressor::writeUint64(std::ostream& out, std::uint64_t value) {
    // The file format stores integers in little-endian byte order.
    for (int i = 0; i < 8; ++i) {
        out.put(static_cast<char>(value & 0xFFU));
        value >>= 8;
    }
    return static_cast<bool>(out);
}

bool HuffmanCompressor::readUint64(std::istream& in, std::uint64_t& value) {
    value = 0;
    for (int i = 0; i < 8; ++i) {
        char byte = 0;
        if (!in.get(byte)) {
            return false;
        }
        const auto unsignedByte = static_cast<std::uint64_t>(
            static_cast<unsigned char>(byte));
        value |= (unsignedByte << (8 * i));
    }
    return true;
}

std::uintmax_t HuffmanCompressor::fileSize(const std::string& path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file) {
        return 0;
    }
    const auto position = file.tellg();
    return position < 0 ? 0 : static_cast<std::uintmax_t>(position);
}

bool HuffmanCompressor::compress(const std::string& inputPath,
                                 const std::string& outputPath) {
    reset();

    std::vector<unsigned char> data;
    if (!readWholeFile(inputPath, data)) {
        return false;
    }

    for (unsigned char byte : data) {
        if (frequencies_[byte] == std::numeric_limits<std::uint64_t>::max()) {
            std::cerr << "Error: byte frequency overflow.\n";
            return false;
        }
        ++frequencies_[byte];
    }

    buildTree();
    generateCodes(root_, "");

    std::ofstream output(outputPath, std::ios::binary);
    if (!output) {
        std::cerr << "Error: cannot create output file: " << outputPath << '\n';
        return false;
    }

    output.write(MAGIC, sizeof(MAGIC));
    if (!writeUint64(output, static_cast<std::uint64_t>(data.size()))) {
        std::cerr << "Error: failed to write file header.\n";
        return false;
    }

    for (std::uint64_t frequency : frequencies_) {
        if (!writeUint64(output, frequency)) {
            std::cerr << "Error: failed to write frequency table.\n";
            return false;
        }
    }

    BitWriter writer(output);
    for (unsigned char byte : data) {
        writer.writeCode(codes_[byte]);
    }
    writer.flush();

    if (!output) {
        std::cerr << "Error: failed while writing compressed data.\n";
        return false;
    }

    output.close();

    const std::uintmax_t compressedBytes = fileSize(outputPath);
    const std::uintmax_t originalBytes = data.size();

    std::cout << "\nCompression complete.\n"
              << "Original size:   " << originalBytes << " bytes\n"
              << "Compressed size: " << compressedBytes << " bytes\n";

    if (originalBytes != 0) {
        const double saved = 100.0 *
            (1.0 - static_cast<double>(compressedBytes) /
                       static_cast<double>(originalBytes));
        std::cout << "Space saved:     " << saved << "%\n";
        if (compressedBytes != 0) {
            std::cout << "Size ratio:      "
                      << static_cast<double>(originalBytes) /
                             static_cast<double>(compressedBytes)
                      << ":1\n";
        }
    } else {
        std::cout << "Space saved:     not applicable (empty input)\n";
    }

    return true;
}

bool HuffmanCompressor::decompress(const std::string& inputPath,
                                   const std::string& outputPath) {
    reset();

    std::ifstream input(inputPath, std::ios::binary);
    if (!input) {
        std::cerr << "Error: cannot open compressed file: " << inputPath << '\n';
        return false;
    }

    char magic[4] = {};
    if (!input.read(magic, sizeof(magic)) ||
        !std::equal(std::begin(MAGIC), std::end(MAGIC), std::begin(magic))) {
        std::cerr << "Error: invalid HUF1 file signature.\n";
        return false;
    }

    std::uint64_t originalSize = 0;
    if (!readUint64(input, originalSize)) {
        std::cerr << "Error: incomplete file header.\n";
        return false;
    }

    std::uint64_t totalFrequency = 0;
    for (int value = 0; value < 256; ++value) {
        if (!readUint64(input, frequencies_[value])) {
            std::cerr << "Error: incomplete frequency table.\n";
            return false;
        }

        if (frequencies_[value] >
            std::numeric_limits<std::uint64_t>::max() - totalFrequency) {
            std::cerr << "Error: invalid frequency table (overflow).\n";
            return false;
        }
        totalFrequency += frequencies_[value];
    }

    if (totalFrequency != originalSize) {
        std::cerr << "Error: header is inconsistent or corrupted.\n";
        return false;
    }

    buildTree();

    std::ofstream output(outputPath, std::ios::binary);
    if (!output) {
        std::cerr << "Error: cannot create restored output file.\n";
        return false;
    }

    if (originalSize == 0) {
        std::cout << "\nDecompression complete. Restored empty file.\n";
        return true;
    }

    if (root_ == nullptr) {
        std::cerr << "Error: missing Huffman tree.\n";
        return false;
    }

    // A file containing one distinct byte has a one-node tree.
    if (root_->isLeaf()) {
        for (std::uint64_t i = 0; i < originalSize; ++i) {
            output.put(static_cast<char>(root_->symbol));
        }
        if (!output) {
            std::cerr << "Error: failed while restoring single-symbol file.\n";
            return false;
        }
        std::cout << "\nDecompression complete. Restored "
                  << originalSize << " bytes.\n";
        return true;
    }

    BitReader reader(input);
    Node* current = root_;
    std::uint64_t decodedBytes = 0;

    while (decodedBytes < originalSize) {
        unsigned int bit = 0;
        if (!reader.readBit(bit)) {
            std::cerr << "Error: compressed data ended unexpectedly.\n";
            return false;
        }

        current = (bit == 0) ? current->left : current->right;
        if (current == nullptr) {
            std::cerr << "Error: invalid Huffman bitstream.\n";
            return false;
        }

        if (current->isLeaf()) {
            output.put(static_cast<char>(current->symbol));
            if (!output) {
                std::cerr << "Error: failed while writing restored data.\n";
                return false;
            }
            ++decodedBytes;
            current = root_;
        }
    }

    std::cout << "\nDecompression complete. Restored "
              << decodedBytes << " bytes.\n";
    return true;
}
