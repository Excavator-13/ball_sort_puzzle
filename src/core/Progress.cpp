#include "core/Progress.h"

#include <algorithm>

namespace fireworks {

bool ProgressState::operator==(const ProgressState& other) const {
    return version == other.version && balance == other.balance &&
           ownedItems == other.ownedItems &&
           maxUnlockedLevel == other.maxUnlockedLevel;
}

ProgressState newProgress() {
    ProgressState state;
    state.version = kSaveVersion;
    state.balance = 0;
    state.maxUnlockedLevel = 1;
    return state;
}

const std::vector<ShopItem>& shopItems() {
    static const std::vector<ShopItem> items = {
        ShopItem{kLampItemId, 30},
        ShopItem{kStarItemId, 30},
    };
    return items;
}

const ShopItem* findShopItem(const std::string& id) {
    for (const ShopItem& item : shopItems()) {
        if (item.id == id) {
            return &item;
        }
    }
    return nullptr;
}

bool ownsItem(const ProgressState& state, const std::string& id) {
    return state.ownedItems.count(id) > 0;
}

bool ownsLamp(const ProgressState& state) { return ownsItem(state, kLampItemId); }

bool ownsStar(const ProgressState& state) { return ownsItem(state, kStarItemId); }

PurchaseEvaluation evaluatePurchase(const ProgressState& state,
                                    const std::string& itemId) {
    PurchaseEvaluation evaluation;
    evaluation.candidate = state;

    const ShopItem* item = findShopItem(itemId);
    if (item == nullptr) {
        evaluation.error = PurchaseError::UnknownItem;
        return evaluation;
    }
    if (ownsItem(state, itemId)) {
        evaluation.error = PurchaseError::AlreadyOwned;
        return evaluation;
    }
    if (state.balance < item->price) {
        evaluation.error = PurchaseError::InsufficientFunds;
        return evaluation;
    }

    evaluation.candidate.balance -= item->price;
    evaluation.candidate.ownedItems.insert(itemId);
    evaluation.candidate.version = kSaveVersion;
    return evaluation;
}

ProgressState applyDelivery(ProgressState state, int deliveredLevel, int reward,
                            int totalLevels) {
    state.version = kSaveVersion;
    state.balance += reward;
    if (totalLevels > 0) {
        const int nextLevel = std::min(deliveredLevel + 1, totalLevels);
        state.maxUnlockedLevel = std::max(state.maxUnlockedLevel, nextLevel);
    }
    return state;
}

}  // namespace fireworks
