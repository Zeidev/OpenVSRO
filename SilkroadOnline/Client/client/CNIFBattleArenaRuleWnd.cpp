#include "CNIFBattleArenaRuleWnd.h"
#include "CNIFBattleArenaGuildWnd.h"
#include "CNIFScrollBar.h"
#include "CIFMessageBox.h"                      // SetParam / GetParam
#include "CNInterfaceResource.h"                // g_NInterfaceResource
#include "CGame.h"                              // BeginNetRequest / SendNetMessage
#include "CGInterface.h"                        // g_pCGInterface
#include "CTextStringManager.h"                 // g_TextStringManager
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer
#include "SGWndRuntimeClass.h"
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new
#include <stdio.h>                              // swprintf_s
#include <string.h>                             // memset

// --- runtime-class record ---
// 0x00EE8110 (registered at 0xD66540): "CNIFBattleArenaRuleWnd", sizeof 0x7EC, base CNIFMainFrame.
SGWndRuntimeClass g_CNIFBattleArenaRuleWndRuntimeClass("CNIFBattleArenaRuleWnd",
                                                       CNIFBattleArenaRuleWnd::CreateObject,
                                                       CNIFBattleArenaRuleWnd::DestroyObject,
                                                       &g_CNIFMainFrameRuntimeClass,
                                                       sizeof(CNIFBattleArenaRuleWnd), 0);

// 0xD8D16C: the CNIFBattleArenaRuleWnd message map, walked by CObjChild::DispatchMessageToHandlers
// (0xB92790).
BEGIN_MSGMAP(CNIFBattleArenaRuleWnd, CNIFMainFrame)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFBattleArenaRuleWnd::OnBindControls)         // 0x583870
    MSGMAP_ENTRY(0x1, 0x0, 8, 8, MSGSIG_V, CNIFBattleArenaRuleWnd::OnJoinClick)                             // 0x584030
    MSGMAP_ENTRY(0x1, 0x0, 9, 9, MSGSIG_V, CNIFBattleArenaRuleWnd::CloseArenaWindows)                       // 0x5838A0
    MSGMAP_ENTRY(0x1, 0x0, 10, 10, MSGSIG_V, CNIFBattleArenaRuleWnd::OnSelectRuleSlotClick)                 // 0x584AB0
    MSGMAP_ENTRY(0x8077, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFBattleArenaRuleWnd::OnConfirmationResult)   // 0x584830
END_MSGMAP()

namespace
{
    const char* const s_szSourceFile = "D:\\vss-od\\Silkroad\\Client\\client\\NIFBattleArenaRuleWnd.cpp";

    const char* const kBarSelected = "interface\\ifcommon\\com_bar01select_";
    const char* const kBarPlain    = "interface\\ifcommon\\com_bar01_";

    enum
    {
        OPCODE_ARENA_JOIN = 0x74D3,
        ARENA_JOIN_MODE   = 1,   // the join request's first byte
        ARENA_GUILD       = 2,   // its second byte for a guild arena (else the arena kind)
    };

    // The arena kind's caption (CNIFBattleArenaRuleWnd::m_byArenaType).
    const wchar_t* ArenaTypeKey(BYTE byArenaType)
    {
        switch ( byArenaType )
        {
        case 0:  return L"UIIT_STT_ARENA_RANDOMMATCH";
        case 1:  return L"UIIT_STT_ARENA_PARTY";
        case 2:  return L"UIIT_STT_ARENA_GUILD";
        case 3:  return L"UIIT_STT_ARENA_JOB";
        default: return NULL;
        }
    }
}

// 0x583EB0
CNIFBattleArenaRuleWnd::CNIFBattleArenaRuleWnd()   // : CNIFMainFrame() (0x4799C0)
    : m_byArenaType(0),
      m_pGuildWnd(NULL),
      m_pSelectedRule(NULL)
{
    for ( int i = 0; i < SLOT_COUNT; ++i )
    {
        m_aSlots[i].pRule  = NULL;
        m_aSlots[i].pShown = NULL;
    }
}

