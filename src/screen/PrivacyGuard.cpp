#include "screen/PrivacyGuard.h"

namespace Devi {

PrivacyGuard::PrivacyGuard(SettingsStore* settings)
    : m_settings(settings) {}

bool PrivacyGuard::canInspectScreen(const QString& processName, const QString& windowTitle,
                                    QString* outReason) const {
    if (m_paused) {
        if (outReason) *outReason = QStringLiteral("Screen access is temporarily paused.");
        return false;
    }
    if (m_settings && !m_settings->screenAwarenessEnabled()) {
        if (outReason) *outReason = QStringLiteral("Screen awareness is disabled in Privacy settings.");
        return false;
    }
    if (m_settings) {
        for (const QString& rule : m_settings->blockedApps()) {
            const QString r = rule.trimmed();
            if (r.isEmpty()) continue;
            if (processName.contains(r, Qt::CaseInsensitive) ||
                windowTitle.contains(r, Qt::CaseInsensitive)) {
                if (outReason) {
                    *outReason = QStringLiteral("Blocked by Privacy rule matching '%1'.").arg(r);
                }
                return false;
            }
        }
    }
    return true;
}

bool PrivacyGuard::canCaptureScreenshot(bool isCloudProvider, const QString& processName,
                                        const QString& windowTitle, QString* outReason) const {
    if (!canInspectScreen(processName, windowTitle, outReason)) {
        return false;
    }
    if (isCloudProvider && m_settings && !m_settings->cloudVisionAuthorized()) {
        if (outReason) {
            *outReason = QStringLiteral("Sending screenshots to external AI is not authorized in Privacy settings.");
        }
        return false;
    }
    return true;
}

} // namespace Devi
