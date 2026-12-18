#include "screen/Win32UIAInspector.h"

#ifdef Q_OS_WIN
#include <Windows.h>
#include <ole2.h>
#include <UIAutomation.h>
#include <comdef.h>
#include <psapi.h>
#endif

#include <QElapsedTimer>
#include <QFileInfo>

namespace Devi {

#ifdef Q_OS_WIN
namespace {
QString bstrToQString(BSTR b) {
    if (!b) return QString();
    return QString::fromWCharArray(b, static_cast<int>(SysStringLen(b)));
}

QString controlTypeName(CONTROLTYPEID id) {
    switch (id) {
    case UIA_ButtonControlTypeId: return QStringLiteral("button");
    case UIA_EditControlTypeId: return QStringLiteral("edit");
    case UIA_DocumentControlTypeId: return QStringLiteral("document");
    case UIA_TextControlTypeId: return QStringLiteral("text");
    case UIA_HyperlinkControlTypeId: return QStringLiteral("link");
    case UIA_MenuItemControlTypeId: return QStringLiteral("menuitem");
    case UIA_TabItemControlTypeId: return QStringLiteral("tab");
    case UIA_CheckBoxControlTypeId: return QStringLiteral("checkbox");
    case UIA_RadioButtonControlTypeId: return QStringLiteral("radio");
    case UIA_ComboBoxControlTypeId: return QStringLiteral("combobox");
    case UIA_ListItemControlTypeId: return QStringLiteral("listitem");
    case UIA_TreeItemControlTypeId: return QStringLiteral("treeitem");
    case UIA_WindowControlTypeId: return QStringLiteral("window");
    default: return QStringLiteral("control");
    }
}

void walkTree(IUIAutomationTreeWalker* walker, IUIAutomationElement* el, int depth,
              int maxDepth, int maxElements, const QElapsedTimer& timer, int budgetMs,
              QVector<UIElementInfo>& out) {
    if (!el || depth > maxDepth || out.size() >= maxElements || timer.elapsed() > budgetMs) {
        return;
    }

    BOOL isPwd = FALSE;
    el->get_CurrentIsPassword(&isPwd);
    if (isPwd) {
        return; // Never inspect password fields or their children
    }

    BOOL offscreen = FALSE;
    el->get_CurrentIsOffscreen(&offscreen);
    if (!offscreen) {
        CONTROLTYPEID ct = 0;
        el->get_CurrentControlType(&ct);

        BSTR nameB = nullptr;
        BSTR autoIdB = nullptr;
        el->get_CurrentName(&nameB);
        el->get_CurrentAutomationId(&autoIdB);
        const QString name = bstrToQString(nameB).trimmed().left(120);
        const QString autoId = bstrToQString(autoIdB).trimmed().left(80);
        if (nameB) SysFreeString(nameB);
        if (autoIdB) SysFreeString(autoIdB);

        RECT rc{};
        el->get_CurrentBoundingRectangle(&rc);
        const QRect qrc(rc.left, rc.top, rc.right - rc.left, rc.bottom - rc.top);

        BOOL enabled = TRUE;
        el->get_CurrentIsEnabled(&enabled);

        const bool interesting = (ct == UIA_ButtonControlTypeId || ct == UIA_EditControlTypeId ||
                                  ct == UIA_HyperlinkControlTypeId || ct == UIA_MenuItemControlTypeId ||
                                  ct == UIA_TabItemControlTypeId || ct == UIA_CheckBoxControlTypeId ||
                                  ct == UIA_RadioButtonControlTypeId || ct == UIA_ComboBoxControlTypeId ||
                                  ct == UIA_ListItemControlTypeId);

        if (interesting && qrc.width() > 2 && qrc.height() > 2 && (!name.isEmpty() || !autoId.isEmpty())) {
            UIElementInfo info;
            info.name = name;
            info.controlType = controlTypeName(ct);
            info.automationId = autoId;
            info.boundingRect = qrc;
            info.enabled = (enabled != FALSE);

            if (ct == UIA_EditControlTypeId || ct == UIA_ComboBoxControlTypeId) {
                IUIAutomationValuePattern* valPat = nullptr;
                if (SUCCEEDED(el->GetCurrentPatternAs(UIA_ValuePatternId, IID_PPV_ARGS(&valPat))) && valPat) {
                    BSTR valB = nullptr;
                    if (SUCCEEDED(valPat->get_CurrentValue(&valB)) && valB) {
                        info.value = bstrToQString(valB).left(160);
                        SysFreeString(valB);
                    }
                    valPat->Release();
                }
            }
            out.push_back(std::move(info));
        }
    }

    IUIAutomationElement* child = nullptr;
    if (SUCCEEDED(walker->GetFirstChildElement(el, &child)) && child) {
        while (child && out.size() < maxElements && timer.elapsed() <= budgetMs) {
            walkTree(walker, child, depth + 1, maxDepth, maxElements, timer, budgetMs, out);
            IUIAutomationElement* next = nullptr;
            if (FAILED(walker->GetNextSiblingElement(child, &next))) {
                next = nullptr;
            }
            child->Release();
            child = next;
        }
        if (child) child->Release();
    }
}
} // namespace
#endif

bool Win32UIAInspector::queryForegroundWindowMeta(quint64& hwndOut, quint32& pidOut,
                                                  QString& processNameOut, QString& titleOut,
                                                  QRect& rectOut, double& dpiScaleOut) {
#ifdef Q_OS_WIN
    HWND hwnd = GetForegroundWindow();
    if (!hwnd) return false;
    hwndOut = reinterpret_cast<quint64>(hwnd);

    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    pidOut = static_cast<quint32>(pid);

    wchar_t titleBuf[512] = {};
    const int len = GetWindowTextW(hwnd, titleBuf, 511);
    titleOut = QString::fromWCharArray(titleBuf, len);

    processNameOut.clear();
    if (pid > 0) {
        HANDLE hProc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
        if (hProc) {
            wchar_t pathBuf[MAX_PATH] = {};
            DWORD pathLen = MAX_PATH;
            if (QueryFullProcessImageNameW(hProc, 0, pathBuf, &pathLen)) {
                processNameOut = QFileInfo(QString::fromWCharArray(pathBuf, static_cast<int>(pathLen))).fileName();
            }
            CloseHandle(hProc);
        }
    }

    RECT rc{};
    if (GetWindowRect(hwnd, &rc)) {
        rectOut = QRect(rc.left, rc.top, rc.right - rc.left, rc.bottom - rc.top);
    }

    const UINT dpi = GetDpiForWindow(hwnd);
    dpiScaleOut = dpi > 0 ? static_cast<double>(dpi) / 96.0 : 1.0;
    return true;
#else
    Q_UNUSED(hwndOut); Q_UNUSED(pidOut); Q_UNUSED(processNameOut);
    Q_UNUSED(titleOut); Q_UNUSED(rectOut); Q_UNUSED(dpiScaleOut);
    return false;
#endif
}

QVector<UIElementInfo> Win32UIAInspector::inspectForegroundElements(int maxElements, int maxDepth,
                                                                    int timeBudgetMs) {
    QVector<UIElementInfo> out;
#ifdef Q_OS_WIN
    HWND hwnd = GetForegroundWindow();
    if (!hwnd) return out;

    const HRESULT hrCo = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    IUIAutomation* uia = nullptr;
    if (SUCCEEDED(CoCreateInstance(CLSID_CUIAutomation, nullptr, CLSCTX_INPROC_SERVER,
                                   IID_PPV_ARGS(&uia))) && uia) {
        IUIAutomationElement* root = nullptr;
        if (SUCCEEDED(uia->ElementFromHandle(hwnd, &root)) && root) {
            IUIAutomationTreeWalker* walker = nullptr;
            if (SUCCEEDED(uia->get_ControlViewWalker(&walker)) && walker) {
                QElapsedTimer timer;
                timer.start();
                walkTree(walker, root, 0, maxDepth, maxElements, timer, timeBudgetMs, out);
                walker->Release();
            }
            root->Release();
        }
        uia->Release();
    }
    if (SUCCEEDED(hrCo)) CoUninitialize();
#else
    Q_UNUSED(maxElements); Q_UNUSED(maxDepth); Q_UNUSED(timeBudgetMs);
#endif
    return out;
}

} // namespace Devi
