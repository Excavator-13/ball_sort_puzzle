#include "core/Board.h"

#include <algorithm>
#include <set>

namespace fireworks {

char colorCode(Color color) {
    switch (color) {
        case Color::Red:
            return 'R';
        case Color::Green:
            return 'G';
        case Color::Blue:
            return 'B';
        case Color::Yellow:
            return 'Y';
        case Color::None:
            break;
    }
    return '-';
}

std::optional<Color> colorFromCode(char code) {
    switch (code) {
        case 'R':
        case 'r':
            return Color::Red;
        case 'G':
        case 'g':
            return Color::Green;
        case 'B':
        case 'b':
            return Color::Blue;
        case 'Y':
        case 'y':
            return Color::Yellow;
        default:
            return std::nullopt;
    }
}

const char* colorName(Color color) {
    switch (color) {
        case Color::Red:
            return "red";
        case Color::Green:
            return "green";
        case Color::Blue:
            return "blue";
        case Color::Yellow:
            return "yellow";
        case Color::None:
            break;
    }
    return "none";
}

bool BoardState::operator==(const BoardState& other) const {
    return tubes == other.tubes && completionOrder == other.completionOrder;
}

SortingSession::SortingSession(Puzzle puzzle) : puzzle_(std::move(puzzle)) {
    if (puzzle_.colorCount <= 0) {
        std::set<Color> colors;
        for (const Tube& tube : puzzle_.initialTubes) {
            for (Color color : tube) {
                if (isPlayableColor(color)) {
                    colors.insert(color);
                }
            }
        }
        puzzle_.colorCount = static_cast<int>(colors.size());
    }
    state_.tubes = puzzle_.initialTubes;
    initial_ = state_;
}

bool SortingSession::isTubeComplete(int index) const {
    if (index < 0 || index >= static_cast<int>(state_.tubes.size())) {
        return false;
    }
    const Tube& tube = state_.tubes[static_cast<std::size_t>(index)];
    if (static_cast<int>(tube.size()) != kTubeCapacity || tube.empty()) {
        return false;
    }
    const Color first = tube.front();
    if (!isPlayableColor(first)) {
        return false;
    }
    return std::all_of(tube.begin(), tube.end(),
                       [first](Color color) { return color == first; });
}

bool SortingSession::canSelect(int index) const {
    if (delivered_ || index < 0 || index >= static_cast<int>(state_.tubes.size())) {
        return false;
    }
    const Tube& tube = state_.tubes[static_cast<std::size_t>(index)];
    return !tube.empty() && !isTubeComplete(index);
}

bool SortingSession::isLegalTarget(int from, int to) const {
    if (from < 0 || to < 0 || from == to || delivered_) {
        return false;
    }
    const int tubeCount = static_cast<int>(state_.tubes.size());
    if (from >= tubeCount || to >= tubeCount) {
        return false;
    }
    if (!canSelect(from) || isTubeComplete(to)) {
        return false;
    }
    const Tube& source = state_.tubes[static_cast<std::size_t>(from)];
    const Tube& target = state_.tubes[static_cast<std::size_t>(to)];
    if (static_cast<int>(target.size()) >= kTubeCapacity) {
        return false;
    }
    if (target.empty()) {
        return true;
    }
    return target.back() == source.back();
}

std::vector<int> SortingSession::legalTargetsFrom(int from) const {
    std::vector<int> targets;
    for (int index = 0; index < static_cast<int>(state_.tubes.size()); ++index) {
        if (isLegalTarget(from, index)) {
            targets.push_back(index);
        }
    }
    return targets;
}

void SortingSession::appendCompletionIfNeeded(int tubeIndex, Color color) {
    if (!isTubeComplete(tubeIndex)) {
        return;
    }
    // A locked tube can never be completed twice, but an initial board could
    // theoretically start complete; only record genuine newly finished tubes.
    const auto& order = state_.completionOrder;
    if (std::count(order.begin(), order.end(), color) == 0) {
        state_.completionOrder.push_back(color);
    }
}

MoveResult SortingSession::clickTube(int index) {
    MoveResult result;
    if (delivered_ || index < 0 || index >= static_cast<int>(state_.tubes.size())) {
        return result;
    }

    if (selected_ < 0) {
        if (!canSelect(index)) {
            return result;
        }
        selected_ = index;
        result.kind = MoveResult::Kind::Selected;
        result.to = index;
        return result;
    }

    if (index == selected_) {
        selected_ = -1;
        result.kind = MoveResult::Kind::Deselected;
        result.from = index;
        return result;
    }

    if (!isLegalTarget(selected_, index)) {
        // Keep the selection and its legal-target highlights intact.
        return result;
    }

    history_.push_back(state_);
    const int from = selected_;
    const Color ball = state_.tubes[static_cast<std::size_t>(from)].back();
    state_.tubes[static_cast<std::size_t>(from)].pop_back();
    state_.tubes[static_cast<std::size_t>(index)].push_back(ball);
    selected_ = -1;

    appendCompletionIfNeeded(index, ball);

    result.kind = MoveResult::Kind::Moved;
    result.from = from;
    result.to = index;
    result.movedColor = ball;
    if (isTubeComplete(index)) {
        result.completedColor = ball;
    }
    return result;
}

bool SortingSession::canUndo() const {
    return !delivered_ && !history_.empty();
}

bool SortingSession::undo() {
    if (!canUndo()) {
        return false;
    }
    state_ = history_.back();
    history_.pop_back();
    selected_ = -1;
    return true;
}

bool SortingSession::restart() {
    if (delivered_) {
        return false;
    }
    state_ = initial_;
    history_.clear();
    selected_ = -1;
    return true;
}

bool SortingSession::isSolved() const {
    for (int index = 0; index < static_cast<int>(state_.tubes.size()); ++index) {
        const Tube& tube = state_.tubes[static_cast<std::size_t>(index)];
        if (!tube.empty() && !isTubeComplete(index)) {
            return false;
        }
    }
    return static_cast<int>(state_.completionOrder.size()) == puzzle_.colorCount;
}

PreferenceStatus SortingSession::preferenceStatus() const {
    if (!puzzle_.hasPreference()) {
        return PreferenceStatus::NotApplicable;
    }

    const std::vector<Color>& order = state_.completionOrder;
    if (order.empty()) {
        return PreferenceStatus::Pending;
    }

    if (order.front() != Color::Red) {
        return PreferenceStatus::Conflict;
    }

    const bool bluePlaced =
        std::find(order.begin(), order.end(), Color::Blue) != order.end();
    if (bluePlaced && static_cast<int>(order.size()) < puzzle_.colorCount) {
        // Blue must be the final firework; making it early is already a
        // conflict even if everything else is still unsorted.
        return PreferenceStatus::Conflict;
    }

    if (static_cast<int>(order.size()) >= puzzle_.colorCount) {
        if (order.front() == Color::Red && order.back() == Color::Blue) {
            return PreferenceStatus::Met;
        }
        return PreferenceStatus::Conflict;
    }

    return PreferenceStatus::Pending;
}

bool SortingSession::canDeliver() const {
    return !delivered_ && isSolved();
}

std::optional<DeliveryResult> SortingSession::deliver() {
    if (!canDeliver()) {
        return std::nullopt;
    }
    // Mark first: any repeated click during animation must not pay twice.
    delivered_ = true;
    DeliveryResult result;
    result.baseReward = puzzle_.baseReward;
    result.tip = preferenceMet() ? puzzle_.preferenceTip : 0;
    result.total = result.baseReward + result.tip;
    return result;
}

}  // namespace fireworks
