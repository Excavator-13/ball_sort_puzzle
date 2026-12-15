#include "persistence/SaveStore.h"
#include "core/Levels.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QtTest>

using namespace fireworks;

namespace {

ProgressState richProgress() {
    ProgressState state = newProgress();
    state.balance = 80;
    state.maxUnlockedLevel = 3;
    state.finalLevelCompleted = true;
    state.ownedItems = {kLampItemId, kStarItemId, kTextItemId};
    state.equippedItems = {kLampItemId, kTextItemId};
    state.customText = "新年";
    return state;
}

RunSnapshot richRun() {
    RunSnapshot run;
    run.level = 2;
    run.type = OrderType::Normal;
    run.challenges = ChallengeOptions{true, false};
    run.locked = true;
    run.elapsedMs = 1234;
    run.moves = {MoveRecord{1, 3}, MoveRecord{0, 3}};
    run.tubeShapes = {TubeShapeRecord{0, FireworkShape::Star}};
    return run;
}

void writeJson(const QString& path, const QJsonObject& object) {
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(QJsonDocument(object).toJson());
}

QJsonObject legacyV1Object() {
    QJsonObject object;
    object.insert(QStringLiteral("version"), 1);
    object.insert(QStringLiteral("balance"), 30);
    object.insert(QStringLiteral("maxUnlockedLevel"), 3);
    QJsonArray owned;
    owned.append(QString::fromLatin1(kLampItemId));
    owned.append(QString::fromLatin1(kStarItemId));
    object.insert(QStringLiteral("ownedItems"), owned);
    return object;
}

}  // namespace

class PersistenceTest : public QObject {
    Q_OBJECT

private slots:
    void missingFileStartsFresh();
    void saveAndLoadRoundTrip();
    void savedJsonIsVersioned();
    void earlierV2SaveDoesNotAssumeFinalLevelCompleted();
    void upgradeFestival() {
        QTemporaryDir dir;
        auto path = dir.filePath("progress.json");
        SaveStore store(path);
        auto state = richProgress();
        auto run = richRun();
        auto legacy = progressToJson(state);
        legacy.remove("letterText");
        auto payload = runToJson(run);
        payload["tubeShapes"] = QJsonArray{QJsonObject{{"tube", 0}, {"shape", "star"}}};
        writeJson(path, {{"version", 3}, {"progress", legacy}, {"run", payload}});
        auto old = store.load();
        QCOMPARE(old.state, state);
        QVERIFY(old.run && *old.run == run);
        state = evaluatePurchase(state, kLetterItemId, "夏夜").candidate;
        run.tubeShapes.front().shape = FireworkShape::Letter;
        auto backup = dir.filePath("progress.v3.backup.json");
        QVERIFY(QDir().mkdir(backup));
        QVERIFY(!store.save(SaveData{state, run}));
        QCOMPARE(store.load().state, old.state);
        QVERIFY(QDir().rmdir(backup));
        QVERIFY(store.save(SaveData{state, run}));
        QVERIFY(QFile::exists(backup));
        auto loaded = SaveStore(path).load();
        QCOMPARE(loaded.state, state);
        QVERIFY(loaded.run && *loaded.run == run);
    }
    void version2MigrationDependsOnFinalMarker_data();
    void version2MigrationDependsOnFinalMarker();
    void version2BackupIsPreservedBeforeV3Save();
    void version2ReupgradeBacksUpActiveSnapshot();
    void legacyV1IsMigrated();
    void legacyV1IsBackedUpBeforeV2Save();
    void failedLegacyBackupPreservesOriginalUntilRetry();
    void corruptedJsonIsRejected();
    void unsupportedVersionIsRejected();
    void invalidRunIsDiscardedButProgressSurvives();
    void generatedRunRoundTripsInV3();
    void generatorMismatchOnlyDropsGeneratedRun();
    void failedSaveLeavesPreviousFileIntact();
    void retryAfterFailureSucceeds();
    void defaultPathIsBesideExecutable();
};

