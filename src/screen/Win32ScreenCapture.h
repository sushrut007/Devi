#pragma once

#include <QByteArray>
#include <QImage>
#include <QRect>

namespace Devi {

class Win32ScreenCapture {
public:
    static QImage captureForegroundOrPrimary(const QRect& preferredRect = QRect(), int maxEdgePx = 1440);
    static QByteArray encodeJpeg(const QImage& image, int quality = 78);
    static int monitorCount();
    static QRect virtualDesktopBounds();
};

} // namespace Devi
