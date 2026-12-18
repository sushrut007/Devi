#include "screen/ScreenContextService.h"

#include "screen/Win32ScreenCapture.h"
#include "screen/Win32UIAInspector.h"

#include <QDateTime>
#include <QMetaObject>
#include <QtConcurrent>

namespace Devi {

ScreenContextService::ScreenContextService(SettingsStore* settings, QObject* parent)
    : QObject(parent)
    , m_privacy(settings) {}

void ScreenContextService::captureContextAsync(bool includeScreenshot, bool isCloudProvider,
                                                 std::function<void(ScreenSnapshot)> callback) {
    const int monitors = Win32ScreenCapture::monitorCount();
    const QRect vdesk = Win32ScreenCapture::virtualDesktopBounds();

    (void)QtConcurrent::run([this, includeScreenshot, isCloudProvider, monitors, vdesk,
                             cb = std::move(callback)]() mutable {
        ScreenSnapshot snap;
        snap.capturedAtMs = QDateTime::currentMSecsSinceEpoch();
        snap.monitorCount = monitors;
        snap.virtualDesktopRect = vdesk;

        Win32UIAInspector::queryForegroundWindowMeta(snap.windowHandle, snap.processId,
                                                     snap.processName, snap.windowTitle,
                                                     snap.windowRect, snap.dpiScale);

        QString reason;
        if (!m_privacy.canInspectScreen(snap.processName, snap.windowTitle, &reason)) {
            snap.accessBlocked = true;
            snap.blockReason = reason;
        } else {
            snap.elements = Win32UIAInspector::inspectForegroundElements();
            if (includeScreenshot &&
                m_privacy.canCaptureScreenshot(isCloudProvider, snap.processName, snap.windowTitle, nullptr)) {
                const QImage img = Win32ScreenCapture::captureForegroundOrPrimary(snap.windowRect, 1440);
                snap.screenshotJpeg = Win32ScreenCapture::encodeJpeg(img, 76);
            }
        }

        QMetaObject::invokeMethod(this, [cb = std::move(cb), snap = std::move(snap)]() mutable {
            cb(std::move(snap));
        }, Qt::QueuedConnection);
    });
}

} // namespace Devi
