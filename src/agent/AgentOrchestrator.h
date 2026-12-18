#pragma once

#include "ai/AIProviderRegistry.h"
#include "automation/RiskClassifier.h"
#include "automation/Win32AutomationEngine.h"
#include "config/SettingsStore.h"
#include "screen/ScreenContextService.h"
#include "storage/HistoryStore.h"

#include <QObject>
#include <QVector>

namespace Devi {

class AgentOrchestrator : public QObject {
    Q_OBJECT
public:
    enum class State {
        Idle,
        AcquiringContext,
        Reasoning,
        AwaitingApproval,
        Executing,
        Completed,
        Cancelled,
        Error
    };
    Q_ENUM(State)

    AgentOrchestrator(SettingsStore* settings, HistoryStore* history,
                      AIProviderRegistry* aiRegistry, ScreenContextService* screen,
                      Win32AutomationEngine* automation, QObject* parent = nullptr);

    State state() const { return m_state; }
    void submitUserCommand(const QString& userText);
    void cancelRun();
    void resolveApproval(bool approved);

signals:
    void stateChanged(State state, const QString& phaseText);
    void streamDelta(const QString& text);
    void automationProgress(const QString& stepText);
    void runFinished(const QString& finalReply);
    void runFailed(const QString& errorMessage);

    void approvalRequested(const QString& title, const QString& actionType,
                           const QString& target, const QString& paramsJson,
                           const QString& riskLevel);

    void screenPauseRequested(bool paused);
    void voiceModeRequested(SettingsStore::VoiceMode mode);

private:
    void beginReasoningStep();
    void executeNextPendingTool();
    void executeSingleAutomation(const AIToolCall& call, const AutomationAction& act);
    void finishRun(State terminalState, const QString& replyText, const QString& statusLabel);
    QString buildSystemPrompt() const;

    SettingsStore* m_settings = nullptr;
    HistoryStore* m_history = nullptr;
    AIProviderRegistry* m_ai = nullptr;
    ScreenContextService* m_screen = nullptr;
    Win32AutomationEngine* m_automation = nullptr;

    State m_state = State::Idle;
    quint64 m_runGeneration = 0;
    int m_stepCount = 0;
    static constexpr int kMaxSteps = 10;

    QString m_activeRequestId;
    QString m_activeProviderId;
    QString m_currentUserPrompt;
    QString m_accumulatedReply;
    QString m_lastWindowTitle;
    QVector<AIMessage> m_messages;
    QVector<AIToolCall> m_pendingTools;
    int m_pendingToolIndex = 0;
    AutomationAction m_awaitingAction;
};

} // namespace Devi
