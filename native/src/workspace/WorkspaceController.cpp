#include "workspace/WorkspaceController.h"

#include <QFileInfo>
#include <QFutureWatcher>
#include <QtConcurrentRun>

namespace inkstill {

WorkspaceController::WorkspaceController(QObject *parent)
    : QObject(parent)
{
}

WorkspaceFileModel *WorkspaceController::fileModel()
{
    return &m_fileModel;
}

QString WorkspaceController::workspacePath() const
{
    return m_workspacePath;
}

QString WorkspaceController::workspaceName() const
{
    return m_workspacePath.isEmpty()
        ? QStringLiteral("No folder open")
        : QFileInfo(m_workspacePath).fileName();
}

bool WorkspaceController::scanning() const
{
    return m_scanning;
}

int WorkspaceController::fileCount() const
{
    return m_fileModel.totalCount();
}

QString WorkspaceController::statusMessage() const
{
    return m_statusMessage;
}

void WorkspaceController::openFolder(const QUrl &folderUrl)
{
    if (!folderUrl.isLocalFile()) {
        setStatusMessage(QStringLiteral("Choose a local folder."));
        return;
    }

    const QFileInfo folder(folderUrl.toLocalFile());
    if (!folder.exists() || !folder.isDir()) {
        setStatusMessage(QStringLiteral("The workspace folder does not exist."));
        return;
    }

    m_workspacePath = folder.canonicalFilePath();
    ++m_scanGeneration;
    const quint64 generation = m_scanGeneration;
    emit workspaceChanged();
    setScanning(true);
    setStatusMessage(QStringLiteral("Scanning workspace…"));

    auto *watcher = new QFutureWatcher<WorkspaceScanResult>(this);
    connect(watcher, &QFutureWatcher<WorkspaceScanResult>::finished, this, [this, watcher, generation] {
        const WorkspaceScanResult result = watcher->result();
        watcher->deleteLater();
        if (generation != m_scanGeneration) {
            return;
        }

        m_fileModel.setFiles(result.files);
        emit fileCountChanged();
        setScanning(false);
        if (!result.error.isEmpty()) {
            setStatusMessage(result.error);
        } else if (result.truncated) {
            setStatusMessage(
                QStringLiteral("Showing the first %1 Markdown files.")
                    .arg(WorkspaceScanner::maximumFiles));
        } else {
            setStatusMessage(QStringLiteral("%1 Markdown files").arg(result.files.size()));
        }
    });
    watcher->setFuture(QtConcurrent::run([path = m_workspacePath] {
        return WorkspaceScanner::scan(path);
    }));
}

void WorkspaceController::setFilter(const QString &filter)
{
    m_fileModel.setFilter(filter);
}

void WorkspaceController::setScanning(bool scanning)
{
    if (m_scanning == scanning) {
        return;
    }
    m_scanning = scanning;
    emit scanningChanged();
}

void WorkspaceController::setStatusMessage(const QString &message)
{
    if (m_statusMessage == message) {
        return;
    }
    m_statusMessage = message;
    emit statusMessageChanged();
}

} // namespace inkstill
