#pragma once
#include <atomic>
#include <cstdint>
#include <mutex>

namespace NativeMotion {
class BowChargeReplay {
    std::mutex mutex;
    uint64_t lastEpoch=0;
    double lastPost=0;
    std::atomic<uint64_t> duplicateCount{0};

public:
    // A single charge completion can be posted by two different emitters in
    // the same frame. The alternate cue occurs at a later stage of the draw.
    static constexpr uint32_t event=0xd27b0cda;
    static constexpr double simultaneousSeconds=.025;

    uint64_t duplicates()const{return duplicateCount.load(std::memory_order_relaxed);}

    template<class Clock,class Submit>
    bool submit(uint64_t epoch,Clock clock,Submit post){
        if(!(epoch&1))return false;
        const std::lock_guard<std::mutex> lock(mutex);
        const double now=clock();
        if(epoch==lastEpoch&&now>=lastPost&&now-lastPost<simultaneousSeconds){
            duplicateCount.fetch_add(1,std::memory_order_relaxed);
            return false;
        }
        if(!post())return false;
        lastEpoch=epoch;
        lastPost=now;
        return true;
    }
};
}