void PersistenceTest::missingFileStartsFresh() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    SaveStore store(dir.filePath(QStringLiteral("save/progress.json")));
    const SaveLoadResult loaded = store.load();
    QVERIFY(loaded.ok);
    QVERIFY(!loaded.existed);
    QVERIFY(loaded.usedFreshState());
    QVERIFY(!loaded.run.has_value());
    QCOMPARE(loaded.state.balance, 0);
    QCOMPARE(loaded.state.maxUnlockedLevel, 1);
}

void PersistenceTest::saveAndLoadRoundTrip() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("nested/progress.json"));
    SaveStore store(path);

    const ProgressState state = richProgress();
    const RunSnapshot run = richRun();
    QString error;
    QVERIFY2(store.save(SaveData{state, run}, &error), qPrintable(error));
    QVERIFY(QFile::exists(path));

    SaveStore reader(path);
    const SaveLoadResult loaded = reader.load();
    QVERIFY(loaded.ok);
    QVERIFY(loaded.existed);
    QVERIFY(!loaded.migratedFromV1);
    QVERIFY(!loaded.runDiscarded);
    QCOMPARE(loaded.state, state);
    QVERIFY(loaded.run.has_value());
    QCOMPARE(*loaded.run, run);
}

void PersistenceTest::savedJsonIsVersioned() {
    QTemporaryDir dir;
    SaveStore store(dir.filePath(QStringLiteral("progress.json")));
    QVERIFY(store.save(SaveData{richProgress(), richRun()}));

    QFile file(store.filePath());
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QJsonObject root = QJsonDocument::fromJson(file.readAll()).object();
    QCOMPARE(root.value(QStringLiteral("version")).toInt(), kSaveVersion);
    QCOMPARE(root.value(QStringLiteral("generatorVersion")).toInt(),
             kLevelGeneratorVersion);

    const QJsonObject progress = root.value(QStringLiteral("progress")).toObject();
    QCOMPARE(progress.value(QStringLiteral("balance")).toInt(), 80);
    QCOMPARE(progress.value(QStringLiteral("maxUnlockedLevel")).toInt(), 3);
    QVERIFY(progress.value(QStringLiteral("finalLevelCompleted")).toBool());
    QCOMPARE(progress.value(QStringLiteral("ownedItems")).toArray().size(), 3);
    QCOMPARE(progress.value(QStringLiteral("equippedItems")).toArray().size(), 2);
    QCOMPARE(progress.value(QStringLiteral("customText")).toString(),
             QStringLiteral("新年"));

    const QJsonObject run = root.value(QStringLiteral("run")).toObject();
    QCOMPARE(run.value(QStringLiteral("level")).toInt(), 2);
    QCOMPARE(run.value(QStringLiteral("type")).toString(), QStringLiteral("normal"));
    QVERIFY(run.value(QStringLiteral("locked")).toBool());
    QCOMPARE(run.value(QStringLiteral("elapsedMs")).toInt(), 1234);
    QCOMPARE(run.value(QStringLiteral("moves")).toArray().size(), 2);
    QCOMPARE(run.value(QStringLiteral("tubeShapes")).toArray().size(), 1);

    file.close();
    QVERIFY(store.save(SaveData{richProgress(), std::nullopt}));
    QFile cleared(store.filePath());
    QVERIFY(cleared.open(QIODevice::ReadOnly));
    const QJsonObject clearedRoot = QJsonDocument::fromJson(cleared.readAll()).object();
    QVERIFY(clearedRoot.value(QStringLiteral("run")).isNull());
}

