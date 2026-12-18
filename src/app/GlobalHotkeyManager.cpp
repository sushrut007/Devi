#include "app/GlobalHotkeyManager.h"

#include "logging/DeviLogger.h"

#ifdef Q_OS_WIN
#include <Windows.h>
#endif

#include <QCoreApplication>

namespace Devi {

namespace {
constexpr int kFloatingBarId = 0x4401;
constexpr int kEmergencyStopId = 0x4402;

bool parseWinHotKey(const QString& chord, unsigned int& modsOut, unsigned int& vkOut) {
#ifdef Q_OS_WIN
    modsOut = MOD_NOREPEAT;
    vkOut = 0;
    const QStringList parts = chord.split(QLatin1Char('+'), Qt::SkipEmptyParts);
    for (const QString& raw : parts) {
        const QString p = raw.trimmed().toUpper();
        if (p == QLatin1String("CTRL") || p == QLatin1String("CONTROL")) modsOut |= MOD_CONTROL;
        else if (p == QLatin1String("SHIFT")) modsOut |= MOD_SHIFT;
        else if (p == QLatin1String("ALT")) modsOut |= MOD_ALT;
        else if (p == QLatin1String("WIN") || p == QLatin1String("META")) modsOut |= MOD_WIN;
        else if (p == QLatin1String("SPACE")) vkOut = VK_SPACE;
        else if (p == QLatin1String("ESCAPE") || p == QLatin1String("ESC")) vkOut = VK_ESCAPE;
        else if (p.startsWith(QLatin1Char('F')) && p.size() <= 3) {
            bool ok = false;
            const int n = p.mid(1).toInt(&ok);
            if (ok && n >= 1 && n <= 24) vkOut = static_cast<unsigned int>(VK_F1 + n - 1);
        } else if (p.size() == 1) {
            const QChar c = p.at(0);
            if ((c >= QLatin1Char('A') && c <= QLatin1Char('Z')) ||
                (c >= QLatin1Char('0') && c <= QLatin1Char('9'))) {
                vkOut = static_cast<unsigned int>(c.unicode());
            }
        }
    }
    return vkOut != 0;
#else
    Q_UNUSED(chord); Q_UNUSED(modsOut); Q_UNUSED(vkOut);
    return false;
#endif
}
} // namespace

GlobalHotkeyManager::GlobalHotkeyManager(QObject* parent)
    : QObject(parent) {
    if (auto* app = QCoreApplication::instance()) {
        app->installNativeEventFilter(this);
    }
}

GlobalHotkeyManager::~GlobalHotkeyManager() {
    unregisterAll();
    if (auto* app = QCoreApplication::instance()) {
        app->removeNativeEventFilter(this);
    }
}

void GlobalHotkeyManager::unregisterAll() {
#ifdef Q_OS_WIN
    for (auto it = m_registered.constBegin(); it != m_registered.constEnd(); ++it) {
        UnregisterHotKey(nullptr, it.key());
    }
#endif
    m_registered.clear();
}

bool GlobalHotkeyManager::tryRegister(int id, const QString& chord) {
#ifdef Q_OS_WIN
    unsigned int mods = 0;
    unsigned int vk = 0;
    if (!parseWinHotKey(chord, mods, vk)) {
        m_conflicts.push_back(QStringLiteral("Invalid shortcut format: %1").arg(chord));
        return false;
    }
    if (!RegisterHotKey(nullptr, id, mods, vk)) {
        const DWORD err = GetLastError();
        qCWarning(lcDeviCore) << "RegisterHotKey failed for" << chord << "err=" << err;
        m_conflicts.push_back(QStringLiteral("Shortcut '%1' is already in use by another app").arg(chord));
        return false;
    }
    m_registered.insert(id, chord);
    return true;
#else
    Q_UNUSED(id); Q_UNUSED(chord);
    return false;
#endif
}

void GlobalHotkeyManager::registerBindings(const QString& floatingBarHotkey,
                                           const QString& emergencyStopHotkey) {
    unregisterAll();
    m_conflicts.clear();
    if (!floatingBarHotkey.trimmed().isEmpty()) {
        tryRegister(kFloatingBarId, floatingBarHotkey.trimmed());
    }
    if (!emergencyStopHotkey.trimmed().isEmpty()) {
        tryRegister(kEmergencyStopId, emergencyStopHotkey.trimmed());
    }
    emit conflictsChanged(m_conflicts);
}

bool GlobalHotkeyManager::nativeEventFilter(const QByteArray& eventType, void* message, qintptr* result) {
    Q_UNUSED(result);
#ifdef Q_OS_WIN
    if (eventType == "windows_generic_MSG" || eventType == "windows_dispatcher_MSG") {
        const auto* msg = static_cast<const MSG*>(message);
        if (msg && msg->message == WM_HOTKEY) {
            if (msg->wParam == kFloatingBarId) {
                emit floatingBarHotkeyPressed();
                return true;
            }
            if (msg->wParam == kEmergencyStopId) {
                emit emergencyStopHotkeyPressed();
                return true;
            }
        }
    }
#else
    Q_UNUSED(eventType); Q_UNUSED(message);
#endif
    return false;
}

} // namespace Devi
