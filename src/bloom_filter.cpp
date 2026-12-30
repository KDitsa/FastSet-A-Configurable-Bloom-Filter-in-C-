#include "bloom_filter.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <utility>

namespace {
    constexpr double LN2 = 0.69314718055994530942;
    constexpr char MAGIC[8] = {'F', 'A', 'S', 'T', 'S', 'E', 'T', '1'};
    constexpr std::uint32_t VERSION = 1;
}

BloomFilter::BloomFilter(
    std::size_t expected_items,
    double false_positive_rate
) : bit_count_(0),
    hash_count_(0),
    inserted_count_(0) {

    if (expected_items == 0) {
        throw std::invalid_argument(
            "Expected item count must be greater than zero."
        );
    }

    if (!(false_positive_rate > 0.0 &&
          false_positive_rate < 1.0)) {
        throw std::invalid_argument(
            "False-positive rate must be between 0 and 1."
        );
    }

    // Optimal bit count:
    // m = -(n * ln(p)) / (ln(2)^2)

    const double m =
        -(static_cast<double>(expected_items) *
          std::log(false_positive_rate)) / (LN2 * LN2);

    if (!std::isfinite(m) ||
        m > static_cast<double>(
            std::numeric_limits<std::size_t>::max() - 63
        )) {
        throw std::invalid_argument("Requested filter is too large.");
    }

    bit_count_ = std::max<std::size_t>(
        64,
        static_cast<std::size_t>(std::ceil(m))
    );

    // Optimal hash count:
    // k = (m / n) * ln(2)

    const double k =
        (static_cast<double>(bit_count_) /
         static_cast<double>(expected_items)) * LN2;

    hash_count_ = std::max<std::size_t>(
        1,
        static_cast<std::size_t>(std::round(k))
    );

    // Keep the hash count within a practical range.
    hash_count_ = std::min<std::size_t>(hash_count_, 32);

    // One uint64_t stores 64 bits.
    bits_.resize((bit_count_ + 63) / 64, 0);
}

std::uint64_t BloomFilter::fnv1aHash(
    const std::string& value
) {
    constexpr std::uint64_t OFFSET_BASIS =
        14695981039346656037ULL;

    constexpr std::uint64_t PRIME =
        1099511628211ULL;

    std::uint64_t hash = OFFSET_BASIS;

    for (unsigned char c : value) {
        hash ^= c;
        hash *= PRIME;
    }

    return hash;
}

std::uint64_t BloomFilter::splitmix64(
    std::uint64_t value
) {
    value += 0x9e3779b97f4a7c15ULL;

    value = (value ^ (value >> 30)) *
            0xbf58476d1ce4e5b9ULL;

    value = (value ^ (value >> 27)) *
            0x94d049bb133111ebULL;

    return value ^ (value >> 31);
}

std::pair<std::uint64_t, std::uint64_t>
BloomFilter::getHashes(const std::string& value) const {

    const std::uint64_t first = fnv1aHash(value);

    const std::uint64_t second =
        splitmix64(first ^ 0x517cc1b727220a95ULL) | 1ULL;

    return {first, second};
}

void BloomFilter::setBit(std::size_t index) {
    const std::size_t word_index = index / 64;
    const std::size_t bit_position = index % 64;

    bits_[word_index] |= (1ULL << bit_position);
}

bool BloomFilter::getBit(std::size_t index) const {
    const std::size_t word_index = index / 64;
    const std::size_t bit_position = index % 64;

    return (bits_[word_index] & (1ULL << bit_position)) != 0;
}

void BloomFilter::add(const std::string& value) {
    const auto [h1, h2] = getHashes(value);

    for (std::size_t i = 0; i < hash_count_; ++i) {
        const std::uint64_t combined =
            h1 + static_cast<std::uint64_t>(i) * h2;

        const std::size_t index =
            static_cast<std::size_t>(combined % bit_count_);

        setBit(index);
    }

    ++inserted_count_;
}

bool BloomFilter::possiblyContains(
    const std::string& value
) const {
    const auto [h1, h2] = getHashes(value);

    for (std::size_t i = 0; i < hash_count_; ++i) {
        const std::uint64_t combined =
            h1 + static_cast<std::uint64_t>(i) * h2;

        const std::size_t index =
            static_cast<std::size_t>(combined % bit_count_);

        if (!getBit(index)) {
            return false;
        }
    }

    return true;
}

