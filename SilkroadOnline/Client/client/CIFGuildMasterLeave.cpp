#include "CIFGuildMasterLeave.h"
#include "CIFGuildMasterLeaveSlot.h"
#include "CIFScrollManager.h"
#include "CIFButton.h"
#include "CIFStatic.h"                          // g_CIFStaticRuntimeClass
#include "CIFDragableArea.h"                    // g_CIFDragableAreaRuntimeClass
#include "CIF_NPCWindow.h"
#include "CIF_NPCTalk.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CGFXMainFrame.h"                      // g_pMainFrame
#include "CCharacterDependentData.h"            // g_charDependentData: the guild
#include "SGuildInfo.h"
#include "SGuildMember.h"
#include "CGlobalDataManager.h"                 // g_GlobalDataManager: the fortress wars
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEB308 (registration call 0xD6EA90): "CIFGuildMasterLeave", sizeof 0x7D0, base CIFFrame.
SGWndRuntimeClass g_CIFGuildMasterLeaveRuntimeClass("CIFGuildMasterLeave", CIFGuildMasterLeave::CreateObject,
                                                    CIFGuildMasterLeave::DestroyObject, &g_CIFFrameRuntimeClass,
                                                    sizeof(CIFGuildMasterLeave), 0);

// 0xDB000C: the CIFGuildMasterLeave message map (OnConfirm 0x70A170, OnCancel 0x709B40,
// OnMemberSelectionChanged 0x70A6D0), walked by the dispatcher.
BEGIN_MSGMAP(CIFGuildMasterLeave, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 11, 11, MSGSIG_V, CIFGuildMasterLeave::OnConfirm)                    // 0x70A170
    MSGMAP_ENTRY(0x1, 0x0, 12, 12, MSGSIG_V, CIFGuildMasterLeave::OnCancel)                     // 0x709B40
    MSGMAP_ENTRY(0x1, 0x0, 301, 301, MSGSIG_V, CIFGuildMasterLeave::OnMemberSelectionChanged)   // 0x70A6D0
END_MSGMAP()

namespace
{
    const char* const s_szLayout = "resinfo\\ifguildmasterleave.txt";

    const int   ROW_WIDTH        = 196;
    const int   ROW_HEIGHT       = 24;
    const int   LIST_ROW_HEIGHT  = 23;
    const int   LIST_ROWS        = 7;
    const DWORD FONT_MASK_SLOT   = 5;
}

// 0x709FB0
CIFGuildMasterLeave::CIFGuildMasterLeave()   // : CIFFrame() (0x8151E0)
{
    m_pTitle    = NULL;
    m_pDragBar  = NULL;
    m_pSelected = NULL;
    // m_pList / m_pConfirm are set by OnCreate.
}

// 0x709E80 (scalar deleting 0x709F50)
CIFGuildMasterLeave::~CIFGuildMasterLeave()
{
    // m_slots cleared and its head node freed by the member; ~CIFFrame (0x815210) - implicit.
}

// 0x70A030
CIFGuildMasterLeave* CIFGuildMasterLeave::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFGuildMasterLeave));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFGuildMasterLeave();
}

// 0x709A50
void CIFGuildMasterLeave::DestroyObject(CIFGuildMasterLeave* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFGuildMasterLeave();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x709EC0)
void* CIFGuildMasterLeave::GetClassMetadataAddress()
{
    return &g_CIFGuildMasterLeaveRuntimeClass;
}

// slot 1 (0x709EE0): the dword at record+0x0C (0xEEB314).
INT_PTR CIFGuildMasterLeave::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFGuildMasterLeaveRuntimeClass.pParent;
}

// slot 3 (0x709A80)
void* CIFGuildMasterLeave::GetSharedDispatchMetadata()
{
    return &g_CIFGuildMasterLeaveMessageMap;
}

// slot 21 (0x709B10)
int CIFGuildMasterLeave::SetExtentAlias(int cx, int cy)
{
    CIFTileWnd::SetExtentAlias(cx, cy);
    LayoutControls();
    return 0;   // the original returns LayoutControls' residue
}

// slot 43 (0x709B30)
char CIFGuildMasterLeave::CloseWindow()
{
    g_pCGInterface->ToggleGuildMasterLeaveWnd(0);
    return 1;
}

// 0x709A90
void CIFGuildMasterLeave::LayoutControls()
{
    RECT rc;   // {x, y, cx, cy}
    GetRect(&rc);
    int nWidth = rc.right - 21;
    m_pTitle->MoveTo(rc.left + 10, rc.top + 12);
    m_pTitle->SetExtentAlias(nWidth, 12);
    m_pDragBar->MoveTo(rc.left + 10, rc.top);
    m_pDragBar->SetExtentAlias(nWidth, 34);
}

