#include "CNIFSummonPartyUserWnd.h"
#include "CNIFSummonPartyUserSlot.h"
#include "CNIFButton.h"
#include "CIFMessageBox.h"                      // SetTextBoxLayout
#include "CGInterface.h"                        // g_pCGInterface
#include "CCharacterDependentData.h"            // g_charDependentData (the party)
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "StringConvert.h"                      // MultiToLWString
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EE9298: "CNIFSummonPartyUserWnd", sizeof 0x7D0, base CNIFMainFrame (registered at 0xD69B80).
SGWndRuntimeClass g_CNIFSummonPartyUserWndRuntimeClass("CNIFSummonPartyUserWnd",
                                                       CNIFSummonPartyUserWnd::CreateObject,
                                                       CNIFSummonPartyUserWnd::DestroyObject,
                                                       &g_CNIFMainFrameRuntimeClass,
                                                       sizeof(CNIFSummonPartyUserWnd), 0);

// 0xD97EEC: the CNIFSummonPartyUserWnd message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFSummonPartyUserWnd, CNIFMainFrame)
    MSGMAP_ENTRY(0x102, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CNIFSummonPartyUserWnd::OnKeyDown)        // 0x607780
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFSummonPartyUserWnd::OnSummonClicked)        // 0x607660
    MSGMAP_ENTRY(0x1, 0x0, 7, 7, MSGSIG_V, CNIFSummonPartyUserWnd::SummonSelectedUser)                      // 0x607C80
    MSGMAP_ENTRY(0x8077, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFSummonPartyUserWnd::OnSummonConfirmation)   // 0x6076D0
END_MSGMAP()

// 0x609C90
CNIFSummonPartyUserWnd::CNIFSummonPartyUserWnd()   // : CNIFMainFrame() (0x4799C0)
    : m_pSelectedSlot(NULL),
      m_pRequestBox(NULL),
      m_dwRequestId(0),
      m_dwRequestValue(0)
{
}

// 0x608610: the containers free themselves; then ~CNIFMainFrame (0x479A30).
CNIFSummonPartyUserWnd::~CNIFSummonPartyUserWnd()
{
}

// 0x609F10
CNIFSummonPartyUserWnd* CNIFSummonPartyUserWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFSummonPartyUserWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFSummonPartyUserWnd();
}

// 0x607590
void CNIFSummonPartyUserWnd::DestroyObject(CNIFSummonPartyUserWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFSummonPartyUserWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6086B0)
void* CNIFSummonPartyUserWnd::GetClassMetadataAddress()
{
    return &g_CNIFSummonPartyUserWndRuntimeClass;
}

// slot 1 (0x6086D0): the dword at record+0x0C (0xEE92A4).
INT_PTR CNIFSummonPartyUserWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFSummonPartyUserWndRuntimeClass.pParent;
}

// slot 3 (0x607650)
void* CNIFSummonPartyUserWnd::GetSharedDispatchMetadata()
{
    return &g_CNIFSummonPartyUserWndMessageMap;
}

// slot 5 (0x607680)
void CNIFSummonPartyUserWnd::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId != TIMER_REQUEST_EXPIRED )
        return;
    if ( m_pRequestBox )
    {
        CGWnd::ScheduleWindowDelete(m_pRequestBox);
        m_pRequestBox = NULL;
    }
    m_dwRequestId    = 0;
    m_dwRequestValue = 0;
    KillTimer(TIMER_REQUEST_EXPIRED);
}

// slot 23 (0x6077A0)
int CNIFSummonPartyUserWnd::SetVisible(unsigned char bVisible)
{
    if ( bVisible )
        static_cast<CNIFButton*>(FindChildById(CONTROL_SUMMON))->SetEnabled(false);
    return CNIFMainFrame::SetVisible(bVisible);
}

// 0x607730: with a row selected the button is only enabled for a member that can be summoned.
void CNIFSummonPartyUserWnd::SetSummonButtonEnabled(unsigned char bEnabled)
{
    CNIFButton* pSummon = static_cast<CNIFButton*>(FindChildById(CONTROL_SUMMON));
    if ( m_pSelectedSlot && bEnabled && !m_pSelectedSlot->IsSummonable() )
        pSummon->SetEnabled(false);
    else
        pSummon->SetEnabled(bEnabled != 0);
}

