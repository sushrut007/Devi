#pragma once

#include "config/SettingsStore.h"

#include <QColor>
#include <QObject>

namespace Devi {

class ThemeManager : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool dark READ isDark NOTIFY themeChanged)
    Q_PROPERTY(int themeMode READ themeMode WRITE setThemeMode NOTIFY themeChanged)

    Q_PROPERTY(QColor bg READ bg NOTIFY themeChanged)
    Q_PROPERTY(QColor rail READ rail NOTIFY themeChanged)
    Q_PROPERTY(QColor surface READ surface NOTIFY themeChanged)
    Q_PROPERTY(QColor surfaceElevated READ surfaceElevated NOTIFY themeChanged)
    Q_PROPERTY(QColor ink READ ink NOTIFY themeChanged)
    Q_PROPERTY(QColor muted READ muted NOTIFY themeChanged)
    Q_PROPERTY(QColor line READ line NOTIFY themeChanged)
    Q_PROPERTY(QColor hover READ hover NOTIFY themeChanged)
    Q_PROPERTY(QColor accent READ accent NOTIFY themeChanged)
    Q_PROPERTY(QColor accentSoft READ accentSoft NOTIFY themeChanged)
    Q_PROPERTY(QColor good READ good NOTIFY themeChanged)
    Q_PROPERTY(QColor warn READ warn NOTIFY themeChanged)
    Q_PROPERTY(QColor danger READ danger NOTIFY themeChanged)
    Q_PROPERTY(QColor floatingBg READ floatingBg NOTIFY themeChanged)
    Q_PROPERTY(QColor floatingBorder READ floatingBorder NOTIFY themeChanged)

public:
    explicit ThemeManager(SettingsStore* settings, QObject* parent = nullptr);

    bool isDark() const { return m_dark; }
    int themeMode() const;
    void setThemeMode(int mode);

    QColor bg() const { return m_dark ? QColor(QStringLiteral("#14161B")) : QColor(QStringLiteral("#FFFFFF")); }
    QColor rail() const { return m_dark ? QColor(QStringLiteral("#0F1115")) : QColor(QStringLiteral("#F5F6F8")); }
    QColor surface() const { return m_dark ? QColor(QStringLiteral("#1B1E25")) : QColor(QStringLiteral("#F9FAFB")); }
    QColor surfaceElevated() const { return m_dark ? QColor(QStringLiteral("#222631")) : QColor(QStringLiteral("#FFFFFF")); }
    QColor ink() const { return m_dark ? QColor(QStringLiteral("#F3F4F6")) : QColor(QStringLiteral("#18191D")); }
    QColor muted() const { return m_dark ? QColor(QStringLiteral("#9CA3AF")) : QColor(QStringLiteral("#646771")); }
    QColor line() const { return m_dark ? QColor(QStringLiteral("#2C313D")) : QColor(QStringLiteral("#E5E7EB")); }
    QColor hover() const { return m_dark ? QColor(QStringLiteral("#272C37")) : QColor(QStringLiteral("#ECEEF2")); }
    QColor accent() const { return m_dark ? QColor(QStringLiteral("#60A5FA")) : QColor(QStringLiteral("#2563EB")); }
    QColor accentSoft() const { return m_dark ? QColor(QStringLiteral("#1E3A5F")) : QColor(QStringLiteral("#DBEAFE")); }
    QColor good() const { return m_dark ? QColor(QStringLiteral("#34D399")) : QColor(QStringLiteral("#059669")); }
    QColor warn() const { return m_dark ? QColor(QStringLiteral("#FBBF24")) : QColor(QStringLiteral("#D97706")); }
    QColor danger() const { return m_dark ? QColor(QStringLiteral("#F87171")) : QColor(QStringLiteral("#DC2626")); }
    QColor floatingBg() const { return m_dark ? QColor(QStringLiteral("#F2141D33")) : QColor(QStringLiteral("#F5FFFFFF")); }
    QColor floatingBorder() const { return m_dark ? QColor(QStringLiteral("#40FFFFFF")) : QColor(QStringLiteral("#2018191D")); }

signals:
    void themeChanged();

private:
    void refreshDarkFlag();
    static bool detectSystemDark();

    SettingsStore* m_settings = nullptr;
    bool m_dark = false;
};

} // namespace Devi
