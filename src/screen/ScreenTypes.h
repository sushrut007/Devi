#pragma once

#include <QByteArray>
#include <QJsonArray>
#include <QJsonObject>
#include <QRect>
#include <QString>
#include <QVector>

namespace Devi {

struct UIElementInfo {
    QString name;
    QString controlType;
    QString automationId;
    QString value;
    QRect boundingRect;
    bool enabled = true;
    bool focusable = false;
};

struct ScreenSnapshot {
    qint64 capturedAtMs = 0;
    bool accessBlocked = false;
    QString blockReason;

    quint64 windowHandle = 0;
    quint32 processId = 0;
    QString processName;
    QString windowTitle;
    QRect windowRect;
    double dpiScale = 1.0;
    int monitorCount = 1;
    QRect virtualDesktopRect;

    QVector<UIElementInfo> elements;
    QByteArray screenshotJpeg;

    QJsonObject toContextJson() const {
        QJsonObject obj;
        obj[QStringLiteral("accessBlocked")] = accessBlocked;
        if (accessBlocked) {
            obj[QStringLiteral("blockReason")] = blockReason;
            return obj;
        }
        obj[QStringLiteral("windowTitle")] = windowTitle;
        obj[QStringLiteral("processName")] = processName;
        obj[QStringLiteral("processId")] = static_cast<qint64>(processId);
        obj[QStringLiteral("dpiScale")] = dpiScale;
        obj[QStringLiteral("monitorCount")] = monitorCount;
        obj[QStringLiteral("windowRect")] = QJsonObject{
            {QStringLiteral("x"), windowRect.x()},
            {QStringLiteral("y"), windowRect.y()},
            {QStringLiteral("w"), windowRect.width()},
            {QStringLiteral("h"), windowRect.height()}
        };

        QJsonArray arr;
        for (const auto& el : elements) {
            QJsonObject e;
            e[QStringLiteral("type")] = el.controlType;
            if (!el.name.isEmpty()) e[QStringLiteral("name")] = el.name;
            if (!el.automationId.isEmpty()) e[QStringLiteral("id")] = el.automationId;
            if (!el.value.isEmpty()) e[QStringLiteral("value")] = el.value;
            e[QStringLiteral("enabled")] = el.enabled;
            e[QStringLiteral("rect")] = QJsonObject{
                {QStringLiteral("x"), el.boundingRect.x()},
                {QStringLiteral("y"), el.boundingRect.y()},
                {QStringLiteral("w"), el.boundingRect.width()},
                {QStringLiteral("h"), el.boundingRect.height()}
            };
            arr.push_back(e);
        }
        obj[QStringLiteral("elements")] = arr;
        return obj;
    }
};

} // namespace Devi
