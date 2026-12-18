#include "automation/Win32AutomationEngine.h"

#include "logging/DeviLogger.h"

#ifdef Q_OS_WIN
#include <Windows.h>
#include <ole2.h>
#include <shellapi.h>
#include <UIAutomation.h>
#endif

#include <QElapsedTimer>
#include <QHash>
#include <QMetaObject>
#include <QtConcurrent>
#include <thread>
#include <vector>

namespace Devi {

Win32AutomationEngine::Win32AutomationEngine(QObject* parent)
    : QObject(parent) {}

void Win32AutomationEngine::requestEmergencyStop() {
    if (!m_emergencyStop.exchange(true)) {
        qCWarning(lcDeviAuto) << "Emergency Stop requested!";
        emit emergencyStopTriggered();
    }
}

void Win32AutomationEngine::clearEmergencyStop() {
    m_emergencyStop.store(false);
}

void Win32AutomationEngine::executeAsync(const AutomationAction& action, int timeoutMs,
                                         std::function<void(AutomationResult)> callback) {
    (void)QtConcurrent::run([this, action, timeoutMs, cb = std::move(callback)]() mutable {
        AutomationResult res = executeSync(action, timeoutMs);
        QMetaObject::invokeMethod(this, [cb = std::move(cb), res = std::move(res)]() mutable {
            cb(std::move(res));
        }, Qt::QueuedConnection);
    });
}

AutomationResult Win32AutomationEngine::executeSync(const AutomationAction& action, int timeoutMs) {
    Q_UNUSED(timeoutMs);
    if (m_emergencyStop.load()) {
        return {false, true, QStringLiteral("EMERGENCY_STOP"), QStringLiteral("Aborted by Emergency Stop.")};
    }

    switch (action.type) {
    case ActionType::OpenApplication:
        return runOpenApplication(action.params[QStringLiteral("app")].toString());
    case ActionType::SwitchWindow:
        return runSwitchWindow(action.params[QStringLiteral("query")].toString());
    case ActionType::ClickElement:
        return runClickElement(action.params[QStringLiteral("name")].toString(),
                               action.params[QStringLiteral("automationId")].toString());
    case ActionType::ClickPoint:
        return runClickPoint(action.params[QStringLiteral("x")].toInt(),
                             action.params[QStringLiteral("y")].toInt());
    case ActionType::TypeText:
        return runTypeText(action.params[QStringLiteral("text")].toString());
    case ActionType::PressShortcut:
        return runPressShortcut(action.params[QStringLiteral("keys")].toString());
    case ActionType::Scroll:
        return runScroll(action.params[QStringLiteral("direction")].toString(QStringLiteral("down")),
                         action.params[QStringLiteral("amount")].toInt(3));
    case ActionType::BrowserAction: {
        const QString b = action.params[QStringLiteral("action")].toString().toLower();
        if (b == QLatin1String("new_tab")) return runPressShortcut(QStringLiteral("Ctrl+T"));
        if (b == QLatin1String("close_tab")) return runPressShortcut(QStringLiteral("Ctrl+W"));
        if (b == QLatin1String("focus_address_bar")) return runPressShortcut(QStringLiteral("Ctrl+L"));
        if (b == QLatin1String("next_tab")) return runPressShortcut(QStringLiteral("Ctrl+Tab"));
        if (b == QLatin1String("prev_tab")) return runPressShortcut(QStringLiteral("Ctrl+Shift+Tab"));
        return {false, false, QStringLiteral("UNSUPPORTED"), QStringLiteral("Unsupported browser action.")};
    }
    case ActionType::WaitMs:
        return runWaitMs(action.params[QStringLiteral("ms")].toInt(500));
    }
    return {false, false, QStringLiteral("UNKNOWN"), QStringLiteral("Unknown action.")};
}

AutomationResult Win32AutomationEngine::runOpenApplication(const QString& app) {
#ifdef Q_OS_WIN
    const QString key = app.trimmed().toLower();
    static const QHash<QString, QString> kAliases = {
        {QStringLiteral("notepad"), QStringLiteral("notepad.exe")},
        {QStringLiteral("calculator"), QStringLiteral("calc.exe")},
        {QStringLiteral("calc"), QStringLiteral("calc.exe")},
        {QStringLiteral("paint"), QStringLiteral("mspaint.exe")},
        {QStringLiteral("mspaint"), QStringLiteral("mspaint.exe")},
        {QStringLiteral("explorer"), QStringLiteral("explorer.exe")},
        {QStringLiteral("file explorer"), QStringLiteral("explorer.exe")},
        {QStringLiteral("chrome"), QStringLiteral("chrome.exe")},
        {QStringLiteral("google chrome"), QStringLiteral("chrome.exe")},
        {QStringLiteral("edge"), QStringLiteral("msedge.exe")},
        {QStringLiteral("microsoft edge"), QStringLiteral("msedge.exe")},
        {QStringLiteral("settings"), QStringLiteral("ms-settings:")},
        {QStringLiteral("youtube"), QStringLiteral("https://www.youtube.com")}
    };
    const QString target = kAliases.value(key, app.trimmed());
    const HINSTANCE res = ShellExecuteW(nullptr, L"open",
                                        reinterpret_cast<LPCWSTR>(target.utf16()),
                                        nullptr, nullptr, SW_SHOWNORMAL);
    if (reinterpret_cast<INT_PTR>(res) <= 32) {
        return {false, false, QStringLiteral("LAUNCH_FAILED"),
                QStringLiteral("Windows could not launch '%1' (code %2).").arg(target).arg(reinterpret_cast<INT_PTR>(res))};
    }
    return {true, false, {}, QStringLiteral("Opened %1").arg(target)};
#else
    Q_UNUSED(app);
    return {false, false, QStringLiteral("UNSUPPORTED"), QStringLiteral("Windows only.")};
#endif
}

AutomationResult Win32AutomationEngine::runSwitchWindow(const QString& query) {
#ifdef Q_OS_WIN
    struct SearchCtx {
        QString queryLower;
        HWND found = nullptr;
        QString foundTitle;
    } ctx{query.trimmed().toLower(), nullptr, {}};

    EnumWindows(
        [](HWND hwnd, LPARAM lparam) -> BOOL {
            if (!IsWindowVisible(hwnd)) return TRUE;
            wchar_t buf[512] = {};
            const int len = GetWindowTextW(hwnd, buf, 511);
            if (len <= 0) return TRUE;
            const QString title = QString::fromWCharArray(buf, len);
            auto* c = reinterpret_cast<SearchCtx*>(lparam);
            if (title.toLower().contains(c->queryLower)) {
                c->found = hwnd;
                c->foundTitle = title;
                return FALSE;
            }
            return TRUE;
        },
        reinterpret_cast<LPARAM>(&ctx));

    if (!ctx.found) {
        return {false, false, QStringLiteral("WINDOW_NOT_FOUND"),
                QStringLiteral("No visible window matching '%1'.").arg(query)};
    }
    if (IsIconic(ctx.found)) {
        ShowWindow(ctx.found, SW_RESTORE);
    }
    SetForegroundWindow(ctx.found);
    return {true, false, {}, QStringLiteral("Switched to '%1'").arg(ctx.foundTitle)};
#else
    Q_UNUSED(query);
    return {false, false, QStringLiteral("UNSUPPORTED"), QStringLiteral("Windows only.")};
#endif
}

AutomationResult Win32AutomationEngine::runClickElement(const QString& name, const QString& autoId) {
#ifdef Q_OS_WIN
    HWND fg = GetForegroundWindow();
    if (!fg) {
        return {false, false, QStringLiteral("NO_FOREGROUND"), QStringLiteral("No foreground window.")};
    }

    const HRESULT hrCo = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    IUIAutomation* uia = nullptr;
    AutomationResult result{false, false, QStringLiteral("ELEMENT_NOT_FOUND"),
                            QStringLiteral("Could not find element '%1'.").arg(name.isEmpty() ? autoId : name)};

    if (SUCCEEDED(CoCreateInstance(CLSID_CUIAutomation, nullptr, CLSCTX_INPROC_SERVER,
                                   IID_PPV_ARGS(&uia))) && uia) {
        IUIAutomationElement* root = nullptr;
        if (SUCCEEDED(uia->ElementFromHandle(fg, &root)) && root) {
            IUIAutomationCondition* cond = nullptr;
            VARIANT v{};
            v.vt = VT_BSTR;
            if (!autoId.isEmpty()) {
                v.bstrVal = SysAllocString(reinterpret_cast<const OLECHAR*>(autoId.utf16()));
                uia->CreatePropertyCondition(UIA_AutomationIdPropertyId, v, &cond);
            } else {
                v.bstrVal = SysAllocString(reinterpret_cast<const OLECHAR*>(name.utf16()));
                uia->CreatePropertyCondition(UIA_NamePropertyId, v, &cond);
            }
            SysFreeString(v.bstrVal);

            IUIAutomationElement* found = nullptr;
            if (cond && SUCCEEDED(root->FindFirst(TreeScope_Descendants, cond, &found)) && found) {
                if (m_emergencyStop.load()) {
                    result = {false, true, QStringLiteral("EMERGENCY_STOP"), QStringLiteral("Stopped before click.")};
                } else {
                    IUIAutomationInvokePattern* inv = nullptr;
                    if (SUCCEEDED(found->GetCurrentPatternAs(UIA_InvokePatternId, IID_PPV_ARGS(&inv))) && inv) {
                        if (SUCCEEDED(inv->Invoke())) {
                            result = {true, false, {}, QStringLiteral("Invoked '%1'").arg(name.isEmpty() ? autoId : name)};
                        }
                        inv->Release();
                    }
                    if (!result.ok) {
                        RECT rc{};
                        if (SUCCEEDED(found->get_CurrentBoundingRectangle(&rc)) && (rc.right > rc.left)) {
                            result = runClickPoint((rc.left + rc.right) / 2, (rc.top + rc.bottom) / 2);
                        }
                    }
                }
                found->Release();
            }
            if (cond) cond->Release();
            root->Release();
        }
        uia->Release();
    }
    if (SUCCEEDED(hrCo)) CoUninitialize();
    return result;
#else
    Q_UNUSED(name); Q_UNUSED(autoId);
    return {false, false, QStringLiteral("UNSUPPORTED"), QStringLiteral("Windows only.")};
#endif
}

AutomationResult Win32AutomationEngine::runClickPoint(int x, int y) {
#ifdef Q_OS_WIN
    if (m_emergencyStop.load()) {
        return {false, true, QStringLiteral("EMERGENCY_STOP"), QStringLiteral("Aborted.")};
    }
    const int vx = GetSystemMetrics(SM_XVIRTUALSCREEN);
    const int vy = GetSystemMetrics(SM_YVIRTUALSCREEN);
    const int vw = qMax(1, GetSystemMetrics(SM_CXVIRTUALSCREEN));
    const int vh = qMax(1, GetSystemMetrics(SM_CYVIRTUALSCREEN));

    const LONG nx = static_cast<LONG>(((x - vx) * 65535.0) / vw);
    const LONG ny = static_cast<LONG>(((y - vy) * 65535.0) / vh);

    INPUT inputs[3]{};
    inputs[0].type = INPUT_MOUSE;
    inputs[0].mi.dx = nx;
    inputs[0].mi.dy = ny;
    inputs[0].mi.dwFlags = MOUSEEVENTF_MOVE | MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_VIRTUALDESK;

    inputs[1].type = INPUT_MOUSE;
    inputs[1].mi.dwFlags = MOUSEEVENTF_LEFTDOWN;

    inputs[2].type = INPUT_MOUSE;
    inputs[2].mi.dwFlags = MOUSEEVENTF_LEFTUP;

    const UINT sent = SendInput(3, inputs, sizeof(INPUT));
    if (sent != 3) {
        return {false, false, QStringLiteral("SENDINPUT_FAILED"),
                QStringLiteral("SendInput click failed (UIPI or blocked).")};
    }
    return {true, false, {}, QStringLiteral("Clicked (%1, %2)").arg(x).arg(y)};
#else
    Q_UNUSED(x); Q_UNUSED(y);
    return {false, false, QStringLiteral("UNSUPPORTED"), QStringLiteral("Windows only.")};
#endif
}

AutomationResult Win32AutomationEngine::runTypeText(const QString& text) {
#ifdef Q_OS_WIN
    const auto utf16 = text.toStdU16String();
    for (size_t i = 0; i < utf16.size(); ++i) {
        if (m_emergencyStop.load()) {
            return {false, true, QStringLiteral("EMERGENCY_STOP"), QStringLiteral("Typing stopped by Emergency Stop.")};
        }
        const char16_t ch = utf16[i];
        INPUT inp[2]{};
        if (ch == u'\n') {
            inp[0].type = INPUT_KEYBOARD;
            inp[0].ki.wVk = VK_RETURN;
            inp[1].type = INPUT_KEYBOARD;
            inp[1].ki.wVk = VK_RETURN;
            inp[1].ki.dwFlags = KEYEVENTF_KEYUP;
        } else {
            inp[0].type = INPUT_KEYBOARD;
            inp[0].ki.wScan = static_cast<WORD>(ch);
            inp[0].ki.dwFlags = KEYEVENTF_UNICODE;
            inp[1].type = INPUT_KEYBOARD;
            inp[1].ki.wScan = static_cast<WORD>(ch);
            inp[1].ki.dwFlags = KEYEVENTF_UNICODE | KEYEVENTF_KEYUP;
        }
        if (SendInput(2, inp, sizeof(INPUT)) != 2) {
            return {false, false, QStringLiteral("SENDINPUT_FAILED"),
                    QStringLiteral("Keystroke injection blocked (check if target is elevated).")};
        }
        if ((i % 12) == 11) {
            std::this_thread::sleep_for(std::chrono::milliseconds(4));
        }
    }
    return {true, false, {}, QStringLiteral("Typed %1 characters").arg(text.size())};
#else
    Q_UNUSED(text);
    return {false, false, QStringLiteral("UNSUPPORTED"), QStringLiteral("Windows only.")};
#endif
}

AutomationResult Win32AutomationEngine::runPressShortcut(const QString& keys) {
#ifdef Q_OS_WIN
    if (m_emergencyStop.load()) {
        return {false, true, QStringLiteral("EMERGENCY_STOP"), QStringLiteral("Aborted.")};
    }
    std::vector<WORD> vks;
    const QStringList parts = keys.split(QLatin1Char('+'), Qt::SkipEmptyParts);
    for (const QString& raw : parts) {
        const QString p = raw.trimmed().toUpper();
        if (p == QLatin1String("CTRL") || p == QLatin1String("CONTROL")) vks.push_back(VK_CONTROL);
        else if (p == QLatin1String("SHIFT")) vks.push_back(VK_SHIFT);
        else if (p == QLatin1String("ALT")) vks.push_back(VK_MENU);
        else if (p == QLatin1String("WIN") || p == QLatin1String("META")) vks.push_back(VK_LWIN);
        else if (p == QLatin1String("ENTER") || p == QLatin1String("RETURN")) vks.push_back(VK_RETURN);
        else if (p == QLatin1String("TAB")) vks.push_back(VK_TAB);
        else if (p == QLatin1String("ESC") || p == QLatin1String("ESCAPE")) vks.push_back(VK_ESCAPE);
        else if (p == QLatin1String("SPACE")) vks.push_back(VK_SPACE);
        else if (p == QLatin1String("DELETE") || p == QLatin1String("DEL")) vks.push_back(VK_DELETE);
        else if (p == QLatin1String("UP")) vks.push_back(VK_UP);
        else if (p == QLatin1String("DOWN")) vks.push_back(VK_DOWN);
        else if (p == QLatin1String("LEFT")) vks.push_back(VK_LEFT);
        else if (p == QLatin1String("RIGHT")) vks.push_back(VK_RIGHT);
        else if (p.startsWith(QLatin1Char('F')) && p.size() <= 3) {
            bool ok = false;
            const int n = p.mid(1).toInt(&ok);
            if (ok && n >= 1 && n <= 24) vks.push_back(static_cast<WORD>(VK_F1 + n - 1));
        } else if (p.size() == 1) {
            const QChar c = p.at(0);
            if ((c >= QLatin1Char('A') && c <= QLatin1Char('Z')) ||
                (c >= QLatin1Char('0') && c <= QLatin1Char('9'))) {
                vks.push_back(static_cast<WORD>(c.unicode()));
            }
        }
    }
    if (vks.empty()) {
        return {false, false, QStringLiteral("INVALID_SHORTCUT"),
                QStringLiteral("Could not parse shortcut '%1'.").arg(keys)};
    }

    std::vector<INPUT> seq;
    seq.reserve(vks.size() * 2);
    for (WORD vk : vks) {
        INPUT in{};
        in.type = INPUT_KEYBOARD;
        in.ki.wVk = vk;
        seq.push_back(in);
    }
    for (auto it = vks.rbegin(); it != vks.rend(); ++it) {
        INPUT in{};
        in.type = INPUT_KEYBOARD;
        in.ki.wVk = *it;
        in.ki.dwFlags = KEYEVENTF_KEYUP;
        seq.push_back(in);
    }
    if (SendInput(static_cast<UINT>(seq.size()), seq.data(), sizeof(INPUT)) != seq.size()) {
        return {false, false, QStringLiteral("SENDINPUT_FAILED"), QStringLiteral("Shortcut SendInput failed.")};
    }
    return {true, false, {}, QStringLiteral("Pressed %1").arg(keys)};
#else
    Q_UNUSED(keys);
    return {false, false, QStringLiteral("UNSUPPORTED"), QStringLiteral("Windows only.")};
#endif
}

AutomationResult Win32AutomationEngine::runScroll(const QString& direction, int amount) {
#ifdef Q_OS_WIN
    if (m_emergencyStop.load()) {
        return {false, true, QStringLiteral("EMERGENCY_STOP"), QStringLiteral("Aborted.")};
    }
    const int steps = qBound(1, amount, 20);
    const bool up = direction.trimmed().toLower() == QLatin1String("up");
    INPUT in{};
    in.type = INPUT_MOUSE;
    in.mi.dwFlags = MOUSEEVENTF_WHEEL;
    in.mi.mouseData = static_cast<DWORD>(WHEEL_DELTA * steps * (up ? 1 : -1));
    if (SendInput(1, &in, sizeof(INPUT)) != 1) {
        return {false, false, QStringLiteral("SENDINPUT_FAILED"), QStringLiteral("Scroll failed.")};
    }
    return {true, false, {}, QStringLiteral("Scrolled %1").arg(direction)};
#else
    Q_UNUSED(direction); Q_UNUSED(amount);
    return {false, false, QStringLiteral("UNSUPPORTED"), QStringLiteral("Windows only.")};
#endif
}

AutomationResult Win32AutomationEngine::runWaitMs(int ms) {
    const int total = qBound(10, ms, 10000);
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < total) {
        if (m_emergencyStop.load()) {
            return {false, true, QStringLiteral("EMERGENCY_STOP"), QStringLiteral("Wait aborted.")};
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
    return {true, false, {}, QStringLiteral("Waited %1 ms").arg(total)};
}

} // namespace Devi
