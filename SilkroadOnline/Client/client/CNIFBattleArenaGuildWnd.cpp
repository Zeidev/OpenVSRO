#include "CNIFBattleArenaGuildWnd.h"
#include "CNIFBattleArenaRuleWnd.h"
#include "CNIFScrollBar.h"
#include "CNIFStatic.h"
#include "CNInterfaceResource.h"                // g_NInterfaceResource
#include "CGInterface.h"                        // g_pCGInterface
#include "CCharacterDependentData.h"            // g_charDependentData
#include "SGuildMember.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new
#include <stdio.h>                              // swprintf_s
#include <string.h>                             // memset

// --- runtime-class record ---
// 0x00EE80B0 (registered at 0xD662D0): "CNIFBattleArenaGuildWnd", sizeof 0x83C, base CNIFMainFrame.
SGWndRuntimeClass g_CNIFBattleArenaGuildWndRuntimeClass("CNIFBattleArenaGuildWnd",
                                                        CNIFBattleArenaGuildWnd::CreateObject,
                                                        CNIFBattleArenaGuildWnd::DestroyObject,
                                                        &g_CNIFMainFrameRuntimeClass,
                                                        sizeof(CNIFBattleArenaGuildWnd), 0);

// 0xD8C918: the CNIFBattleArenaGuildWnd message map, walked by CObjChild::DispatchMessageToHandlers
// (0xB92790).
BEGIN_MSGMAP(CNIFBattleArenaGuildWnd, CNIFMainFrame)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFBattleArenaGuildWnd::LoadGuildMembers)     // 0x582B40
    MSGMAP_ENTRY(0x1, 0x0, 10, 10, MSGSIG_V, CNIFBattleArenaGuildWnd::AddSelectedArenaMember)              // 0x582600
    MSGMAP_ENTRY(0x1, 0x0, 11, 11, MSGSIG_V, CNIFBattleArenaGuildWnd::RemoveSelectedArenaMember)           // 0x582790
    MSGMAP_ENTRY(0x1, 0x0, 12, 12, MSGSIG_V, CNIFBattleArenaGuildWnd::OpenRuleSelection)                   // 0x580C80
    MSGMAP_ENTRY(0x1, 0x0, 13, 13, MSGSIG_V, CNIFBattleArenaGuildWnd::CloseArenaGuildWindow)               // 0x5808F0
    MSGMAP_ENTRY(0x1, 0x0, 100, 100, MSGSIG_V, CNIFBattleArenaGuildWnd::OnSelectGuildMember)               // 0x5822B0
    MSGMAP_ENTRY(0x1, 0x0, 200, 200, MSGSIG_V, CNIFBattleArenaGuildWnd::OnSelectArenaMember)               // 0x582310
    MSGMAP_ENTRY(0x2, 0x1, 6, 6, MSGSIG_V_MESSAGE_HWND, CNIFBattleArenaGuildWnd::OnGuildMembersScrolled)   // 0x582920
    MSGMAP_ENTRY(0x2, 0x1, 7, 7, MSGSIG_V_MESSAGE_HWND, CNIFBattleArenaGuildWnd::OnArenaMembersScrolled)   // 0x582980
END_MSGMAP()

namespace
{
    const char* const s_szSourceFile = "D:\\vss-od\\Silkroad\\Client\\client\\NIFBattleArenaGuildWnd.cpp";

    const char* const kBarSelected   = "interface\\ifcommon\\com_bar01select_";
    const char* const kBarPlain      = "interface\\ifcommon\\com_bar01_";
    const char* const kRuleSelectFile = "res_ui\\arena_rule_select.2dt";
    const wchar_t* const kNumberFormat = L"%d";   // 0xE18B1C
}

