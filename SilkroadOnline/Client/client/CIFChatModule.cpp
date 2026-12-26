#include "CIFChatModule.h"
#include "CIFTextBox.h"
#include "CIFVerticalScroll.h"
#include "CGInterface.h"                        // g_pCGInterface->QueueChatMessage
#include "CGame.h"                              // g_Game.m_settings, m_pStringCheck, BeginNetRequest / SendNetMessage
#include "CGFXMainFrame.h"                      // g_pMainFrame->GetHWnd
#include "SChatMessage.h"
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer
#include "StringConvert.h"                      // WideToMulti
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE9988 (registered at 0xD6B7A0): "CIFChatModule", sizeof 0x7D4, base CIFFrame.
SGWndRuntimeClass g_CIFChatModuleRuntimeClass("CIFChatModule", CIFChatModule::CreateObject,
                                              CIFChatModule::DestroyObject, &g_CIFFrameRuntimeClass,
                                              sizeof(CIFChatModule), 0);

// 0xD9F8EC: the CIFChatModule message map (entries 0xEB71C8: WM_CHAR OnChatKey, scroll bar 3
// OnChatScrollChanged), walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFChatModule, CIFWnd)
    MSGMAP_ENTRY(0x102, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CIFChatModule::OnChatKey)   // 0x65B720
    MSGMAP_ENTRY(0x2, 0x1, 3, 3, MSGSIG_V_MESSAGE_HWND, CIFChatModule::OnChatScrollChanged)   // 0x65ACD0
END_MSGMAP()

// --- unported callees ---
class CStringCheck;
#include "BSLib/Util/StringCheck.h"   // CStringCheck: the name / text filters

namespace
{
    const char* const s_szLayout = "resinfo\\ifchatmodule.txt";

    const UINT  CHAR_ENTER   = 13;
    const UINT  CHAR_ESCAPE  = 27;
    const WORD  OP_CHAT      = 0x7025;
    const DWORD COLOR_FILTER = 0xFFFF0000;   // the filter message

    const int   LIST_ROW_HEIGHT = 15;
    const int   CHAT_MAX_LINES  = 50;
    const int   CHAT_ROWS       = 5;
    const int   USER_ROWS       = 6;
    const int   SCROLL_BACK     = 5;          // AppendChatText: the scroll position m_nChatMaxLines - 5

    // The chat lines and the participants share the text-box set-up of OnCreate.
    void SetUpTextBox(CIFTextBox* pBox, CIFWnd* pOwner, int nMaxVisibleRows, BYTE bBottomAlign)
    {
        pBox->m_dw1EC = reinterpret_cast<DWORD_PTR>(pOwner);   // the box's owner window
        pBox->SetVisible(1);
        pBox->SetRowHeight(LIST_ROW_HEIGHT);
        pBox->m_nMaxItems = CHAT_MAX_LINES;
        pBox->m_nMaxVisibleRows = nMaxVisibleRows;
        pBox->m_bBottomAlign = bBottomAlign;
        pBox->SetIndentWrappedLines(bBottomAlign);
    }
}

// 0x65AC50
CIFChatModule::CIFChatModule()   // : CIFFrame() (0x8151E0)
    : m_byChatType(0),
      m_nChatVisibleRows(CHAT_ROWS),
      m_nUserVisibleRows(USER_ROWS),
      m_nChatMaxLines(CHAT_MAX_LINES),
      m_nReserved7D0(8)
{
    // The control pointers are left unset until OnCreate.
}

// 0x65ACB0 (scalar deleting 0x65AE90): ~CIFFrame (0x815210).
CIFChatModule::~CIFChatModule()
{
}

// 0x65AE20
CIFChatModule* CIFChatModule::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFChatModule));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFChatModule();
}

// 0x65AC10
void CIFChatModule::DestroyObject(CIFChatModule* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFChatModule();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x65ACA0)
void* CIFChatModule::GetClassMetadataAddress()
{
    return &g_CIFChatModuleRuntimeClass;
}

// slot 1 (0x65AE10): the dword at record+0x0C (0xEE9994).
INT_PTR CIFChatModule::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFChatModuleRuntimeClass.pParent;
}

// slot 3 (0x65AC40)
void* CIFChatModule::GetSharedDispatchMetadata()
{
    return &g_CIFChatModuleMessageMap;
}

// slot 10 (0x65B510)
char CIFChatModule::OnCreate(int nParam)
{
    CIFFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);

    CIFTextBox* pChat = static_cast<CIFTextBox*>(m_resource.FindValueByKey(CONTROL_CHAT, true));
    SetUpTextBox(pChat, this, CHAT_ROWS, 1);

    m_pUserList = static_cast<CIFTextBox*>(m_resource.FindValueByKey(CONTROL_USERS, true));
    SetUpTextBox(m_pUserList, this, USER_ROWS, 0);
    m_pUserList->m_bWrapToWidth = 0;

    m_pChatScroll = static_cast<CIFVerticalScroll*>(m_resource.FindValueByKey(CONTROL_CHAT_SCROLL, true));
    m_pUserScroll = static_cast<CIFVerticalScroll*>(m_resource.FindValueByKey(CONTROL_USER_SCROLL, true));
    m_pInput      = m_resource.FindValueByKey(CONTROL_INPUT, true);
    pChat->SetScrollBar(m_pChatScroll);
    m_pUserList->SetScrollBar(m_pUserScroll);
    return 1;
}

