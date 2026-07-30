#pragma once

#include <QString>

#include <optional>

namespace inkstill {

enum class LineEnding {
    Lf,
    CrLf,
};

struct DocumentFormat {
    LineEnding lineEnding = LineEnding::Lf;
    bool utf8Bom = false;
    bool mixedLineEndings = false;
};

struct LoadedDocument {
    QString path;
    QString text;
    DocumentFormat format;
};

class DocumentFile final
{
public:
    [[nodiscard]] static std::optional<LoadedDocument> load(
        const QString &path,
        QString *errorMessage = nullptr);

    [[nodiscard]] static bool saveAtomic(
        const QString &path,
        const QString &text,
        const DocumentFormat &format,
        QString *errorMessage = nullptr);

private:
    [[nodiscard]] static QString normalizeToLf(const QString &text);
};

} // namespace inkstill
