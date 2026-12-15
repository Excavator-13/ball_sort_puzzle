#pragma once

#include "core/Board.h"
#include "core/Progress.h"

#include <QJsonObject>
#include <QString>

#include <optional>

namespace fireworks {

struct SaveLoadResult {
    ProgressState state;
    std::optional<RunSnapshot> run;
    bool ok = true;
    bool existed = false;
    bool migratedFromV1 = false;
    bool migratedFromV2 = false;
    bool migratedFromV4 = false;
    bool runDiscarded = false;
    QString error;

    bool usedFreshState() const { return !existed; }
};

/// Everything a current-version save contains.  The run is absent when no order is
/// waiting for delivery, which is how a successful delivery clears it.
struct SaveData {
    ProgressState progress;
    std::optional<RunSnapshot> run;
};

/// Versioned JSON save of the out-of-run state plus the resumable current run.
/// Saves are written to a QSaveFile and committed atomically; callers replace
/// their in-memory state only after save() reports success.  The first write
/// over an older-version file keeps a copy next to it as
/// `*.vN.backup.json`.
class SaveStore {
public:
    explicit SaveStore(QString filePath = QString());
    ~SaveStore() = default;

    static QString defaultFilePath();

    QString filePath() const;
    void setFilePath(const QString& filePath);
    /// Version-1 compatibility helper; equivalent to version 1 below.
    QString backupFilePath() const;
    QString backupFilePathForVersion(int version) const;
    QString v2BackupFilePath() const;

    SaveLoadResult load() const;
    bool save(const SaveData& data, QString* error = nullptr);

    /// Test seam for exercising the "write failed, retry" flow.
    void setWriteFailureForTesting(bool fail);
    bool writeFailureForTesting() const { return failWrites_; }

private:
    bool backupLegacyIfNeeded(QString* error);

    QString filePath_;
    bool failWrites_ = false;
};

QJsonObject progressToJson(const ProgressState& state);
QJsonObject runToJson(const RunSnapshot& snapshot);

}  // namespace fireworks
