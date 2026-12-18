#pragma once

#include "ai/AITypes.h"

#include <QVector>

namespace Devi {

class ToolRegistry {
public:
    static QVector<AIToolDefinition> desktopTools();
};

} // namespace Devi
