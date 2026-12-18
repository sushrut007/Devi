#pragma once

#include "core/Result.h"

#include <QString>

namespace Devi {

class CredentialStore {
public:
    explicit CredentialStore(QString targetPrefix = QStringLiteral("Devi/"));

    Result<void> setSecret(const QString& keyId, const QString& secret);
    Result<QString> getSecret(const QString& keyId) const;
    Result<void> removeSecret(const QString& keyId);
    bool hasSecret(const QString& keyId) const;
    Result<void> clearAll();

private:
    QString fullTargetName(const QString& keyId) const;
    QString m_prefix;
};

} // namespace Devi