// 0x6096E0
void CNIFSummonPartyUserWnd::SetSelectedSlot(CNIFSummonPartyUserSlot* pSlot)
{
    for ( size_t i = 0; i < m_vecSlots.size(); ++i )
        m_vecSlots[i]->SetPrimaryTextureName(LString("interface\\ifcommon\\com_bar01_Left.ddj"), 0, 0);
    if ( !pSlot )
        return;

    m_pSelectedSlot = pSlot;
    pSlot->SetPrimaryTextureName(LString("interface\\ifcommon\\com_bar01select_Left.ddj"), 0, 0);
    if ( m_pSelectedSlot->m_bCooldown || !m_pSelectedSlot->IsSummonable() )
        SetSummonButtonEnabled(0);
    else
        SetSummonButtonEnabled(1);
}

// 0x609FF0
void CNIFSummonPartyUserWnd::AddSlot(CNIFSummonPartyUserSlot* pSlot)
{
    m_listSlots.push_front(pSlot);
    m_vecSlots.clear();
    for ( LList<CNIFSummonPartyUserSlot*>::Type::iterator it = m_listSlots.begin(); it != m_listSlots.end(); ++it )
        m_vecSlots.push_back(*it);
}

// 0x609AC0
void CNIFSummonPartyUserWnd::RefreshSlots()
{
    LList<SSummonPartyEntry>::Type::iterator it = m_listEntries.begin();
    for ( size_t nRow = 0; nRow < m_vecSlots.size(); ++nRow )
    {
        if ( it == m_listEntries.end() )
        {
            m_vecSlots[nRow]->SetEntry(NULL);
        }
        else
        {
            m_vecSlots[nRow]->SetEntry(&*it);
            ++it;
        }
    }
    SetSelectedSlot(NULL);
}

// 0x609D40
void CNIFSummonPartyUserWnd::ClearUsers()
{
    m_listEntries.clear();
    RefreshSlots();
}

// 0x609D60
void CNIFSummonPartyUserWnd::AddUser(DWORD dwPlayerId, BYTE byState, BYTE byLevel, WORD wMinutes)
{
    SSummonPartyEntry entry;
    entry.dwPlayerId = dwPlayerId;
    entry.byState    = byState;
    entry.byLevel    = byLevel;
    entry.wMinutes   = wMinutes;
    m_listEntries.push_back(entry);
    RefreshSlots();
}

// 0x608A60: the text is formatted by FormatWString (0x653A20) in the original.
void CNIFSummonPartyUserWnd::ShowSummonRequest(DWORD dwRequestId, DWORD dwValue, const char* pszName)
{
    m_dwRequestValue = dwValue;
    m_dwRequestId    = dwRequestId;

    const LWString strName = MultiToLWString(pszName);
    wchar_t szText[1024];
    swprintf_s(szText, 1024, g_TextStringManager.GetText(L"UIIT_STT_GNGWC_PARTY_MEMBER_CALL")->c_str(),
               strName.c_str());
    const LWString strText(szText);

    if ( !m_pRequestBox )
        m_pRequestBox = g_pCGInterface->CreateSimpleMsgBoxEx(this, strText,
                                                           LWString(L"UIIT_STT_CONFIRM_BOX"), 1, NULL);
    m_pRequestBox->SetTextBoxLayout(1, 1);
    AddTimer(TIMER_REQUEST_EXPIRED, REQUEST_LIFETIME_MS);
}

// 0x607780
int CNIFSummonPartyUserWnd::OnKeyDown(int nKey, int /*nArg2*/, int /*nArg3*/)
{
    if ( nKey != VK_ESCAPE )
        return 0;
    SetVisible(0);
    return 1;
}

// 0x607660
int CNIFSummonPartyUserWnd::OnSummonClicked(const int* /*pInfo*/, const void* /*pArgument*/)
{
    static_cast<CNIFButton*>(FindChildById(CONTROL_SUMMON))->SetEnabled(false);
    return 0;
}

// 0x607C80
void CNIFSummonPartyUserWnd::SummonSelectedUser()
{
    if ( !m_pSelectedSlot )
        return;
    m_pSelectedSlot->StartSummonCooldown();
    g_InterfaceNetSender.SendPartySummonRequest(m_pSelectedSlot->m_pEntry->dwPlayerId);
}

// 0x6076D0
int CNIFSummonPartyUserWnd::OnSummonConfirmation(DWORD /*wParam*/, int nResult)
{
    const DWORD dwParty = g_charDependentData.GetParty()->dw18;
    g_InterfaceNetSender.SendPartySummonReply(m_dwRequestId, dwParty, nResult == 1 ? 1 : 0);
    if ( m_pRequestBox )
    {
        CGWnd::ScheduleWindowDelete(m_pRequestBox);
        m_pRequestBox = NULL;
    }
    return 1;
}
