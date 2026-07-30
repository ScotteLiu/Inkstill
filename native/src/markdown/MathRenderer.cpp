#include "markdown/MathRenderer.h"

#include <QHash>

#include <utility>

namespace inkstill {
namespace {

QString escapeCharacter(QChar character)
{
    switch (character.unicode()) {
    case u'&': return QStringLiteral("&amp;");
    case u'<': return QStringLiteral("&lt;");
    case u'>': return QStringLiteral("&gt;");
    case u'"': return QStringLiteral("&quot;");
    default: return QString(character);
    }
}

class Parser
{
public:
    explicit Parser(QString source)
        : m_source(std::move(source))
    {
    }

    QString parse()
    {
        return parseUntil(QChar());
    }

private:
    QString parseUntil(QChar terminator)
    {
        QString output;
        while (m_position < m_source.size()) {
            const QChar current = m_source.at(m_position);
            if (!terminator.isNull() && current == terminator) {
                ++m_position;
                break;
            }
            if (current == u'\\') {
                output += parseCommand();
            } else if (current == u'^' || current == u'_') {
                ++m_position;
                const QString content = parseArgument();
                output += current == u'^'
                    ? QStringLiteral("<sup>%1</sup>").arg(content)
                    : QStringLiteral("<sub>%1</sub>").arg(content);
            } else if (current == u'{') {
                ++m_position;
                output += parseUntil(u'}');
            } else if (current == u'}') {
                ++m_position;
                break;
            } else if (current.isSpace()) {
                ++m_position;
                output += QStringLiteral("&#160;");
            } else {
                ++m_position;
                output += escapeCharacter(current);
            }
        }
        return output;
    }

    QString parseArgument()
    {
        while (m_position < m_source.size() && m_source.at(m_position).isSpace()) {
            ++m_position;
        }
        if (m_position >= m_source.size()) {
            return {};
        }
        if (m_source.at(m_position) == u'{') {
            ++m_position;
            return parseUntil(u'}');
        }
        if (m_source.at(m_position) == u'\\') {
            return parseCommand();
        }
        return escapeCharacter(m_source.at(m_position++));
    }

