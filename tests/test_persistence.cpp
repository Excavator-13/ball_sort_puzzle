#include "persistence/SaveStore.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QtTest>

using namespace fireworks;

class PersistenceTest : public QObject {
    Q_OBJECT

private slots:
    void missingFileStartsFresh();
    void saveAndLoadRoundTrip();
    void savedJsonIsVersioned();
    void corruptedJsonIsRejected();
    void unsupportedVersionIsRejected();
    void failedSaveLeavesPreviousFileIntact();
    void retryAfterFailureSucceeds();
    void defaultPathIsUsable();
};

void PersistenceTest::missingFileStartsFresh() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    SaveStore store(dir.filePath(QStringLiteral("save/progress.json")));
    const SaveLoadResult loaded = store.load();
    QVERIFY(loaded.ok);
    QVERIFY(!loaded.existed);
    QVERIFY(loaded.usedFreshState());
    QCOMPARE(loaded.state.balance, 0);
    QCOMPARE(loaded.state.maxUnlockedLevel, 1);
}

void PersistenceTest::saveAndLoadRoundTrip() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("nested/progress.json"));
    SaveStore store(path);

    ProgressState state = newProgress();
    state.balance = 40;
    state.maxUnlockedLevel = 3;
    state.ownedItems = {kLampItemId};
    QString error;
    QVERIFY2(store.save(state, &error), qPrintable(error));
    QVERIFY(QFile::exists(path));

    SaveStore reader(path);
    const SaveLoadResult loaded = reader.load();
    QVERIFY(loaded.ok);
    QVERIFY(loaded.existed);
    QCOMPARE(loaded.state, state);
}

void PersistenceTest::savedJsonIsVersioned() {
    QTemporaryDir dir;
    SaveStore store(dir.filePath(QStringLiteral("progress.json")));
    ProgressState state = newProgress();
    state.balance = 30;
    state.ownedItems = {kStarItemId};
    state.maxUnlockedLevel = 2;
    QVERIFY(store.save(state));

    QFile file(store.filePath());
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QJsonObject object = QJsonDocument::fromJson(file.readAll()).object();
    QCOMPARE(object.value(QStringLiteral("version")).toInt(), kSaveVersion);
    QCOMPARE(object.value(QStringLiteral("balance")).toInt(), 30);
    QCOMPARE(object.value(QStringLiteral("maxUnlockedLevel")).toInt(), 2);
    QCOMPARE(object.value(QStringLiteral("ownedItems")).toArray().size(), 1);
    QCOMPARE(object.value(QStringLiteral("ownedItems")).toArray().at(0).toString(),
             QString::fromLatin1(kStarItemId));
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
    {
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(QJsonDocument(object).toJson());
    }
    SaveStore store(path);
    const SaveLoadResult loaded = store.load();
    QVERIFY(!loaded.ok);
    QVERIFY(loaded.existed);
    QVERIFY(!loaded.error.isEmpty());
}

void PersistenceTest::failedSaveLeavesPreviousFileIntact() {
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    SaveStore store(path);
    ProgressState first = newProgress();
    first.balance = 30;
    QVERIFY(store.save(first));

    store.setWriteFailureForTesting(true);
    ProgressState second = first;
    second.balance = 60;
    QString error;
    QVERIFY(!store.save(second, &error));
    QVERIFY(!error.isEmpty());

    SaveStore reader(path);
    const SaveLoadResult loaded = reader.load();
    QVERIFY(loaded.ok);
    QCOMPARE(loaded.state.balance, 30);
}

void PersistenceTest::retryAfterFailureSucceeds() {
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    SaveStore store(path);
    store.setWriteFailureForTesting(true);

    ProgressState state = newProgress();
    state.balance = 30;
    state.ownedItems = {kLampItemId};
    QString error;
    QVERIFY(!store.save(state, &error));
    QVERIFY(!QFile::exists(path));

    store.setWriteFailureForTesting(false);
    QVERIFY2(store.save(state, &error), qPrintable(error));
    const SaveLoadResult loaded = SaveStore(path).load();
    QVERIFY(loaded.ok);
    QCOMPARE(loaded.state.balance, 30);
    QVERIFY(ownsLamp(loaded.state));
}

void PersistenceTest::defaultPathIsUsable() {
    const QString path = SaveStore::defaultFilePath();
    QVERIFY(!path.isEmpty());
    QVERIFY(path.endsWith(QStringLiteral("progress.json")));
}

QTEST_GUILESS_MAIN(PersistenceTest)

#include "test_persistence.moc"