void PersistenceTest::earlierV2SaveDoesNotAssumeFinalLevelCompleted() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    QJsonObject progress = progressToJson(richProgress());
    progress.remove(QStringLiteral("finalLevelCompleted"));
    writeJson(path, QJsonObject{{QStringLiteral("version"), 2},
                                {QStringLiteral("progress"), progress}});

    const SaveLoadResult loaded = SaveStore(path).load();
    QVERIFY(loaded.ok);
    QVERIFY(loaded.migratedFromV2);
    QCOMPARE(loaded.state.maxUnlockedLevel, 3);
    QVERIFY(!loaded.state.finalLevelCompleted);
}

void PersistenceTest::version2MigrationDependsOnFinalMarker_data() {
    QTest::addColumn<bool>("finalCompleted");
    QTest::addColumn<int>("expectedLevel");
    QTest::newRow("third level unlocked only") << false << 3;
    QTest::newRow("third level delivered") << true << 4;
}

void PersistenceTest::version2MigrationDependsOnFinalMarker() {
    QFETCH(bool, finalCompleted);
    QFETCH(int, expectedLevel);
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    ProgressState state = richProgress();
    state.maxUnlockedLevel = 3;
    state.finalLevelCompleted = finalCompleted;
    writeJson(path, QJsonObject{{QStringLiteral("version"), 2},
                                {QStringLiteral("progress"), progressToJson(state)}});

    const SaveLoadResult loaded = SaveStore(path).load();
    QVERIFY(loaded.ok);
    QVERIFY(loaded.migratedFromV2);
    QCOMPARE(loaded.state.version, kSaveVersion);
    QCOMPARE(loaded.state.maxUnlockedLevel, expectedLevel);
    QCOMPARE(loaded.state.balance, state.balance);
    QVERIFY(ownsItem(loaded.state, kLampItemId));
    QVERIFY(isEquipped(loaded.state, kLampItemId));
    QCOMPARE(loaded.state.customText, state.customText);
}

void PersistenceTest::version2BackupIsPreservedBeforeV3Save() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    ProgressState state = richProgress();
    state.maxUnlockedLevel = 3;
    state.finalLevelCompleted = true;
    writeJson(path, QJsonObject{{QStringLiteral("version"), 2},
                                {QStringLiteral("progress"), progressToJson(state)}});

    SaveStore store(path);
    const SaveLoadResult loaded = store.load();
    QVERIFY(loaded.ok);
    QVERIFY(loaded.migratedFromV2);
    QCOMPARE(loaded.state.maxUnlockedLevel, 4);
    QVERIFY(!QFile::exists(store.v2BackupFilePath()));

    QVERIFY(store.save(SaveData{loaded.state, std::nullopt}));
    QVERIFY(QFile::exists(store.v2BackupFilePath()));
    QVERIFY(!QFile::exists(store.backupFilePath()));

    ProgressState changed = loaded.state;
    changed.balance += 10;
    QVERIFY(store.save(SaveData{changed, std::nullopt}));

    QFile backup(store.v2BackupFilePath());
    QVERIFY(backup.open(QIODevice::ReadOnly));
    const QJsonObject backupRoot = QJsonDocument::fromJson(backup.readAll()).object();
    QCOMPARE(backupRoot.value(QStringLiteral("version")).toInt(), 2);
    QCOMPARE(backupRoot.value(QStringLiteral("progress"))
                 .toObject()
                 .value(QStringLiteral("balance"))
                 .toInt(),
             state.balance);

    QFile current(path);
    QVERIFY(current.open(QIODevice::ReadOnly));
    const QJsonObject currentRoot = QJsonDocument::fromJson(current.readAll()).object();
    QCOMPARE(currentRoot.value(QStringLiteral("version")).toInt(), kSaveVersion);
    QCOMPARE(currentRoot.value(QStringLiteral("progress"))
                 .toObject()
                 .value(QStringLiteral("balance"))
                 .toInt(),
             changed.balance);
}

