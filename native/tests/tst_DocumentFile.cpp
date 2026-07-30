#include "core/DocumentFile.h"

#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

class DocumentFileTest final : public QObject
{
    Q_OBJECT

private slots:
    void loadsUtf8BomAndNormalizesCrLf();
    void preservesCrLfAndBomWhenSaving();
    void reportsMixedLineEndings();
    void rejectsInvalidUtf8();
    void rejectsMissingFiles();
};

void DocumentFileTest::loadsUtf8BomAndNormalizesCrLf()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("document.md"));

    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write("\xEF\xBB\xBF# Heading\r\n\r\nBody\r\n"), 22);
    file.close();

    QString error;
    const auto document = inkstill::DocumentFile::load(path, &error);
    QVERIFY2(document.has_value(), qPrintable(error));
    QCOMPARE(document->text, QStringLiteral("# Heading\n\nBody\n"));
    QVERIFY(document->format.utf8Bom);
    QCOMPARE(document->format.lineEnding, inkstill::LineEnding::CrLf);
    QVERIFY(!document->format.mixedLineEndings);
}

void DocumentFileTest::preservesCrLfAndBomWhenSaving()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("document.md"));
    const inkstill::DocumentFormat format{
        .lineEnding = inkstill::LineEnding::CrLf,
        .utf8Bom = true,
        .mixedLineEndings = false,
    };

    QString error;
    QVERIFY2(
        inkstill::DocumentFile::saveAtomic(
            path,
            QStringLiteral("# Heading\n\nBody\n"),
            format,
            &error),
        qPrintable(error));

    QFile file(path);
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QByteArray bytes = file.readAll();
    QVERIFY(bytes.startsWith("\xEF\xBB\xBF"));
    QCOMPARE(bytes.mid(3), QByteArray("# Heading\r\n\r\nBody\r\n"));
}

void DocumentFileTest::reportsMixedLineEndings()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("mixed.md"));

    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    QVERIFY(file.write("first\r\nsecond\nthird\r") > 0);
    file.close();

    const auto document = inkstill::DocumentFile::load(path);
    QVERIFY(document.has_value());
    QVERIFY(document->format.mixedLineEndings);
    QCOMPARE(document->text, QStringLiteral("first\nsecond\nthird\n"));
}

void DocumentFileTest::rejectsInvalidUtf8()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("invalid.md"));

    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    QByteArray invalidUtf8;
    invalidUtf8.append(static_cast<char>(0xC3));
    invalidUtf8.append(static_cast<char>(0x28));
    QCOMPARE(file.write(invalidUtf8), invalidUtf8.size());
    file.close();

    QString error;
    const auto document = inkstill::DocumentFile::load(path, &error);
    QVERIFY(!document.has_value());
    QVERIFY(error.contains(QStringLiteral("UTF-8")));
}

void DocumentFileTest::rejectsMissingFiles()
{
    QString error;
    const auto document = inkstill::DocumentFile::load(
        QStringLiteral("this-file-does-not-exist.md"),
        &error);
    QVERIFY(!document.has_value());
    QVERIFY(!error.isEmpty());
}

QTEST_APPLESS_MAIN(DocumentFileTest)

#include "tst_DocumentFile.moc"
