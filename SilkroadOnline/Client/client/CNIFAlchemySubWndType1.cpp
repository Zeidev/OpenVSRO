#include "CNIFAlchemySubWndType1.h"
#include "CAlchemyMgr.h"
#include "CNIFAlchemyWnd.h"
#include "CIFSlotWithHelp.h"
#include "CNIFGauge.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CIFSlotWithHelpEx.h"                // CIFSlotWithHelpEx host of an item slot
#include <stddef.h>                             // offsetof
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EE8508: "CNIFAlchemySubWndType1", sizeof 0x360, base CNIFAlchemySubWnd (registered at 0xD67110).
SGWndRuntimeClass g_CNIFAlchemySubWndType1RuntimeClass("CNIFAlchemySubWndType1", CNIFAlchemySubWndType1::CreateObject,
                                                       CNIFAlchemySubWndType1::DestroyObject,
                                                       &g_CNIFAlchemySubWndRuntimeClass,
                                                       sizeof(CNIFAlchemySubWndType1), 0);

// 0xD8ECF4: the CNIFAlchemySubWndType1 message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFAlchemySubWndType1, CNIFAlchemySubWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFAlchemySubWndType1::OnBindControls)   // 0x59CC80
END_MSGMAP()

// 0x59CC80: hosts 17, 26 .. 29.
const int CNIFAlchemySubWndType1::s_anSlotHostIds[SLOT_COUNT] = { 17, 26, 27, 28, 29 };

namespace
{
    const BYTE kDisjointingManager = CNIFAlchemyWnd::PAGE_DISJOINTING;
}

// (the factory 0x59EA40 inlines it)
CNIFAlchemySubWndType1::CNIFAlchemySubWndType1()   // : CNIFAlchemySubWnd() (0x59E800)
{
}

// 0x59E950: ~CNIFAlchemySubWnd (0x59E630).
CNIFAlchemySubWndType1::~CNIFAlchemySubWndType1()
{
}

// 0x59EA40
CNIFAlchemySubWndType1* CNIFAlchemySubWndType1::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFAlchemySubWndType1));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFAlchemySubWndType1();
}

// 0x591310
void CNIFAlchemySubWndType1::DestroyObject(CNIFAlchemySubWndType1* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFAlchemySubWndType1();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x59E920)
void* CNIFAlchemySubWndType1::GetClassMetadataAddress()
{
    return &g_CNIFAlchemySubWndType1RuntimeClass;
}

// slot 1 (0x59E940): the dword at record+0x0C (0xEE8514).
INT_PTR CNIFAlchemySubWndType1::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFAlchemySubWndType1RuntimeClass.pParent;
}

// slot 3 (0x5916B0)
void* CNIFAlchemySubWndType1::GetSharedDispatchMetadata()
{
    return &g_CNIFAlchemySubWndType1MessageMap;
}

// 0x59CC80
int CNIFAlchemySubWndType1::OnBindControls(const int* pInfo, const void* pArgument)
{
    CNIFAlchemySubWnd::OnBindControls(pInfo, pArgument);
    for ( int i = 0; i < SLOT_COUNT; ++i )
        m_mapSlotHosts[(BYTE)i] = static_cast<CNIFWnd*>(FindChildById(s_anSlotHostIds[i]));
    for ( int i = 0; i < SLOT_COUNT; ++i )
    {
        CIFSlotWithHelp* pSlot = GetSlot((BYTE)i);
        pSlot->SetSlotKind(SLOT_KIND_ALCHEMY);
        pSlot->m_bSlotEnabled = 1;
        pSlot->m_nSourceIndex = i;
        pSlot->SetSlotObject(NULL);
        pSlot->SetSlotState(1);
        pSlot->SetFlag64(1);
    }
    return 1;
}

// 0x59CF60
void CNIFAlchemySubWndType1::ResetDisjointingSlots()
{
    SetHelpText(LWString(L"UIIT_STT_ALCHEMYBOX_HELP_DISJOINTING"));
    for ( LMap<BYTE, CNIFWnd*>::Type::iterator it = m_mapSlotHosts.begin(); it != m_mapSlotHosts.end(); ++it )
    {
        CIFSlotWithHelp* pSlot = static_cast<CIFSlotWithHelpEx*>(it->second)->m_pSlot;
        pSlot->ClearSlot();
        pSlot->SetTooltipText(g_TextStringManager.GetText(L"UIIT_STT_ALCHEMYBOX_TIP_DISJOINTING_BYPRODUCT_SLOT"));
    }
    CNIFAlchemyWnd* pPane = static_cast<CNIFAlchemyWnd*>(GetParent());
    CAlchemyMgr* pManager = pPane->m_mapManagers[kDisjointingManager];
    if ( CAlchemyMgr::CountRondo01Items() )
        pManager->TryLoadItem(CAlchemyMgr::FindRondo01Slot());
    m_pGauge->m_fCurrent = 0.0f;
    m_pGauge->m_fTarget = 0.0f;
}
