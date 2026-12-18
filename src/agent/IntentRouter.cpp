#include "agent/IntentRouter.h"

#include <QJsonObject>

namespace Devi {

DeterministicIntent IntentRouter::matchFastPath(const QString& input) {
    const QString norm = input.trimmed().toLower();
    if (norm.isEmpty()) return {};

    if (norm == QLatin1String("stop") || norm == QLatin1String("cancel") || norm == QLatin1String("ruko")) {
        return {DeterministicIntent::Kind::EmergencyStop, {}, QStringLiteral("Stopped.")};
    }
    if (norm == QLatin1String("pause screen") || norm == QLatin1String("pause screen access")) {
        return {DeterministicIntent::Kind::PauseScreenAccess, {}, QStringLiteral("Screen access paused.")};
    }
    if (norm == QLatin1String("resume screen") || norm == QLatin1String("resume screen access")) {
        return {DeterministicIntent::Kind::ResumeScreenAccess, {}, QStringLiteral("Screen access resumed.")};
    }
    if (norm == QLatin1String("switch to dictation") || norm == QLatin1String("dictation mode")) {
        return {DeterministicIntent::Kind::SwitchToDictation, {}, QStringLiteral("Switched to Dictation mode.")};
    }
    if (norm == QLatin1String("switch to ai command") || norm == QLatin1String("command mode")) {
        return {DeterministicIntent::Kind::SwitchToCommand, {}, QStringLiteral("Switched to AI Command mode.")};
    }

    auto makeOpen = [](const QString& app, const QString& label) -> DeterministicIntent {
        AutomationAction act;
        act.type = ActionType::OpenApplication;
        act.rawName = QStringLiteral("open_application");
        act.params = QJsonObject{{QStringLiteral("app"), app}};
        return {DeterministicIntent::Kind::DirectAutomation, act, QStringLiteral("Opening %1.").arg(label)};
    };

    if (norm == QLatin1String("open notepad") || norm == QLatin1String("notepad kholo")) {
        return makeOpen(QStringLiteral("notepad"), QStringLiteral("Notepad"));
    }
    if (norm == QLatin1String("open calculator") || norm == QLatin1String("calculator kholo") ||
        norm == QLatin1String("open calc")) {
        return makeOpen(QStringLiteral("calculator"), QStringLiteral("Calculator"));
    }
    if (norm == QLatin1String("open paint") || norm == QLatin1String("paint kholo")) {
        return makeOpen(QStringLiteral("paint"), QStringLiteral("Paint"));
    }
    if (norm == QLatin1String("show desktop") || norm == QLatin1String("desktop dikhao")) {
        AutomationAction act;
        act.type = ActionType::PressShortcut;
        act.rawName = QStringLiteral("press_shortcut");
        act.params = QJsonObject{{QStringLiteral("keys"), QStringLiteral("Win+D")}};
        return {DeterministicIntent::Kind::DirectAutomation, act, QStringLiteral("Showing desktop.")};
    }

    return {};
}

} // namespace Devi
