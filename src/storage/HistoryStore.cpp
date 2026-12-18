#include "storage/HistoryStore.h"

#include "core/AppPaths.h"
#include "logging/DeviLogger.h"

#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>

namespace Devi {

HistoryStore::HistoryStore(const QString& dbPath, QObject* parent)
    : QObject(parent)
    , m_dbPath(dbPath.isEmpty() ? AppPaths::databaseFilePath() : dbPath)
    , m_connectionName(QStringLiteral("devi_history_%1").arg(QUuid::createUuid().toString(QUuid::Id128))) {}

HistoryStore::~HistoryStore() {
    if (QSqlDatabase::contains(m_connectionName)) {
        {
            QSqlDatabase db = QSqlDatabase::database(m_connectionName, false);
            if (db.isOpen()) {
                db.close();
            }
        }
        QSqlDatabase::removeDatabase(m_connectionName);
    }
}

bool HistoryStore::initialize() {
    const QFileInfo fi(m_dbPath);
    QDir().mkpath(fi.absolutePath());

    QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connectionName);
    db.setDatabaseName(m_dbPath);
    if (!db.open()) {
        qCWarning(lcDeviCore) << "Failed to open history DB:" << db.lastError().text();
        return false;
    }

    QSqlQuery q(db);
    const bool ok = q.exec(QStringLiteral(
        "CREATE TABLE IF NOT EXISTS history_entries ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, "
        "created_at_ms INTEGER NOT NULL, "
        "kind TEXT NOT NULL, "
        "input_text TEXT NOT NULL, "
        "output_text TEXT, "
        "provider_id TEXT, "
        "status TEXT NOT NULL, "
        "details_json TEXT"
        ")"));
    if (!ok) {
        qCWarning(lcDeviCore) << "Failed to create history table:" << q.lastError().text();
        return false;
    }
    q.exec(QStringLiteral("CREATE INDEX IF NOT EXISTS idx_history_created ON history_entries(created_at_ms DESC)"));
    return true;
}

qint64 HistoryStore::addEntry(const HistoryEntry& entry) {
    QSqlDatabase db = QSqlDatabase::database(m_connectionName, false);
    if (!db.isOpen()) {
        return -1;
    }
    QSqlQuery q(db);
    q.prepare(QStringLiteral(
        "INSERT INTO history_entries "
        "(created_at_ms, kind, input_text, output_text, provider_id, status, details_json) "
        "VALUES (?, ?, ?, ?, ?, ?, ?)"));
    const qint64 ts = entry.createdAtMs > 0 ? entry.createdAtMs : QDateTime::currentMSecsSinceEpoch();
    q.addBindValue(ts);
    q.addBindValue(entry.kind);
    q.addBindValue(DeviLogger::redactSecrets(entry.inputText));
    q.addBindValue(DeviLogger::redactSecrets(entry.outputText));
    q.addBindValue(entry.providerId);
    q.addBindValue(entry.status);
    q.addBindValue(DeviLogger::redactSecrets(entry.detailsJson));
    if (!q.exec()) {
        qCWarning(lcDeviCore) << "Insert history failed:" << q.lastError().text();
        return -1;
    }
    const qint64 id = q.lastInsertId().toLongLong();
    emit historyChanged();
    return id;
}

QVector<HistoryEntry> HistoryStore::listEntries(const QString& filterKind,
                                                const QString& searchText,
                                                int limit) const {
    QVector<HistoryEntry> out;
    QSqlDatabase db = QSqlDatabase::database(m_connectionName, false);
    if (!db.isOpen()) {
        return out;
    }

    QString sql = QStringLiteral(
        "SELECT id, created_at_ms, kind, input_text, output_text, provider_id, status, details_json "
        "FROM history_entries WHERE 1=1");
    if (!filterKind.isEmpty() && filterKind != QLatin1String("all")) {
        sql += QStringLiteral(" AND kind = :kind");
    }
    if (!searchText.trimmed().isEmpty()) {
        sql += QStringLiteral(" AND (input_text LIKE :q OR output_text LIKE :q)");
    }
    sql += QStringLiteral(" ORDER BY created_at_ms DESC, id DESC LIMIT :lim");

    QSqlQuery q(db);
    q.prepare(sql);
    if (!filterKind.isEmpty() && filterKind != QLatin1String("all")) {
        q.bindValue(QStringLiteral(":kind"), filterKind);
    }
    if (!searchText.trimmed().isEmpty()) {
        q.bindValue(QStringLiteral(":q"), QStringLiteral("%%1%").arg(searchText.trimmed()));
    }
    q.bindValue(QStringLiteral(":lim"), qMax(1, limit));

    if (!q.exec()) {
        qCWarning(lcDeviCore) << "Query history failed:" << q.lastError().text();
        return out;
    }
    while (q.next()) {
        HistoryEntry e;
        e.id = q.value(0).toLongLong();
        e.createdAtMs = q.value(1).toLongLong();
        e.kind = q.value(2).toString();
        e.inputText = q.value(3).toString();
        e.outputText = q.value(4).toString();
        e.providerId = q.value(5).toString();
        e.status = q.value(6).toString();
        e.detailsJson = q.value(7).toString();
        out.push_back(std::move(e));
    }
    return out;
}

bool HistoryStore::removeEntry(qint64 id) {
    QSqlDatabase db = QSqlDatabase::database(m_connectionName, false);
    if (!db.isOpen()) {
        return false;
    }
    QSqlQuery q(db);
    q.prepare(QStringLiteral("DELETE FROM history_entries WHERE id = ?"));
    q.addBindValue(id);
    if (!q.exec()) {
        return false;
    }
    emit historyChanged();
    return q.numRowsAffected() > 0;
}

bool HistoryStore::clearAll() {
    QSqlDatabase db = QSqlDatabase::database(m_connectionName, false);
    if (!db.isOpen()) {
        return false;
    }
    QSqlQuery q(db);
    if (!q.exec(QStringLiteral("DELETE FROM history_entries"))) {
        return false;
    }
    emit historyChanged();
    return true;
}

} // namespace Devi
