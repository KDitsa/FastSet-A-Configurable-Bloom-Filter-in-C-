#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
#include <utility>

class BloomFilter {
public:
    BloomFilter(std::size_t expected_items, double false_positive_rate);

    void add(const std::string& value);
    bool possiblyContains(const std::string& value) const;

    std::size_t bitCount() const;
    std::size_t hashCount() const;
    std::size_t insertedCount() const;
    std::size_t setBitCount() const;

    double estimatedFalsePositiveRate() const;
    double occupancy() const;

    bool save(const std::string& filename) const;
    bool load(const std::string& filename);

private:
    std::size_t bit_count_;
    std::size_t hash_count_;
    std::size_t inserted_count_;
    std::vector<std::uint64_t> bits_;

    static std::uint64_t fnv1aHash(const std::string& value);
    static std::uint64_t splitmix64(std::uint64_t value);

    void setBit(std::size_t index);
    bool getBit(std::size_t index) const;

    std::pair<std::uint64_t, std::uint64_t>
    getHashes(const std::string& value) const;
};