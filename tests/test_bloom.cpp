#include "bloom_filter.hpp"

#include <cassert>
#include <iostream>
#include <string>
#include <vector>

int main() {
    std::cout << "Running FastSet tests...\n";

    BloomFilter filter(10000, 0.01);

    // Test 1: Insert and find known values.
    std::vector<std::string> inserted = {
        "apple",
        "banana",
        "orange",
        "mango",
        "grape"
    };

    for (const auto& value : inserted) {
        filter.add(value);
    }

    for (const auto& value : inserted) {
        assert(filter.possiblyContains(value));
    }

    std::cout << "[PASS] Insert and lookup\n";

    // Test 2: Check basic statistics.
    assert(filter.insertedCount() == inserted.size());
    assert(filter.bitCount() > 0);
    assert(filter.hashCount() > 0);
    assert(filter.occupancy() > 0.0);

    std::cout << "[PASS] Statistics\n";

    // Test 3: Save and load.
    assert(filter.save("test_filter.bin"));

    BloomFilter loaded_filter(100, 0.05);
    assert(loaded_filter.load("test_filter.bin"));

    for (const auto& value : inserted) {
        assert(loaded_filter.possiblyContains(value));
    }

    assert(loaded_filter.insertedCount() == inserted.size());

    std::cout << "[PASS] Save and load\n";

    // Test 4: Measure false positives.
    BloomFilter test_filter(1000, 0.01);

    for (int i = 0; i < 1000; ++i) {
        test_filter.add("inserted_" + std::to_string(i));
    }

    int false_positives = 0;
    const int test_count = 10000;

    for (int i = 0; i < test_count; ++i) {
        const std::string value =
            "not_inserted_" + std::to_string(i);

        if (test_filter.possiblyContains(value)) {
            ++false_positives;
        }
    }

    const double measured_rate =
        static_cast<double>(false_positives) / test_count;

    std::cout << "[INFO] False positives: "
              << false_positives << "/" << test_count << '\n';

    std::cout << "[INFO] Measured false-positive rate: "
              << measured_rate * 100.0 << "%\n";

    std::cout << "[INFO] Estimated false-positive rate: "
              << test_filter.estimatedFalsePositiveRate() * 100.0
              << "%\n";

    std::cout << "\nAll tests completed.\n";

    return 0;
}