// 0x584A20: the rules are deleted, then m_listRules and ~CNIFMainFrame (0x479A30).
CNIFBattleArenaRuleWnd::~CNIFBattleArenaRuleWnd()
{
    DeleteRuleEntries();
}

// 0x583FC0
CNIFBattleArenaRuleWnd* CNIFBattleArenaRuleWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFBattleArenaRuleWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFBattleArenaRuleWnd();
}

// 0x583810
void CNIFBattleArenaRuleWnd::DestroyObject(CNIFBattleArenaRuleWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFBattleArenaRuleWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x583F90)
void* CNIFBattleArenaRuleWnd::GetClassMetadataAddress()
{
    return &g_CNIFBattleArenaRuleWndRuntimeClass;
}

// slot 1 (0x583FB0): the dword at record+0x0C (0xEE811C).
INT_PTR CNIFBattleArenaRuleWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFBattleArenaRuleWndRuntimeClass.pParent;
}

// slot 3 (0x583840)
void* CNIFBattleArenaRuleWnd::GetSharedDispatchMetadata()
{
    return &g_CNIFBattleArenaRuleWndMessageMap;
}

// slot 4 (0x583850)
int CNIFBattleArenaRuleWnd::ReturnMinusOneForArgument(void* pId)
{
    return (unsigned int)((int)(INT_PTR)pId - CONTROL_SLOT_FIRST) > SLOT_COUNT - 1 ? -1 : CONTROL_SLOT_FIRST;
}

// slot 43 (0x5839E0)
char CNIFBattleArenaRuleWnd::CloseWindow()
{
    CloseArenaWindows();
    return 1;
}

// 0x5838A0
void CNIFBattleArenaRuleWnd::CloseArenaWindows()
{
    if ( m_pGuildWnd )
    {
        m_pGuildWnd->CloseArenaGuildWindow();
        m_pGuildWnd = NULL;
    }
    g_NInterfaceResource.RemoveInterface(NIF_RULE_SELECT);
}

// 0x584740
void CNIFBattleArenaRuleWnd::DeleteRuleEntries()
{
    for ( LList<SRule*>::Type::iterator it = m_listRules.begin(); it != m_listRules.end(); ++it )
        delete *it;   // 0x583D20: the two strings, then CRT free
    m_listRules.clear();
}

// 0x5847E0
CNIFBattleArenaRuleWnd::SRule* CNIFBattleArenaRuleWnd::GetRuleAtIndex(int nIndex)
{
    if ( m_listRules.empty() )
        return NULL;
    LList<SRule*>::Type::iterator it = m_listRules.begin();
    for ( int i = 0; i < nIndex; ++i, ++it )
    {
        if ( it == m_listRules.end() )
            return NULL;
    }
    return *it;
}

// 0x584C60
void CNIFBattleArenaRuleWnd::PopulateAvailableRules(BYTE byMask)
{
    if ( byMask & RULE_MASK_SCORE )
    {
        SRule* pRule = new SRule();
        pRule->bRandom = 0;
        pRule->byType = RULE_TYPE_SCORE;
        pRule->strName.assign(*g_TextStringManager.GetText(L"UIIT_STT_ARENA_SCORE"), 0, LWString::npos);
        pRule->strDescription.assign(*g_TextStringManager.GetText(L"UIIT_MSG_ARENA_JOIN_WINDOW_DESCRIPTION_SCORE"),
                                     0, LWString::npos);
        m_listRules.push_back(pRule);
    }
    if ( byMask & RULE_MASK_FLAG )
    {
        SRule* pRule = new SRule();
        pRule->bRandom = 0;
        pRule->byType = RULE_TYPE_FLAG;
        pRule->strName.assign(*g_TextStringManager.GetText(L"UIIT_STT_ARENA_FLAG"), 0, LWString::npos);
        pRule->strDescription.assign(*g_TextStringManager.GetText(L"UIIT_MSG_ARENA_JOIN_WINDOW_DESCRIPTION_FLAG"),
                                     0, LWString::npos);
        m_listRules.push_back(pRule);
    }
    InitializeRuleSlots();
}

