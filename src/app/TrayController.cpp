#include "app/TrayController.h"

#include <QAction>
#include <QIcon>
#include <QMenu>

namespace Devi {

TrayController::TrayController(QObject* parent)
    : QObject(parent)
    , m_tray(new QSystemTrayIcon(this))
    , m_menu(new QMenu()) {
    m_tray->setIcon(QIcon(QStringLiteral(":/icons/devi.svg")));
    m_tray->setToolTip(QStringLiteral("Devi — AI Desktop Assistant"));

    m_statusAction = m_menu->addAction(QStringLiteral("Status: Ready"));
    m_statusAction->setEnabled(false);
    m_menu->addSeparator();

    QAction* openAction = m_menu->addAction(QStringLiteral("Open Devi"));
    connect(openAction, &QAction::triggered, this, &TrayController::openMainWindowRequested);

    QAction* barAction = m_menu->addAction(QStringLiteral("Toggle Floating Bar"));
    connect(barAction, &QAction::triggered, this, &TrayController::toggleFloatingBarRequested);

    m_modeAction = m_menu->addAction(QStringLiteral("Mode: AI Command (Switch)"));
    connect(m_modeAction, &QAction::triggered, this, &TrayController::toggleVoiceModeRequested);

    m_pauseScreenAction = m_menu->addAction(QStringLiteral("Pause Screen Access"));
    m_pauseScreenAction->setCheckable(true);
    connect(m_pauseScreenAction, &QAction::triggered, this, &TrayController::toggleScreenPauseRequested);

    QAction* settingsAction = m_menu->addAction(QStringLiteral("Preferences"));
    connect(settingsAction, &QAction::triggered, this, &TrayController::openSettingsRequested);

    m_menu->addSeparator();
    QAction* quitAction = m_menu->addAction(QStringLiteral("Quit Devi"));
    connect(quitAction, &QAction::triggered, this, &TrayController::quitRequested);

    m_tray->setContextMenu(m_menu);
    connect(m_tray, &QSystemTrayIcon::activated, this,
            [this](QSystemTrayIcon::ActivationReason reason) {
                if (reason == QSystemTrayIcon::Trigger || reason == QSystemTrayIcon::DoubleClick) {
                    emit openMainWindowRequested();
                }
            });
}

TrayController::~TrayController() {
    if (m_tray) {
        m_tray->hide();
    }
    delete m_menu;
}

void TrayController::show() {
    if (QSystemTrayIcon::isSystemTrayAvailable()) {
        m_tray->show();
    }
}

void TrayController::updateState(const QString& statusText, bool screenPaused, bool dictationMode) {
    if (m_statusAction) {
        m_statusAction->setText(QStringLiteral("Status: %1").arg(statusText));
    }
    if (m_modeAction) {
        m_modeAction->setText(dictationMode
                                  ? QStringLiteral("Mode: Dictation (Switch to AI Command)")
                                  : QStringLiteral("Mode: AI Command (Switch to Dictation)"));
    }
    if (m_pauseScreenAction) {
        m_pauseScreenAction->setChecked(screenPaused);
    }
    if (m_tray) {
        m_tray->setToolTip(QStringLiteral("Devi — %1").arg(statusText));
    }
}

} // namespace Devi
