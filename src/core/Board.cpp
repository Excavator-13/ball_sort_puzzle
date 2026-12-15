#include "core/Board.h"
#include "core/Progress.h"

#include "core/Levels.h"

#include <algorithm>
#include <cmath>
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
        case Color::Purple:
            return 'P';
        case Color::Orange:
            return 'O';
        case Color::Cyan:
            return 'C';
        case Color::Magenta:
            return 'M';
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
        case 'P':
        case 'p':
            return Color::Purple;
        case 'O':
        case 'o':
            return Color::Orange;
        case 'C':
        case 'c':
            return Color::Cyan;
        case 'M':
        case 'm':
            return Color::Magenta;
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
        case Color::Purple:
            return "purple";
        case Color::Orange:
            return "orange";
        case Color::Cyan:
            return "cyan";
        case Color::Magenta:
            return "magenta";
        case Color::None:
            break;
    }
    return "none";
}

const char* shapeCode(FireworkShape shape) {
    switch (shape) {
        case FireworkShape::Default:
            return "default";
        case FireworkShape::Circle:
            return "circle";
        case FireworkShape::Star:
            return kStarItemId;
        case FireworkShape::Text:
            return kTextItemId;
        case FireworkShape::Sakura:
            return kSakuraItemId;
        case FireworkShape::Letter:
            return kLetterItemId;
    }
    return "default";
}

std::optional<FireworkShape> shapeFromCode(const std::string& code) {
    if (code == "default") {
        return FireworkShape::Default;
    }
    if (code == "circle") {
        return FireworkShape::Circle;
    }
    if (code == kLetterItemId) return FireworkShape::Letter;
    if (code == kSakuraItemId) return FireworkShape::Sakura;
    if (code == "star" || code == kStarItemId) {
        return FireworkShape::Star;
    }
    if (code == "text" || code == kTextItemId) {
        return FireworkShape::Text;
    }
    return std::nullopt;
}

bool isTextShape(FireworkShape shape) {
    return shape == FireworkShape::Text || shape == FireworkShape::Letter;
}

bool BoardState::operator==(const BoardState& other) const {
    return tubes == other.tubes && completionOrder == other.completionOrder;
}

bool RunSnapshot::operator==(const RunSnapshot& other) const {
    return level == other.level && type == other.type &&
           challenges == other.challenges && locked == other.locked &&
           elapsedMs == other.elapsedMs && moves == other.moves &&
           tubeShapes == other.tubeShapes;
}

SortingSession::SortingSession(Puzzle puzzle, ChallengeOptions challenges,
                               ChallengeClock::NowFn now)
    : puzzle_(std::move(puzzle)),
      challenges_(challenges),
      clock_(std::move(now)) {
    if (!puzzle_.offersOrderChallenge) {
        challenges_.ordered = false;
    }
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
    resetState();
}

