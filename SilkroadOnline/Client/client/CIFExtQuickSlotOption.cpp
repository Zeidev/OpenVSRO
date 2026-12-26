#include "CIFExtQuickSlotOption.h"
#include "CIFExtQuickSlot.h"
#include "CIFCheckBox.h"
#include "CGInterface.h"                        // g_pCGInterface (the quick-slot bar)
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE9A48 (registered at 0xD6BA20): "CIFExtQuickSlotOption", sizeof 0x7BC, base CIFMainFrame.
SGWndRuntimeClass g_CIFExtQuickSlotOptionRuntimeClass("CIFExtQuickSlotOption", CIFExtQuickSlotOption::CreateObject,
                                                      CIFExtQuickSlotOption::DestroyObject,
                                                      &g_CIFMainFrameRuntimeClass,
                                                      sizeof(CIFExtQuickSlotOption), 0);

// 0x00DA0648: the CIFExtQuickSlotOption message map (the confirm button -> ApplyAndClose,
// ApplyOptionChecks; registered by the dynamic initializer 0xD6BA40).
BEGIN_MSGMAP(CIFExtQuickSlotOption, CIFMainFrame)
    MSGMAP_NULL_ENTRY(0x1, 0x0, 25, 25, MSGSIG_V)
    MSGMAP_NULL_ENTRY(0x1, 0x0, 26, 26, MSGSIG_V)
    MSGMAP_NULL_ENTRY(0x1, 0x0, 27, 27, MSGSIG_V)
    MSGMAP_NULL_ENTRY(0x1, 0x0, 28, 28, MSGSIG_V)
    MSGMAP_ENTRY(0x1, 0x0, 35, 35, MSGSIG_V, CIFExtQuickSlotOption::ApplyAndClose)               // 0x65F9B0
    MSGMAP_ENTRY(0x1, 0x0, 36, 36, MSGSIG_V, CIFExtQuickSlotOption::ApplyOptionChecks)           // 0x65F870
END_MSGMAP()

namespace
{
    const char* const s_szLayout = "resinfo\\ifextquickslotoption.txt";

    const int CONTROL_TRANSPARENT   = 25;   // check boxes
    const int CONTROL_SLOTS_LOCKED  = 26;
    const int CONTROL_WINDOW_LOCKED = 27;
    const int CONTROL_TWO_ROWS      = 28;
}

// 0x65F790
CIFExtQuickSlotOption::CIFExtQuickSlotOption()   // : CIFMainFrame() (0x816F20)
{
}

// 0x65F7C0 (scalar deleting 0x65F990)
CIFExtQuickSlotOption::~CIFExtQuickSlotOption()
{
    // ~CIFMainFrame (0x816F60) - implicit.
}

// 0x65F920
CIFExtQuickSlotOption* CIFExtQuickSlotOption::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFExtQuickSlotOption));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFExtQuickSlotOption();
}

// 0x65F760
void CIFExtQuickSlotOption::DestroyObject(CIFExtQuickSlotOption* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFExtQuickSlotOption();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x65F7B0)
void* CIFExtQuickSlotOption::GetClassMetadataAddress()
{
    return &g_CIFExtQuickSlotOptionRuntimeClass;
}

// slot 1 (0x65F910): the dword at record+0x0C (0xEE9A54).
INT_PTR CIFExtQuickSlotOption::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFExtQuickSlotOptionRuntimeClass.pParent;
}

// slot 3 (0x65F780)
void* CIFExtQuickSlotOption::GetSharedDispatchMetadata()
{
    return &g_CIFExtQuickSlotOptionMessageMap;
}

// slot 10 (0x65F9D0)
char CIFExtQuickSlotOption::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    return 1;
}

// slot 43 (0x65F7E0)
char CIFExtQuickSlotOption::CloseWindow()
{
    static_cast<CIFExtQuickSlot*>(g_pCGInterface->GetExtQuickSlotWnd())->ShowOptions(0);
    return 0;
}

// 0x65F800
void CIFExtQuickSlotOption::SetOptionChecks(BYTE bTransparent, BYTE bSlotsLocked, BYTE bWindowLocked,
                                            BYTE bTwoRows)
{
    static_cast<CIFCheckBox*>(m_resource.FindValueByKey(CONTROL_TRANSPARENT, true))->SetChecked(bTransparent);
    static_cast<CIFCheckBox*>(m_resource.FindValueByKey(CONTROL_SLOTS_LOCKED, true))->SetChecked(bSlotsLocked);
    static_cast<CIFCheckBox*>(m_resource.FindValueByKey(CONTROL_WINDOW_LOCKED, true))->SetChecked(bWindowLocked);
    static_cast<CIFCheckBox*>(m_resource.FindValueByKey(CONTROL_TWO_ROWS, true))->SetChecked(bTwoRows);
}

// 0x65F870
void CIFExtQuickSlotOption::ApplyOptionChecks()
{
    CIFExtQuickSlot* pBar = static_cast<CIFExtQuickSlot*>(g_pCGInterface->GetExtQuickSlotWnd());
    pBar->SetTransparentBackground(static_cast<CIFCheckBox*>(m_resource.FindValueByKey(CONTROL_TRANSPARENT, true))->IsChecked());
    pBar->SetSlotInteractionLocked(static_cast<CIFCheckBox*>(m_resource.FindValueByKey(CONTROL_SLOTS_LOCKED, true))->IsChecked());
    pBar->SetWindowMovementLocked(static_cast<CIFCheckBox*>(m_resource.FindValueByKey(CONTROL_WINDOW_LOCKED, true))->IsChecked());
    pBar->SetTwoRowLayout(static_cast<CIFCheckBox*>(m_resource.FindValueByKey(CONTROL_TWO_ROWS, true))->IsChecked());
    pBar->ApplyOptions();
}

// 0x65F9B0
char CIFExtQuickSlotOption::ApplyAndClose()
{
    ApplyOptionChecks();
    return CloseWindow();
}
