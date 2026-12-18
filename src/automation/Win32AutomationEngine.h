#pragma once

#include "automation/AutomationAction.h"

#include <QObject>
#include <atomic>
#include <functional>

namespace Devi {

class Win32AutomationEngine : public QObject {
    Q_OBJECT
public:
    explicit Win32AutomationEngine(QObject* parent = nullptr);

    void requestEmergencyStop();
    void clearEmergencyStop();
    bool isEmergencyStopRequested() const { return m_emergencyStop.load(); }

    void executeAsync(const AutomationAction& action, int timeoutMs,
                      std::function<void(AutomationResult)> callback);

    // Synchronous execution helper (for background worker or isolated tests)
    AutomationResult executeSync(const AutomationAction& action, int timeoutMs);

signals:
    void emergencyStopTriggered();

private:
    AutomationResult runOpenApplication(const QString& app);
    AutomationResult runSwitchWindow(const QString& query);
    AutomationResult runClickElement(const QString& name, const QString& autoId);
    AutomationResult runClickPoint(int x, int y);
    AutomationResult runTypeText(const QString& text);
    AutomationResult runPressShortcut(const QString& keys);
    AutomationResult runScroll(const QString& direction, int amount);
    AutomationResult runWaitMs(int ms);

    std::atomic<bool> m_emergencyStop{false};
};

} // namespace Devi
