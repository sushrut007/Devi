#include "agent/ToolRegistry.h"

#include <QJsonArray>

namespace Devi {

namespace {
QJsonObject propStr(const QString& desc) {
    return QJsonObject{{QStringLiteral("type"), QStringLiteral("string")},
                       {QStringLiteral("description"), desc}};
}
QJsonObject propInt(const QString& desc) {
    return QJsonObject{{QStringLiteral("type"), QStringLiteral("integer")},
                       {QStringLiteral("description"), desc}};
}
QJsonObject schemaObj(const QJsonObject& props, const QStringList& required = {}) {
    QJsonObject s{{QStringLiteral("type"), QStringLiteral("object")},
                  {QStringLiteral("properties"), props}};
    if (!required.isEmpty()) {
        s[QStringLiteral("required")] = QJsonArray::fromStringList(required);
    }
    return s;
}
} // namespace

QVector<AIToolDefinition> ToolRegistry::desktopTools() {
    return {
        {QStringLiteral("read_screen"),
         QStringLiteral("Inspect the current active window, visible UI controls, and optionally capture a screenshot."),
         schemaObj({{QStringLiteral("includeScreenshot"),
                     QJsonObject{{QStringLiteral("type"), QStringLiteral("boolean")},
                                 {QStringLiteral("description"), QStringLiteral("Request visual screenshot if permitted.")}}}})},

        {QStringLiteral("open_application"),
         QStringLiteral("Open an application by name (e.g. notepad, calculator, chrome, edge, explorer)."),
         schemaObj({{QStringLiteral("app"), propStr(QStringLiteral("Application name or executable"))}},
                   {QStringLiteral("app")})},

        {QStringLiteral("switch_window"),
         QStringLiteral("Bring a visible window matching the title query to the foreground."),
         schemaObj({{QStringLiteral("query"), propStr(QStringLiteral("Substring of target window title"))}},
                   {QStringLiteral("query")})},

        {QStringLiteral("click_element"),
         QStringLiteral("Click an interactive UI control in the active window by accessible name or automationId."),
         schemaObj({{QStringLiteral("name"), propStr(QStringLiteral("Accessible control name"))},
                    {QStringLiteral("automationId"), propStr(QStringLiteral("UIA AutomationId"))},
                    {QStringLiteral("effect"), propStr(QStringLiteral("Optional semantic effect e.g. send, delete"))}})},

        {QStringLiteral("click_point"),
         QStringLiteral("Click physical screen coordinates (x, y) on the virtual desktop."),
         schemaObj({{QStringLiteral("x"), propInt(QStringLiteral("X screen coordinate"))},
                    {QStringLiteral("y"), propInt(QStringLiteral("Y screen coordinate"))},
                    {QStringLiteral("effect"), propStr(QStringLiteral("Optional semantic effect"))}},
                   {QStringLiteral("x"), QStringLiteral("y")})},

        {QStringLiteral("type_text"),
         QStringLiteral("Type Unicode text into the currently focused field."),
         schemaObj({{QStringLiteral("text"), propStr(QStringLiteral("Text to type"))},
                    {QStringLiteral("effect"), propStr(QStringLiteral("Optional semantic effect"))}},
                   {QStringLiteral("text")})},

        {QStringLiteral("press_shortcut"),
         QStringLiteral("Press a keyboard shortcut chord such as Ctrl+T, Ctrl+L, Win+D, Enter, or Alt+Tab."),
         schemaObj({{QStringLiteral("keys"), propStr(QStringLiteral("Shortcut chord"))},
                    {QStringLiteral("effect"), propStr(QStringLiteral("Optional semantic effect"))}},
                   {QStringLiteral("keys")})},

        {QStringLiteral("scroll"),
         QStringLiteral("Scroll the active view up or down."),
         schemaObj({{QStringLiteral("direction"), propStr(QStringLiteral("'up' or 'down'"))},
                    {QStringLiteral("amount"), propInt(QStringLiteral("Wheel steps (1-10)"))}},
                   {QStringLiteral("direction")})},

        {QStringLiteral("browser_action"),
         QStringLiteral("Control browser tabs safely: new_tab, close_tab, focus_address_bar, next_tab, prev_tab."),
         schemaObj({{QStringLiteral("action"), propStr(QStringLiteral("Tab action name"))}},
                   {QStringLiteral("action")})},

        {QStringLiteral("wait_ms"),
         QStringLiteral("Wait briefly for UI transitions (100-5000 ms)."),
         schemaObj({{QStringLiteral("ms"), propInt(QStringLiteral("Milliseconds to wait"))}},
                   {QStringLiteral("ms")})}
    };
}

} // namespace Devi
