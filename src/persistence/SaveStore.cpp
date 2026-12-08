#include "persistence/SaveStore.h"

#include "core/Levels.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QSaveFile>
#include <QStandardPaths>

#include <algorithm>

namespace fireworks {
namespace {

QString freshError() { return QStringLiteral("存档格式无效"); }

}  // namespace

SaveStore::SaveStore(QString filePath) : filePath_(std::move(filePath)) {}

QString SaveStore::defaultFilePath() {
    QString directory =
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (directory.isEmpty()) {
        directory = QDir::homePath() + QStringLiteral("/.fireworks-shop");
    }
    return directory + QStringLiteral("/progress.json");
}

QString SaveStore::filePath() const {
    return filePath_.isEmpty() ? defaultFilePath() : filePath_;
}

void SaveStore::setFilePath(const QString& filePath) { filePath_ = filePath; }

void SaveStore::setWriteFailureForTesting(bool fail) { failWrites_ = fail; }

QJsonObject progressToJson(const ProgressState& state) {
    QJsonObject object;
    object.insert(QStringLiteral("version"), state.version);
    object.insert(QStringLiteral("balance"), state.balance);
    object.insert(QStringLiteral("maxUnlockedLevel"), state.maxUnlockedLevel);

    QJsonArray owned;
    for (const std::string& id : state.ownedItems) {
        owned.append(QString::fromStdString(id));
    }
    object.insert(QStringLiteral("ownedItems"), owned);
    return object;
}

SaveLoadResult progressFromJson(const QJsonObject& object) {
    SaveLoadResult result;
    result.existed = true;
    result.state = newProgress();

    const QJsonValue versionValue = object.value(QStringLiteral("version"));
    if (!versionValue.isDouble() || versionValue.toInt() != kSaveVersion) {
        result.ok = false;
        result.error = QStringLiteral("存档版本不受支持");
        return result;
    }

    const QJsonValue balanceValue = object.value(QStringLiteral("balance"));
    if (!balanceValue.isDouble() || balanceValue.toInt() < 0) {
        result.ok = false;
        result.error = freshError();
        return result;
    }

    const QJsonValue levelValue = object.value(QStringLiteral("maxUnlockedLevel"));
    if (!levelValue.isDouble() || levelValue.toInt() < 1) {
        result.ok = false;
        result.error = freshError();
        return result;
    }

    const QJsonValue ownedValue = object.value(QStringLiteral("ownedItems"));
    if (!ownedValue.isArray()) {
        result.ok = false;
        result.error = freshError();
        return result;
    }

    ProgressState state;
    state.version = kSaveVersion;
    state.balance = balanceValue.toInt();
    state.maxUnlockedLevel =
        std::clamp(levelValue.toInt(), 1, std::max(1, levelCount()));
    for (const QJsonValue& value : ownedValue.toArray()) {
        if (!value.isString()) {
            result.ok = false;
            result.error = freshError();
            return result;
        }
        state.ownedItems.insert(value.toString().toStdString());
    }

    result.state = std::move(state);
    return result;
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

    QJsonParseError parseError{};
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        result.ok = false;
        result.existed = true;
        result.error = QStringLiteral("存档不是有效的 JSON");
        return result;
    }

    return progressFromJson(document.object());
}

bool SaveStore::save(const ProgressState& state, QString* error) {
    if (failWrites_) {
        if (error != nullptr) {
            *error = QStringLiteral("模拟写入失败（测试注入），请重试");
        }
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

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        if (error != nullptr) {
            *error = QStringLiteral("无法写入存档：%1").arg(file.errorString());
        }
        return false;
    }

    const QByteArray payload = QJsonDocument(progressToJson(state)).toJson(QJsonDocument::Indented);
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
