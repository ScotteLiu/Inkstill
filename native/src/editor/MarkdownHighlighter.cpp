#include "editor/MarkdownHighlighter.h"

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
    constexpr int codeBlockState = 1;
    const QRegularExpression fence(QStringLiteral(R"(^\s{0,3}(```+|~~~+))"));
    const bool isFence = fence.match(text).hasMatch();

    if (previousBlockState() == codeBlockState) {
        setFormat(0, text.size(), isFence ? m_fenceFormat : m_codeBlockFormat);
        setCurrentBlockState(isFence ? -1 : codeBlockState);
        return;
    }

    if (isFence) {
        setFormat(0, text.size(), m_fenceFormat);
        setCurrentBlockState(codeBlockState);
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
