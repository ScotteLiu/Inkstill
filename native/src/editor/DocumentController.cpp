#include "editor/DocumentController.h"

#include "editor/MarkdownHighlighter.h"
#include "markdown/MarkdownPreviewRenderer.h"

#include <QFileInfo>
#include <QQuickTextDocument>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTextDocument>
#include <QUuid>

namespace inkstill {

DocumentController::DocumentController(QObject *parent)
    : QObject(parent)
    , m_recoveryStore(
          QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
          + QStringLiteral("/recovery"))
    , m_documentId(QUuid::createUuid().toString(QUuid::WithoutBraces))
{
    m_statisticsTimer.setInterval(120);
    m_statisticsTimer.setSingleShot(true);
    connect(&m_statisticsTimer, &QTimer::timeout, this, &DocumentController::updateStatistics);

    m_previewTimer.setInterval(180);
    m_previewTimer.setSingleShot(true);
    connect(&m_previewTimer, &QTimer::timeout, this, &DocumentController::updatePreview);

    m_recoveryTimer.setInterval(800);
    m_recoveryTimer.setSingleShot(true);
    connect(&m_recoveryTimer, &QTimer::timeout, this, &DocumentController::writeRecovery);
}

DocumentController::~DocumentController() = default;

QString DocumentController::filePath() const
{
    return m_filePath;
}

QString DocumentController::displayName() const
{
    return m_filePath.isEmpty()
        ? QStringLiteral("Untitled.md")
        : QFileInfo(m_filePath).fileName();
}

bool DocumentController::hasFilePath() const
{
    return !m_filePath.isEmpty();
}

bool DocumentController::dirty() const
{
    return m_dirty;
}

int DocumentController::wordCount() const
{
    return m_wordCount;
}

int DocumentController::characterCount() const
{
    return m_characterCount;
}

QString DocumentController::lineEndingLabel() const
{
    return m_format.lineEnding == LineEnding::CrLf
        ? QStringLiteral("CRLF")
        : QStringLiteral("LF");
}

QString DocumentController::statusMessage() const
{
    return m_statusMessage;
}

QString DocumentController::previewHtml() const
{
    return m_previewHtml;
}

QString DocumentController::previewNotice() const
{
    return m_previewNotice;
}

bool DocumentController::previewEnabled() const
{
    return m_previewEnabled;
}

void DocumentController::setPreviewEnabled(bool enabled)
{
    if (m_previewEnabled == enabled) {
        return;
    }
    m_previewEnabled = enabled;
    emit previewEnabledChanged();
    if (enabled) {
        m_previewTimer.start(0);
    } else {
        m_previewTimer.stop();
    }
}

void DocumentController::attachDocument(QQuickTextDocument *quickDocument)
{
    if (quickDocument == m_quickDocument) {
        return;
    }

    if (m_document != nullptr) {
        disconnect(m_document, nullptr, this, nullptr);
    }

    m_highlighter.reset();
    m_quickDocument = quickDocument;
    m_document = quickDocument != nullptr ? quickDocument->textDocument() : nullptr;
    if (m_document == nullptr) {
        return;
    }

    m_highlighter = std::make_unique<MarkdownHighlighter>(m_document);
    connect(m_document, &QTextDocument::contentsChanged, this, [this] {
        if (!m_loading) {
            setDirty(true);
            m_recoveryTimer.start();
        }
        m_statisticsTimer.start();
        if (m_previewEnabled) {
            m_previewTimer.start();
        }
    });
    updateStatistics();
    if (m_previewEnabled) {
        updatePreview();
    }
}

bool DocumentController::openUrl(const QUrl &url)
{
    if (m_document == nullptr || !url.isLocalFile()) {
        setStatusMessage(QStringLiteral("Choose a local Markdown file."));
        return false;
    }

    QString error;
    const auto loaded = DocumentFile::load(url.toLocalFile(), &error);
    if (!loaded.has_value()) {
        setStatusMessage(error);
        return false;
    }

    m_filePath = loaded->path;
    m_format = loaded->format;
    m_documentId = QUuid::createUuid().toString(QUuid::WithoutBraces);
    replaceDocumentText(loaded->text);
    emit filePathChanged();
    emit formatChanged();
    setStatusMessage(
        loaded->format.mixedLineEndings
            ? QStringLiteral("Opened with mixed line endings; saving will normalize them.")
            : QStringLiteral("Opened %1").arg(displayName()));
    return true;
}

bool DocumentController::save()
{
    if (m_filePath.isEmpty()) {
        setStatusMessage(QStringLiteral("Choose where to save this document."));
        return false;
    }
    return saveToPath(m_filePath);
}

bool DocumentController::saveAs(const QUrl &url)
{
    if (!url.isLocalFile()) {
        setStatusMessage(QStringLiteral("Choose a local destination."));
        return false;
    }
    return saveToPath(url.toLocalFile());
}

void DocumentController::newDocument()
{
    m_filePath.clear();
    m_format = DocumentFormat{};
    m_documentId = QUuid::createUuid().toString(QUuid::WithoutBraces);
    replaceDocumentText(QString());
    emit filePathChanged();
    emit formatChanged();
    setStatusMessage(QStringLiteral("New document"));
}

void DocumentController::inspectExternalLink(const QUrl &url)
{
    setStatusMessage(
        url.isValid()
            ? QStringLiteral("External link requires confirmation: %1").arg(url.toString())
            : QStringLiteral("The link is invalid."));
}

void DocumentController::setDirty(bool dirty)
{
    if (m_dirty == dirty) {
        return;
    }
    m_dirty = dirty;
    if (m_document != nullptr) {
        m_document->setModified(dirty);
    }
    emit dirtyChanged();
}

void DocumentController::setStatusMessage(const QString &message)
{
    if (m_statusMessage == message) {
        return;
    }
    m_statusMessage = message;
    emit statusMessageChanged();
}

void DocumentController::replaceDocumentText(const QString &text)
{
    if (m_document == nullptr) {
        return;
    }

    m_loading = true;
    m_document->setPlainText(text);
    m_loading = false;
    setDirty(false);
    updateStatistics();
}

void DocumentController::updateStatistics()
{
    if (m_document == nullptr) {
        return;
    }

    const QString text = m_document->toPlainText();
    const QRegularExpression wordExpression(
        QStringLiteral(R"([\p{L}\p{N}]+(?:['’_-][\p{L}\p{N}]+)*)"));
    int words = 0;
    QRegularExpressionMatchIterator iterator = wordExpression.globalMatch(text);
    while (iterator.hasNext()) {
        iterator.next();
        ++words;
    }

    const int characters = text.size();
    if (words == m_wordCount && characters == m_characterCount) {
        return;
    }
    m_wordCount = words;
    m_characterCount = characters;
    emit statisticsChanged();
}

void DocumentController::updatePreview()
{
    if (!m_previewEnabled || m_document == nullptr) {
        return;
    }

    const QString markdown = m_document->toPlainText();
    if (markdown.size() > 2'000'000) {
        const QString message = QStringLiteral(
            "<h2>Preview paused</h2>"
            "<p>This document is larger than the live-preview safety threshold. "
            "Editing and saving remain available.</p>");
        if (!m_previewNotice.isEmpty()) {
            m_previewNotice.clear();
            emit previewNoticeChanged();
        }
        if (m_previewHtml != message) {
            m_previewHtml = message;
            emit previewHtmlChanged();
        }
        return;
    }

    const PreviewRenderResult rendered =
        MarkdownPreviewRenderer::render(markdown, m_filePath);
    const QString notice = rendered.blockedImages > 0
        ? QStringLiteral("%1 image(s) blocked by the local preview policy.")
              .arg(rendered.blockedImages)
        : QString();
    if (m_previewNotice != notice) {
        m_previewNotice = notice;
        emit previewNoticeChanged();
    }
    if (m_previewHtml != rendered.html) {
        m_previewHtml = rendered.html;
        emit previewHtmlChanged();
    }
}

void DocumentController::writeRecovery()
{
    if (!m_dirty || m_document == nullptr) {
        return;
    }

    QString error;
    const bool written = m_recoveryStore.write(
        RecoveryRecord{
            .id = m_documentId,
            .filePath = m_filePath,
            .text = m_document->toPlainText(),
            .format = m_format,
            .updatedAt = QDateTime::currentDateTimeUtc(),
        },
        &error);
    if (!written) {
        setStatusMessage(QStringLiteral("Recovery failed: %1").arg(error));
    }
}

bool DocumentController::saveToPath(const QString &path)
{
    if (m_document == nullptr) {
        return false;
    }

    QString error;
    if (!DocumentFile::saveAtomic(path, m_document->toPlainText(), m_format, &error)) {
        setStatusMessage(error);
        return false;
    }

    const bool pathChanged = m_filePath != path;
    m_filePath = path;
    setDirty(false);
    m_recoveryTimer.stop();
    QString recoveryError;
    const bool recoveryDiscarded = m_recoveryStore.discard(
        m_documentId,
        &recoveryError);
    if (pathChanged) {
        emit filePathChanged();
    }
    setStatusMessage(
        recoveryDiscarded
            ? QStringLiteral("Saved %1").arg(displayName())
            : QStringLiteral("Saved, but recovery cleanup failed: %1").arg(recoveryError));
    return true;
}

} // namespace inkstill
