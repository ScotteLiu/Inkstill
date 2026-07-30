#include "workspace/WorkspaceFileModel.h"

#include <QUrl>

#include <utility>

namespace inkstill {

WorkspaceFileModel::WorkspaceFileModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int WorkspaceFileModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_visibleRows.size();
}

QVariant WorkspaceFileModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_visibleRows.size()) {
        return {};
    }

    const WorkspaceFile &file = m_files.at(m_visibleRows.at(index.row()));
    switch (role) {
    case NameRole:
        return file.name;
    case RelativePathRole:
        return file.relativePath;
    case AbsolutePathRole:
        return file.absolutePath;
    case FileUrlRole:
        return QUrl::fromLocalFile(file.absolutePath);
    default:
        return {};
    }
}

QHash<int, QByteArray> WorkspaceFileModel::roleNames() const
{
    return {
        {NameRole, "name"},
        {RelativePathRole, "relativePath"},
        {AbsolutePathRole, "absolutePath"},
        {FileUrlRole, "fileUrl"},
    };
}

void WorkspaceFileModel::setFiles(QVector<WorkspaceFile> files)
{
    beginResetModel();
    m_files = std::move(files);
    m_visibleRows.clear();
    const QString needle = m_filter.trimmed();
    for (int row = 0; row < m_files.size(); ++row) {
        if (needle.isEmpty()
            || m_files.at(row).relativePath.contains(needle, Qt::CaseInsensitive)) {
            m_visibleRows.append(row);
        }
    }
    endResetModel();
}

void WorkspaceFileModel::setFilter(const QString &filter)
{
    if (m_filter == filter) {
        return;
    }
    m_filter = filter;
    rebuildVisibleRows();
}

int WorkspaceFileModel::totalCount() const
{
    return m_files.size();
}

void WorkspaceFileModel::rebuildVisibleRows()
{
    beginResetModel();
    m_visibleRows.clear();
    const QString needle = m_filter.trimmed();
    for (int row = 0; row < m_files.size(); ++row) {
        if (needle.isEmpty()
            || m_files.at(row).relativePath.contains(needle, Qt::CaseInsensitive)) {
            m_visibleRows.append(row);
        }
    }
    endResetModel();
}

} // namespace inkstill
