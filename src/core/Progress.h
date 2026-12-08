#pragma once

#include <set>
#include <string>
#include <vector>

namespace fireworks {

constexpr int kSaveVersion = 1;
constexpr const char* kLampItemId = "workbench_lamp";
constexpr const char* kStarItemId = "star_firework";

struct ProgressState {
    int version = kSaveVersion;
    int balance = 0;
    std::set<std::string> ownedItems;
    int maxUnlockedLevel = 1;

    bool operator==(const ProgressState& other) const;
    bool operator!=(const ProgressState& other) const { return !(*this == other); }
};

ProgressState newProgress();

struct ShopItem {
    std::string id;
    int price = 0;
};

const std::vector<ShopItem>& shopItems();
const ShopItem* findShopItem(const std::string& id);

bool ownsItem(const ProgressState& state, const std::string& id);
bool ownsLamp(const ProgressState& state);
bool ownsStar(const ProgressState& state);

enum class PurchaseError {
    None,
    UnknownItem,
    AlreadyOwned,
    InsufficientFunds,
};

struct PurchaseEvaluation {
    PurchaseError error = PurchaseError::None;
    ProgressState candidate;

    bool ok() const { return error == PurchaseError::None; }
};

/// Pure purchase calculation.  The caller writes the candidate to disk and
/// only then replaces its in-memory state, so a failed write never deducts.
PurchaseEvaluation evaluatePurchase(const ProgressState& state, const std::string& itemId);

/// Produces the out-of-run state after delivering a level.  Balance increases
/// once and the next level opens, capped at the last level.
ProgressState applyDelivery(ProgressState state, int deliveredLevel, int reward,
                            int totalLevels);

}  // namespace fireworks
