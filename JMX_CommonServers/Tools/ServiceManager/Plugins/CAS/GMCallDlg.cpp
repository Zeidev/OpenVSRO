#include "GMCallDlg.h"

#include <stdio.h>
#include <string.h>

#include "BSNet/Msg.h"
#include "CAS.h"
#include "CASUtil.h"
#include "MainWindow.h"
#include "resource.h"

using namespace ServerFramework;

// The controls of the dialog 110.
enum
{
    IDC_GC_CHAT_LOG = IDC_PR_TALK_REPORTER,     // 1019, the chat (read only)
};

// What the GM sends in 0x7416.
enum
{
    CAS_GMCALL_INVITE   = 0,    // DWORD JID
    CAS_GMCALL_CLOSE    = 1,    // DWORD session
    CAS_GMCALL_CHAT     = 2,    // DWORD session, string text
};

// 0x10092DAC: the window procedure of the chat edit before the subclass. One for every dialog:
// each Create overwrites it (with the same procedure of the "Edit" class).
static WNDPROC g_pfnPrevEditProc = NULL;

// 0x10002FA0: the chat edit's procedure: Enter posts CAS_WM_GMCALL_SEND to the dialog.
static LRESULT CALLBACK ChatEditProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    if (uMsg == WM_KEYDOWN && wParam == VK_RETURN)
        PostMessageA(GetParent(hWnd), CAS_WM_GMCALL_SEND, 0, 0);
    return CallWindowProcA(g_pfnPrevEditProc, hWnd, uMsg, wParam, lParam);
}

// 0x10004F20
CGMCallDlg::CGMCallDlg()
{
    m_bClosed = 0;
    m_b8C = 1;
    m_dwSessionID = (DWORD)-1;
    m_dwJID = (DWORD)-1;
}

// 0x10005090
CGMCallDlg::~CGMCallDlg()
{
}

// 0x10002FF0
bool CGMCallDlg::Create()
{
    if (!CWin32Dialog::Create(m_hDlgInstance, IDD_GMCALL, (CWindowBase*)NULL))
        return false;
    g_pfnPrevEditProc = (WNDPROC)SetWindowLongPtrA(GetItem(IDC_GC_MESSAGE), GWLP_WNDPROC,
                                                   (LONG_PTR)ChatEditProc);
    InsertMsgHandler(WM_CLOSE, &CGMCallDlg::OnClose);
    InsertMsgHandler(CAS_WM_GMCALL_SEND, &CGMCallDlg::OnSend);
    InsertCommandHandler(IDC_GC_SEND, &CGMCallDlg::OnSend);
    InsertCommandHandler(IDOK, &CGMCallDlg::OnOK);

    char szText[256];
    memset(szText, 0, 255);
    std::string strShard = CAS_GetShardName(m_wShardID);
    sprintf_s(szText, 255, "[Shard: %s] %s", strShard.c_str(), m_strCharName.c_str());
    SetItemText(IDC_GC_TITLE, szText);
    if (m_dwCASSerial)
    {
        sprintf_s(szText, 255, "GM Call[Idx: %d, CAS: %d]: %s", m_dwSessionID, m_dwCASSerial,
                  m_strCharName.c_str());
    }
    else
    {
        sprintf_s(szText, 255, "GM Call[Idx: %d, Direct]: %s", m_dwSessionID,
                  m_strCharName.c_str());
    }
    SetWindowTextA(m_hWnd, szText);
    Show(SW_SHOW);
    Update();
    m_hChatLog = GetItem(IDC_GC_CHAT_LOG);
    SetFocus(m_hChatLog);
    return true;
}

// 0x10003280
LRESULT CGMCallDlg::OnClose(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    if (!m_bClosed)
        return OnOK(0, 0);
    DestroyWindowBase();
    PostMessageA(g_hCASWnd, CAS_WM_REMOVE_GMCALL, m_dwSessionID, 0);
    return 0;
}

// 0x100032D0
LRESULT CGMCallDlg::OnOK(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    CMsg* pMsg = g_pSMNet->AllocMsg(CAS_OP_GMCALL_REQ);
    BYTE byOperation = CAS_GMCALL_CLOSE;
    *pMsg << byOperation;
    *pMsg << m_dwSessionID;
    g_pSMNet->SendMsg(pMsg);
    return 0;
}

// 0x10003330
LRESULT CGMCallDlg::OnSend(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    if (m_dwSessionID == (DWORD)-1)
        return 0;
    std::string strText = GetItemText(IDC_GC_MESSAGE);
    if (strText.size() > CAS_CHAT_TEXT_MAX)
    {
        SMLog(SM_LOG_WARNING, "Chatting Message must be smaller than 100 Bytes");
        return 0;
    }
    CMsg* pMsg = g_pSMNet->AllocMsg(CAS_OP_GMCALL_REQ);
    BYTE byOperation = CAS_GMCALL_CHAT;
    *pMsg << byOperation;
    *pMsg << m_dwSessionID;
    *pMsg << strText.c_str();
    g_pSMNet->SendMsg(pMsg);
    SetItemText(IDC_GC_MESSAGE, "");
    SetFocus(GetItem(IDC_GC_MESSAGE));
    return 0;
}

// 0x100034C0
void CGMCallDlg::AddChat(bool bGM, const std::string& strText)
{
    std::string strWho;
    if (bGM)
        strWho.assign("GM", 2);
    else
        strWho.assign(m_strCharName, 0, std::string::npos);
    SYSTEMTIME st;
    GetLocalTime(&st);
    TIMESTAMP_STRUCT timeNow;
    SystemTime_ToTimestamp(&timeNow, &st);
    std::string strTime = Timestamp_Format(&timeNow);

    char szLine[264];
    memset(szLine, 0, MAX_PATH);
    sprintf_s(szLine, MAX_PATH, "(%s) %s: %s\r\n", strTime.c_str(), strWho.c_str(),
              strText.c_str());
    m_vecChatLine.push_back(std::string(szLine));
    m_strChatLog.append(szLine, strlen(szLine));
    SetItemText(IDC_GC_CHAT_LOG, m_strChatLog.c_str());
    LRESULT nLines = SendMessageA(m_hChatLog, EM_GETLINECOUNT, 0, 0);
    SendMessageA(m_hChatLog, EM_LINESCROLL, 0, nLines);
    SetFocus(GetItem(IDC_GC_MESSAGE));
}

// 0x100037D0
BOOL CGMCallDlg::OnSessionClosed()
{
    MessageBoxA(m_hWnd, "Session was closed! Dialog will be closed.", "GMCall Session",
                MB_ICONINFORMATION);
    m_bClosed = 1;
    return PostMessageA(m_hWnd, WM_CLOSE, 0, 0);
}

// 0x10003800
HWND CGMCallDlg::EnableChat()
{
    EnableItem(IDC_GC_MESSAGE, true);
    EnableItem(IDC_GC_SEND, true);
    return SetFocus(GetItem(IDC_GC_MESSAGE));
}
