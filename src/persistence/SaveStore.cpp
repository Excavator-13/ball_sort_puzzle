#include "persistence/SaveStore.h"

#include "core/Levels.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QSaveFile>

#include <algorithm>
#include <cmath>
#include <limits>

namespace fireworks {
namespace {

QString formatError() { return QStringLiteral("存档格式无效"); }

constexpr int kMaxSavedTube = 63;

bool readPositiveInt(const QJsonObject& object, const char* key, int* value) {
    const QJsonValue raw = object.value(QLatin1String(key));
    if (!raw.isDouble()) {
        return false;
    }
    const double number = raw.toDouble();
    if (number < 0.0 || number > std::numeric_limits<int>::max() ||
        number != std::floor(number)) {
        return false;
    }
    *value = static_cast<int>(number);
    return true;
}

bool readStringSet(const QJsonObject& object, const char* key,
                   std::set<std::string>* values, bool required,
                   QString* error) {
    const QJsonValue raw = object.value(QLatin1String(key));
    if (raw.isUndefined() || raw.isNull()) {
        return !required;
    }
    if (!raw.isArray()) {
        if (error != nullptr) {
            *error = formatError();
        }
        return false;
    }
    values->clear();
    for (const QJsonValue& value : raw.toArray()) {
        if (!value.isString()) {
            if (error != nullptr) {
                *error = formatError();
            }
            return false;
        }
        values->insert(value.toString().toStdString());
    }
    return true;
}

bool parseProgress(const QJsonObject& object, ProgressState* state,
                   QString* error) {
    const QJsonValue balanceValue = object.value(QStringLiteral("balance"));
    const qint64 balance = balanceValue.toInteger(-1);
    int maxLevel = 0;
    if (balance < 0 ||
        !readPositiveInt(object, "maxUnlockedLevel", &maxLevel) || maxLevel < 1) {
        if (error != nullptr) {
            *error = formatError();
        }
        return false;
    }

    std::set<std::string> owned;
    std::set<std::string> equipped;
    if (!readStringSet(object, "ownedItems", &owned, true, error) ||
        !readStringSet(object, "equippedItems", &equipped, false, error)) {
        return false;
    }

    ProgressState parsed;
    parsed.version = kSaveVersion;
    parsed.balance = balance;
    parsed.maxUnlockedLevel = maxLevel;
    parsed.finalLevelCompleted =
        object.value(QStringLiteral("finalLevelCompleted")).toBool();
    parsed.ownedItems = std::move(owned);
    parsed.equippedItems = std::move(equipped);

    const QJsonValue phrasesValue = object.value(QStringLiteral("textPhrases"));
    if (!phrasesValue.isUndefined() && !phrasesValue.isNull()) {
        if (!phrasesValue.isObject()) {
            if (error != nullptr) {
                *error = formatError();
            }
            return false;
        }
        const QJsonObject phraseMap = phrasesValue.toObject();
        for (const char* id : {kTextItemId, kLetterItemId}) {
            const QJsonValue value =
                phraseMap.value(QString::fromLatin1(id));
            if (value.isUndefined() || value.isNull()) {
                continue;
            }
            if (!value.isArray()) {
                if (error != nullptr) {
                    *error = formatError();
                }
                return false;
            }
            auto& phrases = parsed.textPhrases[id];
            for (const QJsonValue& phraseValue : value.toArray()) {
                if (!phraseValue.isString()) {
                    if (error != nullptr) {
                        *error = formatError();
                    }
                    return false;
                }
                const std::string phrase =
                    trimCustomText(phraseValue.toString().toStdString());
                if (validateCustomText(phrase) != TextValidation::Ok ||
                    !parsed.ownedItems.count(id)) {
                    continue;
                }
                if (std::find(phrases.begin(), phrases.end(), phrase) ==
                    phrases.end()) {
                    phrases.push_back(phrase);
                }
            }
        }
    } else {
        // Older saves stored one phrase per text style in flat fields.  Import
        // each owned style's valid phrase once, preserving the old order.
        for (const auto& [id, key] :
             {std::pair<const char*, const char*>{kTextItemId, "customText"},
              std::pair<const char*, const char*>{kLetterItemId, "letterText"}}) {
            const QJsonValue textValue = object.value(QLatin1String(key));
            if (textValue.isUndefined() || textValue.isNull()) {
                continue;
            }
            if (!textValue.isString()) {
                if (error != nullptr) {
                    *error = formatError();
                }
                return false;
            }
            const std::string phrase =
                trimCustomText(textValue.toString().toStdString());
            if (validateCustomText(phrase) == TextValidation::Ok &&
                parsed.ownedItems.count(id)) {
                auto& phrases = parsed.textPhrases[id];
                if (std::find(phrases.begin(), phrases.end(), phrase) ==
                    phrases.end()) {
                    phrases.push_back(phrase);
                }
            }
        }
    }
    for (const char* id : {kTextItemId, kLetterItemId}) {
        if (!parsed.ownedItems.count(id)) {
            parsed.textPhrases.erase(id);
        }
    }
    normalizeEquipment(parsed);
    *state = std::move(parsed);
    return true;
}

bool parseLegacyProgress(const QJsonObject& object, ProgressState* state,
                         QString* error) {
    if (!parseProgress(object, state, error)) {
        return false;
    }
    // Version 1 only knew the lamp and the star.  Both should stay enabled
    // after the upgrade, matching the old all-purchases-active behaviour.
    state->equippedItems.clear();
    for (const std::string& id : state->ownedItems) {
        if (isKnownItem(id)) {
            state->equippedItems.insert(id);
        }
    }
    state->textPhrases.clear();
    state->finalLevelCompleted = false;
    return true;
}

bool parseRun(const QJsonObject& object, RunSnapshot* run) {
    int level = 0;
    if (!readPositiveInt(object, "level", &level) || level < 1) {
        return false;
    }

    const QString type = object.value(QStringLiteral("type")).toString();
    if (type != QStringLiteral("normal") && type != QStringLiteral("preference")) {
        return false;
    }

    ChallengeOptions challenges;
    const QJsonValue challengesValue = object.value(QStringLiteral("challenges"));
    if (!challengesValue.isUndefined() && !challengesValue.isNull()) {
        if (!challengesValue.isObject()) {
            return false;
        }
        const QJsonObject challengeObject = challengesValue.toObject();
        const QJsonValue timed = challengeObject.value(QStringLiteral("timed"));
        const QJsonValue ordered = challengeObject.value(QStringLiteral("ordered"));
        if ((!timed.isUndefined() && !timed.isBool()) ||
            (!ordered.isUndefined() && !ordered.isBool())) {
            return false;
        }
        challenges.timed = timed.toBool(false);
        challenges.ordered = ordered.toBool(false);
    }

    const QJsonValue lockedValue = object.value(QStringLiteral("locked"));
    if (!lockedValue.isUndefined() && !lockedValue.isBool()) {
        return false;
    }

    const QJsonValue elapsedValue = object.value(QStringLiteral("elapsedMs"));
    if (!elapsedValue.isDouble()) {
        return false;
    }
    const double elapsed = elapsedValue.toDouble();
    if (elapsed < 0.0 || elapsed > 1.0e12) {
        return false;
    }

    const QJsonValue movesValue = object.value(QStringLiteral("moves"));
    if (!movesValue.isArray()) {
        return false;
    }

    RunSnapshot parsed;
    parsed.level = level;
    parsed.type = type == QStringLiteral("preference") ? OrderType::Preference
                                                       : OrderType::Normal;
    parsed.challenges = challenges;
    parsed.locked = lockedValue.toBool(false);
    parsed.elapsedMs = static_cast<long long>(std::llround(elapsed));

    for (const QJsonValue& value : movesValue.toArray()) {
        if (!value.isArray()) {
            return false;
        }
        const QJsonArray pair = value.toArray();
        if (pair.size() != 2 || !pair.at(0).isDouble() || !pair.at(1).isDouble()) {
            return false;
        }
        const int from = pair.at(0).toInt(-1);
        const int to = pair.at(1).toInt(-1);
        if (from < 0 || to < 0 || from > kMaxSavedTube || to > kMaxSavedTube) {
            return false;
        }
        parsed.moves.push_back(MoveRecord{from, to});
    }

    const QJsonValue shapesValue = object.value(QStringLiteral("tubeShapes"));
    if (!shapesValue.isUndefined() && !shapesValue.isNull()) {
        if (!shapesValue.isArray()) {
            return false;
        }
        for (const QJsonValue& value : shapesValue.toArray()) {
            if (!value.isObject()) {
                return false;
            }
            const QJsonObject shapeObject = value.toObject();
            int tube = -1;
            if (!readPositiveInt(shapeObject, "tube", &tube) ||
                tube > kMaxSavedTube) {
                return false;
            }
            const QJsonValue shapeValue = shapeObject.value(QStringLiteral("shape"));
            if (!shapeValue.isString()) {
                return false;
            }
            const std::optional<FireworkShape> shape =
                shapeFromCode(shapeValue.toString().toStdString());
            if (!shape || *shape == FireworkShape::Default) {
                return false;
            }
            const QJsonValue textValue = shapeObject.value(QStringLiteral("text"));
            if (!textValue.isUndefined() && !textValue.isNull() && !textValue.isString()) {
                if (isTextShape(*shape)) {
                    continue;
                }
                return false;
            }
            parsed.tubeShapes.push_back(
                TubeShapeRecord{tube, *shape, textValue.toString().toStdString()});
        }
    }

    *run = std::move(parsed);
    return true;
}

}  // namespace

SaveStore::SaveStore(QString filePath) : filePath_(std::move(filePath)) {}

QString SaveStore::defaultFilePath() {
    QDir directory(QCoreApplication::applicationDirPath());
#ifdef Q_OS_MACOS
    QDir bundle = directory;
    if (bundle.dirName() == QStringLiteral("MacOS") && bundle.cdUp() &&
        bundle.dirName() == QStringLiteral("Contents") && bundle.cdUp() &&
        bundle.dirName().endsWith(QStringLiteral(".app"), Qt::CaseInsensitive) &&
        bundle.cdUp()) {
        directory = bundle;
    }
#endif
    return directory.filePath(QStringLiteral("fireworks-save/progress.json"));
}

QString SaveStore::filePath() const {
    return filePath_.isEmpty() ? defaultFilePath() : filePath_;
}

void SaveStore::setFilePath(const QString& filePath) { filePath_ = filePath; }

QString SaveStore::backupFilePath() const {
    return backupFilePathForVersion(1);
}

QString SaveStore::backupFilePathForVersion(int version) const {
    const QFileInfo info(filePath());
    const QString base = info.completeBaseName().isEmpty()
                             ? QStringLiteral("progress")
                             : info.completeBaseName();
    return info.absolutePath() + QLatin1Char('/') + base +
           QStringLiteral(".v%1.backup.json").arg(version);
}

QString SaveStore::v2BackupFilePath() const {
    return backupFilePathForVersion(2);
}

void SaveStore::setWriteFailureForTesting(bool fail) { failWrites_ = fail; }

QJsonObject progressToJson(const ProgressState& state) {
    QJsonObject object;
    object.insert(QStringLiteral("balance"), static_cast<qint64>(state.balance));
    object.insert(QStringLiteral("maxUnlockedLevel"), state.maxUnlockedLevel);
    object.insert(QStringLiteral("finalLevelCompleted"), state.finalLevelCompleted);

    QJsonArray owned;
    for (const std::string& id : state.ownedItems) {
        owned.append(QString::fromStdString(id));
    }
    object.insert(QStringLiteral("ownedItems"), owned);

    QJsonArray equipped;
    for (const std::string& id : state.equippedItems) {
        equipped.append(QString::fromStdString(id));
    }
    object.insert(QStringLiteral("equippedItems"), equipped);
    QJsonObject phraseMap;
    for (const char* id : {kTextItemId, kLetterItemId}) {
        QJsonArray phrases;
        for (const std::string& phrase : textPhrasesFor(state, id)) {
            phrases.append(QString::fromStdString(phrase));
        }
        phraseMap.insert(QString::fromLatin1(id), phrases);
    }
    object.insert(QStringLiteral("textPhrases"), phraseMap);
    return object;
}

QJsonObject runToJson(const RunSnapshot& snapshot) {
    QJsonObject object;
    object.insert(QStringLiteral("level"), snapshot.level);
    object.insert(QStringLiteral("type"),
                  snapshot.type == OrderType::Preference ? QStringLiteral("preference")
                                                         : QStringLiteral("normal"));

    QJsonObject challenges;
    challenges.insert(QStringLiteral("timed"), snapshot.challenges.timed);
    challenges.insert(QStringLiteral("ordered"), snapshot.challenges.ordered);
    object.insert(QStringLiteral("challenges"), challenges);
    object.insert(QStringLiteral("locked"), snapshot.locked);
    object.insert(QStringLiteral("elapsedMs"),
                  static_cast<double>(snapshot.elapsedMs));

    QJsonArray moves;
    for (const MoveRecord& move : snapshot.moves) {
        QJsonArray pair;
        pair.append(move.from);
        pair.append(move.to);
        moves.append(pair);
    }
    object.insert(QStringLiteral("moves"), moves);

    QJsonArray shapes;
    for (const TubeShapeRecord& record : snapshot.tubeShapes) {
        QJsonObject shape;
        shape.insert(QStringLiteral("tube"), record.tube);
        shape.insert(QStringLiteral("shape"),
                     QString::fromLatin1(shapeCode(record.shape)));
        shape.insert(QStringLiteral("text"),
                     QString::fromStdString(record.text));
        shapes.append(shape);
    }
    object.insert(QStringLiteral("tubeShapes"), shapes);
    return object;
}

bool SaveStore::backupLegacyIfNeeded(QString* error) {
    const QString path = filePath();
    if (!QFile::exists(path)) {
        return true;
    }

    QFile existing(path);
    if (!existing.open(QIODevice::ReadOnly)) {
        if (error != nullptr) {
            *error = QStringLiteral("无法检查旧版存档：%1").arg(existing.errorString());
        }
        return false;
    }
    const QByteArray legacyBytes = existing.readAll();
    if (existing.error() != QFileDevice::NoError) {
        if (error != nullptr) {
            *error = QStringLiteral("无法检查旧版存档：%1").arg(existing.errorString());
        }
        return false;
    }
    existing.close();
    const QJsonDocument document = QJsonDocument::fromJson(legacyBytes);
    const int version =
        document.object().value(QStringLiteral("version")).toInt(-1);
    if (version < 1 || version >= kSaveVersion) {
        return true;
    }

    const QString backup = backupFilePathForVersion(version);
    const QFileInfo backupInfo(backup);
    if (!backupInfo.isSymLink() && (!backupInfo.exists() || backupInfo.isFile())) {
        QSaveFile backupFile(backup);
        if (backupFile.open(QIODevice::WriteOnly) &&
            backupFile.write(legacyBytes) == legacyBytes.size() &&
            backupFile.commit()) {
            return true;
        }
    }

    if (error != nullptr) {
        *error = QStringLiteral("无法创建或使用旧版存档备份：%1").arg(backup);
    }
    return false;
}

SaveLoadResult SaveStore::load() const {
    SaveLoadResult result;
    result.state = newProgress();

    const QString path = filePath();
    const QFileInfo info(path);
    if (!info.exists()) {
        result.ok = true;
        result.existed = false;
        return result;
    }

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        result.ok = false;
        result.existed = true;
        result.error = QStringLiteral("无法读取存档：%1").arg(file.errorString());
        return result;
    }
    result.existed = true;

