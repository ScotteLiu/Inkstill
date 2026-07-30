#pragma once

#include "workspace/WorkspaceScanner.h"

#include <QAbstractListModel>
#include <QtQmlIntegration/qqmlintegration.h>

namespace inkstill {

class WorkspaceFileModel : public QAbstractListModel
{
    Q_OBJECT
    QML_NAMED_ELEMENT(WorkspaceFileModel)
    QML_UNCREATABLE("WorkspaceFileModel is owned by WorkspaceController")

public:
    enum Role {
        NameRole = Qt::UserRole + 1,
        RelativePathRole,
        AbsolutePathRole,
        FileUrlRole,
    };
    Q_ENUM(Role)

    explicit WorkspaceFileModel(QObject *parent = nullptr);

    [[nodiscard]] int rowCount(const QModelIndex &parent = {}) const override;
    [[nodiscard]] QVariant data(const QModelIndex &index, int role) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

    void setFiles(QVector<WorkspaceFile> files);
    void setFilter(const QString &filter);
    [[nodiscard]] int totalCount() const;

private:
    void rebuildVisibleRows();

    QVector<WorkspaceFile> m_files;
    QVector<int> m_visibleRows;
    QString m_filter;
};

} // namespace inkstill
