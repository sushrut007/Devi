#pragma once

#include <QObject>
#include <QPoint>

class QWindow;

namespace Devi {

class FloatingWindowHelper : public QObject {
    Q_OBJECT
public:
    explicit FloatingWindowHelper(QObject* parent = nullptr);

    Q_INVOKABLE void applyNonActivatingStyle(QWindow* window, bool nonActivating);
    Q_INVOKABLE QPoint clampToAvailableScreen(const QPoint& desired, int width, int height) const;
    Q_INVOKABLE QPoint defaultBottomCenterPosition(int width, int height) const;
};

} // namespace Devi
