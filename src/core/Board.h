#pragma once

#include "core/Challenge.h"
#include "core/Color.h"

#include <map>
#include <optional>
#include <string>
#include <vector>

namespace fireworks {

using Tube = std::vector<Color>;

/// A complete in-run board snapshot: every tube plus the achieved firework
/// order.  The full snapshot makes undo/restore a single assignment.
struct BoardState {
    std::vector<Tube> tubes;
    std::vector<Color> completionOrder;

    bool operator==(const BoardState& other) const;
    bool operator!=(const BoardState& other) const { return !(*this == other); }
};

enum class OrderType { Normal, Preference };

/// Shape chosen for one finished firework.  `Default` means "use the equipped
/// default" (star when the star is equipped, otherwise the round burst).
enum class FireworkShape { Default, Circle, Star, Text, Sakura, Letter };

const char* shapeCode(FireworkShape shape);
std::optional<FireworkShape> shapeFromCode(const std::string& code);
bool isTextShape(FireworkShape shape);

/// One persisted legal move, used to rebuild the undo stack on load.
struct MoveRecord {
    int from = -1;
    int to = -1;

    bool operator==(const MoveRecord& other) const {
        return from == other.from && to == other.to;
    }
};

/// Per-tube shape override saved with an unfinished run.
struct TubeShapeRecord {
    int tube = -1;
    FireworkShape shape = FireworkShape::Default;
    std::string text;

    bool operator==(const TubeShapeRecord& other) const {
        return tube == other.tube && shape == other.shape && text == other.text;
    }
};

/// Everything needed to resume an unfinished run.  Only the move sequence is
/// stored (never a UI snapshot); the session replays it to rebuild the board
/// and its undo history.
struct RunSnapshot {
    int level = 1;
    OrderType type = OrderType::Normal;
    ChallengeOptions challenges;
    bool locked = false;
    long long elapsedMs = 0;
    std::vector<MoveRecord> moves;
    std::vector<TubeShapeRecord> tubeShapes;

    bool operator==(const RunSnapshot& other) const;
    bool operator!=(const RunSnapshot& other) const { return !(*this == other); }
};

enum class OrderChallengeStatus {
    NotApplicable,  // order challenge not selected / not offered
    Pending,        // red not yet first, or blue not yet made last
    Met,            // red first and blue last
    Conflict,       // an achieved colour already violates the order
};

/// Everything needed to play one fixed order.
struct Puzzle {
    int level = 1;
    OrderType type = OrderType::Normal;
    std::vector<Tube> initialTubes;
    int baseReward = 0;
    int challengeTip = kChallengeTip;
    int colorCount = 0;
    bool offersOrderChallenge = false;
    /// First and last colour required by the optional order challenge.  Fixed
    /// levels use red/blue; generated levels take the two ends of their
    /// verified reference route.
    Color orderFirstColor = Color::Red;
    Color orderLastColor = Color::Blue;
    /// Number of moves in the verified reference route.  Only generated
    /// levels use this to derive their timed challenge limit.
    int referenceSteps = 0;

    bool hasPreference() const { return type == OrderType::Preference; }
};

struct MoveResult {
    enum class Kind { Ignored, Selected, Deselected, Moved };

    Kind kind = Kind::Ignored;
    int from = -1;
    int to = -1;
    Color movedColor = Color::None;
    Color completedColor = Color::None;

    bool moved() const { return kind == Kind::Moved; }
    bool completed() const { return completedColor != Color::None; }
};

struct DeliveryResult {
    int baseReward = 0;
    int timingTip = 0;
    int orderTip = 0;
    bool timedChallenge = false;
    bool timedMet = false;
    bool orderedChallenge = false;
    bool orderedMet = false;

    int tip() const { return timingTip + orderTip; }
    int total() const { return baseReward + tip(); }
};

/// One attempt at one order.  All sorting rules live here so the Qt layer can
/// only visualise state, never invent it.
class SortingSession {
public:
    explicit SortingSession(Puzzle puzzle, ChallengeOptions challenges = {},
                            ChallengeClock::NowFn now = {});

    const Puzzle& puzzle() const { return puzzle_; }
    const BoardState& state() const { return state_; }
    const std::vector<Tube>& tubes() const { return state_.tubes; }
    const std::vector<Color>& completionOrder() const { return state_.completionOrder; }

    int selected() const { return selected_; }
    bool canSelect(int index) const;
    bool isLegalTarget(int from, int to) const;
    bool isTubeComplete(int index) const;
    std::vector<int> legalTargetsFrom(int from) const;

    /// Handles a click on a tube.  Invalid targets deliberately leave the
    /// current selection and its highlights untouched.  The first valid pick
    /// locks the challenges and starts the timed clock.
    MoveResult clickTube(int index);

    bool canUndo() const;
    bool undo();
    bool restart();

    bool isSolved() const;
    OrderChallengeStatus orderChallengeStatus() const;
    bool orderChallengeMet() const {
        return orderChallengeStatus() == OrderChallengeStatus::Met;
    }

    bool canDeliver() const;
    bool delivered() const { return delivered_; }
    std::optional<DeliveryResult> deliveryResult() const;
    /// Marks the order delivered and returns its one payment.  A second call
    /// returns std::nullopt, which is the guard against double settlement.
    std::optional<DeliveryResult> deliver();

    int moveCount() const { return static_cast<int>(history_.size()); }
    const std::vector<MoveRecord>& moves() const { return moves_; }

    /// The challenges can be edited only before the first valid pick; a
    /// restart returns the run to that preparation phase.
    const ChallengeOptions& challenges() const { return challenges_; }
    bool setChallenges(const ChallengeOptions& options);
    bool challengesLocked() const { return locked_; }
    bool canChangeChallenges() const { return !locked_ && !delivered_; }

    int timeLimitSeconds() const;
    long long elapsedMs() const { return clock_.elapsedMs(); }
    int elapsedSeconds() const;  // rounded up, for display
    bool timerRunning() const { return clock_.running(); }
    bool timedOut() const;
    void pauseClock();
    void resumeClock();

    /// Per-firework shape override.  Only a locked (finished) tube accepts one;
    /// undoing the move that finished it removes just that override.  Text
    /// shapes require a non-empty phrase; non-text shapes clear any phrase.
    bool setTubeShape(int tubeIndex, FireworkShape shape,
                      const std::string& text = std::string());
    FireworkShape tubeShape(int tubeIndex) const;
    const std::map<int, FireworkShape>& tubeShapes() const { return tubeShapes_; }
    const std::string& tubeText(int tubeIndex) const;
    int completedTubeFor(Color color) const;

    /// Replays a persisted route.  Returns false (and leaves the board at its
    /// initial state) if any step is illegal.
    bool replayMoves(const std::vector<MoveRecord>& moves);

    /// Applies a persisted run on top of a freshly constructed session.
    bool restoreRun(const RunSnapshot& snapshot);
    /// Serialises the resumable part of this run.
    RunSnapshot snapshot() const;

private:
    bool applyMove(int from, int to);
    void appendCompletionIfNeeded(int tubeIndex, Color color);
    void pruneTubeShapes();
    void refreshClock();
    void resetState();

    Puzzle puzzle_;
    BoardState state_;
    BoardState initial_;
    std::vector<BoardState> history_;
    std::vector<MoveRecord> moves_;
    std::map<int, FireworkShape> tubeShapes_;
    std::map<int, std::string> tubeTexts_;
    ChallengeOptions challenges_;
    ChallengeClock clock_;
    int selected_ = -1;
    bool delivered_ = false;
    bool locked_ = false;
    bool paused_ = false;
};

}  // namespace fireworks
