#include "ui/DeviIconProvider.h"

#include <QColor>
#include <QPainter>
#include <QSvgRenderer>
#include <QUrlQuery>

namespace Devi {

DeviIconProvider::DeviIconProvider()
    : QQuickImageProvider(QQuickImageProvider::Pixmap) {}

QPixmap DeviIconProvider::requestPixmap(const QString& id, QSize* size, const QSize& requestedSize) {
    const int qIdx = id.indexOf(QLatin1Char('?'));
    const QString name = (qIdx >= 0) ? id.left(qIdx) : id;
    QColor tint(QStringLiteral("#FFFFFF"));
    if (qIdx >= 0) {
        const QUrlQuery q(id.mid(qIdx + 1));
        if (q.hasQueryItem(QStringLiteral("color"))) {
            const QColor parsed(q.queryItemValue(QStringLiteral("color")));
            if (parsed.isValid()) {
                tint = parsed;
            }
        }
    }

    const int w = requestedSize.width() > 0 ? requestedSize.width() : 24;
    const int h = requestedSize.height() > 0 ? requestedSize.height() : 24;
    if (size) {
        *size = QSize(w, h);
    }

    QPixmap pm(w, h);
    pm.fill(Qt::transparent);

    const QString resPath = QStringLiteral(":/icons/%1.svg").arg(name);
    QSvgRenderer renderer(resPath);
    if (!renderer.isValid()) {
        return pm;
    }

    QPainter painter(&pm);
    painter.setRenderHint(QPainter::Antialiasing, true);
    renderer.render(&painter, QRectF(0, 0, w, h));
    painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
    painter.fillRect(pm.rect(), tint);
    painter.end();
    return pm;
}

} // namespace Devi
