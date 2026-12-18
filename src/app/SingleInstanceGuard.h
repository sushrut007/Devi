#pragma once

#include <QObject>
#include <QString>

class QLocalServer;

namespace Devi {

class SingleInstanceGuard : public QObject {
    Q_OBJECT
public:
    explicit SingleInstanceGuard(QString serverName = QStringLiteral("DeviSingleInstance_v1"),
                                 QObject* parent = nullptr);
    ~SingleInstanceGuard() override;

    bool tryAcquire();

signals:
    void secondInstanceActivated();

private:
    QString m_serverName;
    QLocalServer* m_server = nullptr;
};

} // namespace Devi
