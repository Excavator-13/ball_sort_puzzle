#pragma once

#include "core/Board.h"
#include "core/Challenge.h"
#include "core/Levels.h"
#include "core/Progress.h"
#include "persistence/SaveStore.h"

namespace ui {

using fireworks::BoardState;
using fireworks::ChallengeClock;
using fireworks::ChallengeOptions;
using fireworks::Color;
using fireworks::customTextLength;
using fireworks::DeliveryResult;
using fireworks::equipItem;
using fireworks::evaluatePurchase;
using fireworks::findShopItem;
using fireworks::FireworkShape;
using fireworks::isEquipped;
using fireworks::isKnownItem;
using fireworks::isShapeItem;
using fireworks::kChallengeTip;
using fireworks::kLakeItemId;
using fireworks::kLampItemId;
using fireworks::kStarItemId;
using fireworks::kTextItemId;
using fireworks::kWoodItemId;
using fireworks::kWrapperItemId;
using fireworks::LevelDefinition;
using fireworks::levelCount;
using fireworks::levelDefinitions;
using fireworks::makePuzzle;
using fireworks::MoveRecord;
using fireworks::MoveResult;
using fireworks::newProgress;
using fireworks::normalizeEquipment;
using fireworks::OrderChallengeStatus;
using fireworks::OrderType;
using fireworks::ownsItem;
using fireworks::ownsLamp;
using fireworks::ownsStar;
using fireworks::parseTubePattern;
using fireworks::ProgressState;
using fireworks::PurchaseError;
using fireworks::PurchaseEvaluation;
using fireworks::Puzzle;
using fireworks::RunSnapshot;
using fireworks::SaveData;
using fireworks::SaveLoadResult;
using fireworks::SaveStore;
using fireworks::ShopItem;
using fireworks::ShopScene;
using fireworks::shopItems;
using fireworks::SortingSession;
using fireworks::TextValidation;
using fireworks::Tube;
using fireworks::TubeShapeRecord;
using fireworks::unequipItem;
using fireworks::validateCustomText;
using fireworks::applyDelivery;
using fireworks::defaultChallenges;

}  // namespace ui
