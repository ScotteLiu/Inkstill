#pragma once

#include <QString>

namespace inkstill {

class MathRenderer
{
public:
    [[nodiscard]] static QString toHtml(const QString &latex, bool displayMode);
};

} // namespace inkstill