    QJsonParseError parseError{};
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        result.ok = false;
        result.error = QStringLiteral("存档不是有效的 JSON");
        return result;
    }

    const QJsonObject root = document.object();
    const QJsonValue versionValue = root.value(QStringLiteral("version"));
    if (!versionValue.isDouble()) {
        result.ok = false;
        result.error = formatError();
        return result;
    }
    const int version = versionValue.toInt(-1);
    if (version < 1 || version > kSaveVersion) {
        result.ok = false;
        result.error = QStringLiteral("存档版本不受支持");
        return result;
    }

    if (version == 1) {
        if (!parseLegacyProgress(root, &result.state, &result.error)) {
            result.ok = false;
            return result;
        }
        result.migratedFromV1 = true;
        return result;
    }

    const QJsonValue progressValue = root.value(QStringLiteral("progress"));
    if (!progressValue.isObject() ||
        !parseProgress(progressValue.toObject(), &result.state, &result.error)) {
        result.ok = false;
        if (result.error.isEmpty()) {
            result.error = formatError();
        }
        return result;
    }

    if (version == 2) {
        // Version 2 recorded only whether level 3 had been delivered through
        // finalLevelCompleted.  Without that marker the third level was only
        // unlocked, so it must not silently open level 4.
        if (result.state.finalLevelCompleted) {
            result.state.maxUnlockedLevel =
                std::max(result.state.maxUnlockedLevel, 4);
        }
        result.migratedFromV2 = true;
    }
    if (version == 4) {
        result.migratedFromV4 = true;
    }

    int savedGeneratorVersion = kLevelGeneratorVersion;
    if (version >= 3) {
        const QJsonValue generatorValue =
            root.value(QStringLiteral("generatorVersion"));
        if (!generatorValue.isUndefined() && !generatorValue.isNull()) {
            if (!generatorValue.isDouble() ||
                generatorValue.toDouble() !=
                    std::floor(generatorValue.toDouble()) ||
                generatorValue.toInt(-1) < 1) {
                result.ok = false;
                result.error = formatError();
                return result;
            }
            savedGeneratorVersion = generatorValue.toInt(-1);
        }
    }

    const QJsonValue runValue = root.value(QStringLiteral("run"));
    if (runValue.isObject()) {
        RunSnapshot run;
        if (parseRun(runValue.toObject(), &run)) {
            if (run.level > kFixedLevelCount &&
                savedGeneratorVersion != kLevelGeneratorVersion) {
                // A generated board cannot be rebuilt by a different level
                // generator; keep the out-of-run state and drop only the run.
                result.runDiscarded = true;
            } else {
                // Older runs recorded the style but not the phrase.  Bind that
                // style's migrated legacy phrase; for every version, an empty
                // or unowned phrase only resets its own tube to the default.
                const auto styleFor = [](FireworkShape shape) -> const char* {
                    if (shape == FireworkShape::Text) return kTextItemId;
                    if (shape == FireworkShape::Letter) return kLetterItemId;
                    return nullptr;
                };
                std::vector<TubeShapeRecord> normalized;
                normalized.reserve(run.tubeShapes.size());
                for (TubeShapeRecord record : run.tubeShapes) {
                    if (!isTextShape(record.shape)) {
                        record.text.clear();
                        normalized.push_back(std::move(record));
                        continue;
                    }
                    const char* styleId = styleFor(record.shape);
                    if (styleId == nullptr) {
                        continue;
                    }
                    std::string phrase = trimCustomText(record.text);
                    if (phrase.empty() && version < kSaveVersion) {
                        const auto& phrases = textPhrasesFor(result.state, styleId);
                        if (!phrases.empty()) {
                            phrase = phrases.front();
                        }
                    }
                    if (phrase.empty() ||
                        validateCustomText(phrase) != TextValidation::Ok ||
                        !result.state.ownedItems.count(styleId) ||
                        !ownsTextPhrase(result.state, styleId, phrase)) {
                        continue;
                    }
                    record.text = phrase;
                    normalized.push_back(std::move(record));
                }
                run.tubeShapes = std::move(normalized);
                result.run = std::move(run);
            }
        } else {
            // A broken run must not cost the player their balance or shop
            // purchases; drop the run and let the workbench start fresh.
            result.runDiscarded = true;
        }
    } else if (!runValue.isUndefined() && !runValue.isNull()) {
        result.runDiscarded = true;
    }

    return result;
}

