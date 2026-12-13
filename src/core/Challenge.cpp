#include "core/Challenge.h"

#include <algorithm>
#include <chrono>

namespace fireworks {
namespace {

long long steadyNowMs() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

}  // namespace

int challengeTimeLimitSeconds(int level, const ChallengeOptions& options) {
    if (!options.timed) {
        return 0;
    }
    switch (level) {
        case 1:
            return 30;
        case 2:
            return 60;
        case 3:
            return options.ordered ? 120 : 90;
        default:
            return 90;
    }
}

ChallengeClock::ChallengeClock() : now_(steadyNowMs) {}

ChallengeClock::ChallengeClock(NowFn now)
    : now_(now ? std::move(now) : NowFn(steadyNowMs)) {}

void ChallengeClock::reset() {
    accumulatedMs_ = 0;
    startedAtMs_ = 0;
    running_ = false;
}

void ChallengeClock::start() {
    if (running_) {
        return;
    }
    startedAtMs_ = now_();
    running_ = true;
}

void ChallengeClock::stop() {
    if (!running_) {
        return;
    }
    accumulatedMs_ += std::max<long long>(0LL, now_() - startedAtMs_);
    startedAtMs_ = 0;
    running_ = false;
}

long long ChallengeClock::elapsedMs() const {
    long long elapsed = accumulatedMs_;
    if (running_) {
        elapsed += std::max<long long>(0LL, now_() - startedAtMs_);
    }
    return elapsed;
}

void ChallengeClock::restoreElapsedMs(long long elapsedMs) {
    accumulatedMs_ = std::max<long long>(0LL, elapsedMs);
    startedAtMs_ = 0;
    running_ = false;
}

}  // namespace fireworks
