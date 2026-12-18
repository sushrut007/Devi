#pragma once

#include "automation/AutomationAction.h"
#include "config/SettingsStore.h"

#include <QString>

namespace Devi {

struct RiskAssessment {
    RiskLevel level = RiskLevel::Low;
    bool requiresApproval = false;
    QString reason;
};

class RiskClassifier {
public:
    static RiskAssessment evaluate(const AutomationAction& action,
                                   SettingsStore::ApprovalPolicy policy,
                                   const QString& activeWindowTitle = QString());

    static QString riskLabel(RiskLevel level);
};

} // namespace Devi
