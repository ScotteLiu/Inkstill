#include "workspace/WorkspaceScanner.h"

#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QSet>

#include <algorithm>

namespace inkstill {
namespace {

const QSet<QString> ignoredDirectories{
    QStringLiteral(".git"),
    QStringLiteral(".hg"),
    QStringLiteral(".svn"),
    QStringLiteral("node_modules"),
    QStringLiteral("build"),
    QStringLiteral("dist"),
};

bool isMarkdownFile(const QFileInfo &file)
{
    static const QSet<QString> extensions{
        QStringLiteral("md"),
        QStringLiteral("markdown"),
        QStringLiteral("mdown"),
        QStringLiteral("mkd"),
        QStringLiteral("txt"),
    };
    return extensions.contains(file.suffix().toLower());
}

bool hasIgnoredDirectory(const QString &relativePath)
{
    QString normalized = relativePath;
    normalized.replace(u'\\', u'/');
    const QStringList parts = normalized.split(u'/', Qt::SkipEmptyParts);
    return std::any_of(parts.cbegin(), parts.cend(), [](const QString &part) {
        return ignoredDirectories.contains(part);
    });
}

} // namespace

WorkspaceScanResult WorkspaceScanner::scan(const QString &rootPath)
{
    WorkspaceScanResult result;
    const QFileInfo rootInfo(rootPath);
    if (!rootInfo.exists() || !rootInfo.isDir()) {
        result.error = QStringLiteral("The workspace folder does not exist.");
        return result;
    }

    const QDir root(rootInfo.canonicalFilePath());
    QDirIterator iterator(
        root.absolutePath(),
        QDir::Files | QDir::Readable | QDir::NoSymLinks,
        QDirIterator::Subdirectories);

    while (iterator.hasNext()) {
        iterator.next();
        const QFileInfo file = iterator.fileInfo();
        const QString relativePath = root.relativeFilePath(file.absoluteFilePath());
        if (hasIgnoredDirectory(relativePath) || !isMarkdownFile(file)) {
            continue;
        }
        if (result.files.size() >= maximumFiles) {
            result.truncated = true;
            break;
        }
        result.files.append({
            .name = file.fileName(),
            .relativePath = QDir::toNativeSeparators(relativePath),
            .absolutePath = file.absoluteFilePath(),
        });
    }

    std::sort(result.files.begin(), result.files.end(), [](const auto &left, const auto &right) {
        return left.relativePath.compare(right.relativePath, Qt::CaseInsensitive) < 0;
    });
    return result;
}

} // namespace inkstill