void SortingSession::resetState() {
    state_.tubes = puzzle_.initialTubes;
    state_.completionOrder.clear();
    initial_ = state_;
    history_.clear();
    moves_.clear();
    tubeShapes_.clear();
    tubeTexts_.clear();
    selected_ = -1;
    delivered_ = false;
    locked_ = false;
    paused_ = false;
    clock_.reset();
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

bool SortingSession::applyMove(int from, int to) {
    if (!isLegalTarget(from, to)) {
        return false;
    }
    history_.push_back(state_);
    const Color ball = state_.tubes[static_cast<std::size_t>(from)].back();
    state_.tubes[static_cast<std::size_t>(from)].pop_back();
    state_.tubes[static_cast<std::size_t>(to)].push_back(ball);
    moves_.push_back(MoveRecord{from, to});
    appendCompletionIfNeeded(to, ball);
    selected_ = -1;
    return true;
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
        if (!locked_) {
            // The first valid pick locks the challenge choice and starts the
            // clock; both only happen once, and a restart unlocks them again.
            locked_ = true;
            refreshClock();
        }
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

    const int from = selected_;
    const Color ball = state_.tubes[static_cast<std::size_t>(from)].back();
    if (!applyMove(from, index)) {
        return result;
    }
    refreshClock();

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
    if (!moves_.empty()) {
        moves_.pop_back();
    }
    selected_ = -1;
    pruneTubeShapes();
    refreshClock();
    return true;
}

bool SortingSession::restart() {
    if (delivered_) {
        return false;
    }
    state_ = initial_;
    history_.clear();
    moves_.clear();
    tubeShapes_.clear();
    tubeTexts_.clear();
    selected_ = -1;
    // Restart returns to the preparation phase but keeps the selected
    // challenges so they can be edited before the next first pick.
    locked_ = false;
    paused_ = false;
    clock_.reset();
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

OrderChallengeStatus SortingSession::orderChallengeStatus() const {
    if (!puzzle_.offersOrderChallenge || !challenges_.ordered) {
        return OrderChallengeStatus::NotApplicable;
    }

    const std::vector<Color>& order = state_.completionOrder;
    if (order.empty()) {
        return OrderChallengeStatus::Pending;
    }

    if (order.front() != puzzle_.orderFirstColor) {
        return OrderChallengeStatus::Conflict;
    }

    const bool lastPlaced =
        std::find(order.begin(), order.end(), puzzle_.orderLastColor) !=
        order.end();
    if (lastPlaced && static_cast<int>(order.size()) < puzzle_.colorCount) {
        // The required final colour must be the final firework; making it
        // early is already a
        // conflict even if everything else is still unsorted.
        return OrderChallengeStatus::Conflict;
    }

    if (static_cast<int>(order.size()) >= puzzle_.colorCount) {
        if (order.front() == puzzle_.orderFirstColor &&
            order.back() == puzzle_.orderLastColor) {
            return OrderChallengeStatus::Met;
        }
        return OrderChallengeStatus::Conflict;
    }

    return OrderChallengeStatus::Pending;
}

bool SortingSession::canDeliver() const {
    return !delivered_ && isSolved();
}

std::optional<DeliveryResult> SortingSession::deliveryResult() const {
    if (!canDeliver()) {
        return std::nullopt;
    }
    DeliveryResult result;
    result.baseReward = puzzle_.baseReward;
    result.timedChallenge = challenges_.timed;
    result.timedMet = challenges_.timed && !timedOut();
    result.timingTip = result.timedMet ? puzzle_.challengeTip : 0;
    result.orderedChallenge = challenges_.ordered;
    result.orderedMet = orderChallengeStatus() == OrderChallengeStatus::Met;
    result.orderTip = result.orderedMet ? puzzle_.challengeTip : 0;
    return result;
}

std::optional<DeliveryResult> SortingSession::deliver() {
    const auto result = deliveryResult();
    if (result) {
        clock_.stop();
        delivered_ = true;
    }
    return result;
}

bool SortingSession::setChallenges(const ChallengeOptions& options) {
    if (!canChangeChallenges()) {
        return false;
    }
    challenges_ = options;
    if (!puzzle_.offersOrderChallenge) {
        challenges_.ordered = false;
    }
    refreshClock();
    return true;
}

int SortingSession::timeLimitSeconds() const {
    if (puzzle_.level > kFixedLevelCount && puzzle_.referenceSteps > 0) {
        if (!challenges_.timed) {
            return 0;
        }
        const long long steps = puzzle_.referenceSteps;
        long long limit = std::max(90LL, steps * 6LL);
        if (challenges_.ordered) {
            limit += 30LL;
        }
        return static_cast<int>(std::min<long long>(limit, 1000000000LL));
    }
    return challengeTimeLimitSeconds(puzzle_.level, challenges_);
}

int SortingSession::elapsedSeconds() const {
    return static_cast<int>((elapsedMs() + 999) / 1000);
}

bool SortingSession::timedOut() const {
    if (!challenges_.timed) {
        return false;
    }
    return elapsedMs() > static_cast<long long>(timeLimitSeconds()) * 1000;
}

void SortingSession::pauseClock() {
    paused_ = true;
    clock_.stop();
}

void SortingSession::resumeClock() {
    paused_ = false;
    refreshClock();
}

void SortingSession::refreshClock() {
    const bool shouldRun =
        challenges_.timed && locked_ && !delivered_ && !paused_ && !isSolved();
    if (shouldRun) {
        clock_.start();
    } else {
        clock_.stop();
    }
}

bool SortingSession::setTubeShape(int tubeIndex, FireworkShape shape,
                                  const std::string& text) {
    if (delivered_ || !isTubeComplete(tubeIndex)) {
        return false;
    }
    if (shape == FireworkShape::Default) {
        tubeShapes_.erase(tubeIndex);
        tubeTexts_.erase(tubeIndex);
    } else if (isTextShape(shape)) {
        if (text.empty()) {
            return false;
        }
        tubeShapes_[tubeIndex] = shape;
        tubeTexts_[tubeIndex] = text;
    } else {
        tubeShapes_[tubeIndex] = shape;
        tubeTexts_.erase(tubeIndex);
    }
    return true;
}

FireworkShape SortingSession::tubeShape(int tubeIndex) const {
    const auto found = tubeShapes_.find(tubeIndex);
    return found == tubeShapes_.end() ? FireworkShape::Default : found->second;
}

const std::string& SortingSession::tubeText(int tubeIndex) const {
    static const std::string empty;
    const auto found = tubeTexts_.find(tubeIndex);
    return found == tubeTexts_.end() ? empty : found->second;
}

int SortingSession::completedTubeFor(Color color) const {
    for (int index = 0; index < static_cast<int>(state_.tubes.size()); ++index) {
        const Tube& tube = state_.tubes[static_cast<std::size_t>(index)];
        if (isTubeComplete(index) && !tube.empty() && tube.front() == color) {
            return index;
        }
    }
    return -1;
}

void SortingSession::pruneTubeShapes() {
    for (auto it = tubeShapes_.begin(); it != tubeShapes_.end();) {
        if (!isTubeComplete(it->first)) {
            const int tube = it->first;
            it = tubeShapes_.erase(it);
            tubeTexts_.erase(tube);
        } else {
            ++it;
        }
    }
    for (auto it = tubeTexts_.begin(); it != tubeTexts_.end();) {
        if (tubeShapes_.find(it->first) == tubeShapes_.end()) {
            it = tubeTexts_.erase(it);
        } else {
            ++it;
        }
    }
}

bool SortingSession::replayMoves(const std::vector<MoveRecord>& moves) {
    for (const MoveRecord& move : moves) {
        if (!applyMove(move.from, move.to)) {
            return false;
        }
    }
    return true;
}

bool SortingSession::restoreRun(const RunSnapshot& snapshot) {
    if (delivered_ || snapshot.level != puzzle_.level ||
        snapshot.type != puzzle_.type) {
        return false;
    }

    state_ = initial_;
    state_.completionOrder.clear();
    history_.clear();
    moves_.clear();
    tubeShapes_.clear();
    tubeTexts_.clear();
    selected_ = -1;
    clock_.reset();
    paused_ = false;

    challenges_ = snapshot.challenges;
    if (!puzzle_.offersOrderChallenge) {
        challenges_.ordered = false;
    }

    if (!replayMoves(snapshot.moves)) {
        state_ = initial_;
        state_.completionOrder.clear();
        history_.clear();
        moves_.clear();
        tubeShapes_.clear();
        tubeTexts_.clear();
        selected_ = -1;
        return false;
    }
    locked_ = snapshot.locked || !moves_.empty();

    for (const TubeShapeRecord& record : snapshot.tubeShapes) {
        if (record.tube < 0 ||
            record.tube >= static_cast<int>(state_.tubes.size())) {
            return false;
        }
        if (record.shape == FireworkShape::Default) {
            continue;
        }
        if (!isTubeComplete(record.tube)) {
            return false;
        }
        if (isTextShape(record.shape)) {
            if (record.text.empty()) {
                continue;
            }
            tubeShapes_[record.tube] = record.shape;
            tubeTexts_[record.tube] = record.text;
        } else {
            tubeShapes_[record.tube] = record.shape;
            tubeTexts_.erase(record.tube);
        }
    }

    clock_.restoreElapsedMs(snapshot.elapsedMs);
    refreshClock();
    return true;
}

RunSnapshot SortingSession::snapshot() const {
    RunSnapshot snapshot;
    snapshot.level = puzzle_.level;
    snapshot.type = puzzle_.type;
    snapshot.challenges = challenges_;
    snapshot.locked = locked_;
    snapshot.elapsedMs = elapsedMs();
    snapshot.moves = moves_;
    snapshot.tubeShapes.reserve(tubeShapes_.size());
    for (const auto& entry : tubeShapes_) {
        const auto text = tubeTexts_.find(entry.first);
        snapshot.tubeShapes.push_back(
            TubeShapeRecord{entry.first, entry.second,
                            text == tubeTexts_.end() ? std::string()
                                                     : text->second});
    }
    return snapshot;
}

}  // namespace fireworks
