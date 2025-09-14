#include "global_counter.hpp"

namespace counters {
    GlobalCounter* GlobalCounter::counter = nullptr;

    // Gets current instance, or creates and returns a new instance if none exists
    GlobalCounter* GlobalCounter::GetInstance() {
        if (counter == nullptr) counter = new GlobalCounter;
        return counter;
    }
}