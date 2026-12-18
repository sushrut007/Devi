#include "ui/FloatingWindowHelper.h"

#ifdef Q_OS_WIN
#include <Windows.h>
#endif

#include <QGuiApplication>
#include <QRect>
#include <QScreen>
#include <QWindow>

namespace Devi {

FloatingWindowHelper::FloatingWindowHelper(QObject* parent)
    : QObject(parent) {}

void FloatingWindowHelper::applyNonActivatingStyle(QWindow* window, bool nonActivating) {
#ifdef Q_OS_WIN
    if (!window) return;
    HWND hwnd = reinterpret_cast<HWND>(window->winId());
    if (!hwnd) return;
    LONG_PTR ex = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
    if (nonActivating) {
        ex |= (WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW);
    } else {
        ex &= ~WS_EX_NOACTIVATE;
    }
    SetWindowLongPtrW(hwnd, GWL_EXSTYLE, ex);
#else
    Q_UNUSED(window); Q_UNUSED(nonActivating);
#endif
}

QPoint FloatingWindowHelper::clampToAvailableScreen(const QPoint& desired, int width, int height) const {
    QScreen* screen = QGuiApplication::screenAt(desired);
    if (!screen) screen = QGuiApplication::primaryScreen();
    if (!screen) return desired;

    const QRect avail = screen->availableGeometry();
    const int x = qBound(avail.left() + 8, desired.x(), avail.right() - width - 8);
    const int y = qBound(avail.top() + 8, desired.y(), avail.bottom() - height - 8);
    return QPoint(x, y);
}

QPoint FloatingWindowHelper::defaultBottomCenterPosition(int width, int height) const {
    QScreen* screen = QGuiApplication::primaryScreen();
    if (!screen) return QPoint(400, 600);
    const QRect avail = screen->availableGeometry();
    const int x = avail.left() + (avail.width() - width) / 2;
    const int y = avail.bottom() - height - 28;
    return QPoint(x, y);
}

} // namespace Devi