// 0x584B40
void CNIFBattleArenaRuleWnd::InitializeRuleSlots()
{
    int nRow = 0;
    for ( LList<SRule*>::Type::iterator it = m_listRules.begin(); it != m_listRules.end() && nRow < SLOT_COUNT; ++it, ++nRow )
        m_aSlots[nRow].pRule = *it;

    CNIFScrollBar* pScrollBar = static_cast<CNIFScrollBar*>(FindChildById(CONTROL_SCROLL_BAR));
    int nMax = (int)m_listRules.size() - SLOT_COUNT;
    if ( nMax < 0 )
        nMax = 0;
    pScrollBar->SetRange(0, nMax, 1);
    RefreshVisibleSlots();
}

// 0x583BB0
void CNIFBattleArenaRuleWnd::RefreshVisibleSlots()
{
    for ( int i = 0; i < SLOT_COUNT; ++i )
    {
        if ( m_aSlots[i].pRule != m_aSlots[i].pShown )
        {
            m_aSlots[i].pShown = m_aSlots[i].pRule;
            SetSlotData(CONTROL_SLOT_FIRST + i, m_aSlots[i].pRule);
        }
    }
}

// 0x583AD0
void CNIFBattleArenaRuleWnd::SetSlotData(int nControlId, SRule* pRule)
{
    CNIFWnd* pRow = static_cast<CNIFWnd*>(FindChildById(nControlId));
    if ( !pRow && !BSAssertDialog(371, s_szSourceFile, "SetSlotData - CNIFWnd == NULL") )
        __debugbreak();
    CNIFWnd* pName = static_cast<CNIFWnd*>(pRow->FindChildById(CONTROL_SLOT_NAME));
    if ( !pName && !BSAssertDialog(375, s_szSourceFile, "SetSlotData - pStaName == NULL") )
        __debugbreak();
    pName->SetText(pRule ? pRule->strName.c_str() : L"");
}

// 0x583A70
void CNIFBattleArenaRuleWnd::SetDescription(const LWString& strText)
{
    CNIFWnd* pBox = static_cast<CNIFWnd*>(FindChildById(CONTROL_DESCRIPTION));
    if ( !pBox && !BSAssertDialog(256, s_szSourceFile, "SetDescription - CNIFTextBox == NULL") )
        __debugbreak();
    pBox->SetText(strText.c_str());
}

// 0x584490
void CNIFBattleArenaRuleWnd::SelectBarWnd(int nControlId, bool bSelected)
{
    CNIFWnd* pRow = static_cast<CNIFWnd*>(FindChildById(nControlId));
    if ( !pRow && !BSAssertDialog(284, s_szSourceFile, "SelectBarWnd - CNIFWnd == NULL") )
        __debugbreak();
    CNIFWnd* pBar = static_cast<CNIFWnd*>(pRow->FindChildById(CONTROL_SLOT_BAR));
    if ( !pBar && !BSAssertDialog(288, s_szSourceFile, "SelectBarWnd - CNIFBarWnd == NULL") )
        __debugbreak();
    pBar->SetPrimaryTextureName(LString(bSelected ? kBarSelected : kBarPlain), 0, 0);
}

// 0x584620
void CNIFBattleArenaRuleWnd::ClearSlotSelection(int nFirstId, int nCount)
{
    for ( int i = 0; i < nCount; ++i )
        SelectBarWnd(nFirstId + i, false);
}

// 0x584AB0
void CNIFBattleArenaRuleWnd::OnSelectRuleSlotClick()
{
    const int nControlId = CGWnd::GetMessageSenderControlId();
    const int nIndex = nControlId - CONTROL_SLOT_FIRST;
    if ( nIndex < 0 && !BSAssertDialog(234, s_szSourceFile, "OnSelectRuleSlotClk - nIndex == MINUS") )
        __debugbreak();
    if ( (int)m_listRules.size() <= nIndex )
        return;
    ClearSlotSelection(CONTROL_SLOT_FIRST, SLOT_COUNT);
    SelectBarWnd(nControlId, true);
    SRule* pRule = GetRuleAtIndex(nIndex);
    if ( pRule )
    {
        SetDescription(pRule->strDescription);
        m_pSelectedRule = pRule;
    }
}

