#include "core/RecoveryStore.h"

#include "core/PerformanceBudget.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QUuid>

#include <algorithm>

namespace {

void setError(QString *destination, const QString &message)
{
    if (destination != nullptr) {
        *destination = message;
    }
}

std::optional<inkstill::RecoveryRecord> decodeRecord(
    const QByteArray &bytes,
    QString *errorMessage)
{
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(bytes, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        setError(errorMessage, QStringLiteral("The recovery journal is not valid JSON."));
        return std::nullopt;
    }

    const QJsonObject object = document.object();
    if (object.value(QStringLiteral("schemaVersion")).toInt() != 1
        || !object.value(QStringLiteral("id")).isString()
        || !object.value(QStringLiteral("filePath")).isString()
        || !object.value(QStringLiteral("text")).isString()
        || !object.value(QStringLiteral("lineEnding")).isString()
        || !object.value(QStringLiteral("utf8Bom")).isBool()
        || !object.value(QStringLiteral("updatedAt")).isString()) {
        setError(errorMessage, QStringLiteral("The recovery journal has an invalid schema."));
        return std::nullopt;
    }

    const QString lineEnding = object.value(QStringLiteral("lineEnding")).toString();
    const QDateTime updatedAt = QDateTime::fromString(
        object.value(QStringLiteral("updatedAt")).toString(),
        Qt::ISODateWithMs);
    if ((lineEnding != QStringLiteral("lf") && lineEnding != QStringLiteral("crlf"))
        || !updatedAt.isValid()) {
        setError(errorMessage, QStringLiteral("The recovery journal contains invalid metadata."));
        return std::nullopt;
    }

    return inkstill::RecoveryRecord{
        .id = object.value(QStringLiteral("id")).toString(),
        .filePath = object.value(QStringLiteral("filePath")).toString(),
        .text = object.value(QStringLiteral("text")).toString(),
        .format = {
            .lineEnding = lineEnding == QStringLiteral("crlf")
                ? inkstill::LineEnding::CrLf
                : inkstill::LineEnding::Lf,
            .utf8Bom = object.value(QStringLiteral("utf8Bom")).toBool(),
            .mixedLineEndings = object.value(QStringLiteral("mixedLineEndings")).toBool(),
        },
        .updatedAt = updatedAt,
    };
}

} // namespace

namespace inkstill {

RecoveryStore::RecoveryStore(QString directory)
    : m_directory(std::move(directory))
{
}

QString RecoveryStore::directory() const
{
    return m_directory;
}

bool RecoveryStore::write(const RecoveryRecord &record, QString *errorMessage) const
{
    if (!isValidId(record.id)) {
        setError(errorMessage, QStringLiteral("The recovery identifier is invalid."));
        return false;
    }

    const QByteArray utf8Text = record.text.toUtf8();
    if (utf8Text.size() > static_cast<qsizetype>(performance::maximumDocumentBytes)) {
        setError(errorMessage, QStringLiteral("The recovery content exceeds the safety limit."));
        return false;
    }

    QDir directory;
    if (!directory.mkpath(m_directory)) {
        setError(errorMessage, QStringLiteral("The recovery directory could not be created."));
        return false;
    }

    const QJsonObject object{
        {QStringLiteral("schemaVersion"), 1},
        {QStringLiteral("id"), record.id},
        {QStringLiteral("filePath"), record.filePath},
        {QStringLiteral("text"), record.text},
        {
            QStringLiteral("lineEnding"),
            record.format.lineEnding == LineEnding::CrLf
                ? QStringLiteral("crlf")
                : QStringLiteral("lf"),
        },
        {QStringLiteral("utf8Bom"), record.format.utf8Bom},
        {QStringLiteral("mixedLineEndings"), record.format.mixedLineEndings},
        {
            QStringLiteral("updatedAt"),
            record.updatedAt.toUTC().toString(Qt::ISODateWithMs),
        },
    };

    QSaveFile file(pathForId(record.id));
    file.setDirectWriteFallback(false);
    if (!file.open(QIODevice::WriteOnly)) {
        setError(errorMessage, file.errorString());
        return false;
    }

    const QByteArray payload = QJsonDocument(object).toJson(QJsonDocument::Compact);
    if (file.write(payload) != payload.size()) {
        setError(errorMessage, file.errorString());
        file.cancelWriting();
        return false;
    }
    if (!file.commit()) {
        setError(errorMessage, file.errorString());
        return false;
    }
    return true;
}

std::optional<RecoveryRecord> RecoveryStore::read(
    const QString &id,
    QString *errorMessage) const
{
    if (!isValidId(id)) {
        setError(errorMessage, QStringLiteral("The recovery identifier is invalid."));
        return std::nullopt;
    }

    QFile file(pathForId(id));
    if (!file.open(QIODevice::ReadOnly)) {
        setError(errorMessage, file.errorString());
        return std::nullopt;
    }

    const auto record = decodeRecord(file.readAll(), errorMessage);
    if (record.has_value() && record->id != id) {
        setError(errorMessage, QStringLiteral("The recovery identifier does not match its file."));
        return std::nullopt;
    }
    return record;
}

std::vector<RecoveryRecord> RecoveryStore::list() const
{
    std::vector<RecoveryRecord> records;
    const QDir directory(m_directory);
    const QStringList files = directory.entryList(
        {QStringLiteral("*.json")},
        QDir::Files | QDir::Readable,
        QDir::Name);
    records.reserve(static_cast<std::size_t>(files.size()));

    for (const QString &fileName : files) {
        const QString id = QFileInfo(fileName).completeBaseName();
        if (const auto record = read(id); record.has_value()) {
            records.push_back(*record);
        }
    }

    std::sort(records.begin(), records.end(), [](const auto &left, const auto &right) {
        return left.updatedAt > right.updatedAt;
    });
    return records;
}

bool RecoveryStore::discard(const QString &id, QString *errorMessage) const
{
    if (!isValidId(id)) {
        setError(errorMessage, QStringLiteral("The recovery identifier is invalid."));
        return false;
    }

    const QString path = pathForId(id);
    if (!QFile::exists(path)) {
        return true;
    }
    if (!QFile::remove(path)) {
        setError(errorMessage, QStringLiteral("The recovery journal could not be removed."));
        return false;
    }
    return true;
}

bool RecoveryStore::isValidId(const QString &id)
{
    const QUuid uuid(id);
    return !uuid.isNull() && uuid.toString(QUuid::WithoutBraces) == id;
}

QString RecoveryStore::pathForId(const QString &id) const
{
    return QDir(m_directory).filePath(id + QStringLiteral(".json"));
}

} // namespace inkstill