std::size_t BloomFilter::bitCount() const {
    return bit_count_;
}

std::size_t BloomFilter::hashCount() const {
    return hash_count_;
}

std::size_t BloomFilter::insertedCount() const {
    return inserted_count_;
}

std::size_t BloomFilter::setBitCount() const {
    std::size_t count = 0;

    for (std::uint64_t word : bits_) {
        count += static_cast<std::size_t>(
            __builtin_popcountll(word)
        );
    }

    return count;
}

double BloomFilter::occupancy() const {
    return static_cast<double>(setBitCount()) /
           static_cast<double>(bit_count_);
}

double BloomFilter::estimatedFalsePositiveRate() const {
    const double occupied = occupancy();

    return std::pow(occupied, static_cast<double>(hash_count_));
}

bool BloomFilter::save(const std::string& filename) const {
    std::ofstream out(filename, std::ios::binary);

    if (!out) {
        return false;
    }

    out.write(MAGIC, sizeof(MAGIC));

    const std::uint64_t bit_count =
        static_cast<std::uint64_t>(bit_count_);

    const std::uint64_t hash_count =
        static_cast<std::uint64_t>(hash_count_);

    const std::uint64_t inserted_count =
        static_cast<std::uint64_t>(inserted_count_);

    const std::uint64_t word_count =
        static_cast<std::uint64_t>(bits_.size());

    out.write(
        reinterpret_cast<const char*>(&VERSION),
        sizeof(VERSION)
    );

    out.write(
        reinterpret_cast<const char*>(&bit_count),
        sizeof(bit_count)
    );

    out.write(
        reinterpret_cast<const char*>(&hash_count),
        sizeof(hash_count)
    );

    out.write(
        reinterpret_cast<const char*>(&inserted_count),
        sizeof(inserted_count)
    );

    out.write(
        reinterpret_cast<const char*>(&word_count),
        sizeof(word_count)
    );

    out.write(
        reinterpret_cast<const char*>(bits_.data()),
        static_cast<std::streamsize>(
            bits_.size() * sizeof(std::uint64_t)
        )
    );

    return static_cast<bool>(out);
}

bool BloomFilter::load(const std::string& filename) {
    std::ifstream in(filename, std::ios::binary);

    if (!in) {
        return false;
    }

    char magic[8];

    in.read(magic, sizeof(magic));

    if (!in || !std::equal(
        magic, magic + 8, MAGIC
    )) {
        return false;
    }

    std::uint32_t version = 0;
    std::uint64_t bit_count = 0;
    std::uint64_t hash_count = 0;
    std::uint64_t inserted_count = 0;
    std::uint64_t word_count = 0;

    in.read(
        reinterpret_cast<char*>(&version),
        sizeof(version)
    );

    in.read(
        reinterpret_cast<char*>(&bit_count),
        sizeof(bit_count)
    );

    in.read(
        reinterpret_cast<char*>(&hash_count),
        sizeof(hash_count)
    );

    in.read(
        reinterpret_cast<char*>(&inserted_count),
        sizeof(inserted_count)
    );

    in.read(
        reinterpret_cast<char*>(&word_count),
        sizeof(word_count)
    );

    if (!in || version != VERSION ||
        bit_count == 0 || hash_count == 0 ||
        hash_count > 32 ||
        bit_count > std::numeric_limits<std::size_t>::max() - 63) {
        return false;
    }

    const std::uint64_t expected_words =
        (bit_count + 63) / 64;

    if (word_count != expected_words ||
        word_count > std::numeric_limits<std::size_t>::max() /
                     sizeof(std::uint64_t)) {
        return false;
    }

    std::vector<std::uint64_t> loaded_bits(
        static_cast<std::size_t>(word_count)
    );

    in.read(
        reinterpret_cast<char*>(loaded_bits.data()),
        static_cast<std::streamsize>(
            loaded_bits.size() * sizeof(std::uint64_t)
        )
    );

    if (!in) {
        return false;
    }

    bit_count_ = static_cast<std::size_t>(bit_count);
    hash_count_ = static_cast<std::size_t>(hash_count);
    inserted_count_ = static_cast<std::size_t>(inserted_count);
    bits_ = std::move(loaded_bits);

    return true;
}