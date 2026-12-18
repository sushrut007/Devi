#include "agent/AgentOrchestrator.h"

#include "agent/IntentRouter.h"
#include "agent/ToolRegistry.h"
#include "logging/DeviLogger.h"

#include <QJsonDocument>
#include <QJsonObject>

namespace Devi {

AgentOrchestrator::AgentOrchestrator(SettingsStore* settings, HistoryStore* history,
                                     AIProviderRegistry* aiRegistry, ScreenContextService* screen,
                                     Win32AutomationEngine* automation, QObject* parent)
    : QObject(parent)
    , m_settings(settings)
    , m_history(history)
    , m_ai(aiRegistry)
    , m_screen(screen)
    , m_automation(automation) {}

void AgentOrchestrator::submitUserCommand(const QString& userText) {
    const QString trimmed = userText.trimmed();
    if (trimmed.isEmpty()) return;

    cancelRun();
    ++m_runGeneration;
    m_automation->clearEmergencyStop();
    m_currentUserPrompt = trimmed;
    m_accumulatedReply.clear();
    m_stepCount = 0;
    m_pendingTools.clear();
    m_pendingToolIndex = 0;

    // 1. Deterministic fast-path for instant local commands
    const DeterministicIntent fast = IntentRouter::matchFastPath(trimmed);
    if (fast.kind == DeterministicIntent::Kind::EmergencyStop) {
        finishRun(State::Cancelled, fast.replyText, QStringLiteral("cancelled"));
        return;
    }
    if (fast.kind == DeterministicIntent::Kind::PauseScreenAccess) {
        emit screenPauseRequested(true);
        finishRun(State::Completed, fast.replyText, QStringLiteral("ok"));
        return;
    }
    if (fast.kind == DeterministicIntent::Kind::ResumeScreenAccess) {
        emit screenPauseRequested(false);
        finishRun(State::Completed, fast.replyText, QStringLiteral("ok"));
        return;
    }
    if (fast.kind == DeterministicIntent::Kind::SwitchToDictation) {
        emit voiceModeRequested(SettingsStore::VoiceMode::Dictation);
        finishRun(State::Completed, fast.replyText, QStringLiteral("ok"));
        return;
    }
    if (fast.kind == DeterministicIntent::Kind::SwitchToCommand) {
        emit voiceModeRequested(SettingsStore::VoiceMode::AICommand);
        finishRun(State::Completed, fast.replyText, QStringLiteral("ok"));
        return;
    }
    if (fast.kind == DeterministicIntent::Kind::DirectAutomation && m_settings->automationEnabled()) {
        const RiskAssessment risk = RiskClassifier::evaluate(fast.action, m_settings->approvalPolicy());
        if (!risk.requiresApproval) {
            m_state = State::Executing;
            emit stateChanged(m_state, QStringLiteral("Executing..."));
            emit automationProgress(fast.replyText);
            const quint64 gen = m_runGeneration;
            m_automation->executeAsync(fast.action, m_settings->automationStepTimeoutMs(),
                                       [this, gen, fast](AutomationResult res) {
                                           if (gen != m_runGeneration) return;
                                           finishRun(res.ok ? State::Completed : State::Error,
                                                     res.ok ? fast.replyText : res.message,
                                                     res.ok ? QStringLiteral("ok") : QStringLiteral("error"));
                                       });
            return;
        }
    }

    // 2. Full AI Agent pipeline: acquire local UIA context (no screenshot unless vision authorized)
    m_state = State::AcquiringContext;
    emit stateChanged(m_state, QStringLiteral("Inspecting screen context..."));
    m_activeProviderId = m_settings->activeProviderId();
    IAIProvider* prov = m_ai->provider(m_activeProviderId);
    const bool isCloud = prov ? !prov->isLocal() : true;
    const bool wantVision = m_settings->providerVisionEnabled(m_activeProviderId) &&
                            (!isCloud || m_settings->cloudVisionAuthorized());

    const quint64 gen = m_runGeneration;
    m_screen->captureContextAsync(wantVision, isCloud, [this, gen](ScreenSnapshot snap) {
        if (gen != m_runGeneration) return;
        m_lastWindowTitle = snap.windowTitle;

        m_messages.clear();
        AIMessage sys;
        sys.role = QStringLiteral("system");
        sys.text = buildSystemPrompt();
        m_messages.push_back(std::move(sys));

        AIMessage userMsg;
        userMsg.role = QStringLiteral("user");
        const QString ctxJson = QString::fromUtf8(QJsonDocument(snap.toContextJson()).toJson(QJsonDocument::Compact));
        userMsg.text = QStringLiteral("User request: %1\n\nActive screen context JSON:\n%2")
                           .arg(m_currentUserPrompt, ctxJson);
        userMsg.imageJpeg = snap.screenshotJpeg;
        m_messages.push_back(std::move(userMsg));

        beginReasoningStep();
    });
}

void AgentOrchestrator::beginReasoningStep() {
    if (m_automation->isEmergencyStopRequested()) {
        finishRun(State::Cancelled, QStringLiteral("Aborted by Emergency Stop."), QStringLiteral("cancelled"));
        return;
    }
    if (m_stepCount >= kMaxSteps) {
        finishRun(State::Completed,
                  m_accumulatedReply.isEmpty() ? QStringLiteral("Stopped after reaching step budget.") : m_accumulatedReply,
                  QStringLiteral("ok"));
        return;
    }
    ++m_stepCount;

    m_state = State::Reasoning;
    emit stateChanged(m_state, QStringLiteral("Thinking..."));

    AIRequest req;
    req.messages = m_messages;
    if (m_settings->automationEnabled() && m_settings->providerToolsEnabled(m_activeProviderId)) {
        req.tools = ToolRegistry::desktopTools();
    }
    req.timeoutMs = m_settings->aiTimeoutSeconds() * 1000;

    const quint64 gen = m_runGeneration;
    m_activeRequestId = m_ai->sendChat(m_activeProviderId, req, {
        [this, gen](const QString& delta) {
            if (gen != m_runGeneration) return;
            m_accumulatedReply += delta;
            emit streamDelta(m_accumulatedReply);
        },
        [this, gen](const QString& fullText, const QVector<AIToolCall>& toolCalls, const AIUsage&) {
            if (gen != m_runGeneration) return;
            m_activeRequestId.clear();

            AIMessage assistantMsg;
            assistantMsg.role = QStringLiteral("assistant");
            assistantMsg.text = fullText;
            assistantMsg.toolCalls = toolCalls;
            m_messages.push_back(std::move(assistantMsg));

            if (toolCalls.isEmpty()) {
                finishRun(State::Completed, fullText.isEmpty() ? m_accumulatedReply : fullText, QStringLiteral("ok"));
                return;
            }
            m_pendingTools = toolCalls;
            m_pendingToolIndex = 0;
            executeNextPendingTool();
        },
        [this, gen](const QString& code, const QString& msg) {
            if (gen != m_runGeneration) return;
            m_activeRequestId.clear();
            if (code == QLatin1String("CANCELLED")) {
                finishRun(State::Cancelled, QStringLiteral("Request cancelled."), QStringLiteral("cancelled"));
            } else {
                finishRun(State::Error, msg, QStringLiteral("error"));
            }
        }
    });
}

void AgentOrchestrator::executeNextPendingTool() {
    if (m_automation->isEmergencyStopRequested()) {
        finishRun(State::Cancelled, QStringLiteral("Stopped by Emergency Stop."), QStringLiteral("cancelled"));
        return;
    }
    if (m_pendingToolIndex >= m_pendingTools.size()) {
        beginReasoningStep();
        return;
    }

    const AIToolCall call = m_pendingTools[m_pendingToolIndex];
    if (call.name == QLatin1String("read_screen")) {
        const quint64 gen = m_runGeneration;
        IAIProvider* prov = m_ai->provider(m_activeProviderId);
        const bool isCloud = prov ? !prov->isLocal() : true;
        const bool wantShot = call.arguments[QStringLiteral("includeScreenshot")].toBool(false) &&
                              m_settings->providerVisionEnabled(m_activeProviderId) &&
                              (!isCloud || m_settings->cloudVisionAuthorized());
        m_state = State::AcquiringContext;
        emit stateChanged(m_state, QStringLiteral("Refreshing screen..."));
        m_screen->captureContextAsync(wantShot, isCloud, [this, gen, call](ScreenSnapshot snap) {
            if (gen != m_runGeneration) return;
            m_lastWindowTitle = snap.windowTitle;
            AIMessage toolMsg;
            toolMsg.role = QStringLiteral("tool");
            toolMsg.toolCallId = call.id;
            toolMsg.toolName = call.name;
            toolMsg.text = QString::fromUtf8(QJsonDocument(snap.toContextJson()).toJson(QJsonDocument::Compact));
            toolMsg.imageJpeg = snap.screenshotJpeg;
            m_messages.push_back(std::move(toolMsg));
            ++m_pendingToolIndex;
            executeNextPendingTool();
        });
        return;
    }

    if (!m_settings->automationEnabled()) {
        AIMessage toolMsg;
        toolMsg.role = QStringLiteral("tool");
        toolMsg.toolCallId = call.id;
        toolMsg.toolName = call.name;
        toolMsg.text = QStringLiteral(R"({"ok":false,"error":"Desktop automation is disabled in settings."})");
        m_messages.push_back(std::move(toolMsg));
        ++m_pendingToolIndex;
        executeNextPendingTool();
        return;
    }

    const auto parsed = AutomationAction::parse(call.name, call.arguments);
    if (!parsed.isOk()) {
        AIMessage toolMsg;
        toolMsg.role = QStringLiteral("tool");
        toolMsg.toolCallId = call.id;
        toolMsg.toolName = call.name;
        toolMsg.text = QStringLiteral(R"({"ok":false,"error":"%1"})").arg(parsed.error().message);
        m_messages.push_back(std::move(toolMsg));
        ++m_pendingToolIndex;
        executeNextPendingTool();
        return;
    }

    const AutomationAction act = parsed.value();
    const RiskAssessment risk = RiskClassifier::evaluate(act, m_settings->approvalPolicy(), m_lastWindowTitle);
    if (risk.requiresApproval) {
        m_awaitingAction = act;
        m_state = State::AwaitingApproval;
        emit stateChanged(m_state, QStringLiteral("Waiting for user approval..."));
        emit approvalRequested(
            QStringLiteral("Approve %1?").arg(act.rawName),
            act.rawName,
            act.targetDescription(),
            QString::fromUtf8(QJsonDocument(act.params).toJson(QJsonDocument::Indented)),
            RiskClassifier::riskLabel(risk.level));
        return;
    }

    executeSingleAutomation(call, act);
}

void AgentOrchestrator::resolveApproval(bool approved) {
    if (m_state != State::AwaitingApproval || m_pendingToolIndex >= m_pendingTools.size()) {
        return;
    }
    const AIToolCall call = m_pendingTools[m_pendingToolIndex];
    if (!approved) {
        finishRun(State::Cancelled,
                  QStringLiteral("Action '%1' denied by user.").arg(call.name),
                  QStringLiteral("denied"));
        return;
    }
    executeSingleAutomation(call, m_awaitingAction);
}

void AgentOrchestrator::executeSingleAutomation(const AIToolCall& call, const AutomationAction& act) {
    m_state = State::Executing;
    emit stateChanged(m_state, QStringLiteral("Executing %1...").arg(act.rawName));
    emit automationProgress(QStringLiteral("Running %1 (%2)").arg(act.rawName, act.targetDescription()));

    const quint64 gen = m_runGeneration;
    m_automation->executeAsync(act, m_settings->automationStepTimeoutMs(),
                               [this, gen, call](AutomationResult res) {
                                   if (gen != m_runGeneration) return;
                                   if (res.cancelled) {
                                       finishRun(State::Cancelled, res.message, QStringLiteral("cancelled"));
                                       return;
                                   }
                                   AIMessage toolMsg;
                                   toolMsg.role = QStringLiteral("tool");
                                   toolMsg.toolCallId = call.id;
                                   toolMsg.toolName = call.name;
                                   const QJsonObject out{
                                       {QStringLiteral("ok"), res.ok},
                                       {QStringLiteral("message"), res.message},
                                       {QStringLiteral("errorCode"), res.errorCode}
                                   };
                                   toolMsg.text = QString::fromUtf8(QJsonDocument(out).toJson(QJsonDocument::Compact));
                                   m_messages.push_back(std::move(toolMsg));
                                   ++m_pendingToolIndex;
                                   executeNextPendingTool();
                               });
}

void AgentOrchestrator::cancelRun() {
    ++m_runGeneration;
    m_automation->requestEmergencyStop();
    if (!m_activeRequestId.isEmpty()) {
        m_ai->cancel(m_activeProviderId, m_activeRequestId);
        m_activeRequestId.clear();
    }
    if (m_state != State::Idle && m_state != State::Completed && m_state != State::Cancelled) {
        m_state = State::Cancelled;
        emit stateChanged(m_state, QStringLiteral("Cancelled"));
    }
}

void AgentOrchestrator::finishRun(State terminalState, const QString& replyText, const QString& statusLabel) {
    m_state = terminalState;
    if (m_history) {
        HistoryEntry entry;
        entry.kind = (m_stepCount > 0 && !m_pendingTools.isEmpty())
            ? QStringLiteral("automation")
            : (terminalState == State::Error ? QStringLiteral("error") : QStringLiteral("ai_command"));
        entry.inputText = m_currentUserPrompt;
        entry.outputText = replyText;
        entry.providerId = m_activeProviderId;
        entry.status = statusLabel;
        m_history->addEntry(entry);
    }

    emit stateChanged(terminalState, terminalState == State::Error ? QStringLiteral("Error") : QStringLiteral("Done"));
    if (terminalState == State::Error) {
        emit runFailed(replyText);
    } else {
        emit runFinished(replyText);
    }
}

QString AgentOrchestrator::buildSystemPrompt() const {
    QString langHint = QStringLiteral("Respond concisely in English.");
    const QString resp = m_settings->responseLanguage();
    if (resp == QLatin1String("hinglish")) {
        langHint = QStringLiteral("Respond in natural Hinglish using Latin letters (e.g. 'Theek hai, Notepad khol diya').");
    } else if (resp == QLatin1String("hi")) {
        langHint = QStringLiteral("Respond in clear Hindi (Devanagari script).");
    }
    return QStringLiteral(
               "You are Devi, a helpful native Windows 11 desktop AI assistant. "
               "Use the provided UI Automation screen context and tools to help the user safely and accurately. "
               "Never fabricate completed actions. If screen access is blocked by privacy settings, inform the user. %1")
        .arg(langHint);
}

} // namespace Devi
