#include "HuffmanCompressor.h"

#include <iostream>
#include <string>

int main() {
    HuffmanCompressor compressor;

    while (true) {
        std::cout << "\n========== HUFFMAN FILE COMPRESSOR ==========\n"
                  << "1. Compress a file\n"
                  << "2. Decompress a file\n"
                  << "3. Exit\n"
                  << "Choose an option: ";

        std::string choice;
        if (!std::getline(std::cin, choice)) {
            break;
        }

        if (choice == "1") {
            std::string input, output;
            std::cout << "Input file: ";
            std::getline(std::cin, input);
            std::cout << "Output .huf file: ";
            std::getline(std::cin, output);

            if (input.empty() || output.empty() || input == output) {
                std::cout << "Please provide two different, non-empty paths.\n";
                continue;
            }

            compressor.compress(input, output);
        } else if (choice == "2") {
            std::string input, output;
            std::cout << "Input .huf file: ";
            std::getline(std::cin, input);
            std::cout << "Restored output file: ";
            std::getline(std::cin, output);

            if (input.empty() || output.empty() || input == output) {
                std::cout << "Please provide two different, non-empty paths.\n";
                continue;
            }

            compressor.decompress(input, output);
        } else if (choice == "3") {
            std::cout << "Goodbye.\n";
            break;
        } else {
            std::cout << "Invalid option. Choose 1, 2, or 3.\n";
        }
    }

    return 0;
}