void PersistenceTest::version2ReupgradeBacksUpActiveSnapshot() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    SaveStore store(path);
    ProgressState state = richProgress();
    state.balance = 30;
    QJsonObject legacy{{QStringLiteral("version"), 2},
                       {QStringLiteral("progress"), progressToJson(state)}};
    writeJson(store.v2BackupFilePath(), legacy);

    state.balance = 90;
    const RunSnapshot run = richRun();
    legacy.insert(QStringLiteral("progress"), progressToJson(state));
    legacy.insert(QStringLiteral("run"), runToJson(run));
    writeJson(path, legacy);

    const auto loaded = store.load();
    QVERIFY(loaded.ok && loaded.migratedFromV2 && loaded.run.has_value());
    QCOMPARE(loaded.state.balance, 90);
    QCOMPARE(*loaded.run, run);
    QVERIFY(store.save(SaveData{loaded.state, loaded.run}));
    ++state.balance;
    QVERIFY(store.save(SaveData{state, run}));

    QFile backup(store.v2BackupFilePath());
    QVERIFY(backup.open(QIODevice::ReadOnly));
    QCOMPARE(backup.readAll(), QJsonDocument(legacy).toJson());
}

void PersistenceTest::legacyV1IsMigrated() {
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    writeJson(path, legacyV1Object());

    SaveStore store(path);
    const SaveLoadResult loaded = store.load();
    QVERIFY(loaded.ok);
    QVERIFY(loaded.existed);
    QVERIFY(loaded.migratedFromV1);
    QVERIFY(!loaded.run.has_value());
    QCOMPARE(loaded.state.version, kSaveVersion);
    QCOMPARE(loaded.state.balance, 30);
    QCOMPARE(loaded.state.maxUnlockedLevel, 3);
    // Version 1 could not distinguish "level 3 cleared" from "just unlocked",
    // so migration opens the highest level without paying anything.
    QVERIFY(!loaded.state.finalLevelCompleted);
    QVERIFY(ownsLamp(loaded.state));
    QVERIFY(ownsStar(loaded.state));
    QVERIFY(isEquipped(loaded.state, kLampItemId));
    QVERIFY(isEquipped(loaded.state, kStarItemId));
    QVERIFY(loaded.state.customText.empty());
}

void PersistenceTest::legacyV1IsBackedUpBeforeV2Save() {
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    writeJson(path, legacyV1Object());

    SaveStore store(path);
    const SaveLoadResult loaded = store.load();
    QVERIFY(loaded.ok);
    QVERIFY(loaded.migratedFromV1);

    QVERIFY(!QFile::exists(store.backupFilePath()));
    QVERIFY(store.save(SaveData{loaded.state, std::nullopt}));
    QVERIFY(QFile::exists(store.backupFilePath()));

    // The backup must still be the original v1 payload, even after more saves.
    ProgressState changed = loaded.state;
    changed.balance = 90;
    QVERIFY(store.save(SaveData{changed, std::nullopt}));

    QFile backup(store.backupFilePath());
    QVERIFY(backup.open(QIODevice::ReadOnly));
    const QJsonObject backupRoot = QJsonDocument::fromJson(backup.readAll()).object();
    QCOMPARE(backupRoot.value(QStringLiteral("version")).toInt(), 1);
    QCOMPARE(backupRoot.value(QStringLiteral("balance")).toInt(), 30);

    QFile current(path);
    QVERIFY(current.open(QIODevice::ReadOnly));
    const QJsonObject currentRoot = QJsonDocument::fromJson(current.readAll()).object();
    QCOMPARE(currentRoot.value(QStringLiteral("version")).toInt(), kSaveVersion);
    QCOMPARE(currentRoot.value(QStringLiteral("progress"))
                 .toObject()
                 .value(QStringLiteral("balance"))
                 .toInt(),
             90);
}

