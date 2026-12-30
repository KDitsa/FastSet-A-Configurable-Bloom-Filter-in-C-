# FastSet – Configurable Bloom Filter in C++

A configurable, space-efficient probabilistic data structure implemented in **C++17** for fast membership testing. FastSet uses a compact 64-bit bit array and double hashing to support efficient insertion and lookup while allowing users to configure the desired false-positive probability.

The project explores the trade-off between memory consumption, lookup performance, and false-positive probability through configurable filters and benchmarks against C++'s `std::unordered_set`.

## Features

- **Configurable Bloom Filter:** Initialize the filter using expected item count and target false-positive probability.
- **Compact Bit Array:** Store filter bits using `std::vector<uint64_t>` for memory-efficient storage.
- **Double Hashing:** Generate multiple bit positions using two 64-bit hash values.
- **Fast Membership Queries:** Check whether an element is possibly present or definitely absent.
- **Runtime Statistics:** Track inserted items, set bits, bit occupancy, and estimated false-positive probability.
- **Binary Serialization:** Save and restore filter state using binary files.
- **Automated Tests:** Validate insertion, lookup, statistics, and persistence.
- **Performance Benchmarking:** Compare successful and unsuccessful lookup performance against `std::unordered_set`.
- **Multiple Configurations:** Evaluate different target false-positive probabilities.

## How Bloom Filters Work

A Bloom Filter is a probabilistic data structure used to test whether an element belongs to a set.

It uses a bit array of size `m` and `k` hash positions for each element.

### Insertion

When an element is inserted:

1. Two hash values are calculated.
2. Double hashing generates `k` bit positions.
3. Each selected bit is set to `1`.

### Lookup

When checking an element:

- If any required bit is `0`, the element is **definitely absent**.
- If all required bits are `1`, the element is **possibly present**.

A Bloom Filter can produce false positives but never false negatives, provided its bits have not been corrupted and the same hash configuration is used.

## Mathematical Foundation

FastSet calculates its optimal filter size and number of hash functions using the standard Bloom Filter equations.

### Optimal bit-array size

\[
m = \frac{-n\ln(p)}{(\ln 2)^2}
\]

### Optimal number of hash functions

\[
k = \frac{m}{n}\ln 2
\]

Where:

| Variable | Description |
|---|---|
| `n` | Expected number of inserted elements |
| `p` | Desired false-positive probability |
| `m` | Number of bits in the filter |
| `k` | Number of hash positions per element |

### Double Hashing

Instead of computing independent hash functions for every bit position, FastSet uses double hashing:

\[
g_i(x) = (h_1(x) + i \cdot h_2(x)) \bmod m
\]

The implementation uses:

- FNV-1a for the first 64-bit hash.
- SplitMix64-derived mixing for the second hash.
- Double hashing to derive multiple bit positions.

This reduces the need to implement and maintain many separate hash functions.

## Project Architecture

```text
FastSet/
│
├── include/
│   └── bloom_filter.hpp
│
├── src/
│   ├── bloom_filter.cpp
│   └── main.cpp
│
├── tests/
│   └── test_bloom.cpp
│
├── benchmarks/
│   └── benchmark.cpp
│
├── CMakeLists.txt
├── README.md
└── .gitignore
```

### Main Components

| Component | Responsibility |
|---|---|
| `bloom_filter.hpp` | Bloom Filter class declaration |
| `bloom_filter.cpp` | Hashing, insertion, lookup, statistics, serialization |
| `main.cpp` | Interactive command-line interface |
| `test_bloom.cpp` | Functional and persistence tests |
| `benchmark.cpp` | Performance and false-positive evaluation |
| `CMakeLists.txt` | CMake build configuration |

## Requirements

- C++17 compatible compiler
- CMake 3.16 or later
- Git (optional)

## Build Instructions

### 1. Clone the repository

```bash
git clone https://github.com/YOUR_USERNAME/FastSet.git
cd FastSet
```

Replace `YOUR_USERNAME` with your GitHub username.

### 2. Configure the project

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
```

### 3. Build

```bash
cmake --build build --config Release
```

## Running FastSet

Run the interactive application.

**Linux:**

```bash
./build/fastset
```

**Windows PowerShell:**

```powershell
.\build\fastset.exe
```

If using a multi-configuration CMake generator on Windows:

```powershell
.\build\Release\fastset.exe
```

### Example Session

```text
=================================
       FASTSET BLOOM FILTER
=================================

Expected number of items: 10000
Desired false-positive rate: 0.01

Filter initialized successfully.
Bits: 95851
Hash functions: 7

FastSet> add apple
Inserted: apple

FastSet> add banana
Inserted: banana

FastSet> add orange
Inserted: orange

