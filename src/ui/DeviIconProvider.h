#pragma once

#include <QQuickImageProvider>

namespace Devi {

class DeviIconProvider : public QQuickImageProvider {
public:
    DeviIconProvider();
    QPixmap requestPixmap(const QString& id, QSize* size, const QSize& requestedSize) override;
};

} // namespace Devi
