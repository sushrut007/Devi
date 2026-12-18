#pragma once

#include "screen/ScreenTypes.h"

namespace Devi {

class Win32UIAInspector {
public:
    static bool queryForegroundWindowMeta(quint64& hwndOut, quint32& pidOut,
                                          QString& processNameOut, QString& titleOut,
                                          QRect& rectOut, double& dpiScaleOut);

    static QVector<UIElementInfo> inspectForegroundElements(int maxElements = 75,
                                                            int maxDepth = 6,
                                                            int timeBudgetMs = 450);
};

} // namespace Devi