    QString parseCommand()
    {
        ++m_position;
        const int commandStart = m_position;
        while (m_position < m_source.size() && m_source.at(m_position).isLetter()) {
            ++m_position;
        }
        QString command = m_source.mid(commandStart, m_position - commandStart);
        if (command.isEmpty() && m_position < m_source.size()) {
            command = m_source.mid(m_position++, 1);
        }

        static const QHash<QString, QString> symbols{
            {QStringLiteral("alpha"), QStringLiteral("α")},
            {QStringLiteral("beta"), QStringLiteral("β")},
            {QStringLiteral("gamma"), QStringLiteral("γ")},
            {QStringLiteral("delta"), QStringLiteral("δ")},
            {QStringLiteral("epsilon"), QStringLiteral("ε")},
            {QStringLiteral("theta"), QStringLiteral("θ")},
            {QStringLiteral("lambda"), QStringLiteral("λ")},
            {QStringLiteral("mu"), QStringLiteral("μ")},
            {QStringLiteral("pi"), QStringLiteral("π")},
            {QStringLiteral("rho"), QStringLiteral("ρ")},
            {QStringLiteral("sigma"), QStringLiteral("σ")},
            {QStringLiteral("tau"), QStringLiteral("τ")},
            {QStringLiteral("phi"), QStringLiteral("φ")},
            {QStringLiteral("chi"), QStringLiteral("χ")},
            {QStringLiteral("psi"), QStringLiteral("ψ")},
            {QStringLiteral("omega"), QStringLiteral("ω")},
            {QStringLiteral("Gamma"), QStringLiteral("Γ")},
            {QStringLiteral("Delta"), QStringLiteral("Δ")},
            {QStringLiteral("Theta"), QStringLiteral("Θ")},
            {QStringLiteral("Lambda"), QStringLiteral("Λ")},
            {QStringLiteral("Pi"), QStringLiteral("Π")},
            {QStringLiteral("Sigma"), QStringLiteral("Σ")},
            {QStringLiteral("Phi"), QStringLiteral("Φ")},
            {QStringLiteral("Psi"), QStringLiteral("Ψ")},
            {QStringLiteral("Omega"), QStringLiteral("Ω")},
            {QStringLiteral("times"), QStringLiteral("×")},
            {QStringLiteral("cdot"), QStringLiteral("·")},
            {QStringLiteral("pm"), QStringLiteral("±")},
            {QStringLiteral("mp"), QStringLiteral("∓")},
            {QStringLiteral("in"), QStringLiteral("∈")},
            {QStringLiteral("notin"), QStringLiteral("∉")},
            {QStringLiteral("le"), QStringLiteral("≤")},
            {QStringLiteral("leq"), QStringLiteral("≤")},
            {QStringLiteral("ge"), QStringLiteral("≥")},
            {QStringLiteral("geq"), QStringLiteral("≥")},
            {QStringLiteral("ne"), QStringLiteral("≠")},
            {QStringLiteral("neq"), QStringLiteral("≠")},
            {QStringLiteral("approx"), QStringLiteral("≈")},
            {QStringLiteral("infty"), QStringLiteral("∞")},
            {QStringLiteral("sum"), QStringLiteral("∑")},
            {QStringLiteral("prod"), QStringLiteral("∏")},
            {QStringLiteral("int"), QStringLiteral("∫")},
            {QStringLiteral("partial"), QStringLiteral("∂")},
            {QStringLiteral("nabla"), QStringLiteral("∇")},
            {QStringLiteral("rightarrow"), QStringLiteral("→")},
            {QStringLiteral("leftarrow"), QStringLiteral("←")},
            {QStringLiteral("leftrightarrow"), QStringLiteral("↔")},
            {QStringLiteral("Rightarrow"), QStringLiteral("⇒")},
            {QStringLiteral("Leftarrow"), QStringLiteral("⇐")},
            {QStringLiteral("Leftrightarrow"), QStringLiteral("⇔")},
            {QStringLiteral("ldots"), QStringLiteral("…")},
            {QStringLiteral("cdots"), QStringLiteral("⋯")},
        };

        if (symbols.contains(command)) {
            return symbols.value(command);
        }
        if (command == QStringLiteral("left") || command == QStringLiteral("right")) {
            return {};
        }
        if (command == QStringLiteral("operatorname")
            || command == QStringLiteral("mathrm")
            || command == QStringLiteral("text")) {
            return QStringLiteral("<span style=\"font-style:normal\">%1</span>")
                .arg(parseArgument());
        }
        if (command == QStringLiteral("mathbf")) {
            return QStringLiteral("<b>%1</b>").arg(parseArgument());
        }
        if (command == QStringLiteral("mathit")) {
            return QStringLiteral("<i>%1</i>").arg(parseArgument());
        }
        if (command == QStringLiteral("sqrt")) {
            return QStringLiteral("√<span style=\"text-decoration:overline\">%1</span>")
                .arg(parseArgument());
        }
        if (command == QStringLiteral("frac")) {
            const QString numerator = parseArgument();
            const QString denominator = parseArgument();
            return QStringLiteral(
                "<span style=\"vertical-align:middle\">"
                "<span style=\"text-decoration:underline\">%1</span>"
                "⁄<span>%2</span></span>")
                .arg(numerator, denominator);
        }
        if (command == QStringLiteral(",") || command == QStringLiteral(";")
            || command == QStringLiteral("quad") || command == QStringLiteral("qquad")) {
            return command == QStringLiteral("qquad")
                ? QStringLiteral("&#160;&#160;&#160;&#160;")
                : QStringLiteral("&#160;&#160;");
        }

        return QStringLiteral("<span style=\"color:#8B4A2F\">\\%1</span>")
            .arg(command.toHtmlEscaped());
    }

    QString m_source;
    qsizetype m_position = 0;
};

} // namespace

QString MathRenderer::toHtml(const QString &latex, bool displayMode)
{
    Parser parser(latex.trimmed());
    const QString content = parser.parse();
    const QString style = displayMode
        ? QStringLiteral(
            "font-family:'Cambria Math','STIX Two Math',serif;"
            "font-size:1.18em;color:#202724;background-color:#F4F1E9")
        : QStringLiteral(
            "font-family:'Cambria Math','STIX Two Math',serif;"
            "color:#202724");
    return QStringLiteral("<span style=\"%1\">%2</span>").arg(style, content);
}

} // namespace inkstill
