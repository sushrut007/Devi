#include "ui/ThemeManager.h"

#include <QGuiApplication>
#include <QSettings>
#include <QStyleHints>

namespace Devi {

ThemeManager::ThemeManager(SettingsStore* settings, QObject* parent)
    : QObject(parent)
    , m_settings(settings) {
    refreshDarkFlag();
    if (m_settings) {
        connect(m_settings, &SettingsStore::themeModeChanged, this, [this]() {
            refreshDarkFlag();
            emit themeChanged();
        });
    }
    if (qGuiApp && qGuiApp->styleHints()) {
        connect(qGuiApp->styleHints(), &QStyleHints::colorSchemeChanged, this, [this]() {
            if (m_settings && m_settings->themeMode() == SettingsStore::ThemeMode::System) {
                refreshDarkFlag();
                emit themeChanged();
            }
        });
    }
}

int ThemeManager::themeMode() const {
    return m_settings ? static_cast<int>(m_settings->themeMode()) : 0;
}

void ThemeManager::setThemeMode(int mode) {
    if (!m_settings) {
        return;
    }
    const auto clamped = qBound(0, mode, 2);
    m_settings->setThemeMode(static_cast<SettingsStore::ThemeMode>(clamped));
}

void ThemeManager::refreshDarkFlag() {
    if (!m_settings) {
        m_dark = detectSystemDark();
        return;
    }
    switch (m_settings->themeMode()) {
    case SettingsStore::ThemeMode::Light:
        m_dark = false;
        break;
    case SettingsStore::ThemeMode::Dark:
        m_dark = true;
        break;
    case SettingsStore::ThemeMode::System:
        m_dark = detectSystemDark();
        break;
    }
}

bool ThemeManager::detectSystemDark() {
    if (qGuiApp && qGuiApp->styleHints()) {
        const auto scheme = qGuiApp->styleHints()->colorScheme();
        if (scheme == Qt::ColorScheme::Dark) {
            return true;
        }
        if (scheme == Qt::ColorScheme::Light) {
            return false;
        }
    }
#ifdef Q_OS_WIN
    QSettings reg(QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize"),
                  QSettings::NativeFormat);
    return reg.value(QStringLiteral("AppsUseLightTheme"), 1).toInt() == 0;
#else
    return false;
#endif
}

} // namespace Devi