bool SaveStore::save(const SaveData& data, QString* error) {
    if (failWrites_) {
        if (error != nullptr) {
            *error = QStringLiteral("模拟写入失败（测试注入），请重试");
        }
        return false;
    }

    if (!backupLegacyIfNeeded(error)) {
        return false;
    }

    const QString path = filePath();
    const QDir directory = QFileInfo(path).absoluteDir();
    if (!directory.exists() && !directory.mkpath(QStringLiteral("."))) {
        if (error != nullptr) {
            *error = QStringLiteral("无法创建存档目录：%1").arg(directory.absolutePath());
        }
        return false;
    }

    QJsonObject root;
    root.insert(QStringLiteral("version"), kSaveVersion);
    root.insert(QStringLiteral("generatorVersion"), kLevelGeneratorVersion);
    root.insert(QStringLiteral("progress"), progressToJson(data.progress));
    if (data.run) {
        root.insert(QStringLiteral("run"), runToJson(*data.run));
    } else {
        root.insert(QStringLiteral("run"), QJsonValue::Null);
    }

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        if (error != nullptr) {
            *error = QStringLiteral("无法写入存档：%1").arg(file.errorString());
        }
        return false;
    }

    const QByteArray payload = QJsonDocument(root).toJson(QJsonDocument::Indented);
    if (file.write(payload) != payload.size()) {
        if (error != nullptr) {
            *error = QStringLiteral("存档写入不完整：%1").arg(file.errorString());
        }
        file.cancelWriting();
        return false;
    }

    if (!file.commit()) {
        if (error != nullptr) {
            *error = QStringLiteral("存档提交失败：%1").arg(file.errorString());
        }
        return false;
    }

    if (error != nullptr) {
        error->clear();
    }
    return true;
}

}  // namespace fireworks