void PersistenceTest::failedLegacyBackupPreservesOriginalUntilRetry() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    writeJson(path, legacyV1Object());
    QFile original(path);
    QVERIFY(original.open(QIODevice::ReadOnly));
    const QByteArray originalBytes = original.readAll();
    original.close();

    SaveStore store(path);
    const SaveLoadResult legacy = store.load();
    QVERIFY(legacy.ok);
    QVERIFY(legacy.migratedFromV1);
    const SaveData migrated{legacy.state, std::nullopt};
    const QString backupPath = store.backupFilePath();
    QVERIFY(QDir().mkdir(backupPath));

    QString error;
    QVERIFY(!store.save(migrated, &error));
    QVERIFY(!error.isEmpty());
    QVERIFY(original.open(QIODevice::ReadOnly));
    QCOMPARE(original.readAll(), originalBytes);
    original.close();
    QVERIFY(store.load().migratedFromV1);

    QVERIFY(QDir().rmdir(backupPath));
    QVERIFY2(store.save(migrated, &error), qPrintable(error));
    QFile backup(backupPath);
    QVERIFY(backup.open(QIODevice::ReadOnly));
    QCOMPARE(backup.readAll(), originalBytes);
    const SaveLoadResult current = store.load();
    QVERIFY(current.ok);
    QVERIFY(!current.migratedFromV1);
    QCOMPARE(current.state, legacy.state);
}

void PersistenceTest::corruptedJsonIsRejected() {
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    {
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("this is not json");
    }
    SaveStore store(path);
    const SaveLoadResult loaded = store.load();
    QVERIFY(!loaded.ok);
    QVERIFY(loaded.existed);
    QCOMPARE(loaded.state.balance, 0);
}

void PersistenceTest::unsupportedVersionIsRejected() {
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    QJsonObject object;
    object.insert(QStringLiteral("version"), 99);
    object.insert(QStringLiteral("balance"), 30);
    object.insert(QStringLiteral("maxUnlockedLevel"), 2);
    object.insert(QStringLiteral("ownedItems"), QJsonArray());
    writeJson(path, object);

    SaveStore store(path);
    const SaveLoadResult loaded = store.load();
    QVERIFY(!loaded.ok);
    QVERIFY(loaded.existed);
    QVERIFY(!loaded.error.isEmpty());
}

void PersistenceTest::invalidRunIsDiscardedButProgressSurvives() {
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("progress.json"));

    QJsonObject root;
    root.insert(QStringLiteral("version"), 2);
    root.insert(QStringLiteral("progress"), progressToJson(richProgress()));
    QJsonObject run;
    run.insert(QStringLiteral("level"), 99);  // no such level
    root.insert(QStringLiteral("run"), run);
    writeJson(path, root);

    SaveStore store(path);
    const SaveLoadResult loaded = store.load();
    QVERIFY(loaded.ok);
    QVERIFY(loaded.runDiscarded);
    QVERIFY(!loaded.run.has_value());
    QCOMPARE(loaded.state.balance, 80);
    QVERIFY(isEquipped(loaded.state, kLampItemId));
}

void PersistenceTest::generatedRunRoundTripsInV3() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("nested/progress.json"));
    SaveStore store(path);

    ProgressState state = newProgress();
    state.balance = 125;
    state.maxUnlockedLevel = 10;
    state.ownedItems = {kStarItemId};
    state.equippedItems = {kStarItemId};
    RunSnapshot run;
    run.level = 7;
    run.type = OrderType::Normal;
    run.challenges = ChallengeOptions{true, true};
    run.locked = true;
    run.elapsedMs = 4321;
    run.moves = referenceMoves(7, OrderType::Normal);
    QVERIFY(!run.moves.empty());
    QString error;
    QVERIFY2(store.save(SaveData{state, run}, &error), qPrintable(error));

    QFile file(path);
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QJsonObject root = QJsonDocument::fromJson(file.readAll()).object();
    QCOMPARE(root.value(QStringLiteral("version")).toInt(), kSaveVersion);
    QCOMPARE(root.value(QStringLiteral("generatorVersion")).toInt(),
             kLevelGeneratorVersion);

    const SaveLoadResult loaded = SaveStore(path).load();
    QVERIFY(loaded.ok);
    QCOMPARE(loaded.state, state);
    QVERIFY(loaded.run.has_value());
    QCOMPARE(*loaded.run, run);
}

