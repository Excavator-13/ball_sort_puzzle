#pragma once

#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace fireworks {

constexpr int kSaveVersion = 5;

constexpr const char* kLampItemId = "workbench_lamp";
constexpr const char* kStarItemId = "star_firework";
constexpr const char* kWoodItemId = "wood_workbench";
constexpr const char* kWrapperItemId = "red_gold_wrapper";
constexpr const char* kLakeItemId = "lakeside_reflection";
constexpr const char* kTextItemId = "custom_text_firework";

constexpr const char* kLanternItemId = "festival_lantern";
constexpr const char* kWorkshopItemId = "summer_workshop";
constexpr const char* kPaperItemId = "sakura_paper";
constexpr const char* kSakuraItemId = "sakura_firework";
constexpr const char* kFestivalItemId = "festival_night";
constexpr const char* kLetterItemId = "flower_letter";

enum class Category { Lamp, Bench, Paper, Shape, Scene, Text };

/// The part of the shop a cosmetic belongs to.
enum class ShopScene { Shop, Craft, Show, Text };

struct ShopItem {
    std::string id;
    int price = 0;
    ShopScene scene = ShopScene::Shop;
    Category category;
};

const std::vector<ShopItem>& shopItems();
const ShopItem* findShopItem(const std::string& id);
bool isShapeItem(const std::string& id);
bool isKnownItem(const std::string& id);
bool isTextItem(const std::string& id);

struct ProgressState {
    int version = kSaveVersion;
    std::int64_t balance = 0;
    std::set<std::string> ownedItems;
    std::set<std::string> equippedItems;
    /// Ordered, de-duplicated phrase collections per text style item id.
    std::map<std::string, std::vector<std::string>> textPhrases;
    int maxUnlockedLevel = 1;
    bool finalLevelCompleted = false;

    bool operator==(const ProgressState& other) const;
    bool operator!=(const ProgressState& other) const { return !(*this == other); }
};

ProgressState newProgress();

bool ownsItem(const ProgressState& state, const std::string& id);
bool isEquipped(const ProgressState& state, const std::string& id);
bool ownsLamp(const ProgressState& state);
bool ownsStar(const ProgressState& state);

/// Equipment only changes appearance; a cosmetic must be owned to be equipped.
bool equipItem(ProgressState& state, const std::string& id);
bool unequipItem(ProgressState& state, const std::string& id);
/// Keeps `equippedItems` a subset of `ownedItems` (used when loading saves).
void normalizeEquipment(ProgressState& state);

enum class TextValidation {
    Ok,
    Empty,
    TooLong,
    NotDisplayable,
};

/// A custom text firework must be 1-6 displayable characters (UTF-8,
/// whitespace-only text is rejected).
TextValidation validateCustomText(const std::string& text);
int customTextLength(const std::string& text);
/// Removes leading/trailing Unicode whitespace while preserving the phrase.
std::string trimCustomText(const std::string& text);
const std::vector<std::string>& textPhrasesFor(const ProgressState& state,
                                               const std::string& itemId);
bool ownsTextPhrase(const ProgressState& state, const std::string& itemId,
                    const std::string& phrase);

enum class PurchaseError {
    None,
    UnknownItem,
    AlreadyOwned,
    AlreadyCollected,
    InsufficientFunds,
    InvalidText,
};

struct PurchaseEvaluation {
    PurchaseError error = PurchaseError::None;
    ProgressState candidate;

    bool ok() const { return error == PurchaseError::None; }
};

/// Pure purchase calculation.  The caller writes the candidate to disk and
/// only then replaces its in-memory state, so a failed write never deducts.
/// The text is used only by the custom text item.
PurchaseEvaluation evaluatePurchase(const ProgressState& state, const std::string& itemId,
                                    const std::string& customText = std::string());

/// Produces the out-of-run state after delivering a level.  Balance increases
/// once and the next unlocked level advances, capped at the last level.
/// Returns no candidate if the reward cannot be credited in full.
std::optional<ProgressState> applyDelivery(ProgressState state, int deliveredLevel,
                                           int reward, int totalLevels);

}  // namespace fireworks
