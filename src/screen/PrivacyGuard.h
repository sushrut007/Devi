#pragma once

#include "config/SettingsStore.h"

#include <QString>

namespace Devi {

class PrivacyGuard {
public:
    explicit PrivacyGuard(SettingsStore* settings);

    void setPaused(bool paused) { m_paused = paused; }
    bool isPaused() const { return m_paused; }

    bool canInspectScreen(const QString& processName, const QString& windowTitle,
                          QString* outReason = nullptr) const;

    bool canCaptureScreenshot(bool isCloudProvider, const QString& processName,
                              const QString& windowTitle, QString* outReason = nullptr) const;

private:
    SettingsStore* m_settings = nullptr;
    bool m_paused = false;
};

} // namespace Devi
