#pragma once

#include "workspace/WorkspaceFileModel.h"

#include <QObject>
#include <QUrl>
#include <QtQmlIntegration/qqmlintegration.h>

namespace inkstill {

class WorkspaceController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(inkstill::WorkspaceFileModel *fileModel READ fileModel CONSTANT)
    Q_PROPERTY(QString workspacePath READ workspacePath NOTIFY workspaceChanged)
    Q_PROPERTY(QString workspaceName READ workspaceName NOTIFY workspaceChanged)
    Q_PROPERTY(bool scanning READ scanning NOTIFY scanningChanged)
    Q_PROPERTY(int fileCount READ fileCount NOTIFY fileCountChanged)
    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusMessageChanged)

public:
    explicit WorkspaceController(QObject *parent = nullptr);

    [[nodiscard]] WorkspaceFileModel *fileModel();
    [[nodiscard]] QString workspacePath() const;
    [[nodiscard]] QString workspaceName() const;
    [[nodiscard]] bool scanning() const;
    [[nodiscard]] int fileCount() const;
    [[nodiscard]] QString statusMessage() const;

    Q_INVOKABLE void openFolder(const QUrl &folderUrl);
    Q_INVOKABLE void setFilter(const QString &filter);

signals:
    void workspaceChanged();
    void scanningChanged();
    void fileCountChanged();
    void statusMessageChanged();

private:
    void setScanning(bool scanning);
    void setStatusMessage(const QString &message);

    WorkspaceFileModel m_fileModel;
    QString m_workspacePath;
    QString m_statusMessage;
    bool m_scanning = false;
    quint64 m_scanGeneration = 0;
};

} // namespace inkstill
