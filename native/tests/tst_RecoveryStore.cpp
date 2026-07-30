#include "core/RecoveryStore.h"

#include <QTemporaryDir>
#include <QtTest>
#include <QUuid>

class RecoveryStoreTest final : public QObject
{
    Q_OBJECT

private slots:
    void writesReadsListsAndDiscards();
    void rejectsUnsafeIdentifiers();
};

void RecoveryStoreTest::writesReadsListsAndDiscards()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const inkstill::RecoveryStore store(directory.filePath(QStringLiteral("recovery")));
    const QString id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    const inkstill::RecoveryRecord record{
        .id = id,
        .filePath = QStringLiteral("C:/Notes/example.md"),
        .text = QStringLiteral("# Unsaved\n\nImportant text."),
        .format = {
            .lineEnding = inkstill::LineEnding::CrLf,
            .utf8Bom = true,
            .mixedLineEndings = false,
        },
        .updatedAt = QDateTime::currentDateTimeUtc(),
    };

    QString error;
    QVERIFY2(store.write(record, &error), qPrintable(error));
    const auto restored = store.read(id, &error);
    QVERIFY2(restored.has_value(), qPrintable(error));
    QCOMPARE(restored->text, record.text);
    QCOMPARE(restored->filePath, record.filePath);
    QCOMPARE(restored->format.lineEnding, inkstill::LineEnding::CrLf);
    QVERIFY(restored->format.utf8Bom);

    const auto records = store.list();
    QCOMPARE(records.size(), std::size_t{1});
    QCOMPARE(records.front().id, id);

    QVERIFY2(store.discard(id, &error), qPrintable(error));
    QVERIFY(store.list().empty());
}

void RecoveryStoreTest::rejectsUnsafeIdentifiers()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const inkstill::RecoveryStore store(directory.path());
    const inkstill::RecoveryRecord record{
        .id = QStringLiteral("../escape"),
        .filePath = QString(),
        .text = QStringLiteral("unsafe"),
        .format = {},
        .updatedAt = QDateTime::currentDateTimeUtc(),
    };

    QString error;
    QVERIFY(!store.write(record, &error));
    QVERIFY(!error.isEmpty());
}

QTEST_APPLESS_MAIN(RecoveryStoreTest)

#include "tst_RecoveryStore.moc"