// 0x581580
CNIFBattleArenaGuildWnd::CNIFBattleArenaGuildWnd()   // : CNIFMainFrame() (0x4799C0)
    : m_wRuleMask(0),
      m_nSelectedGuildRow(-1),
      m_nSelectedArenaRow(-1)
{
    for ( int i = 0; i < SLOT_COUNT; ++i )
    {
        m_aGuildSlots[i].pMember = NULL;
        m_aGuildSlots[i].pShown  = NULL;
        m_aArenaSlots[i].pMember = NULL;
        m_aArenaSlots[i].pShown  = NULL;
    }
}

// 0x582190: the entries still in the guild list are deleted (the arena list's are not), then the
// lists and ~CNIFMainFrame (0x479A30).
CNIFBattleArenaGuildWnd::~CNIFBattleArenaGuildWnd()
{
    for ( LList<SMember*>::Type::iterator it = m_listGuildMembers.begin(); it != m_listGuildMembers.end(); ++it )
        delete *it;
    m_listGuildMembers.clear();
    m_listArenaMembers.clear();
}

// 0x581710
CNIFBattleArenaGuildWnd* CNIFBattleArenaGuildWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFBattleArenaGuildWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFBattleArenaGuildWnd();
}

// 0x580760
void CNIFBattleArenaGuildWnd::DestroyObject(CNIFBattleArenaGuildWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFBattleArenaGuildWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5816E0)
void* CNIFBattleArenaGuildWnd::GetClassMetadataAddress()
{
    return &g_CNIFBattleArenaGuildWndRuntimeClass;
}

// slot 1 (0x581700): the dword at record+0x0C (0xEE80BC).
INT_PTR CNIFBattleArenaGuildWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFBattleArenaGuildWndRuntimeClass.pParent;
}

// slot 3 (0x580780)
void* CNIFBattleArenaGuildWnd::GetSharedDispatchMetadata()
{
    return &g_CNIFBattleArenaGuildWndMessageMap;
}

// slot 4 (0x580790)
int CNIFBattleArenaGuildWnd::ReturnMinusOneForArgument(void* pId)
{
    const int nId = (int)(INT_PTR)pId;
    if ( (unsigned int)(nId - CONTROL_GUILD_FIRST) <= SLOT_COUNT - 1 )
        return CONTROL_GUILD_FIRST;
    return (unsigned int)(nId - CONTROL_ARENA_FIRST) > SLOT_COUNT - 1 ? -1 : CONTROL_ARENA_FIRST;
}

// slot 10 (0x5807C0)
char CNIFBattleArenaGuildWnd::OnCreate(int nParam)
{
    CNIFMainFrame::OnCreate(nParam);
    return 1;
}

// slot 36 (0x580C30)
int CNIFBattleArenaGuildWnd::OnMouseWheel(int /*nKeys*/, int nDelta, int x, int y)
{
    POINT pt = { x, y };
    if ( ScrollMemberListAtPoint(1, (short)nDelta, pt) != 1 )
        ScrollMemberListAtPoint(0, (short)nDelta, pt);
    return 1;
}

// slot 43 (0x580C70)
char CNIFBattleArenaGuildWnd::CloseWindow()
{
    CloseArenaGuildWindow();
    return 1;
}

// 0x5808F0
void CNIFBattleArenaGuildWnd::CloseArenaGuildWindow()
{
    g_NInterfaceResource.RemoveInterface(NIF_GUILD_LINEUP);
}