// slot 36 (0x65AD00)
int CIFChatModule::OnMouseWheel(int /*nKeys*/, int nDelta, int /*x*/, int /*y*/)
{
    const short nWheel = (short)nDelta;
    if ( nWheel > 0 )
        m_pChatScroll->ScrollBackward(0);   // one line step
    else if ( nWheel < 0 )
        m_pChatScroll->ScrollBy(0);
    return 1;
}

// 0x65AD40
void CIFChatModule::InitChatScrollBar(short nTrackLength, int nMin, int nMax, int nLineStep)
{
    m_pChatScroll->Initialize(nTrackLength, nMin, nMax, nLineStep);
}

// 0x65AD50
void CIFChatModule::InitUserScrollBar(short nTrackLength, int nMin, int nMax, int nLineStep)
{
    m_pUserScroll->Initialize(nTrackLength, nMin, nMax, nLineStep);
}

// 0x65AD60
void CIFChatModule::ReturnFocusToGame()
{
    SetFocus(g_pMainFrame->GetHWnd());
    GetParent()->SetFocusWindow();
}

// 0x65ADA0
void CIFChatModule::AddUser(const LWString* pName)
{
    m_pUserList->AddTextW(*pName, 0, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0, 1);
}

// 0x65B040
void CIFChatModule::RemoveUser(const LWString* pName)
{
    for ( int nRow = 0; nRow < m_pUserList->GetContentExtent(); ++nRow )
    {
        LWString strRow;
        m_pUserList->GetItemText(nRow, &strRow);
        if ( strRow == *pName )
        {
            m_pUserList->DeleteItem(nRow);
            return;
        }
    }
}

// 0x65B2B0
void CIFChatModule::ClearChat()
{
    static_cast<CIFTextBox*>(m_resource.FindValueByKey(CONTROL_CHAT, true))->DeleteAllItems();
    m_pUserList->DeleteAllItems();
    m_pInput->SetText(L"");
}

// 0x65B370
void CIFChatModule::AppendChatText(const wchar_t* pszText, DWORD dwColor)
{
    CIFTextBox* pChat = static_cast<CIFTextBox*>(m_resource.FindValueByKey(CONTROL_CHAT, true));
    pChat->AddTextW(LWString(pszText), 0, dwColor, dwColor, dwColor, 0, 1);
    m_pChatScroll->SetPos(m_nChatMaxLines - SCROLL_BACK);
}

// 0x65BA30
void CIFChatModule::CollectUsers(LVector<LWString>::Type* pOut)
{
    pOut->clear();
    for ( int nRow = 0; nRow < m_pUserList->GetContentExtent(); ++nRow )
    {
        LWString strRow;
        m_pUserList->GetItemText(nRow, &strRow);
        pOut->push_back(strRow);
    }
}

// 0x65B720
int CIFChatModule::OnChatKey(UINT nChar, UINT /*nRepeat*/, UINT /*nFlags*/)
{
    if ( nChar == CHAR_ESCAPE )
    {
        if ( !IsFocus() )
            return 0;
        ReturnFocusToGame();
        return 1;
    }
    if ( nChar != CHAR_ENTER )
        return 0;

    LWString strText(m_pInput->GetText());
    if ( strText.empty() )
    {
        ReturnFocusToGame();
        return 1;
    }

    CStringCheck* pFilter = static_cast<CGame*>(g_pMainFrame)->m_pStringCheck;   // 0x4F9C90 (inline)
    if ( pFilter->IsBannedText(strText) )
    {
        AppendChatText(g_TextStringManager.GetText(L"UIIT_MSG_CHATWND_MESSAGE_FILTER")->c_str(), COLOR_FILTER);
        m_pInput->SetText(L"");
        return 1;
    }

    // Not in the start-up mission (SClientSettings::bForceWindowed, 0x4F9C50).
    if ( !g_Game.m_settings.bForceWindowed )
    {
        SChatMessage chat;
        chat.byChatType = m_byChatType;
        chat.strReceiver = L"";
        chat.strMessage = strText;
        g_pCGInterface->QueueChatMessage(&chat);
        if ( BeginNetRequest(OP_CHAT, FALSE) )
        {
            CMsgStreamBuffer msg(OP_CHAT);
            msg.BeginWrite();
            msg << chat.byChatType << chat.bySequence;
            LString strNarrow;
            WideToMulti(chat.strMessage.c_str(), &strNarrow);
            msg << strNarrow;
            msg.BeginRead();
            SendNetMessage(&msg);
        }
    }
    m_pInput->SetText(L"");
    return 1;
}

// 0x65ACD0
void CIFChatModule::OnChatScrollChanged(const int* pInfo, const void* /*pArgument*/)
{
    enum { POS_INFO_POSITION = 3 };
    static_cast<CIFTextBox*>(m_resource.FindValueByKey(CONTROL_CHAT, true))->OnScrollPos(pInfo[POS_INFO_POSITION]);
}