void PersistenceTest::generatorMismatchOnlyDropsGeneratedRun() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    ProgressState state = newProgress();
    state.balance = 80;
    state.maxUnlockedLevel = 10;
    RunSnapshot generated;
    generated.level = 7;
    generated.type = OrderType::Normal;
    generated.moves = referenceMoves(7, OrderType::Normal);
    QVERIFY(!generated.moves.empty());

    QJsonObject root;
    root.insert(QStringLiteral("version"), kSaveVersion);
    root.insert(QStringLiteral("generatorVersion"), kLevelGeneratorVersion + 1);
    root.insert(QStringLiteral("progress"), progressToJson(state));
    root.insert(QStringLiteral("run"), runToJson(generated));
    writeJson(path, root);

    const SaveLoadResult discarded = SaveStore(path).load();
    QVERIFY(discarded.ok);
    QVERIFY(discarded.runDiscarded);
    QVERIFY(!discarded.run.has_value());
    QCOMPARE(discarded.state.balance, 80);
    QCOMPARE(discarded.state.maxUnlockedLevel, 10);

    RunSnapshot fixed;
    fixed.level = 2;
    fixed.type = OrderType::Normal;
    fixed.moves = {MoveRecord{1, 3}};
    root.insert(QStringLiteral("run"), runToJson(fixed));
    writeJson(path, root);
    const SaveLoadResult retained = SaveStore(path).load();
    QVERIFY(retained.ok);
    QVERIFY(!retained.runDiscarded);
    QVERIFY(retained.run.has_value());
    QCOMPARE(retained.run->level, 2);
}

void PersistenceTest::failedSaveLeavesPreviousFileIntact() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    SaveStore store(path);
    ProgressState first = newProgress();
    first.balance = 30;
    QVERIFY(store.save(SaveData{first, richRun()}));

    store.setWriteFailureForTesting(true);
    ProgressState second = first;
    second.balance = 60;
    QString error;
    QVERIFY(!store.save(SaveData{second, std::nullopt}, &error));
    QVERIFY(!error.isEmpty());

    SaveStore reader(path);
    const SaveLoadResult loaded = reader.load();
    QVERIFY(loaded.ok);
    QCOMPARE(loaded.state.balance, 30);
    QVERIFY(loaded.run.has_value());  // the failed write kept the run too
}

void PersistenceTest::retryAfterFailureSucceeds() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    SaveStore store(path);
    store.setWriteFailureForTesting(true);

    ProgressState state = newProgress();
    state.balance = 30;
    state.ownedItems = {kLampItemId};
    state.equippedItems = {kLampItemId};
    QString error;
    QVERIFY(!store.save(SaveData{state, richRun()}, &error));
    QVERIFY(!QFile::exists(path));

    store.setWriteFailureForTesting(false);
    QVERIFY2(store.save(SaveData{state, richRun()}, &error), qPrintable(error));
    const SaveLoadResult loaded = SaveStore(path).load();
    QVERIFY(loaded.ok);
    QCOMPARE(loaded.state.balance, 30);
    QVERIFY(ownsLamp(loaded.state));
    QVERIFY(loaded.run.has_value());
    QCOMPARE(loaded.run->elapsedMs, 1234);
}

void PersistenceTest::defaultPathIsBesideExecutable() {
    const QDir executableDirectory(QCoreApplication::applicationDirPath());
    QCOMPARE(SaveStore::defaultFilePath(),
             executableDirectory.filePath(QStringLiteral("fireworks-save/progress.json")));
}

QTEST_GUILESS_MAIN(PersistenceTest)

#include "test_persistence.moc"
