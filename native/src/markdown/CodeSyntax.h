#pragma once

#include <QString>
#include <QTextCharFormat>
#include <QVector>

namespace inkstill {

enum class CodeLanguage {
    Plain,
    Cpp,
    CSharp,
    Css,
    Go,
    Html,
    Java,
    JavaScript,
    Json,
    PowerShell,
    Python,
    Rust,
    Shell,
    Sql,
    TypeScript,
    Yaml,
};

struct CodeSpan
{
    qsizetype start = 0;
    qsizetype length = 0;
    QTextCharFormat format;
};

class CodeSyntax
{
public:
    [[nodiscard]] static CodeLanguage languageFromName(const QString &name);
    [[nodiscard]] static QString displayName(CodeLanguage language);
    [[nodiscard]] static QVector<CodeSpan> highlightLine(
        const QString &line,
        CodeLanguage language);
};

} // namespace inkstill