// slot 10 (0x70AA00)
char CIFGuildMasterLeave::OnCreate(int nParam)
{
    CIFFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_resource.CreateControlsFromLayout(LString("ListWnd"), this);

    RECT rcMargins = { 0, 0, 0, 0 };
    RECT rcWindow;
    GetRect(&rcWindow);
    RECT rcControl = { 10, 12, rcWindow.right - 21, 12 };   // {x, y, cx, cy}
    m_pTitle = static_cast<CIFWnd*>(CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &rcControl, CONTROL_TITLE, 0));
    m_pTitle->SetClientMargins(&rcMargins);
    m_pTitle->SetFontHandle(g_pMainFrame->GetFontHandle(0));
    m_pTitle->SetLayoutValue1(1);
    m_pTitle->SetLayoutValue2(0);
    m_pTitle->SetText(g_TextStringManager.GetText(L"UIIT_STT_MLEAVE_WINDOWS")->c_str());

    rcControl.top    = 0;
    rcControl.bottom = 34;
    m_pDragBar = static_cast<CIFWnd*>(CGWnd::CreateWnd(this, &g_CIFDragableAreaRuntimeClass, &rcControl, CONTROL_DRAG_BAR, 0));
    m_pDragBar->SetClientMargins(&rcMargins);
    m_pDragBar->SetFontHandle(g_pMainFrame->GetFontHandle(0));
    m_pDragBar->SetLayoutValue1(1);
    m_pDragBar->SetLayoutValue2(0);

    m_resource.FindValueByKey(CONTROL_CONFIRM, true)->m_fontTexture.AddMaskSlot(FONT_MASK_SLOT, 1);
    m_resource.FindValueByKey(CONTROL_LABEL_12, true)->m_fontTexture.AddMaskSlot(FONT_MASK_SLOT, 1);

    m_pList = static_cast<CIFScrollManager*>(m_resource.FindValueByKey(CONTROL_LIST, true));
    m_pList->SetKeepItemVisibility(1);
    m_pList->SetRowHeight(LIST_ROW_HEIGHT);
    m_pList->SetVisibleItemCount(LIST_ROWS);
    m_pList->SetTopOffset(0);
    m_pList->ConfigureMargins(0, 0);

    m_pConfirm = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_CONFIRM, true));
    m_pConfirm->SetEnabled(false);
    PopulateMembers();
    return 1;
}

// 0x70A0A0
CIFGuildMasterLeaveSlot* CIFGuildMasterLeave::CreateMemberSlot(DWORD dwMemberId, LWString strName)
{
    RECT rcRow = { 0, 0, ROW_WIDTH, ROW_HEIGHT };   // {x, y, cx, cy}
    CIFGuildMasterLeaveSlot* pSlot = static_cast<CIFGuildMasterLeaveSlot*>(
        CGWnd::CreateWnd(m_pList, &g_CIFGuildMasterLeaveSlotRuntimeClass, &rcRow, CONTROL_ROW, 0));
    pSlot->SetMemberData(dwMemberId, LWString(strName, 0, LWString::npos));
    return pSlot;
}

// 0x70A7A0
void CIFGuildMasterLeave::PopulateMembers()
{
    if ( m_slots.size() )
    {
        for ( SlotList::iterator it = m_slots.begin(); it != m_slots.end(); ++it )
            CGWnd::DestroyWnd(*it);
        m_slots.clear();
        m_pList->ClearItemList();
    }

    LMap<DWORD, SGuildMember*>::Type mapMembers;
    g_charDependentData.CopyGuildMembers(mapMembers);
    for ( LMap<DWORD, SGuildMember*>::Type::iterator it = mapMembers.begin(); it != mapMembers.end(); ++it )
    {
        const LWString& strName = it->second->strName;
        if ( g_charDependentData.IsGuildMaster(strName) )
            continue;
        CIFGuildMasterLeaveSlot* pSlot = CreateMemberSlot(it->first, LWString(strName, 0, LWString::npos));
        m_slots.push_back(pSlot);
        m_pList->InsertItem(pSlot, 1, 0);
    }
}

// 0x70A170
void CIFGuildMasterLeave::OnConfirm()
{
    if ( !m_pSelected )
        return;
    SGuildInfo* pGuild = g_charDependentData.GetGuild();
    if ( !pGuild )
        return;

    LWString strGuildName(pGuild->strName, 0, LWString::npos);
    if ( g_GlobalDataManager.IsFortressWarActive(pGuild->dwFortressId)
         || g_GlobalDataManager.IsFortressWarActive(g_GlobalDataManager.FindFortressIdByGuildName(
                LWString(strGuildName, 0, LWString::npos))) )
    {
        g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(L"UIIT_MSG_FORT_POSITION_GRANT_FAIL_07")->c_str());
        return;
    }

    LWString strMemberName(m_pSelected->GetMemberName());
    DWORD dwMemberId = m_pSelected->m_dwMemberId;
    CIF_NPCWindow* pNpcWindow = static_cast<CIF_NPCWindow*>(g_pCGInterface->GetNpcWindow());
    pNpcWindow->GetTalk()->ShowGuildMasterLeaveConfirmation(dwMemberId, strMemberName);
    CloseWindow();
}

// 0x709B40
void CIFGuildMasterLeave::OnCancel()
{
    CloseWindow();
}

// 0x70A6D0
void CIFGuildMasterLeave::OnMemberSelectionChanged()
{
    DWORD dwSenderId = GetMessageSenderId();
    for ( SlotList::iterator it = m_slots.begin(); it != m_slots.end(); ++it )
    {
        CIFGuildMasterLeaveSlot* pSlot = *it;
        if ( pSlot->GetWindowId() == dwSenderId )
            m_pSelected = pSlot->IsSelected() ? pSlot : NULL;
        else if ( pSlot->IsSelected() )
            pSlot->SetSelected(0);
    }

    if ( m_pSelected )
    {
        if ( !m_pConfirm->IsEnabled() )
            m_pConfirm->SetEnabled(true);
    }
    else if ( m_pConfirm->IsEnabled() )
    {
        m_pConfirm->SetEnabled(false);
    }
}
