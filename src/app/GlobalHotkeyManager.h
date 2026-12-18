#pragma once

#include <QAbstractNativeEventFilter>
#include <QHash>
#include <QObject>
#include <QString>
#include <QStringList>

namespace Devi {

class GlobalHotkeyManager : public QObject, public QAbstractNativeEventFilter {
    Q_OBJECT
public:
    explicit GlobalHotkeyManager(QObject* parent = nullptr);
    ~GlobalHotkeyManager() override;

    void registerBindings(const QString& floatingBarHotkey, const QString& emergencyStopHotkey);
    void unregisterAll();
    QStringList conflictWarnings() const { return m_conflicts; }

    bool nativeEventFilter(const QByteArray& eventType, void* message, qintptr* result) override;

signals:
    void floatingBarHotkeyPressed();
    void emergencyStopHotkeyPressed();
    void conflictsChanged(const QStringList& conflicts);

private:
    bool tryRegister(int id, const QString& chord);
    QHash<int, QString> m_registered;
    QStringList m_conflicts;
};

} // namespace Devi
