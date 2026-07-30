#include "markdown/CodeSyntax.h"
#include "markdown/MarkdownPreviewRenderer.h"
#include "markdown/MathRenderer.h"

#include <QDir>
#include <QFile>
#include <QImage>
#include <QTemporaryDir>
#include <QtTest>

class MarkdownRendererTest : public QObject
{
    Q_OBJECT

private slots:
    void recognizesFenceAliases();
    void highlightsLanguageTokensWithoutColoringStringContents();
    void highlightsYamlKeysWithValidSpans();
    void rendersCommonMathCommandsSafely();
    void rendersLegacyBracketedMath();
    void labelsAndHighlightsFencedCode();
    void allowsImagesInsideDocumentFolder();
    void constrainsLargeImagesWithoutUpscalingSmallImages();
    void blocksRemoteAndEscapingImages();
    void ignoresMathInsideCode();
};

void MarkdownRendererTest::recognizesFenceAliases()
{
    QCOMPARE(
        inkstill::CodeSyntax::languageFromName(QStringLiteral("cpp")),
        inkstill::CodeLanguage::Cpp);
    QCOMPARE(
        inkstill::CodeSyntax::languageFromName(QStringLiteral("typescript title=app.ts")),
        inkstill::CodeLanguage::TypeScript);
    QCOMPARE(
        inkstill::CodeSyntax::languageFromName(QStringLiteral("unknown-language")),
        inkstill::CodeLanguage::Plain);
}

void MarkdownRendererTest::highlightsLanguageTokensWithoutColoringStringContents()
{
    const QString line = QStringLiteral("const value = \"return 42\"; // return");
    const auto spans = inkstill::CodeSyntax::highlightLine(
        line,
        inkstill::CodeLanguage::JavaScript);
    QVERIFY(spans.size() >= 3);

    const int stringStart = line.indexOf(u'"');
    const int stringEnd = line.lastIndexOf(u'"');
    int containedKeywordSpans = 0;
    for (const auto &span : spans) {
        if (span.start > stringStart && span.start < stringEnd) {
            ++containedKeywordSpans;
        }
    }
    QCOMPARE(containedKeywordSpans, 0);
}

void MarkdownRendererTest::highlightsYamlKeysWithValidSpans()
{
    const QString line = QStringLiteral("title: \"Inkstill\"");
    const auto spans = inkstill::CodeSyntax::highlightLine(
        line,
        inkstill::CodeLanguage::Yaml);
    QVERIFY(!spans.isEmpty());
    for (const auto &span : spans) {
        QVERIFY(span.start >= 0);
        QVERIFY(span.length > 0);
        QVERIFY(span.start + span.length <= line.size());
    }
}

void MarkdownRendererTest::rendersCommonMathCommandsSafely()
{
    const QString html = inkstill::MathRenderer::toHtml(
        QStringLiteral(R"(\frac{x_1}{2} \times \operatorname{median})"),
        true);
    QVERIFY(html.contains(QStringLiteral("x<sub>1</sub>")));
    QVERIFY(html.contains(QStringLiteral("×")));
    QVERIFY(html.contains(QStringLiteral("median")));

    const QString escaped = inkstill::MathRenderer::toHtml(
        QStringLiteral(R"(\text{<script>})"),
        false);
    QVERIFY(!escaped.contains(QStringLiteral("<script>")));
    QVERIFY(escaped.contains(QStringLiteral("&lt;script&gt;")));
}

void MarkdownRendererTest::rendersLegacyBracketedMath()
{
    const auto result = inkstill::MarkdownPreviewRenderer::render(
        QStringLiteral(
            R"([ M_z(y,x)=\operatorname{median}_{(u,v)\in 3\times3} I_z(y+v,x+u) ])"));
    QVERIFY(result.html.contains(QStringLiteral("median")));
    QVERIFY(result.html.contains(QStringLiteral("∈")));
    QVERIFY(result.html.contains(QStringLiteral("×")));
    QVERIFY(!result.html.contains(QStringLiteral("\\operatorname")));
}