// 0x5807E0
int CNIFBattleArenaGuildWnd::ScrollMemberListAtPoint(int bGuildList, short nDelta, POINT pt)
{
    const int nAreaId   = bGuildList == 1 ? CONTROL_GUILD_AREA : CONTROL_ARENA_AREA;
    const int nScrollId = bGuildList == 1 ? CONTROL_GUILD_SCROLL : CONTROL_ARENA_SCROLL;
    CGWnd* pArea = static_cast<CGWnd*>(FindChildById(nAreaId));
    if ( !pArea && !BSAssertDialog(159, s_szSourceFile, "OnMouseWheel - CNIFStretchWnd == NULL %d", nAreaId) )
        __debugbreak();
    RECT rc;
    pArea->GetRect(&rc);   // {x, y, cx, cy} -> a rectangle
    rc.right += rc.left;
    rc.bottom += rc.top;
    if ( PtInRect(&rc, pt) != 1 )
        return 0;

    CNIFScrollBar* pScrollBar = static_cast<CNIFScrollBar*>(FindChildById(nScrollId));
    if ( !pScrollBar && !BSAssertDialog(169, s_szSourceFile, "OnMouseWheel - CNIFVerticalScroll == NULL %d", nScrollId) )
        __debugbreak();
    if ( nDelta > 0 )
        pScrollBar->ScrollBackward(0);
    else if ( nDelta < pScrollBar->GetMaximum() )   // also a zero delta while the list scrolls
        pScrollBar->ScrollForward(0);
    return 1;
}

// 0x580DD0
void CNIFBattleArenaGuildWnd::SetStaticGuildNum()
{
    wchar_t szGuild[128];
    memset(szGuild, 0, sizeof(szGuild));
    const int nGuild = (int)m_listGuildMembers.size();
    swprintf_s(szGuild, 128, g_TextStringManager.GetText(L"UIIT_STT_ARENA_CONSTITUTION_WINDOW_GUILDSMAN")->c_str(),
               nGuild, nGuild + (int)m_listArenaMembers.size());
    CNIFWnd* pGuildStatic = static_cast<CNIFWnd*>(FindChildById(CONTROL_GUILD_COUNT));
    if ( !pGuildStatic && !BSAssertDialog(262, s_szSourceFile, "SetStaticGuildNum - pGuildStatic == NULL") )
        __debugbreak();
    pGuildStatic->SetText(szGuild);

    wchar_t szArena[128];
    memset(szArena, 0, sizeof(szArena));
    swprintf_s(szArena, 128, g_TextStringManager.GetText(L"UIIT_STT_ARENA_CONSTITUTION_WINDOW_ARENA_ENTRY")->c_str(),
               (int)m_listArenaMembers.size(), (int)MAX_ARENA_MEMBERS);
    CNIFWnd* pJoinStatic = static_cast<CNIFWnd*>(FindChildById(CONTROL_ARENA_COUNT));
    if ( !pJoinStatic && !BSAssertDialog(273, s_szSourceFile, "SetStaticGuildNum - pJoinStatic == NULL") )
        __debugbreak();
    pJoinStatic->SetText(szArena);
}

// 0x580F40
void CNIFBattleArenaGuildWnd::SetSlotData(int nControlId, SMember* pMember)
{
    CNIFWnd* pRow = static_cast<CNIFWnd*>(FindChildById(nControlId));
    if ( !pRow && !BSAssertDialog(541, s_szSourceFile, "SetSlotData - CNIFWnd == NULL") )
        __debugbreak();
    CNIFStatic* pLevel = static_cast<CNIFStatic*>(pRow->FindChildById(CONTROL_SLOT_LEVEL));
    if ( !pLevel && !BSAssertDialog(545, s_szSourceFile, "SetSlotData - pStaLevel == NULL") )
        __debugbreak();
    CNIFWnd* pName = static_cast<CNIFWnd*>(pRow->FindChildById(CONTROL_SLOT_NAME));
    if ( !pName && !BSAssertDialog(549, s_szSourceFile, "SetSlotData - pStaName == NULL") )
        __debugbreak();
    if ( pMember )
    {
        pLevel->SetTextFormatted(kNumberFormat, pMember->byLevel);
        pName->SetText(pMember->strName.c_str());
    }
    else
    {
        pLevel->SetText(L"");
        pName->SetText(L"");
    }
}

