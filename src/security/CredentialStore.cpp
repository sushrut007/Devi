#include "security/CredentialStore.h"

#ifdef Q_OS_WIN
#include <Windows.h>
#include <wincred.h>
#endif

#include <QByteArray>

namespace Devi {

CredentialStore::CredentialStore(QString targetPrefix)
    : m_prefix(std::move(targetPrefix)) {}

QString CredentialStore::fullTargetName(const QString& keyId) const {
    return m_prefix + keyId;
}

Result<void> CredentialStore::setSecret(const QString& keyId, const QString& secret) {
    if (keyId.isEmpty()) {
        return Result<void>::fail(QStringLiteral("INVALID_KEY"), QStringLiteral("Key ID cannot be empty."));
    }
    if (secret.isEmpty()) {
        return removeSecret(keyId);
    }
#ifdef Q_OS_WIN
    const QString target = fullTargetName(keyId);
    const QByteArray utf8 = secret.toUtf8();
    CREDENTIALW cred{};
    cred.Type = CRED_TYPE_GENERIC;
    cred.TargetName = const_cast<LPWSTR>(reinterpret_cast<LPCWSTR>(target.utf16()));
    cred.CredentialBlobSize = static_cast<DWORD>(utf8.size());
    cred.CredentialBlob = reinterpret_cast<LPBYTE>(const_cast<char*>(utf8.constData()));
    cred.Persist = CRED_PERSIST_LOCAL_MACHINE;
    cred.UserName = const_cast<LPWSTR>(L"DeviUser");

    if (!CredWriteW(&cred, 0)) {
        return Result<void>::fail(QStringLiteral("CRED_WRITE_FAILED"),
                                  QStringLiteral("CredWriteW failed with error %1").arg(GetLastError()));
    }
    return Result<void>::ok();
#else
    return Result<void>::fail(QStringLiteral("UNSUPPORTED"), QStringLiteral("CredentialStore requires Windows."));
#endif
}

Result<QString> CredentialStore::getSecret(const QString& keyId) const {
#ifdef Q_OS_WIN
    const QString target = fullTargetName(keyId);
    PCREDENTIALW pCred = nullptr;
    if (!CredReadW(reinterpret_cast<LPCWSTR>(target.utf16()), CRED_TYPE_GENERIC, 0, &pCred)) {
        const DWORD err = GetLastError();
        if (err == ERROR_NOT_FOUND) {
            return Result<QString>::ok(QString());
        }
        return Result<QString>::fail(QStringLiteral("CRED_READ_FAILED"),
                                     QStringLiteral("CredReadW failed with error %1").arg(err));
    }
    const QString secret = QString::fromUtf8(reinterpret_cast<const char*>(pCred->CredentialBlob),
                                             static_cast<int>(pCred->CredentialBlobSize));
    SecureZeroMemory(pCred->CredentialBlob, pCred->CredentialBlobSize);
    CredFree(pCred);
    return Result<QString>::ok(secret);
#else
    Q_UNUSED(keyId)
    return Result<QString>::fail(QStringLiteral("UNSUPPORTED"), QStringLiteral("CredentialStore requires Windows."));
#endif
}

Result<void> CredentialStore::removeSecret(const QString& keyId) {
#ifdef Q_OS_WIN
    const QString target = fullTargetName(keyId);
    if (!CredDeleteW(reinterpret_cast<LPCWSTR>(target.utf16()), CRED_TYPE_GENERIC, 0)) {
        const DWORD err = GetLastError();
        if (err == ERROR_NOT_FOUND) {
            return Result<void>::ok();
        }
        return Result<void>::fail(QStringLiteral("CRED_DELETE_FAILED"),
                                  QStringLiteral("CredDeleteW failed with error %1").arg(err));
    }
    return Result<void>::ok();
#else
    Q_UNUSED(keyId)
    return Result<void>::ok();
#endif
}

bool CredentialStore::hasSecret(const QString& keyId) const {
    const auto r = getSecret(keyId);
    return r.isOk() && !r.value().isEmpty();
}

Result<void> CredentialStore::clearAll() {
#ifdef Q_OS_WIN
    const QString filter = m_prefix + QStringLiteral("*");
    DWORD count = 0;
    PCREDENTIALW* creds = nullptr;
    if (!CredEnumerateW(reinterpret_cast<LPCWSTR>(filter.utf16()), 0, &count, &creds)) {
        const DWORD err = GetLastError();
        if (err == ERROR_NOT_FOUND) {
            return Result<void>::ok();
        }
        return Result<void>::fail(QStringLiteral("CRED_ENUM_FAILED"),
                                  QStringLiteral("CredEnumerateW failed with error %1").arg(err));
    }
    for (DWORD i = 0; i < count; ++i) {
        CredDeleteW(creds[i]->TargetName, CRED_TYPE_GENERIC, 0);
    }
    CredFree(creds);
    return Result<void>::ok();
#else
    return Result<void>::ok();
#endif
}

} // namespace Devi