void MarkdownRendererTest::labelsAndHighlightsFencedCode()
{
    const auto result = inkstill::MarkdownPreviewRenderer::render(
        QStringLiteral("```cpp\nconst int answer = 42;\n```"));
    QVERIFY(result.html.contains(QStringLiteral(">C++</span>")));
    QVERIFY(result.html.contains(QStringLiteral("#7c4d8b"), Qt::CaseInsensitive));
}

void MarkdownRendererTest::allowsImagesInsideDocumentFolder()
{
    QTemporaryDir temporary;
    QVERIFY(temporary.isValid());
    QDir root(temporary.path());
    QVERIFY(root.mkpath(QStringLiteral("assets")));

    QFile document(root.filePath(QStringLiteral("note.md")));
    QVERIFY(document.open(QIODevice::WriteOnly));
    document.close();
    QFile image(root.filePath(QStringLiteral("assets/preview.png")));
    QVERIFY(image.open(QIODevice::WriteOnly));
    image.write(QByteArray::fromBase64(
        "iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAQAAAC1HAwCAAAAC0lEQVR42mNk"
        "YAAAAAYAAjCB0C8AAAAASUVORK5CYII="));
    image.close();

    const auto result = inkstill::MarkdownPreviewRenderer::render(
        QStringLiteral("![Preview](assets/preview.png)"),
        document.fileName());
    QCOMPARE(result.blockedImages, 0);
    QVERIFY(result.html.contains(QStringLiteral("file:///")));
}

void MarkdownRendererTest::constrainsLargeImagesWithoutUpscalingSmallImages()
{
    QTemporaryDir temporary;
    QVERIFY(temporary.isValid());
    QDir root(temporary.path());
    const QString documentPath = root.filePath(QStringLiteral("note.md"));
    QFile document(documentPath);
    QVERIFY(document.open(QIODevice::WriteOnly));
    document.close();

    QImage large(1200, 600, QImage::Format_RGB32);
    large.fill(Qt::white);
    QVERIFY(large.save(root.filePath(QStringLiteral("large.png"))));
    QImage small(32, 32, QImage::Format_RGB32);
    small.fill(Qt::white);
    QVERIFY(small.save(root.filePath(QStringLiteral("small.png"))));

    const auto result = inkstill::MarkdownPreviewRenderer::render(
        QStringLiteral("![Large](large.png)\n\n![Small](small.png)"),
        documentPath);
    QVERIFY2(
        result.html.contains(QStringLiteral("width=\"680\"")),
        qPrintable(result.html));
    QVERIFY(result.html.contains(QStringLiteral("height=\"340\"")));
    QVERIFY(!result.html.contains(QStringLiteral("width=\"32\"")));
}

void MarkdownRendererTest::blocksRemoteAndEscapingImages()
{
    QTemporaryDir temporary;
    QVERIFY(temporary.isValid());
    QDir root(temporary.path());
    QVERIFY(root.mkpath(QStringLiteral("notes")));
    QFile document(root.filePath(QStringLiteral("notes/note.md")));
    QVERIFY(document.open(QIODevice::WriteOnly));
    document.close();
    QFile outside(root.filePath(QStringLiteral("outside.png")));
    QVERIFY(outside.open(QIODevice::WriteOnly));
    outside.close();

    const auto result = inkstill::MarkdownPreviewRenderer::render(
        QStringLiteral(
            "![Remote](https://example.com/tracker.png)\n"
            "![Outside](../outside.png)"),
        document.fileName());
    QCOMPARE(result.blockedImages, 2);
    QVERIFY(!result.html.contains(QStringLiteral("https://example.com")));
    QVERIFY(!result.html.contains(QStringLiteral("outside.png")));
}

void MarkdownRendererTest::ignoresMathInsideCode()
{
    const auto result = inkstill::MarkdownPreviewRenderer::render(
        QStringLiteral("`$x_1$`\n\n```python\nvalue = \"$x_2$\"\n```"));
    QVERIFY(result.html.contains(QStringLiteral("$x_1$")));
    QVERIFY(result.html.contains(QStringLiteral("$x_2$")));
}

QTEST_MAIN(MarkdownRendererTest)
#include "tst_MarkdownRenderer.moc"
