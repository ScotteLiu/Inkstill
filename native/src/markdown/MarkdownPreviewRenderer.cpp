#include "markdown/MarkdownPreviewRenderer.h"

#include "markdown/CodeSyntax.h"
#include "markdown/MathRenderer.h"

#include <QDir>
#include <QFileInfo>
#include <QImageReader>
#include <QRegularExpression>
#include <QSet>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextFormat>
#include <QUrl>

#include <utility>

namespace inkstill {
namespace {

struct MathFragment
{
    QString token;
    QString latex;
    bool displayMode = false;
};

struct CodeLabel
{
    QString token;
    QString label;
};

void applyCodeHighlighting(QTextDocument *document)
{
    for (QTextBlock block = document->begin(); block.isValid(); block = block.next()) {
        const QString languageName = block
            .blockFormat()
            .property(QTextFormat::BlockCodeLanguage)
            .toString();
        const CodeLanguage language = CodeSyntax::languageFromName(languageName);
        if (language == CodeLanguage::Plain) {
            continue;
        }
        for (const CodeSpan &span : CodeSyntax::highlightLine(block.text(), language)) {
            QTextCursor cursor(document);
            cursor.setPosition(
                block.position() + static_cast<int>(span.start));
            cursor.setPosition(
                block.position() + static_cast<int>(span.start + span.length),
                QTextCursor::KeepAnchor);
            cursor.mergeCharFormat(span.format);
        }
    }
}

bool insideInlineCode(const QString &line, qsizetype position)
{
    bool inside = false;
    qsizetype cursor = 0;
    while (cursor < position) {
        const qsizetype tick = line.indexOf(u'`', cursor);
        if (tick < 0 || tick >= position) {
            break;
        }
        qsizetype runEnd = tick;
        while (runEnd < line.size() && line.at(runEnd) == u'`') {
            ++runEnd;
        }
        inside = !inside;
        cursor = runEnd;
    }
    return inside;
}

QString protectMath(const QString &markdown, QVector<MathFragment> *fragments)
{
    static const QVector<QPair<QRegularExpression, bool>> expressions{
        {
            QRegularExpression(QStringLiteral(R"((?<!\\)\$\$(.+?)(?<!\\)\$\$)")),
            true,
        },
        {
            QRegularExpression(QStringLiteral(R"(\\\[(.+?)\\\])")),
            true,
        },
        {
            QRegularExpression(QStringLiteral(R"(\\\((.+?)\\\))")),
            false,
        },
        {
            QRegularExpression(QStringLiteral(R"((?<![\\$])\$(?!\$)(.+?)(?<!\\)\$(?!\$))")),
            false,
        },
    };

    QStringList lines = markdown.split(u'\n', Qt::KeepEmptyParts);
    bool inFence = false;
    QChar fenceCharacter;
    int fenceLength = 0;
    const QRegularExpression fenceExpression(
        QStringLiteral(R"(^\s{0,3}(`{3,}|~{3,}))"));

    for (QString &line : lines) {
        const auto fenceMatch = fenceExpression.match(line);
        if (fenceMatch.hasMatch()) {
            const QString marker = fenceMatch.captured(1);
            if (!inFence) {
                inFence = true;
                fenceCharacter = marker.at(0);
                fenceLength = marker.size();
            } else if (marker.at(0) == fenceCharacter && marker.size() >= fenceLength) {
                inFence = false;
            }
            continue;
        }
        if (inFence) {
            continue;
        }

        const QRegularExpression legacyDisplayExpression(
            QStringLiteral(R"(^\s*\[\s*(.*\\[A-Za-z]+.*?)\s*\]\s*$)"));
        const auto legacyDisplay = legacyDisplayExpression.match(line);
        if (legacyDisplay.hasMatch()) {
            const QString token = QStringLiteral("INKSTILLMATH%1TOKEN")
                .arg(fragments->size());
            fragments->append({
                .token = token,
                .latex = legacyDisplay.captured(1),
                .displayMode = true,
            });
            line = token;
            continue;
        }

        for (const auto &[expression, displayMode] : expressions) {
            qsizetype offset = 0;
            while (offset < line.size()) {
                const auto match = expression.match(line, offset);
                if (!match.hasMatch()) {
                    break;
                }
                if (insideInlineCode(line, match.capturedStart())) {
                    offset = match.capturedEnd();
                    continue;
                }
                const QString token = QStringLiteral("INKSTILLMATH%1TOKEN")
                    .arg(fragments->size());
                fragments->append({
                    .token = token,
                    .latex = match.captured(1),
                    .displayMode = displayMode,
                });
                line.replace(match.capturedStart(), match.capturedLength(), token);
                offset = match.capturedStart() + token.size();
            }
        }
    }
    return lines.join(u'\n');
}

QString addCodeLanguageLabels(
    const QString &markdown,
    QVector<CodeLabel> *labels)
{
    QStringList output;
    bool inFence = false;
    QChar fenceCharacter;
    int fenceLength = 0;
    const QRegularExpression fenceExpression(
        QStringLiteral(R"(^(\s{0,3})(`{3,}|~{3,})\s*([A-Za-z0-9_+#.-]*).*$)"));

    for (const QString &line : markdown.split(u'\n', Qt::KeepEmptyParts)) {
        const auto match = fenceExpression.match(line);
        if (!match.hasMatch()) {
            output.append(line);
            continue;
        }

        const QString marker = match.captured(2);
        if (!inFence) {
            inFence = true;
            fenceCharacter = marker.at(0);
            fenceLength = marker.size();
            const CodeLanguage language =
                CodeSyntax::languageFromName(match.captured(3));
            const QString displayName = CodeSyntax::displayName(language);
            if (!displayName.isEmpty()) {
                const QString token = QStringLiteral("INKSTILLCODELABEL%1TOKEN")
                    .arg(labels->size());
                labels->append({.token = token, .label = displayName});
                output.append(token);
            }
        } else if (marker.at(0) == fenceCharacter && marker.size() >= fenceLength) {
            inFence = false;
        }
        output.append(line);
    }
    return output.join(u'\n');
}

QString imagePlaceholder(const QString &reason)
{
    return QStringLiteral(
        "<span style=\"color:#8A7464;background-color:#F0ECE3\">"
        "[Image blocked: %1]</span>")
        .arg(reason.toHtmlEscaped());
}

struct SafeImage
{
    QString url;
    QSize displaySize;
};

bool isPathInside(const QString &rootPath, const QString &candidatePath)
{
    const QDir root(rootPath);
    const QString relative = root.relativeFilePath(candidatePath);
    return !QDir::isAbsolutePath(relative)
        && relative != QStringLiteral("..")
        && !relative.startsWith(QStringLiteral("../"))
        && !relative.startsWith(QStringLiteral("..\\"));
}

SafeImage safeLocalImage(
    const QString &source,
    const QString &documentPath,
    QString *blockedReason)
{
    if (documentPath.isEmpty()) {
        *blockedReason = QStringLiteral("save the document before using local images");
        return {};
    }

    const QUrl sourceUrl(source);
    if (!sourceUrl.scheme().isEmpty() && !sourceUrl.isLocalFile()) {
        *blockedReason = QStringLiteral("remote images are disabled");
        return {};
    }

    const QFileInfo documentInfo(documentPath);
    const QString rootPath = documentInfo.absoluteDir().canonicalPath();
    const QString sourcePath = sourceUrl.isLocalFile()
        ? sourceUrl.toLocalFile()
        : QDir(documentInfo.absolutePath()).absoluteFilePath(
            QUrl::fromPercentEncoding(sourceUrl.path().toUtf8()));
    const QFileInfo imageInfo(sourcePath);
    const QString canonicalPath = imageInfo.canonicalFilePath();
    if (canonicalPath.isEmpty() || !imageInfo.isFile()) {
        *blockedReason = QStringLiteral("file not found");
        return {};
    }
    if (!isPathInside(rootPath, canonicalPath)) {
        *blockedReason = QStringLiteral("path leaves the document folder");
        return {};
    }
    if (imageInfo.size() > 20LL * 1024LL * 1024LL) {
        *blockedReason = QStringLiteral("file exceeds 20 MB");
        return {};
    }

    static const QSet<QString> allowedExtensions{
        QStringLiteral("bmp"),
        QStringLiteral("gif"),
        QStringLiteral("jpeg"),
        QStringLiteral("jpg"),
        QStringLiteral("png"),
        QStringLiteral("webp"),
    };
    if (!allowedExtensions.contains(imageInfo.suffix().toLower())) {
        *blockedReason = QStringLiteral("unsupported image type");
        return {};
    }

    QImageReader reader(canonicalPath);
    const QSize sourceSize = reader.size();
    if (!sourceSize.isValid()
        || static_cast<qint64>(sourceSize.width()) * sourceSize.height()
            > 100'000'000LL) {
        *blockedReason = QStringLiteral("invalid or excessively large dimensions");
        return {};
    }

    constexpr int maximumPreviewWidth = 680;
    const QSize displaySize = sourceSize.width() > maximumPreviewWidth
        ? QSize(
              maximumPreviewWidth,
              qMax(
                  1,
                  qRound(
                      static_cast<double>(sourceSize.height())
                      * maximumPreviewWidth
                      / sourceSize.width())))
        : QSize();
    return {
        .url = QUrl::fromLocalFile(canonicalPath).toString(QUrl::FullyEncoded),
        .displaySize = displaySize,
    };
}

QString sanitizeImages(
    QString html,
    const QString &documentPath,
    int *blockedImages)
{
    const QRegularExpression imageExpression(
        QStringLiteral(R"((<img\b[^>]*\bsrc=")([^"]*)("[^>]*>))"),
        QRegularExpression::CaseInsensitiveOption);
    QVector<QRegularExpressionMatch> matches;
    auto iterator = imageExpression.globalMatch(html);
    while (iterator.hasNext()) {
        matches.append(iterator.next());
    }

    for (auto match = matches.crbegin(); match != matches.crend(); ++match) {
        QString reason;
        const SafeImage safeImage = safeLocalImage(
            match->captured(2),
            documentPath,
            &reason);
        if (safeImage.url.isEmpty()) {
            html.replace(
                match->capturedStart(0),
                match->capturedLength(0),
                imagePlaceholder(reason));
            ++(*blockedImages);
        } else {
            QString safeTag = match->captured(0);
            const qsizetype sourceOffset =
                match->capturedStart(2) - match->capturedStart(0);
            safeTag.replace(
                sourceOffset,
                match->capturedLength(2),
                safeImage.url.toHtmlEscaped());
            const bool hasExplicitWidth = QRegularExpression(
                QStringLiteral(R"(\bwidth\s*=)"),
                QRegularExpression::CaseInsensitiveOption)
                    .match(safeTag)
                    .hasMatch();
    if (!hasExplicitWidth && safeImage.displaySize.isValid()) {
        qsizetype insertionPosition = safeTag.lastIndexOf(QStringLiteral("/>"));
        if (insertionPosition < 0) {
            insertionPosition = safeTag.lastIndexOf(u'>');
        }
        safeTag.insert(
            insertionPosition,
            QStringLiteral(" width=\"%1\" height=\"%2\"")
                .arg(safeImage.displaySize.width())
                .arg(safeImage.displaySize.height()));
    }
            html.replace(
                match->capturedStart(0),
                match->capturedLength(0),
                safeTag);
        }
    }
    return html;
}

} // namespace

PreviewRenderResult MarkdownPreviewRenderer::render(
    const QString &markdown,
    const QString &documentPath)
{
    QVector<MathFragment> mathFragments;
    const QString protectedMarkdown = protectMath(markdown, &mathFragments);
    QVector<CodeLabel> codeLabels;
    const QString labeledMarkdown =
        addCodeLanguageLabels(protectedMarkdown, &codeLabels);

    QTextDocument document;
    document.setMarkdown(
        labeledMarkdown,
        QTextDocument::MarkdownDialectGitHub);
    applyCodeHighlighting(&document);

    PreviewRenderResult result;
    result.html = document.toHtml();
    for (const MathFragment &fragment : mathFragments) {
        result.html.replace(
            fragment.token,
            MathRenderer::toHtml(fragment.latex, fragment.displayMode));
    }
    for (const CodeLabel &label : codeLabels) {
        result.html.replace(
            label.token,
            QStringLiteral(
                "<span style=\"font-family:'Segoe UI',sans-serif;"
                "font-size:0.82em;font-weight:600;color:#1F6F5F;"
                "background-color:#DDEBE6\">%1</span>")
                .arg(label.label.toHtmlEscaped()));
    }
    result.html = sanitizeImages(
        std::move(result.html),
        documentPath,
        &result.blockedImages);
    return result;
}

} // namespace inkstill
