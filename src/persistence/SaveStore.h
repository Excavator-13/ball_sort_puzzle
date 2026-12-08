#pragma once

#include "core/Progress.h"

#include <QJsonObject>
#include <QString>

namespace fireworks {

struct SaveLoadResult {
    ProgressState state;
    bool ok = true;
    bool existed = false;
    QString error;

    bool usedFreshState() const { return !existed; }
};

/// Versioned JSON save of the out-of-run state.  Saves are written to a
/// QSaveFile and committed atomically; callers replace their in-memory state
/// only after save() reports success.
class SaveStore {
public:
    explicit SaveStore(QString filePath = QString());
    ~SaveStore() = default;

    static QString defaultFilePath();

    QString filePath() const;
    void setFilePath(const QString& filePath);

    SaveLoadResult load() const;
    bool save(const ProgressState& state, QString* error = nullptr);

    /// Test seam for exercising the "write failed, retry" flow.
    void setWriteFailureForTesting(bool fail);
    bool writeFailureForTesting() const { return failWrites_; }

private:
    QString filePath_;
    bool failWrites_ = false;
};

QJsonObject progressToJson(const ProgressState& state);
SaveLoadResult progressFromJson(const QJsonObject& object);

}  // namespace fireworks
