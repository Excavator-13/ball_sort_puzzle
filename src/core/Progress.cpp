#include "core/Progress.h"

#include <limits>

#include "core/Levels.h"

#include <algorithm>

namespace fireworks {
namespace {

bool isAsciiSpace(unsigned int codepoint) {
    return codepoint == 0x20 || codepoint == 0x09 || codepoint == 0x0A ||
           codepoint == 0x0D;
}

bool isInvisibleFormat(unsigned int codepoint) {
    return codepoint == 0x200B || codepoint == 0x200C || codepoint == 0x200D ||
           (codepoint >= 0x200E && codepoint <= 0x200F) ||
           (codepoint >= 0x2028 && codepoint <= 0x202F) ||
           codepoint == 0x2060 ||
           (codepoint >= 0x2066 && codepoint <= 0x2069) || codepoint == 0xFEFF;
}

bool isTextWhitespace(unsigned int codepoint) {
    return codepoint == 0x20 || (codepoint >= 0x09 && codepoint <= 0x0D) ||
           codepoint == 0x85 || codepoint == 0xA0 || codepoint == 0x1680 ||
           (codepoint >= 0x2000 && codepoint <= 0x200A) ||
           codepoint == 0x2028 || codepoint == 0x2029 || codepoint == 0x202F ||
           codepoint == 0x205F || codepoint == 0x3000;
}

bool decodeCodepoint(const std::string& text, std::size_t index,
                     unsigned int* codepoint, std::size_t* nextIndex) {
    if (index >= text.size()) {
        return false;
    }
    const unsigned char lead = static_cast<unsigned char>(text[index]);
    std::size_t extra = 0;
    unsigned int value = 0;
    if (lead < 0x80) {
        value = lead;
    } else if ((lead >> 5) == 0x06) {
        value = lead & 0x1F;
        extra = 1;
    } else if ((lead >> 4) == 0x0E) {
        value = lead & 0x0F;
        extra = 2;
    } else if ((lead >> 3) == 0x1E) {
        value = lead & 0x07;
        extra = 3;
    } else {
        return false;
    }
    if (index + 1 + extra > text.size()) {
        return false;
    }
    for (std::size_t offset = 0; offset < extra; ++offset) {
        const unsigned char continuation =
            static_cast<unsigned char>(text[index + 1 + offset]);
        if ((continuation & 0xC0) != 0x80) {
            return false;
        }
        value = (value << 6) | (continuation & 0x3F);
    }
    *codepoint = value;
    *nextIndex = index + 1 + extra;
    return true;
}

}  // namespace

bool ProgressState::operator==(const ProgressState& other) const {
    return version == other.version && balance == other.balance &&
           ownedItems == other.ownedItems &&
           equippedItems == other.equippedItems &&
           textPhrases == other.textPhrases &&
           maxUnlockedLevel == other.maxUnlockedLevel &&
           finalLevelCompleted == other.finalLevelCompleted;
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
        ShopItem{kLampItemId, 30, ShopScene::Shop, Category::Lamp},
        ShopItem{kLanternItemId, 30, ShopScene::Shop, Category::Lamp},
        ShopItem{kWoodItemId, 15, ShopScene::Shop, Category::Bench},
        ShopItem{kWorkshopItemId, 15, ShopScene::Shop, Category::Bench},
        ShopItem{kStarItemId, 30, ShopScene::Show, Category::Shape},
        ShopItem{kSakuraItemId, 30, ShopScene::Show, Category::Shape},
        ShopItem{kTextItemId, 45, ShopScene::Text, Category::Text},
        ShopItem{kLetterItemId, 45, ShopScene::Text, Category::Text},
        ShopItem{kWrapperItemId, 15, ShopScene::Craft, Category::Paper},
        ShopItem{kPaperItemId, 15, ShopScene::Craft, Category::Paper},
        ShopItem{kLakeItemId, 45, ShopScene::Show, Category::Scene},
        ShopItem{kFestivalItemId, 45, ShopScene::Show, Category::Scene},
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

bool isShapeItem(const std::string& id) {
    return id == kStarItemId || id == kTextItemId || id == kSakuraItemId || id == kLetterItemId;
}

bool isKnownItem(const std::string& id) { return findShopItem(id) != nullptr; }

bool isTextItem(const std::string& id) {
    return id == kTextItemId || id == kLetterItemId;
}

bool ownsItem(const ProgressState& state, const std::string& id) {
    return state.ownedItems.count(id) > 0;
}

bool isEquipped(const ProgressState& state, const std::string& id) {
    return state.equippedItems.count(id) > 0;
}

bool ownsLamp(const ProgressState& state) { return ownsItem(state, kLampItemId); }

bool ownsStar(const ProgressState& state) { return ownsItem(state, kStarItemId); }

bool equipItem(ProgressState& state, const std::string& id) {
    if (!isKnownItem(id) || !ownsItem(state, id)) {
        return false;
    }
    const auto* item = findShopItem(id);
    if (!item) return false;
    for (const auto& other : shopItems())
        if (other.category == item->category) state.equippedItems.erase(other.id);
    state.equippedItems.insert(id);
    return true;
}

bool unequipItem(ProgressState& state, const std::string& id) {
    if (!ownsItem(state, id)) {
        return false;
    }
    state.equippedItems.erase(id);
    return true;
}

void normalizeEquipment(ProgressState& state) {
    for (auto it = state.equippedItems.begin(); it != state.equippedItems.end();) {
        if (!isKnownItem(*it) || !ownsItem(state, *it)) {
            it = state.equippedItems.erase(it);
        } else {
            ++it;
        }
    }
}

int customTextLength(const std::string& text) {
    int count = 0;
    for (std::size_t index = 0; index < text.size();) {
        const unsigned char lead = static_cast<unsigned char>(text[index]);
        std::size_t extra = 0;
        if (lead < 0x80) {
            extra = 0;
        } else if ((lead >> 5) == 0x06) {
            extra = 1;
        } else if ((lead >> 4) == 0x0E) {
            extra = 2;
        } else if ((lead >> 3) == 0x1E) {
            extra = 3;
        } else {
            return -1;
        }
        index += 1 + extra;
        if (index > text.size()) {
            return -1;
        }
        ++count;
    }
    return count;
}

std::string trimCustomText(const std::string& text) {
    std::size_t begin = 0;
    std::size_t end = 0;
    bool hasContent = false;
    std::size_t index = 0;
    while (index < text.size()) {
        unsigned int codepoint = 0;
        std::size_t next = index;
        if (!decodeCodepoint(text, index, &codepoint, &next)) {
            return text;
        }
        if (!isTextWhitespace(codepoint)) {
            if (!hasContent) {
                begin = index;
                hasContent = true;
            }
            end = next;
        }
        index = next;
    }
    return hasContent ? text.substr(begin, end - begin) : std::string();
}

const std::vector<std::string>& textPhrasesFor(const ProgressState& state,
                                               const std::string& itemId) {
    static const std::vector<std::string> empty;
    const auto found = state.textPhrases.find(itemId);
    return found == state.textPhrases.end() ? empty : found->second;
}

bool ownsTextPhrase(const ProgressState& state, const std::string& itemId,
                    const std::string& phrase) {
    if (!isTextItem(itemId)) {
        return false;
    }
    const auto& phrases = textPhrasesFor(state, itemId);
    return std::find(phrases.begin(), phrases.end(), phrase) != phrases.end();
}

TextValidation validateCustomText(const std::string& text) {
    if (text.empty()) {
        return TextValidation::Empty;
    }

    int count = 0;
    bool hasVisible = false;
    for (std::size_t index = 0; index < text.size();) {
        const unsigned char lead = static_cast<unsigned char>(text[index]);
        unsigned int codepoint = 0;
        std::size_t extra = 0;
        if (lead < 0x80) {
            codepoint = lead;
            extra = 0;
        } else if ((lead >> 5) == 0x06) {
            codepoint = lead & 0x1F;
            extra = 1;
        } else if ((lead >> 4) == 0x0E) {
            codepoint = lead & 0x0F;
            extra = 2;
        } else if ((lead >> 3) == 0x1E) {
            codepoint = lead & 0x07;
            extra = 3;
        } else {
            return TextValidation::NotDisplayable;
        }
        index += 1;
        if (index + extra > text.size()) {
            return TextValidation::NotDisplayable;
        }
        for (std::size_t offset = 0; offset < extra; ++offset) {
            const unsigned char continuation =
                static_cast<unsigned char>(text[index + offset]);
            if ((continuation & 0xC0) != 0x80) {
                return TextValidation::NotDisplayable;
            }
            codepoint = (codepoint << 6) | (continuation & 0x3F);
        }
        index += extra;

        if (codepoint < 0x20 || codepoint == 0x7F) {
            return TextValidation::NotDisplayable;
        }
        if (codepoint >= 0x80 && codepoint <= 0x9F) {
            return TextValidation::NotDisplayable;
        }
        if (isInvisibleFormat(codepoint)) {
            return TextValidation::NotDisplayable;
        }
        if (!isAsciiSpace(codepoint) && codepoint != 0x3000 &&
            codepoint != 0x2800 && codepoint != 0x3164) {
            hasVisible = true;
        }
        ++count;
    }

    if (!hasVisible) {
        return TextValidation::NotDisplayable;
    }
    if (count > 6) {
        return TextValidation::TooLong;
    }
    return TextValidation::Ok;
}

PurchaseEvaluation evaluatePurchase(const ProgressState& state,
                                    const std::string& itemId,
                                    const std::string& customText) {
    PurchaseEvaluation evaluation;
    evaluation.candidate = state;

    const ShopItem* item = findShopItem(itemId);
    if (item == nullptr) {
        evaluation.error = PurchaseError::UnknownItem;
        return evaluation;
    }
    if (!isTextItem(itemId) && ownsItem(state, itemId)) {
        evaluation.error = PurchaseError::AlreadyOwned;
        return evaluation;
    }
    std::string phrase;
    if (isTextItem(itemId)) {
        phrase = trimCustomText(customText);
        if (validateCustomText(phrase) != TextValidation::Ok) {
            evaluation.error = PurchaseError::InvalidText;
            return evaluation;
        }
        if (ownsTextPhrase(state, itemId, phrase)) {
            evaluation.error = PurchaseError::AlreadyCollected;
            return evaluation;
        }
    }
    if (state.balance < item->price) {
        evaluation.error = PurchaseError::InsufficientFunds;
        return evaluation;
    }

    evaluation.candidate.balance -= item->price;
    evaluation.candidate.ownedItems.insert(itemId);
    equipItem(evaluation.candidate, itemId);
    if (isTextItem(itemId)) {
        auto& phrases = evaluation.candidate.textPhrases[itemId];
        if (std::find(phrases.begin(), phrases.end(), phrase) == phrases.end()) {
            phrases.push_back(phrase);
        }
    }
    evaluation.candidate.version = kSaveVersion;
    normalizeEquipment(evaluation.candidate);
    return evaluation;
}

std::optional<ProgressState> applyDelivery(ProgressState state, int deliveredLevel,
                                           int reward, int totalLevels) {
    if (reward < 0 || state.balance < 0 ||
        state.balance > std::numeric_limits<std::int64_t>::max() - reward) {
        return std::nullopt;
    }
    state.version = kSaveVersion;
    state.balance += reward;
    const int cap = totalLevels > 0 ? totalLevels : kMaxLevel;
    if (deliveredLevel >= 1 && deliveredLevel <= cap) {
        const int nextLevel =
            deliveredLevel < cap ? deliveredLevel + 1 : cap;
        state.maxUnlockedLevel = std::max(state.maxUnlockedLevel, nextLevel);
    }
    if (totalLevels > 0) {
        state.finalLevelCompleted |= deliveredLevel == totalLevels;
    } else {
        state.finalLevelCompleted |= deliveredLevel >= kMaxLevel;
    }
    return state;
}

}  // namespace fireworks
