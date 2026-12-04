# Huffman File Compressor (C++17)

A command-line, lossless file-compression project built with Huffman coding.
It supports arbitrary byte-oriented input (including binary files), writes a
custom `.huf` container, and reconstructs the original bytes during decompression.

## Features

- Huffman coding using a greedy algorithm and a min-priority queue
- Full 256-byte alphabet (0–255)
- Actual bit packing (8 encoded bits per output byte)
- Custom `HUF1` file header with original byte count and a 256-entry frequency table
- File decompression by rebuilding the Huffman tree from metadata
- Handles empty files and files containing only one distinct byte
- Reports compressed size, space saved, and size ratio
- Deterministic tie-breaking for reproducible tree construction

## Requirements

- C++17 compiler (GCC 7+, Clang 5+, or a recent MSVC)
- CMake 3.16+ (optional; direct compiler command is also provided)

## Build

### Linux / macOS / MinGW with GCC

```bash
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic \
    src/main.cpp src/HuffmanCompressor.cpp -o huffman
```

Run:

```bash
./huffman
```

### Windows (MinGW)

```bash
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic src/main.cpp src/HuffmanCompressor.cpp -o huffman.exe
huffman.exe
```

### CMake

```bash
cmake -S . -B build
cmake --build build --config Release
```

The executable will be in the build directory (or `build/Release` on some
Visual Studio generators).

## Usage

Run the program and choose:

1. **Compress**: enter an input path and an output path such as `archive.huf`.
2. **Decompress**: enter the `.huf` path and a destination path such as `restored.bin`.
3. **Exit**.

Example:

```text
========== HUFFMAN FILE COMPRESSOR ==========
1. Compress a file
2. Decompress a file
3. Exit
Choose an option: 1
Input file: sample.txt
Output .huf file: sample.huf

Compression complete.
Original size:   12000 bytes
Compressed size: 6500 bytes
Space saved:     45.8333%
Size ratio:      1.84615:1
```

The numbers above are illustrative; actual results depend on the input.

## Verify lossless restoration

After compressing `sample.txt` to `sample.huf`, decompress it to `restored.txt`.

On Linux/macOS:

```bash
cmp sample.txt restored.txt
```

No output and exit code 0 means the files are byte-for-byte identical.

On Windows:

```powershell
fc.exe /b sample.txt restored.txt
```

## HUF1 file format

All integer fields are unsigned 64-bit little-endian values.

| Offset | Size | Meaning |
|---:|---:|---|
| 0 | 4 bytes | ASCII magic signature `HUF1` |
| 4 | 8 bytes | Original file size in bytes |
| 12 | 2048 bytes | 256 frequency counters, one per byte value |
| 2060 | Variable | Huffman bitstream, most-significant bit first |

The final encoded byte is padded with zero bits if the bitstream does not end
on a byte boundary. The original file size tells the decoder exactly when to
stop, so padding is not interpreted as additional data.

## Algorithm overview

1. Read the input bytes and count the frequency of each byte value.
2. Insert one leaf node for every byte with non-zero frequency into a min-priority queue.
3. Repeatedly remove the two least-frequent nodes, combine them under a new parent,
   and insert the parent back into the queue.
4. Traverse the resulting binary tree: left edges represent `0`, right edges represent `1`.
5. Write each input byte's code to a bit writer, packing bits into bytes.
6. During decompression, rebuild the same tree from the stored frequency table and
   follow each bit from the root. Emit a byte whenever a leaf is reached.

## Complexity

Let `N` be the input size in bytes, `K` the number of distinct byte values
(`K <= 256`), and `L` the maximum code length.

- Frequency counting: `O(N)`
- Tree construction: `O(K log K)`
- Code generation: `O(K)` for a fixed byte alphabet (more precisely, proportional
  to the total number of code bits generated)
- Encoding: `O(N * L)` with this string-based code lookup implementation
- Decoding: `O(N * L)` worst case
- Memory: `O(N + K)` because this educational implementation reads the whole
  input into memory; the tree and frequency table are bounded by the byte alphabet.

## Design decisions and limitations

- This is a learning project, not a production archive format.
- It reads the complete input file into memory before compression. A streaming
  implementation would be more suitable for very large files.
- The fixed frequency table adds 2,048 bytes of metadata, so small files may
  become larger after compression.
- Huffman coding does not guarantee that every file becomes smaller. Files that
  are already compressed or have near-uniform byte distributions may not benefit.
- The decoder checks the signature, header length, frequency total, and premature
  end of bitstream. It is not a fully hardened parser for hostile input.
- Do not use this format as a replacement for established archive formats.

## Suggested extensions

- Stream input instead of loading it all into memory.
- Add CRC32 or another checksum to detect accidental corruption.
- Add automated unit tests and fuzz testing.
- Add a command-line interface with `compress` and `decompress` subcommands.
- Compare Huffman coding with Run-Length Encoding and LZ-based compressors.

## Resume wording (use only after you have built and tested it)

**Huffman-Based Binary File Compressor | C++17**

- Implemented a lossless file compression and decompression utility using Huffman coding.
- Used a min-priority queue and binary tree to generate variable-length prefix codes.
- Implemented bit-level packing/unpacking and a custom binary file header containing frequency metadata.
- Supported all 256 byte values and handled empty and single-symbol files.

Be prepared to explain the implementation and its limitations in an interview.
