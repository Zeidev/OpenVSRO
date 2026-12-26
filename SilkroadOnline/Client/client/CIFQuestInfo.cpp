#include "CIFQuestInfo.h"
#include "CIFQuestInfoSlot.h"
#include "CIFScrollManager.h"
#include "CIFStatic.h"                          // g_CIFStaticRuntimeClass
#include "CGInterface.h"                        // g_pCGInterface: the quest report list
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CQuestData.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEB848 (registration call 0xD6F9B0): "CIFQuestInfo", sizeof 0x7D4, base CIFMainFrame.
SGWndRuntimeClass g_CIFQuestInfoRuntimeClass("CIFQuestInfo", CIFQuestInfo::CreateObject,
                                             CIFQuestInfo::DestroyObject, &g_CIFMainFrameRuntimeClass,
                                             sizeof(CIFQuestInfo), 0);

namespace
{
    const char* const s_szLayout        = "resinfo\\ifquestinfo.txt";
    const char* const s_szSeparatorTile = "interface\\ifcommon\\bg_tile\\com_bg_tile_a.ddj";

    const int   WINDOW_WIDTH    = 315;
    const int   LIST_WIDTH      = 298;
    const int   SLOT_WIDTH      = 280;
    const int   SLOT_HEIGHT     = 96;

    // A separator line {x, y, cx, cy} between two rows.
    void CreateSeparator(CIFWnd* pParent, int y, int nControlId)
    {
        RECT rc = { 40, y, 235, 3 };
        CIFWnd* pLine = static_cast<CIFWnd*>(CGWnd::CreateWnd(pParent, &g_CIFStaticRuntimeClass, &rc, nControlId, 0));
        pLine->SetPrimaryTextureName(LString(s_szSeparatorTile), 0, 0);
    }
}

// 0x730770
CIFQuestInfo::CIFQuestInfo()   // : CIFMainFrame() (0x816F20)
{
    // m_slots: the list head node (0x730630) - constructed by the member.
    m_pList         = NULL;
    m_nSlotCount    = 0;
    m_byPlayerLevel = 0;
}

// 0x730590 (scalar deleting 0x7306B0, CTextBoard thunk 0x7305F0)
CIFQuestInfo::~CIFQuestInfo()
{
    m_slots.clear();
    // m_slots' head node freed by the member; ~CIFMainFrame (0x816F60) - implicit.
}

// 0x7307F0
CIFQuestInfo* CIFQuestInfo::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFQuestInfo));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFQuestInfo();
}

// 0x72FEC0
void CIFQuestInfo::DestroyObject(CIFQuestInfo* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFQuestInfo();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7305E0)
void* CIFQuestInfo::GetClassMetadataAddress()
{
    return &g_CIFQuestInfoRuntimeClass;
}

// slot 1 (0x730600): the dword at record+0x0C (0xEEB854).
INT_PTR CIFQuestInfo::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFQuestInfoRuntimeClass.pParent;
}

// slot 12 (0x72FF00)
void CIFQuestInfo::UpdateChildrenAndOrder()
{
    CIFWnd::UpdateChildrenAndOrder();
}

// slot 10 (0x730C70)
char CIFQuestInfo::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    SetText(g_TextStringManager.GetText(L"UIIT_STT_QUEST_REPORT")->c_str());
    m_pList = static_cast<CIFScrollManager*>(m_resource.FindValueByKey(CONTROL_LIST, true));
    m_pList->SetKeepItemVisibility(1);
    return 1;
}

// 0x730D10
void CIFQuestInfo::ResizeQuestEntries(int nRows)
{
    if ( nRows == 1 )
    {
        SetExtentAlias(WINDOW_WIDTH, 142);
        m_pList->SetExtentAlias(LIST_WIDTH, 96);
        m_pList->SetRowHeight(96);
        m_pList->SetVisibleItemCount(1);
    }
    else if ( nRows == 2 )
    {
        SetExtentAlias(WINDOW_WIDTH, 241);
        m_pList->SetExtentAlias(LIST_WIDTH, 195);
        m_pList->SetRowHeight(99);
        m_pList->SetVisibleItemCount(2);
        CreateSeparator(this, 133, CONTROL_SEPARATOR_1);
    }
    else
    {
        SetExtentAlias(WINDOW_WIDTH, 340);
        m_pList->SetExtentAlias(LIST_WIDTH, 294);
        m_pList->SetRowHeight(99);
        m_pList->SetVisibleItemCount(3);
        CreateSeparator(this, 133, CONTROL_SEPARATOR_1);
        CreateSeparator(this, 232, CONTROL_SEPARATOR_2);
    }
    m_pList->SetTopOffset(0);
    m_pList->ConfigureMargins(0, 0);
}

// 0x731380
void CIFQuestInfo::AppendQuestEntry(const LWString& strName, const LWString& strText1, const LWString& strText2)
{
    RECT rcSlot = { 0, 0, SLOT_WIDTH, SLOT_HEIGHT };   // {x, y, cx, cy}
    CIFQuestInfoSlot* pSlot = static_cast<CIFQuestInfoSlot*>(
        CGWnd::CreateWnd(m_pList, &g_CIFQuestInfoSlotRuntimeClass, &rcSlot, m_nSlotCount + CONTROL_SLOT_BASE, 0));
    pSlot->SetQuestText(strName, strText1, strText2);
    m_pList->InsertItem(pSlot, 1, 0);
    m_slots.push_back(pSlot);
    ++m_nSlotCount;
}

// 0x731440
void CIFQuestInfo::ClearQuestEntries()
{
    if ( !m_slots.size() )
        return;
    for ( SlotList::iterator it = m_slots.begin(); it != m_slots.end(); ++it )
    {
        m_pList->RemoveItem(*it);
        CGWnd::ScheduleWindowDelete(*it);
    }
    m_slots.clear();
    m_nSlotCount = 0;
}

// 0x7318D0
void CIFQuestInfo::RebuildQuestEntries()
{
    ClearQuestEntries();
    LList<CQuestData*>::Type listQuests(g_pCGInterface->m_listQuestInfo);
    m_byPlayerLevel = g_pLocalPlayer->m_byLevel;
    ResizeQuestEntries(g_pCGInterface->m_nQuestInfoCount);
    m_nSlotCount = 0;
    for ( LList<CQuestData*>::Type::iterator it = listQuests.begin(); it != listQuests.end(); ++it )
        AppendQuestEntry((*it)->m_str1, (*it)->m_str4, (*it)->m_str5);
}
