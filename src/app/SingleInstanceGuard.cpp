#include "app/SingleInstanceGuard.h"

#include <QLocalServer>
#include <QLocalSocket>

namespace Devi {

SingleInstanceGuard::SingleInstanceGuard(QString serverName, QObject* parent)
    : QObject(parent)
    , m_serverName(std::move(serverName)) {}

SingleInstanceGuard::~SingleInstanceGuard() {
    if (m_server) {
        m_server->close();
    }
}

bool SingleInstanceGuard::tryAcquire() {
    QLocalSocket probe;
    probe.connectToServer(m_serverName);
    if (probe.waitForConnected(250)) {
        probe.write("ACTIVATE\n");
        probe.waitForBytesWritten(250);
        probe.disconnectFromServer();
        return false;
    }

    QLocalServer::removeServer(m_serverName);
    m_server = new QLocalServer(this);
    m_server->setSocketOptions(QLocalServer::UserAccessOption);
    connect(m_server, &QLocalServer::newConnection, this, [this]() {
        while (QLocalSocket* client = m_server->nextPendingConnection()) {
            connect(client, &QLocalSocket::readyRead, client, [this, client]() {
                const QByteArray msg = client->readAll();
                if (msg.contains("ACTIVATE")) {
                    emit secondInstanceActivated();
                }
                client->disconnectFromServer();
            });
            connect(client, &QLocalSocket::disconnected, client, &QObject::deleteLater);
        }
    });
    return m_server->listen(m_serverName);
}

} // namespace Devi
