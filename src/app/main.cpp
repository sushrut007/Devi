#include "agent/AgentOrchestrator.h"
#include "ai/AIProviderRegistry.h"
#include "app/GlobalHotkeyManager.h"
#include "app/SingleInstanceGuard.h"
#include "app/TrayController.h"
#include "automation/Win32AutomationEngine.h"
#include "config/SettingsStore.h"
#include "core/AppPaths.h"
#include "logging/DeviLogger.h"
#include "screen/ScreenContextService.h"
#include "security/CredentialStore.h"
#include "speech/DeviSpeechService.h"
#include "storage/HistoryStore.h"
#include "ui/DeviIconProvider.h"
#include "ui/FloatingWindowHelper.h"
#include "ui/ThemeManager.h"
#include "ui/viewmodels/AppViewModel.h"
#include "wakeword/WakeWordManager.h"

#include <QApplication>
#include <QDir>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTimer>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("Devi"));
    app.setOrganizationDomain(QStringLiteral("devi.local"));
    app.setApplicationName(QStringLiteral("Devi"));
    app.setApplicationVersion(QStringLiteral(DEVI_VERSION_STR));
    app.setQuitOnLastWindowClosed(false);
    app.setWindowIcon(QIcon(QStringLiteral(":/icons/devi.svg")));

    Devi::AppPaths::ensureDirectoriesExist();
    Devi::DeviLogger::initialize(Devi::AppPaths::logsDir(), Devi::DeviLogger::Level::Info);
    qCInfo(lcDeviCore) << "Starting Devi" << DEVI_VERSION_STR;

    Devi::SingleInstanceGuard instanceGuard;
    if (!instanceGuard.tryAcquire()) {
        qCInfo(lcDeviCore) << "Another Devi instance is active; activating it and exiting.";
        return 0;
    }

    Devi::SettingsStore settings;
    Devi::DeviLogger::setMinLevel(static_cast<Devi::DeviLogger::Level>(settings.logLevel()));

    Devi::HistoryStore history;
    history.initialize();
    Devi::CredentialStore credentials;
    Devi::ThemeManager themeManager(&settings);
    Devi::FloatingWindowHelper floatHelper;
    Devi::AppViewModel appVM(&settings, &history, &credentials);
    Devi::GlobalHotkeyManager globalHotkeys;
    Devi::DeviSpeechService speechService(&settings);
    Devi::WakeWordManager wakeManager(&settings, &speechService);
    Devi::AIProviderRegistry aiRegistry(&settings, &credentials);
    Devi::ScreenContextService screenService(&settings);
    Devi::Win32AutomationEngine automationEngine;
    Devi::AgentOrchestrator agent(&settings, &history, &aiRegistry, &screenService, &automationEngine);

    // Wire AI Command speech + typed commands -> AgentOrchestrator
    QObject::connect(&appVM, &Devi::AppViewModel::textCommandSubmitted, &agent,
                     [&](const QString& text) {
                         appVM.setAssistantResponse(QString(), QString());
                         agent.submitUserCommand(text);
                     });
    QObject::connect(&speechService, &Devi::DeviSpeechService::aiCommandRecognized, &agent,
                     [&](const QString& text) {
                         appVM.setAssistantResponse(QString(), QString());
                         agent.submitUserCommand(text);
                     });

    // Wire AgentOrchestrator -> AppViewModel
    QObject::connect(&agent, &Devi::AgentOrchestrator::stateChanged, &appVM,
                     [&](Devi::AgentOrchestrator::State st, const QString& phase) {
                         const bool busy = (st == Devi::AgentOrchestrator::State::AcquiringContext ||
                                            st == Devi::AgentOrchestrator::State::Reasoning ||
                                            st == Devi::AgentOrchestrator::State::AwaitingApproval ||
                                            st == Devi::AgentOrchestrator::State::Executing);
                         appVM.setVoiceSessionState(speechService.isCapturing(), phase, false,
                                                    appVM.liveTranscript(), busy);
                     });
    QObject::connect(&agent, &Devi::AgentOrchestrator::streamDelta, &appVM,
                     [&](const QString& reply) { appVM.setAssistantResponse(reply, appVM.automationStatus()); });
    QObject::connect(&agent, &Devi::AgentOrchestrator::automationProgress, &appVM,
                     [&](const QString& step) { appVM.setAssistantResponse(appVM.assistantReply(), step); });
    QObject::connect(&agent, &Devi::AgentOrchestrator::runFinished, &appVM,
                     [&](const QString& finalReply) { appVM.setAssistantResponse(finalReply, QString()); });
    QObject::connect(&agent, &Devi::AgentOrchestrator::runFailed, &appVM,
                     [&](const QString& err) {
                         appVM.setAssistantResponse(err, QString());
                         appVM.showToast(err, true);
                     });
    QObject::connect(&agent, &Devi::AgentOrchestrator::approvalRequested, &appVM,
                     [&](const QString& title, const QString& type, const QString& target,
                         const QString& params, const QString& risk) {
                         appVM.setPendingApproval(true, title, type, target, params, risk);
                     });
    QObject::connect(&appVM, &Devi::AppViewModel::approvalDecisionMade,
                     &agent, &Devi::AgentOrchestrator::resolveApproval);
    QObject::connect(&agent, &Devi::AgentOrchestrator::screenPauseRequested,
                     &appVM, &Devi::AppViewModel::setScreenAccessPaused);
    QObject::connect(&agent, &Devi::AgentOrchestrator::voiceModeRequested, &appVM,
                     [&](Devi::SettingsStore::VoiceMode mode) {
                         appVM.setVoiceMode(static_cast<int>(mode));
                     });

    // Wire Emergency Stop & Provider Test Connection
    QObject::connect(&appVM, &Devi::AppViewModel::emergencyStopRequested, &appVM, [&]() {
        speechService.cancelSession();
        agent.cancelRun();
        appVM.showToast(QStringLiteral("Operation stopped."));
    });
    QObject::connect(&appVM, &Devi::AppViewModel::testProviderRequested, &aiRegistry,
                     [&](const QString& providerId) {
                         aiRegistry.testProviderConnection(providerId,
                             [&appVM](bool ok, int, const QString& detail) {
                                 appVM.setConnectionTestFeedback(false, ok, detail);
                             });
                     });
    QObject::connect(&appVM, &Devi::AppViewModel::settingsChanged, &screenService, [&]() {
        screenService.privacyGuard().setPaused(appVM.screenAccessPaused());
    });

    QObject::connect(&speechService, &Devi::DeviSpeechService::readinessChanged,
                     &appVM, &Devi::AppViewModel::setSpeechState);
    QObject::connect(&speechService, &Devi::DeviSpeechService::microphonesUpdated,
                     &appVM, &Devi::AppViewModel::setMicrophones);
    QObject::connect(&speechService, &Devi::DeviSpeechService::modelsUpdated,
                     &appVM, &Devi::AppViewModel::setSpeechModels);
    QObject::connect(&speechService, &Devi::DeviSpeechService::downloadProgress,
                     &appVM, &Devi::AppViewModel::setModelDownloadState);
    QObject::connect(&speechService, &Devi::DeviSpeechService::micLevelChanged,
                     &appVM, &Devi::AppViewModel::setMicLevel);
    QObject::connect(&speechService, &Devi::DeviSpeechService::sessionStateChanged,
                     &appVM, &Devi::AppViewModel::setVoiceSessionState);
    QObject::connect(&speechService, &Devi::DeviSpeechService::speechError, &appVM,
                     [&appVM](const QString& err) { appVM.showToast(err, true); });
    QObject::connect(&speechService, &Devi::DeviSpeechService::dictationResultProduced,
                     &history, [&history](const QString& text) {
                         Devi::HistoryEntry e;
                         e.kind = QStringLiteral("dictation");
                         e.inputText = text;
                         e.status = QStringLiteral("ok");
                         history.addEntry(e);
                     });

    QObject::connect(&appVM, &Devi::AppViewModel::voiceCaptureToggleRequested, &speechService, [&]() {
        speechService.toggleSession(settings.voiceMode());
    });
    QObject::connect(&appVM, &Devi::AppViewModel::downloadModelRequested,
                     &speechService, &Devi::DeviSpeechService::startDownloadModel);
    QObject::connect(&appVM, &Devi::AppViewModel::cancelModelDownloadRequested,
                     &speechService, &Devi::DeviSpeechService::cancelDownloadModel);
    QObject::connect(&appVM, &Devi::AppViewModel::deleteModelRequested, &speechService,
                     [&speechService](const QString& id) { speechService.deleteModel(id); });
    QObject::connect(&appVM, &Devi::AppViewModel::refreshMicrophonesRequested, &appVM, [&]() {
        appVM.setMicrophones(speechService.listMicrophones());
    });

    QObject::connect(&wakeManager, &Devi::WakeWordManager::statusChanged,
                     &appVM, &Devi::AppViewModel::setWakeWordState);
    QObject::connect(&wakeManager, &Devi::WakeWordManager::wakeActivated, &speechService,
                     [&](const QString& phrase) {
                         qCInfo(lcDeviWake) << "Starting AI command session from wake word:" << phrase;
                         speechService.startSession(Devi::SettingsStore::VoiceMode::AICommand);
                     });

    QTimer::singleShot(50, &speechService, &Devi::DeviSpeechService::initializeAsync);

    QQuickStyle::setStyle(QStringLiteral("Basic"));
    QQmlApplicationEngine engine;
    engine.addImageProvider(QStringLiteral("deviicon"), new Devi::DeviIconProvider());
    engine.rootContext()->setContextProperty(QStringLiteral("theme"), &themeManager);
    engine.rootContext()->setContextProperty(QStringLiteral("floatHelper"), &floatHelper);
    engine.rootContext()->setContextProperty(QStringLiteral("appVM"), &appVM);

    auto registerHotkeys = [&]() {
        globalHotkeys.registerBindings(settings.floatingBarHotkey(), settings.emergencyStopHotkey());
        appVM.setOsHotkeyConflicts(globalHotkeys.conflictWarnings());
    };
    QObject::connect(&globalHotkeys, &Devi::GlobalHotkeyManager::floatingBarHotkeyPressed, &appVM, [&]() {
        appVM.setFloatingVisible(!appVM.floatingVisible());
    });
    QObject::connect(&globalHotkeys, &Devi::GlobalHotkeyManager::emergencyStopHotkeyPressed,
                     &appVM, &Devi::AppViewModel::stopCurrentOperation);
    QObject::connect(&settings, &Devi::SettingsStore::settingsChanged, &globalHotkeys, registerHotkeys);
    registerHotkeys();

    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        []() {
            qCCritical(lcDeviCore) << "Failed to create QML root object.";
            QCoreApplication::exit(-1);
        },
        Qt::QueuedConnection);
    engine.loadFromModule(QStringLiteral("DeviUI"), QStringLiteral("MainWindow"));

    auto mainWin = [&engine]() -> QQuickWindow* {
        if (!engine.rootObjects().isEmpty()) {
            return qobject_cast<QQuickWindow*>(engine.rootObjects().first());
        }
        return nullptr;
    };

    const QStringList args = app.arguments();
    if (settings.startMinimizedToTray() || args.contains(QStringLiteral("--minimized"))) {
        if (auto* w = mainWin()) {
            w->hide();
        }
    }

    Devi::TrayController tray;
    tray.show();
    auto syncTray = [&]() {
        tray.updateState(appVM.speechReady() ? QStringLiteral("Ready") : QStringLiteral("Setup Needed"),
                         appVM.screenAccessPaused() || !appVM.screenAwarenessEnabled(),
                         appVM.voiceMode() == 0);
    };
    syncTray();

    QObject::connect(&appVM, &Devi::AppViewModel::settingsChanged, &tray, syncTray);
    QObject::connect(&appVM, &Devi::AppViewModel::statusChanged, &tray, syncTray);

    QObject::connect(&tray, &Devi::TrayController::quitRequested, &app, [&]() {
        appVM.markQuitting();
        app.quit();
    });
    QObject::connect(&tray, &Devi::TrayController::openMainWindowRequested, &engine, [&]() {
        if (auto* w = mainWin()) {
            w->show();
            w->raise();
            w->requestActivate();
        }
    });
    QObject::connect(&tray, &Devi::TrayController::toggleFloatingBarRequested, &appVM, [&]() {
        appVM.setFloatingVisible(!appVM.floatingVisible());
    });
    QObject::connect(&tray, &Devi::TrayController::toggleVoiceModeRequested, &appVM, [&]() {
        appVM.setVoiceMode(appVM.voiceMode() == 0 ? 1 : 0);
    });
    QObject::connect(&tray, &Devi::TrayController::toggleScreenPauseRequested, &appVM, [&]() {
        appVM.setScreenAccessPaused(!appVM.screenAccessPaused());
    });
    QObject::connect(&tray, &Devi::TrayController::openSettingsRequested, &appVM, [&]() {
        appVM.setCurrentPage(QStringLiteral("preferences"));
        if (auto* w = mainWin()) {
            w->show();
            w->raise();
            w->requestActivate();
        }
    });
    QObject::connect(&instanceGuard, &Devi::SingleInstanceGuard::secondInstanceActivated,
                     &tray, &Devi::TrayController::openMainWindowRequested);

    if (args.contains(QStringLiteral("--smoke-exit"))) {
        QTimer::singleShot(450, &app, [&]() {
            appVM.markQuitting();
            app.quit();
        });
    }

    const int exitCode = app.exec();
    wakeManager.deleteLater();
    speechService.shutdown();
    qCInfo(lcDeviCore) << "Devi exiting cleanly with code" << exitCode;
    Devi::DeviLogger::shutdown();
    return exitCode;
}
