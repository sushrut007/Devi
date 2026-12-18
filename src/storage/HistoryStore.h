#pragma once

#include <QObject>
#include <QString>
#include <QVector>

namespace Devi {

struct HistoryEntry {
    qint64 id = 0;
    qint64 createdAtMs = 0;
    QString kind;        // "dictation", "ai_command", "automation", "error"
    QString inputText;
    QString outputText;
    QString providerId;
    QString status;      // "ok", "cancelled", "denied", "error"
    QString detailsJson;
};

class HistoryStore : public QObject {
    Q_OBJECT
public:
    explicit HistoryStore(const QString& dbPath = QString(), QObject* parent = nullptr);
    ~HistoryStore() override;

    bool initialize();
    qint64 addEntry(const HistoryEntry& entry);
    QVector<HistoryEntry> listEntries(const QString& filterKind = QString(),
                                      const QString& searchText = QString(),
                                      int limit = 200) const;
    bool removeEntry(qint64 id);
    bool clearAll();

signals:
    void historyChanged();

private:
    QString m_dbPath;
    QString m_connectionName;
};

} // namespace Devi
