#pragma once

#include "core/DocumentFile.h"
#include "core/RecoveryStore.h"

#include <QObject>
#include <QQuickTextDocument>
#include <QTimer>
#include <QUrl>
#include <QtQmlIntegration/qqmlintegration.h>

#include <memory>

class QTextDocument;

namespace inkstill {

class MarkdownHighlighter;

class DocumentController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString filePath READ filePath NOTIFY filePathChanged)
    Q_PROPERTY(QString displayName READ displayName NOTIFY filePathChanged)
    Q_PROPERTY(bool hasFilePath READ hasFilePath NOTIFY filePathChanged)
    Q_PROPERTY(bool dirty READ dirty NOTIFY dirtyChanged)
    Q_PROPERTY(int wordCount READ wordCount NOTIFY statisticsChanged)
    Q_PROPERTY(int characterCount READ characterCount NOTIFY statisticsChanged)
    Q_PROPERTY(QString lineEndingLabel READ lineEndingLabel NOTIFY formatChanged)
    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusMessageChanged)
    Q_PROPERTY(QString previewHtml READ previewHtml NOTIFY previewHtmlChanged)
    Q_PROPERTY(QString previewNotice READ previewNotice NOTIFY previewNoticeChanged)
    Q_PROPERTY(bool previewEnabled READ previewEnabled WRITE setPreviewEnabled NOTIFY previewEnabledChanged)

public:
    explicit DocumentController(QObject *parent = nullptr);
    ~DocumentController() override;

    [[nodiscard]] QString filePath() const;
    [[nodiscard]] QString displayName() const;
    [[nodiscard]] bool hasFilePath() const;
    [[nodiscard]] bool dirty() const;
    [[nodiscard]] int wordCount() const;
    [[nodiscard]] int characterCount() const;
    [[nodiscard]] QString lineEndingLabel() const;
    [[nodiscard]] QString statusMessage() const;
    [[nodiscard]] QString previewHtml() const;
    [[nodiscard]] QString previewNotice() const;
    [[nodiscard]] bool previewEnabled() const;
    void setPreviewEnabled(bool enabled);

    Q_INVOKABLE void attachDocument(QQuickTextDocument *quickDocument);
    Q_INVOKABLE bool openUrl(const QUrl &url);
    Q_INVOKABLE bool save();
    Q_INVOKABLE bool saveAs(const QUrl &url);
    Q_INVOKABLE void newDocument();
    Q_INVOKABLE void inspectExternalLink(const QUrl &url);

signals:
    void filePathChanged();
    void dirtyChanged();
    void statisticsChanged();
    void formatChanged();
    void statusMessageChanged();
    void previewHtmlChanged();
    void previewNoticeChanged();
    void previewEnabledChanged();

private:
    void setDirty(bool dirty);
    void setStatusMessage(const QString &message);
    void replaceDocumentText(const QString &text);
    void updateStatistics();
    void updatePreview();
    void writeRecovery();
    [[nodiscard]] bool saveToPath(const QString &path);

    QQuickTextDocument *m_quickDocument = nullptr;
    QTextDocument *m_document = nullptr;
    std::unique_ptr<MarkdownHighlighter> m_highlighter;
    QTimer m_statisticsTimer;
    QTimer m_previewTimer;
    QTimer m_recoveryTimer;
    RecoveryStore m_recoveryStore;
    QString m_documentId;
    QString m_filePath;
    QString m_statusMessage;
    QString m_previewHtml;
    QString m_previewNotice;
    DocumentFormat m_format;
    bool m_loading = false;
    bool m_dirty = false;
    bool m_previewEnabled = false;
    int m_wordCount = 0;
    int m_characterCount = 0;
};

} // namespace inkstill
