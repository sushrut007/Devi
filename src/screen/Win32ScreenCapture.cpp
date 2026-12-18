#include "screen/Win32ScreenCapture.h"

#ifdef Q_OS_WIN
#include <Windows.h>
#endif

#include <QBuffer>
#include <QGuiApplication>
#include <QScreen>

namespace Devi {

int Win32ScreenCapture::monitorCount() {
    return QGuiApplication::screens().size();
}

QRect Win32ScreenCapture::virtualDesktopBounds() {
#ifdef Q_OS_WIN
    return QRect(GetSystemMetrics(SM_XVIRTUALSCREEN),
                 GetSystemMetrics(SM_YVIRTUALSCREEN),
                 GetSystemMetrics(SM_CXVIRTUALSCREEN),
                 GetSystemMetrics(SM_CYVIRTUALSCREEN));
#else
    if (auto* s = QGuiApplication::primaryScreen()) {
        return s->virtualGeometry();
    }
    return QRect();
#endif
}

QImage Win32ScreenCapture::captureForegroundOrPrimary(const QRect& preferredRect, int maxEdgePx) {
#ifdef Q_OS_WIN
    QRect target = preferredRect;
    if (!target.isValid() || target.width() < 20 || target.height() < 20) {
        target = QRect(0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN));
    }
    if (!target.isValid() || target.width() <= 0 || target.height() <= 0) {
        return QImage();
    }

    HDC hScreen = GetDC(nullptr);
    if (!hScreen) return QImage();
    HDC hMem = CreateCompatibleDC(hScreen);
    HBITMAP hBmp = CreateCompatibleBitmap(hScreen, target.width(), target.height());
    HGDIOBJ oldObj = SelectObject(hMem, hBmp);
    BitBlt(hMem, 0, 0, target.width(), target.height(), hScreen, target.x(), target.y(), SRCCOPY | CAPTUREBLT);

    BITMAPINFOHEADER bi{};
    bi.biSize = sizeof(BITMAPINFOHEADER);
    bi.biWidth = target.width();
    bi.biHeight = -target.height(); // top-down
    bi.biPlanes = 1;
    bi.biBitCount = 32;
    bi.biCompression = BI_RGB;

    QImage img(target.width(), target.height(), QImage::Format_RGB32);
    GetDIBits(hMem, hBmp, 0, static_cast<UINT>(target.height()), img.bits(),
              reinterpret_cast<BITMAPINFO*>(&bi), DIB_RGB_COLORS);

    SelectObject(hMem, oldObj);
    DeleteObject(hBmp);
    DeleteDC(hMem);
    ReleaseDC(nullptr, hScreen);

    if (maxEdgePx > 0 && (img.width() > maxEdgePx || img.height() > maxEdgePx)) {
        img = img.scaled(maxEdgePx, maxEdgePx, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }
    return img;
#else
    Q_UNUSED(preferredRect); Q_UNUSED(maxEdgePx);
    return QImage();
#endif
}

QByteArray Win32ScreenCapture::encodeJpeg(const QImage& image, int quality) {
    if (image.isNull()) return QByteArray();
    QByteArray out;
    QBuffer buf(&out);
    buf.open(QIODevice::WriteOnly);
    image.save(&buf, "JPEG", qBound(30, quality, 95));
    return out;
}

} // namespace Devi