// 0x5810E0
void CNIFBattleArenaGuildWnd::RefreshVisibleSlots(SSlotView* aSlots, bool bGuildList)
{
    for ( int i = 0; i < SLOT_COUNT; ++i )
    {
        if ( aSlots[i].pMember == aSlots[i].pShown )
            continue;
        aSlots[i].pShown = aSlots[i].pMember;
        SetSlotData((bGuildList ? CONTROL_GUILD_FIRST : CONTROL_ARENA_FIRST) + i, aSlots[i].pMember);
    }
}

// 0x581B00
void CNIFBattleArenaGuildWnd::SelectBarWnd(int nControlId, bool bSelected)
{
    CNIFWnd* pRow = static_cast<CNIFWnd*>(FindChildById(nControlId));
    if ( !pRow && !BSAssertDialog(425, s_szSourceFile, "SelectBarWnd - CNIFWnd == NULL") )
        __debugbreak();
    CNIFWnd* pBar = static_cast<CNIFWnd*>(pRow->FindChildById(CONTROL_SLOT_BAR));
    if ( !pBar && !BSAssertDialog(429, s_szSourceFile, "SelectBarWnd - CNIFBarWnd == NULL") )
        __debugbreak();
    pBar->SetPrimaryTextureName(LString(bSelected ? kBarSelected : kBarPlain), 0, 0);
}

// 0x581D20
void CNIFBattleArenaGuildWnd::ClearSlotSelection(int nFirstId, int nCount)
{
    for ( int i = 0; i < nCount; ++i )
        SelectBarWnd(nFirstId + i, false);
}

// 0x582410
void CNIFBattleArenaGuildWnd::GetVisiblePage(SSlotView* aSlots, LList<SMember*>::Type& listMembers, int nFirst)
{
    for ( int i = 0; i < SLOT_COUNT; ++i )
        aSlots[i].pMember = NULL;
    int nIndex = 0;
    for ( LList<SMember*>::Type::iterator it = listMembers.begin(); it != listMembers.end(); ++it, ++nIndex )
    {
        if ( nIndex < nFirst )
            continue;
        for ( int nRow = 0; it != listMembers.end() && nRow < SLOT_COUNT; ++it, ++nRow )
            aSlots[nRow].pMember = *it;
        return;
    }
}

// 0x582370
void CNIFBattleArenaGuildWnd::InitializeMemberLists()
{
    int nRow = 0;
    for ( LList<SMember*>::Type::iterator it = m_listGuildMembers.begin();
          it != m_listGuildMembers.end() && nRow < SLOT_COUNT; ++it, ++nRow )
        m_aGuildSlots[nRow].pMember = *it;

    int nMax = (int)m_listGuildMembers.size() - SLOT_COUNT;
    if ( nMax < 0 )
        nMax = 0;
    static_cast<CNIFScrollBar*>(FindChildById(CONTROL_GUILD_SCROLL))->SetRange(0, nMax, 1);
    RefreshVisibleSlots(m_aGuildSlots, true);
    static_cast<CNIFScrollBar*>(FindChildById(CONTROL_ARENA_SCROLL))->SetRange(0, 0, 1);
    SetStaticGuildNum();
}

// 0x582B40
int CNIFBattleArenaGuildWnd::LoadGuildMembers(const int* /*pInfo*/, const void* /*pArgument*/)
{
    LMap<DWORD, SGuildMember*>::Type mapMembers;
    g_charDependentData.CopyGuildMembers(mapMembers);
    for ( LMap<DWORD, SGuildMember*>::Type::iterator it = mapMembers.begin(); it != mapMembers.end(); ++it )
    {
        SMember* pEntry = new SMember();
        pEntry->byLevel = 1;
        pEntry->dwMemberId = (DWORD)-1;
        pEntry->dwMemberId = it->second->dwMemberId;
        pEntry->byLevel = it->second->byLevel;
        pEntry->strName.assign(it->second->strName, 0, LWString::npos);
        m_listGuildMembers.push_back(pEntry);
    }
    InitializeMemberLists();
    return 0;
}

