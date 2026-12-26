#include "CIFItemMallStorageRoom.h"
#include "CIFItemMallTrunkExpandBar.h"
#include "CIFStatic.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC528 (registered at 0xD72890): "CIFItemMallStorageRoom", sizeof 0x39C, base CIFWnd.
SGWndRuntimeClass g_CIFItemMallStorageRoomRuntimeClass("CIFItemMallStorageRoom",
                                                       CIFItemMallStorageRoom::CreateObject,
                                                       CIFItemMallStorageRoom::DestroyObject,
                                                       &g_CIFWndRuntimeClass,
                                                       sizeof(CIFItemMallStorageRoom), 0);

// 0xDCB37C: the CIFItemMallStorageRoom message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFItemMallStorageRoom, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 13, 13, MSGSIG_V, CIFItemMallStorageRoom::OnPreviousPageClicked)   // 0x7D31F0
    MSGMAP_ENTRY(0x1, 0x0, 14, 14, MSGSIG_V, CIFItemMallStorageRoom::OnNextPageClicked)       // 0x7D3200
END_MSGMAP()

namespace
{
    const char* const s_szLayout        = "resinfo\\ifitemmallstorageroom.txt";
    const char* const s_szExpandIcon    = "interface\\mall\\mall_store_icon.ddj";
    const char* const s_szExpandIconOff = "interface\\mall\\mall_store_icon_disable.ddj";

    enum
    {
        CONTROL_11             = 11,
        CONTROL_PAGE_LABEL     = 12,
        CONTROL_13             = 13,
        CONTROL_14             = 14,
        CONTROL_EXPAND_BAR     = 51,     // 51 .. 56
        EXPAND_BAR_COUNT       = 6,
        FIRST_BAR_SLOTS        = 30,     // the remaining slots shown by the first (expanded) bar
        LAST_PAGE              = 5
    };
}

// 0x7D3010
CIFItemMallStorageRoom::CIFItemMallStorageRoom()   // : CIFWnd() (0x654520)
{
    m_pControl11 = NULL;
    m_pPageLabel = NULL;
    m_pControl13 = NULL;
    m_pControl14 = NULL;
    for ( int i = 0; i < EXPAND_BAR_COUNT; ++i )
        m_apExpandBars[i] = NULL;
}

// 0x7D3080 (scalar deleting 0x7D3170): ~CIFWnd (0x653720) only.
CIFItemMallStorageRoom::~CIFItemMallStorageRoom()
{
}

// 0x7D3100
CIFItemMallStorageRoom* CIFItemMallStorageRoom::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFItemMallStorageRoom));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFItemMallStorageRoom();
}

// 0x7D2FE0
void CIFItemMallStorageRoom::DestroyObject(CIFItemMallStorageRoom* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFItemMallStorageRoom();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7D3070)
void* CIFItemMallStorageRoom::GetClassMetadataAddress()
{
    return &g_CIFItemMallStorageRoomRuntimeClass;
}

// slot 1 (0x7D30F0): the dword at record+0x0C (0xEEC534).
INT_PTR CIFItemMallStorageRoom::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFItemMallStorageRoomRuntimeClass.pParent;
}

// slot 3 (0x7D3000)
void* CIFItemMallStorageRoom::GetSharedDispatchMetadata()
{
    return &g_CIFItemMallStorageRoomMessageMap;
}

// slot 10 (0x7D3210): CIFWnd's OnCreate is not called.
char CIFItemMallStorageRoom::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_resource.CreateControlsFromLayout(LString("ExpandStorageRoom"), this);

    m_pControl11 = m_resource.FindValueByKey(CONTROL_11, true);
    m_pPageLabel = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_PAGE_LABEL, true));
    m_pControl13 = m_resource.FindValueByKey(CONTROL_13, true);
    m_pControl14 = m_resource.FindValueByKey(CONTROL_14, true);
    for ( int i = 0; i < EXPAND_BAR_COUNT; ++i )
    {
        m_apExpandBars[i] = static_cast<CIFItemMallTrunkExpandBar*>(m_resource.FindValueByKey(CONTROL_EXPAND_BAR + i, true));
        m_apExpandBars[i]->SetIconTextures(LString(s_szExpandIcon), LString(s_szExpandIconOff));
        m_apExpandBars[i]->SetExpanded(0, 0);
    }
    m_apExpandBars[0]->SetExpanded(1, FIRST_BAR_SLOTS);

    m_nPage = 0;
    m_nMaxPage = LAST_PAGE;
    SetPageLabel((BYTE)(m_nPage + 1));
    return 1;
}

// 0x7D30A0
void CIFItemMallStorageRoom::SetPageLabel(BYTE byPage)
{
    m_pPageLabel->SetTextFormatted(L"%d", byPage);
}

// 0x7D3190
void CIFItemMallStorageRoom::PreviousPage()
{
    if ( --m_nPage < 0 )
        m_nPage = 0;
    SetPageLabel((BYTE)(m_nPage + 1));
}

// 0x7D31C0
void CIFItemMallStorageRoom::NextPage()
{
    ++m_nPage;
    if ( m_nPage > m_nMaxPage )
        m_nPage = m_nMaxPage;
    SetPageLabel((BYTE)(m_nPage + 1));
}

// 0x7D31F0
void CIFItemMallStorageRoom::OnPreviousPageClicked()
{
    PreviousPage();
}

// 0x7D3200
void CIFItemMallStorageRoom::OnNextPageClicked()
{
    NextPage();
}
