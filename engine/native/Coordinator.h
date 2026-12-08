// XMP native lifecycle authority. GPL-3.0-only.
#pragma once
#include <cstdint>
#include <array>
namespace XmpNative {
enum class State : std::uint16_t { Idle, Starting, Initializing, Ready, Connecting, Connected, LoadingResources, InGame, Disconnecting, Stopped, Error };
enum class Event : std::uint16_t { Start, Initialize, EngineReady, ConnectRequested, Accepted, Rejected, ResourcesStarted, ResourcesCompleted, GameplayVerified, DisconnectRequested, Disconnected, ShutdownRequested, CoreStopped, Timeout, EngineError, UnexpectedExit, Crash };
enum class Outcome { Applied, Duplicate, Rejected };
inline const char* Name(State s) {
    static const char* names[] = {"Idle","Starting","Initializing","Ready","Connecting","Connected","LoadingResources","InGame","Disconnecting","Stopped","Error"};
    const auto i = static_cast<unsigned>(s); return i < 11 ? names[i] : "Invalid";
}
struct Observation { std::uint64_t revision = 0; Event event = Event::Start; State state = State::Idle; };
class Coordinator {
    std::array<Observation,16> observations_{};
    unsigned count_ = 0;
    State state_ = State::Idle;
    bool accepted_ = false, resources_ = false, gameplay_ = false, shutdown_ = false;
    std::uint64_t revision_ = 0;
    bool failed_ = false;
    Event failure_ = Event::EngineError;
public:
    const std::array<Observation,16>& observations() const { return observations_; }
    unsigned observationCount() const { return count_; }
    State state() const { return state_; }
    std::uint64_t revision() const { return revision_; }
    bool shutdownRequested() const { return shutdown_; }
    bool hasFailure() const { return failed_; }
    Event failure() const { return failure_; }
    Outcome observe(Event e) {
        if(count_ && observations_[count_-1].event==e)return Outcome::Duplicate;
        State next = state_;
        switch (e) {
        case Event::Start: if (state_ != State::Idle) return state_ == State::Starting ? Outcome::Duplicate : Outcome::Rejected; next = State::Starting; break;
        case Event::Initialize: if (state_ != State::Starting) return state_ == State::Initializing ? Outcome::Duplicate : Outcome::Rejected; next = State::Initializing; break;
        case Event::EngineReady: if (state_ != State::Initializing) return state_ == State::Ready ? Outcome::Duplicate : Outcome::Rejected; next = State::Ready; break;
        case Event::ConnectRequested:
            if (shutdown_ || (state_ != State::Ready && state_ != State::Error)) return Outcome::Rejected;
            failed_ = false; accepted_ = resources_ = gameplay_ = false; next = State::Connecting; break;
        case Event::Accepted:
            if (accepted_) return (state_ == State::Connected || state_ == State::LoadingResources || state_ == State::InGame) ? Outcome::Duplicate : Outcome::Rejected;
            if (state_ != State::Connecting && state_ != State::LoadingResources) return Outcome::Rejected;
            accepted_ = true; next = resources_ ? State::LoadingResources : State::Connected; break;
        case Event::ResourcesStarted:
            if (resources_) return Outcome::Duplicate;
            if (state_ != State::Connecting && state_ != State::Connected && state_ != State::InGame) return Outcome::Rejected;
            resources_ = true; next = State::LoadingResources; break;
        case Event::ResourcesCompleted:
            if (!resources_ || state_ != State::LoadingResources) return Outcome::Rejected;
            resources_ = false; next = gameplay_ ? State::InGame : accepted_ ? State::Connected : State::Connecting; break;
        case Event::GameplayVerified:
            if (!accepted_ || resources_) return Outcome::Rejected;
            if (state_ == State::InGame) return Outcome::Duplicate;
            if (state_ != State::Connected) return Outcome::Rejected;
            gameplay_ = true; next = State::InGame; break;
        case Event::DisconnectRequested:
            if (state_ == State::Disconnecting) return Outcome::Duplicate;
            if (state_ != State::Connecting && state_ != State::Connected && state_ != State::LoadingResources && state_ != State::InGame && state_ != State::Error) return Outcome::Rejected;
            next = State::Disconnecting; break;
        case Event::Disconnected:
            if (state_ == State::Ready) return Outcome::Duplicate;
            if (state_ == State::Idle || state_ == State::Starting || state_ == State::Initializing || state_ == State::Stopped) return Outcome::Rejected;
            accepted_ = resources_ = gameplay_ = false; next = shutdown_ ? State::Disconnecting : State::Ready; break;
        case Event::ShutdownRequested:
            if (shutdown_) return Outcome::Duplicate;
            if (state_ == State::Stopped || state_ == State::Idle) return Outcome::Rejected;
            shutdown_ = true; next = State::Disconnecting; break;
        case Event::CoreStopped:
            if (state_ == State::Stopped) return Outcome::Duplicate;
            if (!shutdown_) return Outcome::Rejected;
            next = State::Stopped; break;
        case Event::Rejected:
            if (state_ != State::Connecting && state_ != State::LoadingResources && state_ != State::Connected) return Outcome::Rejected;
            next = State::Error; break;
        case Event::Timeout: case Event::EngineError: case Event::UnexpectedExit: case Event::Crash:
            if (state_ == State::Stopped) return Outcome::Rejected;
            if (state_ == State::Error && (e != Event::Crash || failure_ == Event::Crash)) return Outcome::Duplicate;
            next = State::Error; break;
        default: return Outcome::Rejected;
        }
        if(e==Event::Rejected||e==Event::Timeout||e==Event::EngineError||e==Event::UnexpectedExit||e==Event::Crash){failed_=true;failure_=e;}
        state_ = next; ++revision_;
        if(count_==observations_.size()){for(unsigned i=1;i<count_;++i)observations_[i-1]=observations_[i];--count_;}
        observations_[count_++]={revision_,e,state_};
        return Outcome::Applied;
    }
};
}
