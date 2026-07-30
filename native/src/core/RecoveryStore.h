#pragma once

#include "core/DocumentFile.h"

#include <QDateTime>
#include <QString>

#include <optional>
#include <vector>

namespace inkstill {

struct RecoveryRecord {
    QString id;
    QString filePath;
    QString text;
    DocumentFormat format;
    QDateTime updatedAt;
};

class RecoveryStore final
{
public:
    explicit RecoveryStore(QString directory);

    [[nodiscard]] QString directory() const;
    [[nodiscard]] bool write(
        const RecoveryRecord &record,
        QString *errorMessage = nullptr) const;
    [[nodiscard]] std::optional<RecoveryRecord> read(
        const QString &id,
        QString *errorMessage = nullptr) const;
    [[nodiscard]] std::vector<RecoveryRecord> list() const;
    [[nodiscard]] bool discard(
        const QString &id,
        QString *errorMessage = nullptr) const;

private:
    [[nodiscard]] static bool isValidId(const QString &id);
    [[nodiscard]] QString pathForId(const QString &id) const;

    QString m_directory;
};

} // namespace inkstill
