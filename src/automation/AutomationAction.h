#pragma once

#include "core/Result.h"

#include <QJsonObject>
#include <QString>

namespace Devi {

enum class ActionType {
    OpenApplication,
    SwitchWindow,
    ClickElement,
    ClickPoint,
    TypeText,
    PressShortcut,
    Scroll,
    BrowserAction,
    WaitMs
};

enum class RiskLevel {
    Low,
    Medium,
    High
};

struct AutomationAction {
    ActionType type = ActionType::WaitMs;
    QString rawName;
    QJsonObject params;

    QString targetDescription() const;
    static Result<AutomationAction> parse(const QString& toolName, const QJsonObject& args);
};

struct AutomationResult {
    bool ok = false;
    bool cancelled = false;
    QString errorCode;
    QString message;
};

} // namespace Devi
