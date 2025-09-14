#ifndef BF_EDS_NC_GLOBAL_COUNTER_HPP
#define BF_EDS_NC_GLOBAL_COUNTER_HPP

#include "map"

/**
 * Allows for creation of a global counter singleton, which can be used to count how often certain events occur.
 */

namespace counters {
    /**
     * GlobalCounter
     */
    class GlobalCounter {
    private:
        // Map that keeps track of the counters
        std::map<std::string, uint64_t> c{};

    protected:
        static GlobalCounter* counter;

        // Private constructor to prevent direct construction calls
        GlobalCounter(){}

    public:
        GlobalCounter(GlobalCounter& other) = delete;
        void operator=(const GlobalCounter&) = delete;

        static GlobalCounter* GetInstance();

        uint64_t GetCount(std::string key) {
            return c[key];
        }

        void IncrementCount(std::string key) {
            c[key]++;
        }

        void ResetCount(std::string key) {
            c[key] = 0;
        }
    };
}

#endif //BF_EDS_NC_GLOBAL_COUNTER_HPP
