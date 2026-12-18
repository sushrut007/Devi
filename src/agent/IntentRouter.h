#pragma once

#include "automation/AutomationAction.h"

#include <QString>
#include <optional>

namespace Devi {

struct DeterministicIntent {
    enum class Kind {
        None,
        EmergencyStop,
        PauseScreenAccess,
        ResumeScreenAccess,
        SwitchToDictation,
        SwitchToCommand,
        DirectAutomation
    };
    Kind kind = Kind::None;
    AutomationAction action;
    QString replyText;
};

class IntentRouter {
public:
    static DeterministicIntent matchFastPath(const QString& input);
};

} // namespace Devi
