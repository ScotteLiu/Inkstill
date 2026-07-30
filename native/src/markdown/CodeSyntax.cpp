#include "markdown/CodeSyntax.h"

#include <QColor>
#include <QFont>
#include <QHash>
#include <QRegularExpression>
#include <QSet>

#include <algorithm>

namespace inkstill {
namespace {

enum class TokenKind {
    Comment,
    Keyword,
    Number,
    String,
    Type,
};

QTextCharFormat tokenFormat(TokenKind kind)
{
    QTextCharFormat format;
    format.setFontFamilies({QStringLiteral("Cascadia Mono"), QStringLiteral("Consolas")});
    switch (kind) {
    case TokenKind::Comment:
        format.setForeground(QColor(QStringLiteral("#748078")));
        format.setFontItalic(true);
        break;
    case TokenKind::Keyword:
        format.setForeground(QColor(QStringLiteral("#7C4D8B")));
        format.setFontWeight(QFont::DemiBold);
        break;
    case TokenKind::Number:
        format.setForeground(QColor(QStringLiteral("#A05A2C")));
        break;
    case TokenKind::String:
        format.setForeground(QColor(QStringLiteral("#2F7654")));
        break;
    case TokenKind::Type:
        format.setForeground(QColor(QStringLiteral("#2C6F8D")));
        break;
    }
    return format;
}

struct LanguageRules
{
    QSet<QString> keywords;
    QSet<QString> types;
    QString lineComment;
    bool hashComment = false;
};

LanguageRules rulesFor(CodeLanguage language)
{
    const QSet<QString> commonTypes{
        QStringLiteral("bool"), QStringLiteral("byte"), QStringLiteral("char"),
        QStringLiteral("double"), QStringLiteral("float"), QStringLiteral("int"),
        QStringLiteral("long"), QStringLiteral("short"), QStringLiteral("string"),
        QStringLiteral("uint"), QStringLiteral("void"),
    };

    switch (language) {
    case CodeLanguage::Cpp:
        return {
            {QStringLiteral("alignas"), QStringLiteral("auto"), QStringLiteral("break"),
             QStringLiteral("case"), QStringLiteral("catch"), QStringLiteral("class"),
             QStringLiteral("concept"), QStringLiteral("const"), QStringLiteral("constexpr"),
             QStringLiteral("continue"), QStringLiteral("default"), QStringLiteral("delete"),
             QStringLiteral("do"), QStringLiteral("else"), QStringLiteral("enum"),
             QStringLiteral("explicit"), QStringLiteral("for"), QStringLiteral("if"),
             QStringLiteral("namespace"), QStringLiteral("new"), QStringLiteral("noexcept"),
             QStringLiteral("nullptr"), QStringLiteral("override"), QStringLiteral("private"),
             QStringLiteral("protected"), QStringLiteral("public"), QStringLiteral("requires"),
             QStringLiteral("return"), QStringLiteral("static"), QStringLiteral("struct"),
             QStringLiteral("switch"), QStringLiteral("template"), QStringLiteral("this"),
             QStringLiteral("throw"), QStringLiteral("try"), QStringLiteral("using"),
             QStringLiteral("virtual"), QStringLiteral("while")},
            commonTypes,
            QStringLiteral("//"),
        };
    case CodeLanguage::CSharp:
        return {
            {QStringLiteral("abstract"), QStringLiteral("async"), QStringLiteral("await"),
             QStringLiteral("base"), QStringLiteral("break"), QStringLiteral("case"),
             QStringLiteral("catch"), QStringLiteral("class"), QStringLiteral("const"),
             QStringLiteral("continue"), QStringLiteral("default"), QStringLiteral("delegate"),
             QStringLiteral("do"), QStringLiteral("else"), QStringLiteral("enum"),
             QStringLiteral("event"), QStringLiteral("finally"), QStringLiteral("for"),
             QStringLiteral("foreach"), QStringLiteral("if"), QStringLiteral("interface"),
             QStringLiteral("internal"), QStringLiteral("is"), QStringLiteral("lock"),
             QStringLiteral("namespace"), QStringLiteral("new"), QStringLiteral("null"),
             QStringLiteral("out"), QStringLiteral("override"), QStringLiteral("private"),
             QStringLiteral("protected"), QStringLiteral("public"), QStringLiteral("readonly"),
             QStringLiteral("record"), QStringLiteral("ref"), QStringLiteral("return"),
             QStringLiteral("sealed"), QStringLiteral("static"), QStringLiteral("struct"),
             QStringLiteral("switch"), QStringLiteral("this"), QStringLiteral("throw"),
             QStringLiteral("try"), QStringLiteral("using"), QStringLiteral("var"),
             QStringLiteral("virtual"), QStringLiteral("while")},
            commonTypes,
            QStringLiteral("//"),
        };
    case CodeLanguage::Java:
        return {
            {QStringLiteral("abstract"), QStringLiteral("assert"), QStringLiteral("break"),
             QStringLiteral("case"), QStringLiteral("catch"), QStringLiteral("class"),
             QStringLiteral("const"), QStringLiteral("continue"), QStringLiteral("default"),
             QStringLiteral("do"), QStringLiteral("else"), QStringLiteral("enum"),
             QStringLiteral("extends"), QStringLiteral("final"), QStringLiteral("finally"),
             QStringLiteral("for"), QStringLiteral("if"), QStringLiteral("implements"),
             QStringLiteral("import"), QStringLiteral("instanceof"), QStringLiteral("interface"),
             QStringLiteral("native"), QStringLiteral("new"), QStringLiteral("null"),
             QStringLiteral("package"), QStringLiteral("private"), QStringLiteral("protected"),
             QStringLiteral("public"), QStringLiteral("return"), QStringLiteral("static"),
             QStringLiteral("strictfp"), QStringLiteral("super"), QStringLiteral("switch"),
             QStringLiteral("synchronized"), QStringLiteral("this"), QStringLiteral("throw"),
             QStringLiteral("throws"), QStringLiteral("transient"), QStringLiteral("try"),
             QStringLiteral("volatile"), QStringLiteral("while")},
            commonTypes,
            QStringLiteral("//"),
        };
    case CodeLanguage::JavaScript:
    case CodeLanguage::TypeScript:
        return {
            {QStringLiteral("async"), QStringLiteral("await"), QStringLiteral("break"),
             QStringLiteral("case"), QStringLiteral("catch"), QStringLiteral("class"),
             QStringLiteral("const"), QStringLiteral("continue"), QStringLiteral("debugger"),
             QStringLiteral("default"), QStringLiteral("delete"), QStringLiteral("do"),
             QStringLiteral("else"), QStringLiteral("export"), QStringLiteral("extends"),
             QStringLiteral("finally"), QStringLiteral("for"), QStringLiteral("from"),
             QStringLiteral("function"), QStringLiteral("if"), QStringLiteral("implements"),
             QStringLiteral("import"), QStringLiteral("in"), QStringLiteral("instanceof"),
             QStringLiteral("interface"), QStringLiteral("let"), QStringLiteral("new"),
             QStringLiteral("null"), QStringLiteral("of"), QStringLiteral("private"),
             QStringLiteral("protected"), QStringLiteral("public"), QStringLiteral("readonly"),
             QStringLiteral("return"), QStringLiteral("static"), QStringLiteral("super"),
             QStringLiteral("switch"), QStringLiteral("this"), QStringLiteral("throw"),
             QStringLiteral("try"), QStringLiteral("typeof"), QStringLiteral("undefined"),
             QStringLiteral("var"), QStringLiteral("while"), QStringLiteral("yield")},
            {QStringLiteral("any"), QStringLiteral("bigint"), QStringLiteral("boolean"),
             QStringLiteral("never"), QStringLiteral("number"), QStringLiteral("object"),
             QStringLiteral("string"), QStringLiteral("symbol"), QStringLiteral("unknown"),
             QStringLiteral("void")},
            QStringLiteral("//"),
        };
    case CodeLanguage::Python:
        return {
            {QStringLiteral("and"), QStringLiteral("as"), QStringLiteral("assert"),
             QStringLiteral("async"), QStringLiteral("await"), QStringLiteral("break"),
             QStringLiteral("class"), QStringLiteral("continue"), QStringLiteral("def"),
             QStringLiteral("del"), QStringLiteral("elif"), QStringLiteral("else"),
             QStringLiteral("except"), QStringLiteral("False"), QStringLiteral("finally"),
             QStringLiteral("for"), QStringLiteral("from"), QStringLiteral("global"),
             QStringLiteral("if"), QStringLiteral("import"), QStringLiteral("in"),
             QStringLiteral("is"), QStringLiteral("lambda"), QStringLiteral("None"),
             QStringLiteral("nonlocal"), QStringLiteral("not"), QStringLiteral("or"),
             QStringLiteral("pass"), QStringLiteral("raise"), QStringLiteral("return"),
             QStringLiteral("True"), QStringLiteral("try"), QStringLiteral("while"),
             QStringLiteral("with"), QStringLiteral("yield")},
            {QStringLiteral("bool"), QStringLiteral("bytes"), QStringLiteral("dict"),
             QStringLiteral("float"), QStringLiteral("int"), QStringLiteral("list"),
             QStringLiteral("set"), QStringLiteral("str"), QStringLiteral("tuple")},
            {},
            true,
        };
    case CodeLanguage::Rust:
        return {
            {QStringLiteral("as"), QStringLiteral("async"), QStringLiteral("await"),
             QStringLiteral("break"), QStringLiteral("const"), QStringLiteral("continue"),
             QStringLiteral("crate"), QStringLiteral("dyn"), QStringLiteral("else"),
             QStringLiteral("enum"), QStringLiteral("extern"), QStringLiteral("false"),
             QStringLiteral("fn"), QStringLiteral("for"), QStringLiteral("if"),
             QStringLiteral("impl"), QStringLiteral("in"), QStringLiteral("let"),
             QStringLiteral("loop"), QStringLiteral("match"), QStringLiteral("mod"),
             QStringLiteral("move"), QStringLiteral("mut"), QStringLiteral("pub"),
             QStringLiteral("ref"), QStringLiteral("return"), QStringLiteral("self"),
             QStringLiteral("Self"), QStringLiteral("static"), QStringLiteral("struct"),
             QStringLiteral("super"), QStringLiteral("trait"), QStringLiteral("true"),
             QStringLiteral("type"), QStringLiteral("unsafe"), QStringLiteral("use"),
             QStringLiteral("where"), QStringLiteral("while")},
            {QStringLiteral("bool"), QStringLiteral("char"), QStringLiteral("f32"),
             QStringLiteral("f64"), QStringLiteral("i16"), QStringLiteral("i32"),
             QStringLiteral("i64"), QStringLiteral("i8"), QStringLiteral("isize"),
             QStringLiteral("str"), QStringLiteral("u16"), QStringLiteral("u32"),
             QStringLiteral("u64"), QStringLiteral("u8"), QStringLiteral("usize")},
            QStringLiteral("//"),
        };
    case CodeLanguage::Go:
        return {
            {QStringLiteral("break"), QStringLiteral("case"), QStringLiteral("chan"),
             QStringLiteral("const"), QStringLiteral("continue"), QStringLiteral("default"),
             QStringLiteral("defer"), QStringLiteral("else"), QStringLiteral("fallthrough"),
             QStringLiteral("for"), QStringLiteral("func"), QStringLiteral("go"),
             QStringLiteral("goto"), QStringLiteral("if"), QStringLiteral("import"),
             QStringLiteral("interface"), QStringLiteral("map"), QStringLiteral("package"),
             QStringLiteral("range"), QStringLiteral("return"), QStringLiteral("select"),
             QStringLiteral("struct"), QStringLiteral("switch"), QStringLiteral("type"),
             QStringLiteral("var")},
            {QStringLiteral("bool"), QStringLiteral("byte"), QStringLiteral("complex128"),
             QStringLiteral("complex64"), QStringLiteral("error"), QStringLiteral("float32"),
             QStringLiteral("float64"), QStringLiteral("int"), QStringLiteral("int16"),
             QStringLiteral("int32"), QStringLiteral("int64"), QStringLiteral("int8"),
             QStringLiteral("rune"), QStringLiteral("string"), QStringLiteral("uint"),
             QStringLiteral("uint16"), QStringLiteral("uint32"), QStringLiteral("uint64"),
             QStringLiteral("uint8"), QStringLiteral("uintptr")},
            QStringLiteral("//"),
        };
    case CodeLanguage::Sql:
        return {
            {QStringLiteral("all"), QStringLiteral("alter"), QStringLiteral("and"),
             QStringLiteral("as"), QStringLiteral("asc"), QStringLiteral("begin"),
             QStringLiteral("between"), QStringLiteral("by"), QStringLiteral("case"),
             QStringLiteral("commit"), QStringLiteral("create"), QStringLiteral("delete"),
             QStringLiteral("desc"), QStringLiteral("distinct"), QStringLiteral("drop"),
             QStringLiteral("else"), QStringLiteral("end"), QStringLiteral("exists"),
             QStringLiteral("from"), QStringLiteral("group"), QStringLiteral("having"),
             QStringLiteral("in"), QStringLiteral("index"), QStringLiteral("inner"),
             QStringLiteral("insert"), QStringLiteral("into"), QStringLiteral("is"),
             QStringLiteral("join"), QStringLiteral("left"), QStringLiteral("like"),
             QStringLiteral("limit"), QStringLiteral("not"), QStringLiteral("null"),
             QStringLiteral("on"), QStringLiteral("or"), QStringLiteral("order"),
             QStringLiteral("outer"), QStringLiteral("right"), QStringLiteral("rollback"),
             QStringLiteral("select"), QStringLiteral("set"), QStringLiteral("table"),
             QStringLiteral("then"), QStringLiteral("union"), QStringLiteral("update"),
             QStringLiteral("values"), QStringLiteral("when"), QStringLiteral("where")},
            {},
            QStringLiteral("--"),
        };
    case CodeLanguage::PowerShell:
        return {
            {QStringLiteral("begin"), QStringLiteral("break"), QStringLiteral("catch"),
             QStringLiteral("class"), QStringLiteral("continue"), QStringLiteral("data"),
             QStringLiteral("do"), QStringLiteral("dynamicparam"), QStringLiteral("else"),
             QStringLiteral("elseif"), QStringLiteral("end"), QStringLiteral("enum"),
             QStringLiteral("exit"), QStringLiteral("filter"), QStringLiteral("finally"),
             QStringLiteral("for"), QStringLiteral("foreach"), QStringLiteral("from"),
             QStringLiteral("function"), QStringLiteral("if"), QStringLiteral("in"),
             QStringLiteral("param"), QStringLiteral("process"), QStringLiteral("return"),
             QStringLiteral("switch"), QStringLiteral("throw"), QStringLiteral("trap"),
             QStringLiteral("try"), QStringLiteral("until"), QStringLiteral("using"),
             QStringLiteral("while"), QStringLiteral("workflow")},
            {},
            {},
            true,
        };
    case CodeLanguage::Shell:
        return {
            {QStringLiteral("case"), QStringLiteral("do"), QStringLiteral("done"),
             QStringLiteral("elif"), QStringLiteral("else"), QStringLiteral("esac"),
             QStringLiteral("export"), QStringLiteral("fi"), QStringLiteral("for"),
             QStringLiteral("function"), QStringLiteral("if"), QStringLiteral("in"),
             QStringLiteral("local"), QStringLiteral("return"), QStringLiteral("then"),
             QStringLiteral("until"), QStringLiteral("while")},
            {},
            {},
            true,
        };
    case CodeLanguage::Json:
    case CodeLanguage::Yaml:
    case CodeLanguage::Css:
    case CodeLanguage::Html:
    case CodeLanguage::Plain:
        return {};
    }
    return {};
}

void appendMatches(
    QVector<CodeSpan> &spans,
    const QString &line,
    const QRegularExpression &expression,
    TokenKind kind,
    int capture = 0)
{
    auto matches = expression.globalMatch(line);
    while (matches.hasNext()) {
        const auto match = matches.next();
        spans.append({
            .start = match.capturedStart(capture),
            .length = match.capturedLength(capture),
            .format = tokenFormat(kind),
        });
    }
}

bool overlaps(const CodeSpan &left, const CodeSpan &right)
{
    return left.start < right.start + right.length
        && right.start < left.start + left.length;
}

} // namespace

CodeLanguage CodeSyntax::languageFromName(const QString &name)
{
    static const QHash<QString, CodeLanguage> aliases{
        {QStringLiteral("bash"), CodeLanguage::Shell},
        {QStringLiteral("c"), CodeLanguage::Cpp},
        {QStringLiteral("c++"), CodeLanguage::Cpp},
        {QStringLiteral("cpp"), CodeLanguage::Cpp},
        {QStringLiteral("cs"), CodeLanguage::CSharp},
        {QStringLiteral("csharp"), CodeLanguage::CSharp},
        {QStringLiteral("css"), CodeLanguage::Css},
        {QStringLiteral("go"), CodeLanguage::Go},
        {QStringLiteral("golang"), CodeLanguage::Go},
        {QStringLiteral("html"), CodeLanguage::Html},
        {QStringLiteral("java"), CodeLanguage::Java},
        {QStringLiteral("javascript"), CodeLanguage::JavaScript},
        {QStringLiteral("js"), CodeLanguage::JavaScript},
        {QStringLiteral("json"), CodeLanguage::Json},
        {QStringLiteral("jsx"), CodeLanguage::JavaScript},
        {QStringLiteral("powershell"), CodeLanguage::PowerShell},
        {QStringLiteral("ps1"), CodeLanguage::PowerShell},
        {QStringLiteral("py"), CodeLanguage::Python},
        {QStringLiteral("python"), CodeLanguage::Python},
        {QStringLiteral("rs"), CodeLanguage::Rust},
        {QStringLiteral("rust"), CodeLanguage::Rust},
        {QStringLiteral("sh"), CodeLanguage::Shell},
        {QStringLiteral("shell"), CodeLanguage::Shell},
        {QStringLiteral("sql"), CodeLanguage::Sql},
        {QStringLiteral("ts"), CodeLanguage::TypeScript},
        {QStringLiteral("tsx"), CodeLanguage::TypeScript},
        {QStringLiteral("typescript"), CodeLanguage::TypeScript},
        {QStringLiteral("xml"), CodeLanguage::Html},
        {QStringLiteral("yaml"), CodeLanguage::Yaml},
        {QStringLiteral("yml"), CodeLanguage::Yaml},
    };
    const QString normalized = name.trimmed().split(QRegularExpression(QStringLiteral(R"(\s+)"))).value(0).toLower();
    return aliases.value(normalized, CodeLanguage::Plain);
}

QString CodeSyntax::displayName(CodeLanguage language)
{
    switch (language) {
    case CodeLanguage::Cpp: return QStringLiteral("C++");
    case CodeLanguage::CSharp: return QStringLiteral("C#");
    case CodeLanguage::Css: return QStringLiteral("CSS");
    case CodeLanguage::Go: return QStringLiteral("Go");
    case CodeLanguage::Html: return QStringLiteral("HTML");
    case CodeLanguage::Java: return QStringLiteral("Java");
    case CodeLanguage::JavaScript: return QStringLiteral("JavaScript");
    case CodeLanguage::Json: return QStringLiteral("JSON");
    case CodeLanguage::PowerShell: return QStringLiteral("PowerShell");
    case CodeLanguage::Python: return QStringLiteral("Python");
    case CodeLanguage::Rust: return QStringLiteral("Rust");
    case CodeLanguage::Shell: return QStringLiteral("Shell");
    case CodeLanguage::Sql: return QStringLiteral("SQL");
    case CodeLanguage::TypeScript: return QStringLiteral("TypeScript");
    case CodeLanguage::Yaml: return QStringLiteral("YAML");
    case CodeLanguage::Plain: return QString();
    }
    return {};
}

QVector<CodeSpan> CodeSyntax::highlightLine(const QString &line, CodeLanguage language)
{
    QVector<CodeSpan> protectedSpans;
    appendMatches(
        protectedSpans,
        line,
        QRegularExpression(QStringLiteral(
            R"rx(("(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'|`(?:\\.|[^`\\])*`))rx")),
        TokenKind::String);

    const LanguageRules rules = rulesFor(language);
    int commentStart = -1;
    if (!rules.lineComment.isEmpty()) {
        commentStart = line.indexOf(rules.lineComment);
    }
    if (rules.hashComment) {
        const int hash = line.indexOf(u'#');
        if (commentStart < 0 || (hash >= 0 && hash < commentStart)) {
            commentStart = hash;
        }
    }
    if (commentStart >= 0) {
        const CodeSpan candidate{
            .start = commentStart,
            .length = line.size() - commentStart,
            .format = tokenFormat(TokenKind::Comment),
        };
        const bool insideString = std::any_of(
            protectedSpans.cbegin(),
            protectedSpans.cend(),
            [&candidate](const CodeSpan &span) { return overlaps(span, candidate) && span.start <= candidate.start; });
        if (!insideString) {
            protectedSpans.append(candidate);
        }
    }

    if (language == CodeLanguage::Html) {
        appendMatches(
            protectedSpans,
            line,
            QRegularExpression(QStringLiteral(R"(</?([A-Za-z][A-Za-z0-9:-]*))")),
            TokenKind::Keyword,
            1);
    } else if (language == CodeLanguage::Css) {
        appendMatches(
            protectedSpans,
            line,
            QRegularExpression(QStringLiteral(R"((--?[A-Za-z][\w-]*)(?=\s*:))")),
            TokenKind::Keyword,
            1);
    } else if (language == CodeLanguage::Json) {
        appendMatches(
            protectedSpans,
            line,
            QRegularExpression(QStringLiteral(R"(("(?:\\.|[^"\\])*")(?=\s*:))")),
            TokenKind::String,
            1);
    } else if (language == CodeLanguage::Yaml) {
        appendMatches(
            protectedSpans,
            line,
            QRegularExpression(QStringLiteral(R"(^[\t ]*([A-Za-z0-9_.-]+)(?=\s*:))")),
            TokenKind::String,
            1);
    }

    QVector<CodeSpan> candidates;
    appendMatches(
        candidates,
        line,
        QRegularExpression(QStringLiteral(R"(\b(?:0x[0-9A-Fa-f]+|\d+(?:\.\d+)?)\b)")),
        TokenKind::Number);

    const QRegularExpression words(QStringLiteral(R"(\b[A-Za-z_][A-Za-z0-9_]*\b)"));
    auto wordMatches = words.globalMatch(line);
    while (wordMatches.hasNext()) {
        const auto match = wordMatches.next();
        const QString word = match.captured();
        const bool caseInsensitive = language == CodeLanguage::Sql;
        const auto contains = [caseInsensitive](const QSet<QString> &set, const QString &value) {
            if (!caseInsensitive) {
                return set.contains(value);
            }
            return set.contains(value.toLower());
        };
        if (contains(rules.keywords, word)) {
            candidates.append({
                .start = match.capturedStart(),
                .length = match.capturedLength(),
                .format = tokenFormat(TokenKind::Keyword),
            });
        } else if (contains(rules.types, word)) {
            candidates.append({
                .start = match.capturedStart(),
                .length = match.capturedLength(),
                .format = tokenFormat(TokenKind::Type),
            });
        }
    }

    for (const CodeSpan &candidate : candidates) {
        const bool covered = std::any_of(
            protectedSpans.cbegin(),
            protectedSpans.cend(),
            [&candidate](const CodeSpan &span) { return overlaps(span, candidate); });
        if (!covered) {
            protectedSpans.append(candidate);
        }
    }

    std::sort(protectedSpans.begin(), protectedSpans.end(), [](const auto &left, const auto &right) {
        if (left.start == right.start) {
            return left.length > right.length;
        }
        return left.start < right.start;
    });
    return protectedSpans;
}

} // namespace inkstill
