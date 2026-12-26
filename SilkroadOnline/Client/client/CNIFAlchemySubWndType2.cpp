#include "CNIFAlchemySubWndType2.h"
#include "CIFSlotWithHelp.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EE8528: "CNIFAlchemySubWndType2", sizeof 0x360, base CNIFAlchemySubWnd (registered at 0xD67190).
SGWndRuntimeClass g_CNIFAlchemySubWndType2RuntimeClass("CNIFAlchemySubWndType2", CNIFAlchemySubWndType2::CreateObject,
                                                       CNIFAlchemySubWndType2::DestroyObject,
                                                       &g_CNIFAlchemySubWndRuntimeClass,
                                                       sizeof(CNIFAlchemySubWndType2), 0);

// 0xD8ECFC: the CNIFAlchemySubWndType2 message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFAlchemySubWndType2, CNIFAlchemySubWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFAlchemySubWndType2::OnBindControls)   // 0x59CDA0
END_MSGMAP()

// 0x59CDA0: the host of each slot index.
const int CNIFAlchemySubWndType2::s_anSlotHostIds[SLOT_COUNT] = { 70, 66, 67, 68, 65, 62, 63, 64, 69 };

// (the factory 0x59EAB0 inlines it)
CNIFAlchemySubWndType2::CNIFAlchemySubWndType2()   // : CNIFAlchemySubWnd() (0x59E800)
{
}

// 0x59E9F0: ~CNIFAlchemySubWnd (0x59E630).
CNIFAlchemySubWndType2::~CNIFAlchemySubWndType2()
{
}

// 0x59EAB0
CNIFAlchemySubWndType2* CNIFAlchemySubWndType2::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFAlchemySubWndType2));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFAlchemySubWndType2();
}

// 0x591330
void CNIFAlchemySubWndType2::DestroyObject(CNIFAlchemySubWndType2* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFAlchemySubWndType2();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x59E9C0)
void* CNIFAlchemySubWndType2::GetClassMetadataAddress()
{
    return &g_CNIFAlchemySubWndType2RuntimeClass;
}

// slot 1 (0x59E9E0): the dword at record+0x0C (0xEE8534).
INT_PTR CNIFAlchemySubWndType2::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFAlchemySubWndType2RuntimeClass.pParent;
}

// slot 3 (0x5916C0)
void* CNIFAlchemySubWndType2::GetSharedDispatchMetadata()
{
    return &g_CNIFAlchemySubWndType2MessageMap;
}

// 0x59CDA0
int CNIFAlchemySubWndType2::OnBindControls(const int* pInfo, const void* pArgument)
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
    GetSlot(0)->SetVisible(0);
    return 1;
}
