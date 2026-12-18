#include "automation/AutomationAction.h"

#include <QJsonDocument>

namespace Devi {

QString AutomationAction::targetDescription() const {
    switch (type) {
    case ActionType::OpenApplication:
        return params[QStringLiteral("app")].toString();
    case ActionType::SwitchWindow:
        return params[QStringLiteral("query")].toString();
    case ActionType::ClickElement:
        return params[QStringLiteral("name")].toString().isEmpty()
            ? params[QStringLiteral("automationId")].toString()
            : params[QStringLiteral("name")].toString();
    case ActionType::ClickPoint:
        return QStringLiteral("(%1, %2)").arg(params[QStringLiteral("x")].toInt())
                                        .arg(params[QStringLiteral("y")].toInt());
    case ActionType::TypeText:
        return QStringLiteral("\"%1\"").arg(params[QStringLiteral("text")].toString().left(60));
    case ActionType::PressShortcut:
        return params[QStringLiteral("keys")].toString();
    case ActionType::Scroll:
        return QStringLiteral("%1 (%2)").arg(params[QStringLiteral("direction")].toString(),
                                             QString::number(params[QStringLiteral("amount")].toInt(3)));
    case ActionType::BrowserAction:
        return params[QStringLiteral("action")].toString();
    case ActionType::WaitMs:
        return QStringLiteral("%1 ms").arg(params[QStringLiteral("ms")].toInt(500));
    }
    return rawName;
}

Result<AutomationAction> AutomationAction::parse(const QString& toolName, const QJsonObject& args) {
    AutomationAction act;
    act.rawName = toolName;
    act.params = args;

    if (toolName == QLatin1String("open_application")) {
        if (args[QStringLiteral("app")].toString().trimmed().isEmpty()) {
            return Result<AutomationAction>::fail(QStringLiteral("INVALID_ARGS"),
                                                  QStringLiteral("open_application requires 'app'."));
        }
        act.type = ActionType::OpenApplication;
        return Result<AutomationAction>::ok(act);
    }
    if (toolName == QLatin1String("switch_window")) {
        if (args[QStringLiteral("query")].toString().trimmed().isEmpty()) {
            return Result<AutomationAction>::fail(QStringLiteral("INVALID_ARGS"),
                                                  QStringLiteral("switch_window requires 'query'."));
        }
        act.type = ActionType::SwitchWindow;
        return Result<AutomationAction>::ok(act);
    }
    if (toolName == QLatin1String("click_element")) {
        if (args[QStringLiteral("name")].toString().trimmed().isEmpty() &&
            args[QStringLiteral("automationId")].toString().trimmed().isEmpty()) {
            return Result<AutomationAction>::fail(QStringLiteral("INVALID_ARGS"),
                                                  QStringLiteral("click_element requires 'name' or 'automationId'."));
        }
        act.type = ActionType::ClickElement;
        return Result<AutomationAction>::ok(act);
    }
    if (toolName == QLatin1String("click_point")) {
        if (!args.contains(QStringLiteral("x")) || !args.contains(QStringLiteral("y"))) {
            return Result<AutomationAction>::fail(QStringLiteral("INVALID_ARGS"),
                                                  QStringLiteral("click_point requires numeric 'x' and 'y'."));
        }
        act.type = ActionType::ClickPoint;
        return Result<AutomationAction>::ok(act);
    }
    if (toolName == QLatin1String("type_text")) {
        if (!args.contains(QStringLiteral("text"))) {
            return Result<AutomationAction>::fail(QStringLiteral("INVALID_ARGS"),
                                                  QStringLiteral("type_text requires 'text'."));
        }
        act.type = ActionType::TypeText;
        return Result<AutomationAction>::ok(act);
    }
    if (toolName == QLatin1String("press_shortcut")) {
        if (args[QStringLiteral("keys")].toString().trimmed().isEmpty()) {
            return Result<AutomationAction>::fail(QStringLiteral("INVALID_ARGS"),
                                                  QStringLiteral("press_shortcut requires 'keys'."));
        }
        act.type = ActionType::PressShortcut;
        return Result<AutomationAction>::ok(act);
    }
    if (toolName == QLatin1String("scroll")) {
        act.type = ActionType::Scroll;
        return Result<AutomationAction>::ok(act);
    }
    if (toolName == QLatin1String("browser_action")) {
        const QString b = args[QStringLiteral("action")].toString().trimmed().toLower();
        if (b != QLatin1String("new_tab") && b != QLatin1String("close_tab") &&
            b != QLatin1String("focus_address_bar") && b != QLatin1String("next_tab") &&
            b != QLatin1String("prev_tab")) {
            return Result<AutomationAction>::fail(QStringLiteral("INVALID_ARGS"),
                                                  QStringLiteral("Unsupported browser_action '%1'.").arg(b));
        }
        act.type = ActionType::BrowserAction;
        return Result<AutomationAction>::ok(act);
    }
    if (toolName == QLatin1String("wait_ms")) {
        act.type = ActionType::WaitMs;
        return Result<AutomationAction>::ok(act);
    }

    return Result<AutomationAction>::fail(QStringLiteral("UNKNOWN_ACTION"),
                                          QStringLiteral("Unsupported automation action: %1").arg(toolName));
}

} // namespace Devi
