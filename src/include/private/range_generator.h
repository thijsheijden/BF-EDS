#ifndef BF_EDS_NC_RANGE_GENERATOR_H
#define BF_EDS_NC_RANGE_GENERATOR_H

#include "binary_interval_trees/binary_interval_trees.hpp"
#include "random"

namespace range_generator {
    // This file contains code to create a range generator. Can only generate Int/Uint ranges, no strings.
    template<typename RangeType>
    struct RangeGenerator {
    private:
        RangeType min, max; // Generator bounds

        // Random generator variables
        std::mt19937_64 gen;  // 64-bit Mersenne Twister RNG
        std::uniform_int_distribution<RangeType> dist;

        void generateRandomR();
        binary_interval_trees::range<RangeType> generateRandomRange(std::uniform_int_distribution<RangeType> rValuesDist);
        bool rangeOverlapsWithR(binary_interval_trees::range<RangeType> r);
    public:
        binary_interval_trees::range<RangeType> R; // The range which all other ranges will either overlap, or not overlap with
        std::vector<binary_interval_trees::range<RangeType>> overlappingRanges; // Ranges that overlap with R
        std::vector<binary_interval_trees::range<RangeType>> nonOverlappingRanges; // Ranges that don't overlap with R
        void resetVectors();
        RangeGenerator(RangeType min, RangeType max, const int64_t* seed = nullptr);
        void GenerateNRanges(int N, float overlappingRatio);
    };

    // Constructor which sets the RangeGenerator min and max. All generated ranges will be within these bounds.
    template<typename RangeType>
    RangeGenerator<RangeType>::RangeGenerator(RangeType min, RangeType max, const int64_t* seed) {
        this->min = min;
        this->max = max;

        // Setup random
        this->gen = std::mt19937_64(std::random_device()());  // 64-bit Mersenne Twister RNG
        if (seed != nullptr) this->gen = std::mt19937_64(*seed);

        this->dist = std::uniform_int_distribution<RangeType>(this->min+1, this->max-1);
        this->generateRandomR();
    }

    // Generates a random range R which all other ranges will either overlap or not overlap
    template<typename RangeType>
    void RangeGenerator<RangeType>::generateRandomR() {
        this->R = generateRandomRange(this->dist); // Generate a random range from the full domain distribution
    }

    // Generates a single random range using the given distribution
    template<typename RangeType>
    binary_interval_trees::range<RangeType> RangeGenerator<RangeType>::generateRandomRange(std::uniform_int_distribution<RangeType> rValuesDist) {
        RangeType v1 = rValuesDist(this->gen);
        RangeType v2 = rValuesDist(this->gen);
        return binary_interval_trees::range<RangeType> {
                v1 < v2 ? v1 : v2,
                v1 > v2 ? v1 : v2,
        };
    }

    // Checks whether the given range overlaps with R
    template<typename RangeType>
    bool RangeGenerator<RangeType>::rangeOverlapsWithR(binary_interval_trees::range<RangeType> r) {
        return r.min <= this->R.max && r.max >= this->R.min;
    }

    // Resets the vectors
    template<typename RangeType>
    void RangeGenerator<RangeType>::resetVectors() {
        this->overlappingRanges.clear();
        this->nonOverlappingRanges.clear();
    }

    // Generates N ranges of which 'overlappingRatio' overlap with the member range R. GenerateRandomR must be called before
    // this method is called.
    template<typename RangeType>
    void RangeGenerator<RangeType>::GenerateNRanges(int N, float overlappingRatio) {
        int numOverlappingRanges = int(overlappingRatio*float(N));
        int numNonOverlappingRanges = N-numOverlappingRanges;

        this->overlappingRanges.reserve(numOverlappingRanges);
        while (this->overlappingRanges.size() < numOverlappingRanges) {
            auto r = this->generateRandomRange(this->dist);
            if (!this->rangeOverlapsWithR(r)) continue;
            this->overlappingRanges.push_back(r);
        }

        this->nonOverlappingRanges.reserve(numNonOverlappingRanges);
        // Distribution to choose whether we generate a range left or right of the range R
        std::uniform_int_distribution<int> distToUse(0, 1);
        // Distributions which are left and right of R
        std::vector<std::uniform_int_distribution<RangeType>> leftRightFromRDists = {
                std::uniform_int_distribution<RangeType>(this->min, this->R.min-1),
                std::uniform_int_distribution<RangeType>(this->R.max+1, this->max),
                };

        int d;
        RangeType v1, v2;
        for (int i = 0; i < numNonOverlappingRanges; ++i) {
            d = distToUse(this->gen);
            v1 = leftRightFromRDists[d](this->gen);
            v2 = leftRightFromRDists[d](this->gen);
            this->nonOverlappingRanges.push_back({v1 < v2 ? v1 : v2, v1 > v2 ? v1 : v2});
        }
    }
}

#endif //BF_EDS_NC_RANGE_GENERATOR_H