// 0x582600
void CNIFBattleArenaGuildWnd::AddSelectedArenaMember()
{
    const int nRow = m_nSelectedGuildRow;
    if ( nRow == -1 || nRow >= (int)m_listGuildMembers.size() || m_listArenaMembers.size() >= MAX_ARENA_MEMBERS )
        return;
    SMember* pMember = m_aGuildSlots[nRow].pShown;
    if ( !pMember )
        return;

    int nIndex = 0;
    for ( LList<SMember*>::Type::iterator it = m_listGuildMembers.begin(); it != m_listGuildMembers.end(); ++it, ++nIndex )
    {
        if ( *it == pMember )
        {
            m_listArenaMembers.push_back(pMember);
            m_listGuildMembers.erase(it);
            break;
        }
    }
    const int nGuildPos = nRow == nIndex ? 0 : nIndex - nRow;

    CNIFScrollBar* pGuildScroll = static_cast<CNIFScrollBar*>(FindChildById(CONTROL_GUILD_SCROLL));
    int nGuildMax = (int)m_listGuildMembers.size() - SLOT_COUNT;
    if ( nGuildMax < 0 )
        nGuildMax = 0;
    for ( int i = 0; i < SLOT_COUNT; ++i )
        m_aGuildSlots[i].pMember = NULL;
    pGuildScroll->SetRange(0, nGuildMax, 1);
    pGuildScroll->SetPos(nGuildPos);

    CNIFScrollBar* pArenaScroll = static_cast<CNIFScrollBar*>(FindChildById(CONTROL_ARENA_SCROLL));
    int nArenaMax = (int)m_listArenaMembers.size() - SLOT_COUNT;
    int nArenaPos;
    if ( nArenaMax >= 0 )
    {
        nArenaPos = (int)m_listArenaMembers.size() - 2 * SLOT_COUNT;
    }
    else
    {
        nArenaMax = 0;
        nArenaPos = 0;
    }
    for ( int i = 0; i < SLOT_COUNT; ++i )
        m_aArenaSlots[i].pMember = NULL;
    pArenaScroll->SetRange(0, nArenaMax, 1);
    pArenaScroll->SetPos(nArenaPos);
    SetStaticGuildNum();
}

// 0x582790
void CNIFBattleArenaGuildWnd::RemoveSelectedArenaMember()
{
    const int nRow = m_nSelectedArenaRow;
    if ( nRow == -1 || nRow >= (int)m_listArenaMembers.size() )
        return;
    SMember* pMember = m_aArenaSlots[nRow].pShown;
    if ( !pMember )
        return;

    int nIndex = 0;
    for ( LList<SMember*>::Type::iterator it = m_listArenaMembers.begin(); it != m_listArenaMembers.end(); ++it, ++nIndex )
    {
        if ( *it == pMember )
        {
            m_listGuildMembers.push_back(pMember);
            m_listArenaMembers.erase(it);
            break;
        }
    }
    const int nArenaPos = nRow == nIndex ? 0 : nIndex - nRow;

    CNIFScrollBar* pArenaScroll = static_cast<CNIFScrollBar*>(FindChildById(CONTROL_ARENA_SCROLL));
    int nArenaMax = (int)m_listArenaMembers.size() - SLOT_COUNT;
    if ( nArenaMax < 0 )
        nArenaMax = 0;
    for ( int i = 0; i < SLOT_COUNT; ++i )
        m_aArenaSlots[i].pMember = NULL;
    pArenaScroll->SetRange(0, nArenaMax, 1);
    pArenaScroll->SetPos(nArenaPos);

    CNIFScrollBar* pGuildScroll = static_cast<CNIFScrollBar*>(FindChildById(CONTROL_GUILD_SCROLL));
    int nGuildMax = (int)m_listGuildMembers.size() - SLOT_COUNT;
    int nGuildPos;
    if ( nGuildMax >= 0 )
    {
        nGuildPos = (int)m_listGuildMembers.size() - 2 * SLOT_COUNT;
    }
    else
    {
        nGuildMax = 0;
        nGuildPos = 0;
    }
    for ( int i = 0; i < SLOT_COUNT; ++i )
        m_aGuildSlots[i].pMember = NULL;
    pGuildScroll->SetRange(0, nGuildMax, 1);
    pGuildScroll->SetPos(nGuildPos);
    SetStaticGuildNum();
}

