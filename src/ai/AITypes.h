#pragma once

#include <QByteArray>
#include <QJsonObject>
#include <QString>
#include <QVector>
#include <functional>

namespace Devi {

struct AIToolDefinition {
    QString name;
    QString description;
    QJsonObject parametersSchema;
};

struct AIToolCall {
    QString id;
    QString name;
    QJsonObject arguments;
};

struct AIMessage {
    QString role; // "system", "user", "assistant", "tool"
    QString text;
    QByteArray imageJpeg;
    QString toolCallId;
    QString toolName;
    QVector<AIToolCall> toolCalls;
};

struct AIUsage {
    int promptTokens = 0;
    int completionTokens = 0;
    int totalTokens = 0;
};

struct AIRequest {
    QString model;
    QVector<AIMessage> messages;
    QVector<AIToolDefinition> tools;
    double temperature = 0.2;
    int timeoutMs = 45000;
};

struct AIStreamCallbacks {
    std::function<void(const QString& textDelta)> onDelta;
    std::function<void(const QString& fullText, const QVector<AIToolCall>& toolCalls, const AIUsage& usage)> onComplete;
    std::function<void(const QString& code, const QString& message)> onError;
};

} // namespace Devi
