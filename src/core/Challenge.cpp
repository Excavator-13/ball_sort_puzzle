#include "core/Challenge.h"

#include "core/Levels.h"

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
        default: {
            const std::optional<GeneratedLevelInfo> info =
                generatedLevelInfo(level);
            const long long steps =
                info ? static_cast<long long>(info->referenceSteps) : 0LL;
            const long long base = std::max(90LL, steps * 6LL);
            const long long limit = base + (options.ordered ? 30LL : 0LL);
            return static_cast<int>(std::min<long long>(limit, 1000000000LL));
        }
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
