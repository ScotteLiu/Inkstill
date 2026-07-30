#include "core/DocumentFile.h"

#include "core/PerformanceBudget.h"

#include <QFile>
#include <QSaveFile>
#include <QStringDecoder>

namespace {

constexpr char utf8Bom[] = "\xEF\xBB\xBF";

void setError(QString *destination, const QString &message)
{
    if (destination != nullptr) {
        *destination = message;
    }
}

inkstill::DocumentFormat detectFormat(const QByteArray &bytes)
{
    inkstill::DocumentFormat format;
    format.utf8Bom = bytes.startsWith(utf8Bom);

    const bool hasCrLf = bytes.contains("\r\n");
    QByteArray withoutCrLf = bytes;
    withoutCrLf.replace("\r\n", "");
    const bool hasBareLf = withoutCrLf.contains('\n');
    const bool hasBareCr = withoutCrLf.contains('\r');

    format.lineEnding = hasCrLf ? inkstill::LineEnding::CrLf : inkstill::LineEnding::Lf;
    format.mixedLineEndings = (hasCrLf && (hasBareLf || hasBareCr))
        || (!hasCrLf && hasBareLf && hasBareCr);
    return format;
}

} // namespace

namespace inkstill {

std::optional<LoadedDocument> DocumentFile::load(
    const QString &path,
    QString *errorMessage)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        setError(errorMessage, file.errorString());
        return std::nullopt;
    }

    if (file.size() > static_cast<qint64>(performance::maximumDocumentBytes)) {
        setError(
            errorMessage,
            QStringLiteral("The document exceeds the %1 MB safety limit.")
                .arg(performance::maximumDocumentBytes / (1024U * 1024U)));
        return std::nullopt;
    }

    QByteArray bytes = file.readAll();
    if (file.error() != QFileDevice::NoError) {
        setError(errorMessage, file.errorString());
        return std::nullopt;
    }

    const DocumentFormat format = detectFormat(bytes);
    if (format.utf8Bom) {
        bytes.remove(0, 3);
    }

    QStringDecoder decoder(QStringDecoder::Utf8);
    const QString decoded = decoder.decode(bytes);
    if (decoder.hasError()) {
        setError(errorMessage, QStringLiteral("The document is not valid UTF-8."));
        return std::nullopt;
    }

    return LoadedDocument{
        .path = path,
        .text = normalizeToLf(decoded),
        .format = format,
    };
}

bool DocumentFile::saveAtomic(
    const QString &path,
    const QString &text,
    const DocumentFormat &format,
    QString *errorMessage)
{
    QString output = normalizeToLf(text);
    if (format.lineEnding == LineEnding::CrLf) {
        output.replace(QStringLiteral("\n"), QStringLiteral("\r\n"));
    }

    QByteArray bytes = output.toUtf8();
    if (format.utf8Bom) {
        bytes.prepend(utf8Bom, 3);
    }

    QSaveFile file(path);
    file.setDirectWriteFallback(false);
    if (!file.open(QIODevice::WriteOnly)) {
        setError(errorMessage, file.errorString());
        return false;
    }

    if (file.write(bytes) != bytes.size()) {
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

QString DocumentFile::normalizeToLf(const QString &text)
{
    QString normalized = text;
    normalized.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
    normalized.replace(QChar('\r'), QChar('\n'));
    return normalized;
}

} // namespace inkstill
