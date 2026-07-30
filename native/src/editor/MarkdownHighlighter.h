#pragma once

#include <QRegularExpression>
#include <QSyntaxHighlighter>
#include <QTextCharFormat>

#include <vector>

namespace inkstill {

class MarkdownHighlighter final : public QSyntaxHighlighter
{
    Q_OBJECT

public:
    explicit MarkdownHighlighter(QTextDocument *document);

protected:
    void highlightBlock(const QString &text) override;

private:
    struct Rule {
        QRegularExpression expression;
        QTextCharFormat format;
        int capture = 0;
    };

    std::vector<Rule> m_rules;
    QTextCharFormat m_codeBlockFormat;
    QTextCharFormat m_fenceFormat;
};

} // namespace inkstill
