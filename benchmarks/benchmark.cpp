
#include "bloom_filter.hpp"

#include <chrono>
#include <iomanip>
#include <iostream>
#include <string>
#include <unordered_set>
#include <vector>

using Clock = std::chrono::steady_clock;

constexpr std::size_t INSERT_COUNT = 100000;
constexpr std::size_t QUERY_COUNT = 100000;

struct TimingResult {
    double milliseconds;
    std::size_t hits;
};

template <typename Lookup>
TimingResult benchmarkLookup(
    const std::vector<std::string>& queries,
    Lookup lookup
) {
    volatile std::size_t hits = 0;

    const auto start = Clock::now();

    for (const auto& value : queries) {
        if (lookup(value)) {
            ++hits;
        }
    }

    const auto end = Clock::now();

    const double elapsed =
        std::chrono::duration<double, std::milli>(
            end - start
        ).count();

    return {elapsed, hits};
}

void runBenchmark(double target_rate) {
    std::cout << "\n============================================\n";
    std::cout << "Target false-positive rate: "
              << target_rate * 100.0 << "%\n";
    std::cout << "============================================\n";

    BloomFilter filter(INSERT_COUNT, target_rate);
    std::unordered_set<std::string> normal_set;

    std::vector<std::string> positive_queries;
    std::vector<std::string> negative_queries;

    positive_queries.reserve(QUERY_COUNT);
    negative_queries.reserve(QUERY_COUNT);

    // Prepare and insert data.
    for (std::size_t i = 0; i < INSERT_COUNT; ++i) {
        std::string value = "inserted_" + std::to_string(i);

        filter.add(value);
        normal_set.insert(value);
    }

    // Prepare successful queries.
    for (std::size_t i = 0; i < QUERY_COUNT; ++i) {
        positive_queries.push_back(
            "inserted_" + std::to_string(i % INSERT_COUNT)
        );
    }

    // Prepare unsuccessful queries.
    for (std::size_t i = 0; i < QUERY_COUNT; ++i) {
        negative_queries.push_back(
            "not_inserted_" + std::to_string(i)
        );
    }

    // Bloom Filter: successful lookups.
    const auto bloom_positive = benchmarkLookup(
        positive_queries,
        [&](const std::string& value) {
            return filter.possiblyContains(value);
        }
    );

    // Bloom Filter: unsuccessful lookups.
    const auto bloom_negative = benchmarkLookup(
        negative_queries,
        [&](const std::string& value) {
            return filter.possiblyContains(value);
        }
    );

    // unordered_set: successful lookups.
    const auto set_positive = benchmarkLookup(
        positive_queries,
        [&](const std::string& value) {
            return normal_set.find(value) != normal_set.end();
        }
    );

    // unordered_set: unsuccessful lookups.
    const auto set_negative = benchmarkLookup(
        negative_queries,
        [&](const std::string& value) {
            return normal_set.find(value) != normal_set.end();
        }
    );

    const double actual_fp_rate =
        static_cast<double>(bloom_negative.hits) /
        static_cast<double>(QUERY_COUNT);

    const double estimated_fp_rate =
        filter.estimatedFalsePositiveRate();

    std::cout << std::fixed << std::setprecision(4);

    std::cout << "\n--- Configuration ---\n";
    std::cout << "Inserted items: "
              << INSERT_COUNT << '\n';

    std::cout << "Queries per category: "
              << QUERY_COUNT << '\n';

    std::cout << "Bit count: "
              << filter.bitCount() << '\n';

    std::cout << "Hash functions: "
              << filter.hashCount() << '\n';

    std::cout << "Bloom Filter memory: "
              << filter.bitCount() / 8.0
              << " bytes\n";

    std::cout << "Bit occupancy: "
              << filter.occupancy() * 100.0
              << "%\n";

    std::cout << "\n--- Successful Lookups ---\n";

    std::cout << "Bloom Filter: "
              << bloom_positive.milliseconds
              << " ms | Hits: "
              << bloom_positive.hits << '\n';

    std::cout << "unordered_set: "
              << set_positive.milliseconds
              << " ms | Hits: "
              << set_positive.hits << '\n';

    std::cout << "\n--- Unsuccessful Lookups ---\n";

    std::cout << "Bloom Filter: "
              << bloom_negative.milliseconds
              << " ms | Possible hits: "
              << bloom_negative.hits << '\n';

    std::cout << "unordered_set: "
              << set_negative.milliseconds
              << " ms | Hits: "
              << set_negative.hits << '\n';

    std::cout << "\n--- False Positive Analysis ---\n";

    std::cout << "Target rate: "
              << target_rate * 100.0 << "%\n";

    std::cout << "Estimated rate: "
              << estimated_fp_rate * 100.0 << "%\n";

    std::cout << "Measured rate: "
              << actual_fp_rate * 100.0 << "%\n";

    std::cout << "False positives: "
              << bloom_negative.hits
              << "/" << QUERY_COUNT << '\n';

    if (set_positive.milliseconds > 0.0) {
        std::cout << "\nSuccessful lookup speed ratio: "
                  << set_positive.milliseconds /
                     bloom_positive.milliseconds
                  << "x (unordered_set time / Bloom Filter time)\n";
    }

    if (set_negative.milliseconds > 0.0) {
        std::cout << "Unsuccessful lookup speed ratio: "
                  << set_negative.milliseconds /
                     bloom_negative.milliseconds
                  << "x (unordered_set time / Bloom Filter time)\n";
    }
}

int main() {
    std::cout << "============================================\n";
    std::cout << "       FASTSET PERFORMANCE BENCHMARK\n";
    std::cout << "============================================\n";

    std::cout << "Items: " << INSERT_COUNT << '\n';
    std::cout << "Queries per category: " << QUERY_COUNT << '\n';

    runBenchmark(0.001);
    runBenchmark(0.01);
    runBenchmark(0.05);

    std::cout << "\n============================================\n";
    std::cout << "           BENCHMARK COMPLETED\n";
    std::cout << "============================================\n";

    return 0;
}
