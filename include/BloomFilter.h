
#ifndef BLOOMFILTER_H
#define BLOOMFILTER_H

#include <string>
#include <vector>
#include <cstddef>
#include <cstdint>

class BloomFilter {
private:

    static const size_t FILTER_SIZE = 10000;
    static const int HASH_COUNT = 3;

    std::vector<bool> bits;

    uint64_t hashValue(const std::string& value,
                       uint64_t seed) const {

        uint64_t hash = 14695981039346656037ULL ^ seed;

        for (unsigned char c : value) {
            hash ^= c;
            hash *= 1099511628211ULL;
        }

        return hash;
    }

    size_t getIndex(const std::string& value,
                    int seed) const {

        uint64_t hash = hashValue(value, seed);

        return static_cast<size_t>(hash % FILTER_SIZE);
    }

public:

    BloomFilter() : bits(FILTER_SIZE, false) {}

    void insert(const std::string& fingerprint) {

        for (int i = 1; i <= HASH_COUNT; i++) {
            bits[getIndex(fingerprint, i)] = true;
        }
    }

    bool possiblyContains(
        const std::string& fingerprint) const {

        for (int i = 1; i <= HASH_COUNT; i++) {

            if (!bits[getIndex(fingerprint, i)])
                return false;
        }

        return true;
    }

    void clear() {
        bits.assign(FILTER_SIZE, false);
    }

    size_t getFilterSize() const {
        return FILTER_SIZE;
    }

    int getHashCount() const {
        return HASH_COUNT;
    }
};

#endif