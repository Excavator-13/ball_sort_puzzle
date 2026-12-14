#pragma once

#include <functional>

namespace fireworks {

/// Each optional challenge pays its own tip, independently of the other one.
constexpr int kChallengeTip = 10;

/// The two independent challenges offered by the workbench.  They are stored
/// separately (instead of enumerating four order variants) so the UI, the save
/// file and the tests can treat them as plain toggles.
struct ChallengeOptions {
    bool timed = false;
    bool ordered = false;

    bool any() const { return timed || ordered; }

    bool operator==(const ChallengeOptions& other) const {
        return timed == other.timed && ordered == other.ordered;
    }
    bool operator!=(const ChallengeOptions& other) const { return !(*this == other); }
};

/// Time limit for the timed challenge, in whole seconds.  Zero means the timed
/// challenge is not selected.  Fixed levels keep 30 / 60 / 90 seconds (third
/// level double challenge 120); generated levels use
/// max(90, referenceSteps * 6) seconds, plus 30 when the order challenge is
/// selected.
int challengeTimeLimitSeconds(int level, const ChallengeOptions& options);

/// Monotonic stopwatch used only for the timed challenge.  Time accrues while
/// the clock runs: the session starts it on the first valid pick, stops it when
/// the last firework is made, pauses it while the shop is open and resumes it
/// after an undo.  Tests inject a simulated `NowFn`.
class ChallengeClock {
public:
    using NowFn = std::function<long long()>;

    ChallengeClock();
    explicit ChallengeClock(NowFn now);

    void reset();
    void start();
    void stop();
    bool running() const { return running_; }
    long long elapsedMs() const;

    /// Restores a persisted total without starting the clock.
    void restoreElapsedMs(long long elapsedMs);

private:
    NowFn now_;
    long long accumulatedMs_ = 0;
    long long startedAtMs_ = 0;
    bool running_ = false;
};

}  // namespace fireworks
