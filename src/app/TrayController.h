#pragma once

#include <QObject>
#include <QSystemTrayIcon>

class QAction;
class QMenu;

namespace Devi {

class TrayController : public QObject {
    Q_OBJECT
public:
    explicit TrayController(QObject* parent = nullptr);
    ~TrayController() override;

    void show();
    void updateState(const QString& statusText, bool screenPaused, bool dictationMode);

signals:
    void openMainWindowRequested();
    void toggleFloatingBarRequested();
    void toggleVoiceModeRequested();
    void toggleScreenPauseRequested();
    void openSettingsRequested();
    void quitRequested();

private:
    QSystemTrayIcon* m_tray = nullptr;
    QMenu* m_menu = nullptr;
    QAction* m_statusAction = nullptr;
    QAction* m_modeAction = nullptr;
    QAction* m_pauseScreenAction = nullptr;
};

} // namespace Devi