FastSet> check apple
POSSIBLY PRESENT (could be a false positive)

FastSet> check watermelon
DEFINITELY NOT PRESENT

FastSet> stats

--- FastSet Statistics ---
Total bits: 95851
Memory: 11981.4 bytes
Hash functions: 7
Insertion operations: 3
Set bits: 21
Bit occupancy: 0.021909%
Estimated false-positive rate: 2.42303e-24%
```

## Command Reference

| Command | Description |
|---|---|
| `add <value>` | Insert an element |
| `check <value>` | Check possible membership |
| `stats` | Display filter statistics |
| `save <filename>` | Save filter state |
| `load <filename>` | Restore filter state |
| `help` | Display available commands |
| `quit` | Exit the application |

## Persistence

FastSet supports binary serialization.

Save the current filter:

```text
FastSet> save filter.bin
```

Restore a previously saved filter:

```text
FastSet> load filter.bin
```

The serialized data stores the filter configuration, insertion count, and bit-array contents.

## Testing

FastSet includes tests for:

- Insertion and membership queries.
- Runtime statistics.
- Binary save/load functionality.
- False-positive measurement.

Run tests using:

```bash
ctest --test-dir build -C Release --output-on-failure
```

### Test Results

```text
Test project
    Start 1: BloomFilterTests
1/1 Test #1: BloomFilterTests .......... Passed

100% tests passed, 0 tests failed
```

## Performance Benchmark

FastSet was benchmarked against `std::unordered_set` using:

- 100,000 inserted elements.
- 100,000 successful lookup queries.
- 100,000 unsuccessful lookup queries.
- Three target false-positive configurations.
- Release build.

### False-Positive Results

| Target FPR | Estimated FPR | Measured FPR | False Positives |
|---:|---:|---:|---:|
| 0.1% | 0.0998% | 0.1110% | 111 |
| 1% | 1.0026% | 0.9810% | 981 |
| 5% | 5.0154% | 5.0490% | 5,049 |

The measured false-positive rates were close to their configured targets.

### Successful Lookup Performance

| Target FPR | Bloom Filter | `unordered_set` | Speedup |
|---:|---:|---:|---:|
| 0.1% | 4.1132 ms | 10.3604 ms | 2.52x |
| 1% | 3.2974 ms | 14.2368 ms | 4.32x |
| 5% | 2.1347 ms | 10.6633 ms | 5.00x |

### Unsuccessful Lookup Performance

| Target FPR | Bloom Filter | `unordered_set` | Speedup |
|---:|---:|---:|---:|
| 0.1% | 5.9658 ms | 5.1431 ms | 0.86x |
| 1% | 7.1094 ms | 6.6668 ms | 0.94x |
| 5% | 5.2409 ms | 6.5528 ms | 1.25x |

### Memory Consumption

| Target FPR | Bit Count | Bloom Filter Memory |
|---:|---:|---:|
| 0.1% | 1,437,759 | 175.5 KiB |
| 1% | 958,506 | 117.0 KiB |
| 5% | 623,523 | 76.1 KiB |

**Observations:**

- Lower false-positive probabilities require larger bit arrays.
- Increasing the target false-positive probability reduces memory consumption.
- Successful membership checks were faster than `std::unordered_set` in these benchmark runs.
- Unsuccessful lookup performance varied with the configured false-positive probability.
- The Bloom Filter provides probabilistic membership testing, while `std::unordered_set` provides exact membership testing.

*Benchmark timings are from a single local run and are hardware- and workload-dependent. They should not be interpreted as universal performance guarantees. Memory figures represent the Bloom Filter bit array only, not the full memory consumption of `std::unordered_set`.*

## Limitations

- False positives are possible by design.
- Standard Bloom Filters do not support deletion.
- The filter does not dynamically resize when its capacity is exceeded.
- FNV-1a and SplitMix64 are non-cryptographic hash functions and are not designed to resist adversarial inputs.
- Binary serialization is intended for compatible environments and is not a portable interchange format across arbitrary architectures.

## Technologies Used

- **Language:** C++17
- **Build System:** CMake
- **Data Structure:** Bit Array (`std::vector<uint64_t>`)
- **Hashing:** FNV-1a, SplitMix64-derived hashing, Double Hashing
- **Testing:** CTest
- **Benchmarking:** `std::chrono`
- **Comparison:** `std::unordered_set`

## Future Improvements

Potential extensions include:

- Repeated benchmark runs with statistical summaries.
- Memory usage comparison against exact hash-based containers.
- Alternative hash-function evaluation.
- Improved binary file format portability and integrity checks.
- Automated parameter and capacity evaluation.

---

**FastSet** – Exploring probabilistic data structures, hashing, memory efficiency, and performance in modern C++.