#pragma once

#include "screen/PrivacyGuard.h"
#include "screen/ScreenTypes.h"

#include <QObject>
#include <functional>

namespace Devi {

class ScreenContextService : public QObject {
    Q_OBJECT
public:
    ScreenContextService(SettingsStore* settings, QObject* parent = nullptr);

    PrivacyGuard& privacyGuard() { return m_privacy; }
    const PrivacyGuard& privacyGuard() const { return m_privacy; }

    void captureContextAsync(bool includeScreenshot, bool isCloudProvider,
                             std::function<void(ScreenSnapshot)> callback);

private:
    PrivacyGuard m_privacy;
};

} // namespace Devi
