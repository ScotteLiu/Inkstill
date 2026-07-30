#pragma once

#include <QString>

namespace inkstill {

struct PreviewRenderResult
{
    QString html;
    int blockedImages = 0;
};

class MarkdownPreviewRenderer
{
public:
    [[nodiscard]] static PreviewRenderResult render(
        const QString &markdown,
        const QString &documentPath = {});
};

} // namespace inkstill