// 0x584030
void CNIFBattleArenaRuleWnd::OnJoinClick()
{
    if ( !m_pSelectedRule )
        return;
    const BYTE byRuleType = m_pSelectedRule->byType;

    LWString strArena;
    if ( const wchar_t* pszArenaKey = ArenaTypeKey(m_byArenaType) )
        strArena.assign(*g_TextStringManager.GetText(pszArenaKey), 0, LWString::npos);

    LWString strRule;
    if ( m_pSelectedRule->bRandom == 1 )
        strRule.assign(*g_TextStringManager.GetText(L"UIIT_STT_ARENA_RANDOM"), 0, LWString::npos);
    else if ( byRuleType == RULE_TYPE_SCORE )
        strRule.assign(*g_TextStringManager.GetText(L"UIIT_STT_ARENA_SCORE"), 0, LWString::npos);
    else if ( byRuleType == RULE_TYPE_FLAG )
        strRule.assign(*g_TextStringManager.GetText(L"UIIT_STT_ARENA_FLAG"), 0, LWString::npos);

    wchar_t szText[512];
    memset(szText, 0, sizeof(szText));
    swprintf_s(szText, 512, g_TextStringManager.GetText(L"UIIT_MSG_ARENA_JOIN_WINDOW_CONFIRMATION")->c_str(),
               strArena.c_str(), strRule.c_str());
    CIFMessageBox* pBox = g_pCGInterface->CreateSimpleMsgBox(NULL, LWString(szText), LWString(L"UIIT_STT_CONFIRM_BOX"),
                                                             1, this);
    if ( pBox )
        pBox->SetParam("type", MSGBOX_TYPE_JOIN);
}

// 0x584830
int CNIFBattleArenaRuleWnd::OnConfirmationResult(DWORD dwBoxId, int nResult)
{
    CIFMessageBox* pBox = static_cast<CIFMessageBox*>(g_pCGInterface->GetSimpleMsgBox(dwBoxId));
    if ( !pBox )
        return 1;

    if ( pBox->GetParam("type") == MSGBOX_TYPE_JOIN && nResult == 1 )
    {
        BYTE byRuleType = m_pSelectedRule->byType;
        if ( BeginNetRequest(OPCODE_ARENA_JOIN, FALSE) )
        {
            CMsgStreamBuffer msg((WORD)OPCODE_ARENA_JOIN);
            msg.BeginWrite();
            BYTE byMode = ARENA_JOIN_MODE;
            if ( m_pGuildWnd )
            {
                // A guild arena: the members the guild window chose.
                BYTE byKind = ARENA_GUILD;
                msg.WriteBytes(&byMode, 1);
                msg.WriteBytes(&byKind, 1);
                msg.WriteBytes(&byRuleType, 1);
                LList<CNIFBattleArenaGuildWnd::SMember*>::Type& listMembers = m_pGuildWnd->m_listArenaMembers;
                for ( LList<CNIFBattleArenaGuildWnd::SMember*>::Type::iterator it = listMembers.begin();
                      it != listMembers.end(); ++it )
                {
                    DWORD dwMemberId = (*it)->dwMemberId;
                    msg.WriteBytes(&dwMemberId, 4);
                }
            }
            else
            {
                msg.WriteBytes(&byMode, 1);
                msg.WriteBytes(&m_byArenaType, 1);
                msg.WriteBytes(&byRuleType, 1);
            }
            msg.BeginRead();
            SendNetMessage(&msg);
        }
        CloseArenaWindows();
    }
    g_pCGInterface->CloseSimpleMsgBox(dwBoxId);
    return 1;
}

// 0x583870
int CNIFBattleArenaRuleWnd::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    return 0;
}
