// Mod callbacks may run inside constructors, packet dispatch, or HTTP callbacks.
// Carry values only; GUI/mod queries are deferred to the core frame boundary.
// GPL-3.0-only.
#pragma once
#include "Coordinator.h"
#include <mutex>
namespace XmpNative {
class EventInbox {
    std::mutex mutex_;
    std::array<Event,256> events_{};
    unsigned count_=0;
    bool overflow_=false,closed_=false;
public:
    void push(Event event){std::lock_guard<std::mutex> lock(mutex_);if(closed_)return;if(count_==events_.size())overflow_=true;else events_[count_++]=event;}
    template<class F> void drain(F apply){
        std::array<Event,256> events{};unsigned count;bool overflow;
        {std::lock_guard<std::mutex> lock(mutex_);count=count_;overflow=overflow_;events=events_;count_=0;overflow_=false;}
        // Lost ordering must not turn partial history into Connected/InGame.
        if(overflow){apply(Event::EngineError);return;}
        for(unsigned i=0;i<count;++i)apply(events[i]);
    }
    void close(){std::lock_guard<std::mutex> lock(mutex_);closed_=true;count_=0;overflow_=false;}
};
}
