#include "workspace/WorkspaceScanner.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>

namespace {

void writeFile(const QString &path)
{
    QFile file(path);
    QVERIFY2(file.open(QIODevice::WriteOnly), qPrintable(file.errorString()));
    QCOMPARE(file.write("# Test\n"), 7);
}

} // namespace

class WorkspaceScannerTest : public QObject
{
    Q_OBJECT

private slots:
    void findsMarkdownAndTextFiles();
    void ignoresGeneratedAndNonMarkdownFiles();
    void rejectsMissingFolder();
};

void WorkspaceScannerTest::findsMarkdownAndTextFiles()
{
    QTemporaryDir temporary;
    QVERIFY(temporary.isValid());
    QDir root(temporary.path());
    QVERIFY(root.mkpath(QStringLiteral("notes/nested")));
    writeFile(root.filePath(QStringLiteral("README.md")));
    writeFile(root.filePath(QStringLiteral("notes/nested/idea.markdown")));
    writeFile(root.filePath(QStringLiteral("notes/todo.txt")));

    const inkstill::WorkspaceScanResult result =
        inkstill::WorkspaceScanner::scan(temporary.path());

    QVERIFY(result.error.isEmpty());
    QCOMPARE(result.files.size(), 3);
    const auto readme = std::find_if(
        result.files.cbegin(),
        result.files.cend(),
        [](const inkstill::WorkspaceFile &file) {
            return file.name == QStringLiteral("README.md");
        });
    QVERIFY(readme != result.files.cend());
}

void WorkspaceScannerTest::ignoresGeneratedAndNonMarkdownFiles()
{
    QTemporaryDir temporary;
    QVERIFY(temporary.isValid());
    QDir root(temporary.path());
    QVERIFY(root.mkpath(QStringLiteral("node_modules/package")));
    writeFile(root.filePath(QStringLiteral("node_modules/package/README.md")));
    writeFile(root.filePath(QStringLiteral("image.png")));
    writeFile(root.filePath(QStringLiteral("visible.mkd")));

    const inkstill::WorkspaceScanResult result =
        inkstill::WorkspaceScanner::scan(temporary.path());

    QCOMPARE(result.files.size(), 1);
    QCOMPARE(result.files.first().name, QStringLiteral("visible.mkd"));
}

void WorkspaceScannerTest::rejectsMissingFolder()
{
    const inkstill::WorkspaceScanResult result =
        inkstill::WorkspaceScanner::scan(QStringLiteral("Z:/inkstill-folder-that-does-not-exist"));
    QVERIFY(!result.error.isEmpty());
}

QTEST_MAIN(WorkspaceScannerTest)
#include "tst_WorkspaceScanner.moc"
