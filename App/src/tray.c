#include "app/tray.h"

#include <shellapi.h>
#include <strsafe.h>

#include <sdk/te_types.h>

static NOTIFYICONDATAW g_nid = {0};
static BOOL g_tray_created = FALSE;

static DWORD WINAPI TrayAddWorker(LPVOID param)
{
    NOTIFYICONDATAW* pnid = (NOTIFYICONDATAW*)param;
    if (pnid) {
        if (!Shell_NotifyIconW(NIM_ADD, pnid)) {
            pnid->uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
            Shell_NotifyIconW(NIM_ADD, pnid);
        }
        pnid->uVersion = NOTIFYICON_VERSION_4;
        Shell_NotifyIconW(NIM_SETVERSION, pnid);
    }
    return 0;
}

HRESULT TE_TrayCreate(HWND hwnd_owner, UINT callback_msg)
{
    if (g_tray_created) {
        return TE_S_OK;
    }

    g_nid.cbSize = sizeof(NOTIFYICONDATAW);
    g_nid.hWnd = hwnd_owner;
    g_nid.uID = 1;
    g_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP | NIF_INFO;
    g_nid.uCallbackMessage = callback_msg;

    g_nid.hIcon = LoadIconW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(IDI_APPICON));
    if (!g_nid.hIcon) g_nid.hIcon = LoadIconW(NULL, MAKEINTRESOURCEW(32512));
    StringCchCopyW(g_nid.szTip, ARRAYSIZE(g_nid.szTip), L"TaskbarEngine");
    StringCchCopyW(g_nid.szInfo, ARRAYSIZE(g_nid.szInfo), L"TaskbarEngine is active and running in the system tray.");
    StringCchCopyW(g_nid.szInfoTitle, ARRAYSIZE(g_nid.szInfoTitle), L"TaskbarEngine");
    g_nid.dwInfoFlags = NIIF_INFO;

    HANDLE hThread = CreateThread(NULL, 0, TrayAddWorker, &g_nid, 0, NULL);
    if (hThread) {
        WaitForSingleObject(hThread, 1500);
        CloseHandle(hThread);
    }

    g_tray_created = TRUE;
    return TE_S_OK;
}

static DWORD WINAPI TrayDestroyWorker(LPVOID param)
{
    NOTIFYICONDATAW* pnid = (NOTIFYICONDATAW*)param;
    if (pnid) {
        Shell_NotifyIconW(NIM_DELETE, pnid);
    }
    return 0;
}

void TE_TrayDestroy(void)
{
    if (g_tray_created) {
        HANDLE hThread = CreateThread(NULL, 0, TrayDestroyWorker, &g_nid, 0, NULL);
        if (hThread) {
            WaitForSingleObject(hThread, 1500);
            CloseHandle(hThread);
        }
        g_tray_created = FALSE;
    }
}
