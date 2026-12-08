#pragma once

#include "core/Color.h"

#include <optional>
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

enum class PreferenceStatus {
    NotApplicable,  // ordinary order
    Pending,        // preference not yet decided
    Met,            // red first and blue last
    Conflict,       // an achieved colour already violates the preference
};

/// Everything needed to play one fixed order.
struct Puzzle {
    int level = 1;
    OrderType type = OrderType::Normal;
    std::vector<Tube> initialTubes;
    int baseReward = 0;
    int preferenceTip = 0;
    int colorCount = 0;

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
    int tip = 0;
    int total = 0;
};

/// One attempt at one order.  All sorting rules live here so the Qt layer can
/// only visualise state, never invent it.
class SortingSession {
public:
    explicit SortingSession(Puzzle puzzle);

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
    /// current selection and its highlights untouched.
    MoveResult clickTube(int index);

    bool canUndo() const;
    bool undo();
    bool restart();

    bool isSolved() const;
    PreferenceStatus preferenceStatus() const;
    bool preferenceMet() const { return preferenceStatus() == PreferenceStatus::Met; }

    bool canDeliver() const;
    bool delivered() const { return delivered_; }
    /// Marks the order delivered and returns its one payment.  A second call
    /// returns std::nullopt, which is the guard against double settlement.
    std::optional<DeliveryResult> deliver();

    int moveCount() const { return static_cast<int>(history_.size()); }

private:
    void appendCompletionIfNeeded(int tubeIndex, Color color);

    Puzzle puzzle_;
    BoardState state_;
    BoardState initial_;
    std::vector<BoardState> history_;
    int selected_ = -1;
    bool delivered_ = false;
};

}  // namespace fireworks
