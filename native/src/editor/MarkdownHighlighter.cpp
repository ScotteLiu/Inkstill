#include "editor/MarkdownHighlighter.h"

#include "markdown/CodeSyntax.h"

#include <QColor>
#include <QFont>
#include <QTextDocument>

namespace {

QTextCharFormat makeTextFormat(
    const QColor &foreground,
    QFont::Weight weight = QFont::Normal,
    bool italic = false)
{
    QTextCharFormat result;
    result.setForeground(foreground);
    result.setFontWeight(weight);
    result.setFontItalic(italic);
    return result;
}

} // namespace

namespace inkstill {

MarkdownHighlighter::MarkdownHighlighter(QTextDocument *document)
    : QSyntaxHighlighter(document)
{
    const QColor accent(QStringLiteral("#1F6F5F"));
    const QColor muted(QStringLiteral("#8A7464"));
    const QColor code(QStringLiteral("#8B4A2F"));
    const QColor link(QStringLiteral("#296F9B"));

    QTextCharFormat heading = makeTextFormat(accent, QFont::DemiBold);
    QTextCharFormat marker = makeTextFormat(muted);
    QTextCharFormat emphasis = makeTextFormat(
        QColor(QStringLiteral("#3E4743")),
        QFont::DemiBold);
    QTextCharFormat italic = makeTextFormat(
        QColor(QStringLiteral("#4C5651")),
        QFont::Normal,
        true);
    QTextCharFormat inlineCode = makeTextFormat(code);
    inlineCode.setFontFamilies({QStringLiteral("Cascadia Mono"), QStringLiteral("Consolas")});
    QTextCharFormat linkFormat = makeTextFormat(link);
    linkFormat.setFontUnderline(true);

    m_rules = {
        {QRegularExpression(QStringLiteral(R"(^\s{0,3}(#{1,6})\s+.*$)")), heading, 0},
        {QRegularExpression(QStringLiteral(R"(^\s{0,3}(>\s+))")), marker, 1},
        {QRegularExpression(QStringLiteral(R"(^\s{0,3}([-+*]|\d+[.)])\s+)")), marker, 1},
        {QRegularExpression(QStringLiteral(R"((\*\*|__)(.+?)\1)")), emphasis, 0},
        {QRegularExpression(QStringLiteral(R"((?<!\*)\*([^*\n]+)\*(?!\*))")), italic, 0},
        {QRegularExpression(QStringLiteral(R"(`([^`\n]+)`)")), inlineCode, 0},
        {QRegularExpression(QStringLiteral(R"(!?\[[^\]\n]*\]\([^) \n]+(?:\s+"[^"\n]*")?\))")), linkFormat, 0},
        {QRegularExpression(QStringLiteral(R"(\[\[[^\]\n]+\]\])")), linkFormat, 0},
    };

    m_codeBlockFormat = makeTextFormat(code);
    m_codeBlockFormat.setBackground(QColor(QStringLiteral("#F0ECE3")));
    m_codeBlockFormat.setFontFamilies({QStringLiteral("Cascadia Mono"), QStringLiteral("Consolas")});
    m_fenceFormat = makeTextFormat(muted, QFont::DemiBold);
}

void MarkdownHighlighter::highlightBlock(const QString &text)
{
    constexpr int codeBlockStateBase = 100;
    constexpr int tildeFenceOffset = 32;
    const QRegularExpression fence(
        QStringLiteral(R"(^\s{0,3}(`{3,}|~{3,})\s*([A-Za-z0-9_+#.-]*))"));
    const auto fenceMatch = fence.match(text);

    if (previousBlockState() >= codeBlockStateBase) {
        const int encoded = previousBlockState() - codeBlockStateBase;
        const bool tildeFence = encoded >= tildeFenceOffset;
        const int languageValue = encoded % tildeFenceOffset;
        const bool closesFence = fenceMatch.hasMatch()
            && fenceMatch.captured(1).at(0) == (tildeFence ? u'~' : u'`');
        if (closesFence) {
            setFormat(0, text.size(), m_fenceFormat);
            setCurrentBlockState(-1);
            return;
        }

        setFormat(0, text.size(), m_codeBlockFormat);
        const auto language = static_cast<CodeLanguage>(languageValue);
        for (const CodeSpan &span : CodeSyntax::highlightLine(text, language)) {
            QTextCharFormat format = m_codeBlockFormat;
            format.merge(span.format);
            setFormat(
                static_cast<int>(span.start),
                static_cast<int>(span.length),
                format);
        }
        setCurrentBlockState(previousBlockState());
        return;
    }

    if (fenceMatch.hasMatch()) {
        const CodeLanguage language =
            CodeSyntax::languageFromName(fenceMatch.captured(2));
        const bool tildeFence = fenceMatch.captured(1).at(0) == u'~';
        setFormat(0, text.size(), m_fenceFormat);
        setCurrentBlockState(
            codeBlockStateBase
            + static_cast<int>(language)
            + (tildeFence ? tildeFenceOffset : 0));
        return;
    }

    setCurrentBlockState(-1);
    for (const Rule &rule : m_rules) {
        QRegularExpressionMatchIterator matches = rule.expression.globalMatch(text);
        while (matches.hasNext()) {
            const QRegularExpressionMatch match = matches.next();
            setFormat(
                match.capturedStart(rule.capture),
                match.capturedLength(rule.capture),
                rule.format);
        }
    }
}

} // namespace inkstill