// 0x580C80
void CNIFBattleArenaGuildWnd::OpenRuleSelection()
{
    SetVisible(0);
    CNIFBattleArenaRuleWnd* pRuleWnd = static_cast<CNIFBattleArenaRuleWnd*>(
        g_NInterfaceResource.LoadInterfaceFile(kRuleSelectFile, g_pCGInterface, false));
    if ( !pRuleWnd )
    {
        CloseArenaGuildWindow();
        return;
    }
    pRuleWnd->PopulateAvailableRules((BYTE)m_wRuleMask);
    g_NInterfaceResource.GetInterface(NIF_RULE_SELECT)->AddToTopLevelList();
    pRuleWnd->SetGuildWindow(this);
    pRuleWnd->SetArenaType(ARENA_TYPE_GUILD);
}

// 0x5822B0
void CNIFBattleArenaGuildWnd::OnSelectGuildMember()
{
    const int nControlId = CGWnd::GetMessageSenderControlId();
    const int nRow = nControlId - CONTROL_GUILD_FIRST;
    if ( nRow < 0 && !BSAssertDialog(382, s_szSourceFile, "OnSelectRuleSlotClk - nIndex == MINUS") )
        __debugbreak();
    if ( (int)m_listGuildMembers.size() <= nRow )
        return;
    ClearSlotSelection(CONTROL_GUILD_FIRST, SLOT_COUNT);
    SelectBarWnd(nControlId, true);
    m_nSelectedGuildRow = nRow;
}

// 0x582310
void CNIFBattleArenaGuildWnd::OnSelectArenaMember()
{
    const int nControlId = CGWnd::GetMessageSenderControlId();
    const int nRow = nControlId - CONTROL_ARENA_FIRST;
    if ( nRow < 0 && !BSAssertDialog(401, s_szSourceFile, "OnSelectRuleSlotClk - nIndex == MINUS") )
        __debugbreak();
    if ( (int)m_listArenaMembers.size() <= nRow )
        return;
    ClearSlotSelection(CONTROL_ARENA_FIRST, SLOT_COUNT);
    SelectBarWnd(nControlId, true);
    m_nSelectedArenaRow = nRow;
}

// 0x582920
void CNIFBattleArenaGuildWnd::OnGuildMembersScrolled(int /*nUnused1*/, int /*nUnused2*/)
{
    CNIFScrollBar* pScrollBar = static_cast<CNIFScrollBar*>(FindChildById(CONTROL_GUILD_SCROLL));
    if ( !pScrollBar && !BSAssertDialog(470, s_szSourceFile, "OnScrolled - CNIFVerticalScroll == NULL") )
        __debugbreak();
    GetVisiblePage(m_aGuildSlots, m_listGuildMembers, pScrollBar->GetPos());
    RefreshVisibleSlots(m_aGuildSlots, true);
}

// 0x582980
void CNIFBattleArenaGuildWnd::OnArenaMembersScrolled(int /*nUnused1*/, int /*nUnused2*/)
{
    CNIFScrollBar* pScrollBar = static_cast<CNIFScrollBar*>(FindChildById(CONTROL_ARENA_SCROLL));
    if ( !pScrollBar && !BSAssertDialog(481, s_szSourceFile, "OnScrolled - CNIFVerticalScroll == NULL") )
        __debugbreak();
    GetVisiblePage(m_aArenaSlots, m_listArenaMembers, pScrollBar->GetPos());
    RefreshVisibleSlots(m_aArenaSlots, false);
}
