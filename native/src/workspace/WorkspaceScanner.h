#pragma once

#include <QString>
#include <QVector>

namespace inkstill {

struct WorkspaceFile
{
    QString name;
    QString relativePath;
    QString absolutePath;
};

struct WorkspaceScanResult
{
    QVector<WorkspaceFile> files;
    bool truncated = false;
    QString error;
};

class WorkspaceScanner
{
public:
    static constexpr qsizetype maximumFiles = 25'000;

    [[nodiscard]] static WorkspaceScanResult scan(const QString &rootPath);
};

} // namespace inkstill
