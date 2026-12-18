#include "automation/RiskClassifier.h"

#include <QRegularExpression>

namespace Devi {

namespace {
bool matchesConsequentialKeyword(const QString& text) {
    static const QRegularExpression re(
        QStringLiteral(R"(\b(delete|remove|erase|format|uninstall|send|submit|pay|purchase|checkout|buy|transfer|shutdown|restart|security|password|admin|elevat|cmd|powershell|pwsh|regedit|diskpart|terminal)\b)"),
        QRegularExpression::CaseInsensitiveOption);
    return re.match(text).hasMatch();
}
} // namespace

RiskAssessment RiskClassifier::evaluate(const AutomationAction& action,
                                        SettingsStore::ApprovalPolicy policy,
                                        const QString& activeWindowTitle) {
    RiskAssessment res;
    const QString target = action.targetDescription();
    const QString effect = action.params[QStringLiteral("effect")].toString();

    switch (action.type) {
    case ActionType::WaitMs:
    case ActionType::SwitchWindow:
    case ActionType::Scroll:
        res.level = RiskLevel::Low;
        res.reason = QStringLiteral("Non-destructive navigation/scroll action.");
        break;

    case ActionType::OpenApplication: {
        const QString app = target.toLower();
        if (matchesConsequentialKeyword(app) || app.contains(QLatin1String(".bat")) ||
            app.contains(QLatin1String(".ps1")) || app.contains(QLatin1String(".cmd"))) {
            res.level = RiskLevel::High;
            res.reason = QStringLiteral("Launching shell or system administration tool.");
        } else {
            res.level = RiskLevel::Low;
            res.reason = QStringLiteral("Opening standard application.");
        }
        break;
    }

    case ActionType::BrowserAction: {
        const QString b = target.toLower();
        if (b == QLatin1String("close_tab")) {
            res.level = RiskLevel::Medium;
            res.reason = QStringLiteral("Closing a browser tab.");
        } else {
            res.level = RiskLevel::Low;
            res.reason = QStringLiteral("Browser tab navigation.");
        }
        break;
    }

    case ActionType::ClickElement:
    case ActionType::ClickPoint:
        if (matchesConsequentialKeyword(target) || matchesConsequentialKeyword(effect) ||
            matchesConsequentialKeyword(activeWindowTitle)) {
            res.level = RiskLevel::High;
            res.reason = QStringLiteral("Target or effect involves a consequential action (%1).").arg(target);
        } else {
            res.level = RiskLevel::Medium;
            res.reason = QStringLiteral("UI click interaction.");
        }
        break;

    case ActionType::TypeText:
        if (matchesConsequentialKeyword(effect)) {
            res.level = RiskLevel::High;
            res.reason = QStringLiteral("Typing into consequential action.");
        } else {
            res.level = RiskLevel::Medium;
            res.reason = QStringLiteral("Typing text into active window.");
        }
        break;

    case ActionType::PressShortcut: {
        const QString k = target.toLower();
        if (k.contains(QLatin1String("alt+f4")) || k.contains(QLatin1String("delete")) ||
            k.contains(QLatin1String("win+r")) || matchesConsequentialKeyword(effect)) {
            res.level = RiskLevel::High;
            res.reason = QStringLiteral("Shortcut '%1' may close windows, delete items, or open Run.").arg(target);
        } else if (k.contains(QLatin1String("enter")) && matchesConsequentialKeyword(activeWindowTitle)) {
            res.level = RiskLevel::High;
            res.reason = QStringLiteral("Submitting inside sensitive window.");
        } else {
            res.level = RiskLevel::Medium;
            res.reason = QStringLiteral("Keyboard shortcut execution.");
        }
        break;
    }
    }

    switch (policy) {
    case SettingsStore::ApprovalPolicy::AskAll:
        res.requiresApproval = true;
        break;
    case SettingsStore::ApprovalPolicy::AskMediumAndHigh:
        res.requiresApproval = (res.level != RiskLevel::Low);
        break;
    case SettingsStore::ApprovalPolicy::AskHighRiskOnly:
        res.requiresApproval = (res.level == RiskLevel::High);
        break;
    }
    return res;
}

QString RiskClassifier::riskLabel(RiskLevel level) {
    switch (level) {
    case RiskLevel::Low: return QStringLiteral("LOW");
    case RiskLevel::Medium: return QStringLiteral("MEDIUM");
    case RiskLevel::High: return QStringLiteral("HIGH");
    }
    return QStringLiteral("MEDIUM");
}

} // namespace Devi
