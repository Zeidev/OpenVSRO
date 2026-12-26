#include "CNIFSimpleMsgBox.h"
#include "CNIFFrame.h"                          // g_CNIFFrameRuntimeClass
#include "CIFSlotWithHelpEx.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EE8568: "CNIFSimpleMsgBox", sizeof 0x7A8, base CNIFFrame (as registered at 0xD672C0; the code
// derives from CNIFMainFrame).
SGWndRuntimeClass g_CNIFSimpleMsgBoxRuntimeClass("CNIFSimpleMsgBox", CNIFSimpleMsgBox::CreateObject,
                                                 CNIFSimpleMsgBox::DestroyObject, &g_CNIFFrameRuntimeClass,
                                                 sizeof(CNIFSimpleMsgBox), 0);

// 0xD8ED0C: the CNIFSimpleMsgBox message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFSimpleMsgBox, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFSimpleMsgBox::OnBindControls)   // 0x5917C0
    MSGMAP_ENTRY(0x1, 0x0, 31, 31, MSGSIG_V, CNIFSimpleMsgBox::OnYesClicked)                    // 0x5917E0
    MSGMAP_ENTRY(0x1, 0x0, 32, 32, MSGSIG_V, CNIFSimpleMsgBox::OnNoClicked)                     // 0x591800
END_MSGMAP()

// 0x59E580
CNIFSimpleMsgBox::CNIFSimpleMsgBox()   // : CNIFMainFrame() (0x4799C0)
{
    // m_pSlot is set by OnBindControls.
}

// 0x59E190: the map frees itself; then ~CNIFMainFrame (0x479A30).
CNIFSimpleMsgBox::~CNIFSimpleMsgBox()
{
}

// 0x59E790
CNIFSimpleMsgBox* CNIFSimpleMsgBox::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFSimpleMsgBox));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFSimpleMsgBox();
}

// 0x591370
void CNIFSimpleMsgBox::DestroyObject(CNIFSimpleMsgBox* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFSimpleMsgBox();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x59E230)
void* CNIFSimpleMsgBox::GetClassMetadataAddress()
{
    return &g_CNIFSimpleMsgBoxRuntimeClass;
}

// slot 1 (0x59E250): the dword at record+0x0C (0xEE8574).
INT_PTR CNIFSimpleMsgBox::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFSimpleMsgBoxRuntimeClass.pParent;
}

// slot 3 (0x5917B0)
void* CNIFSimpleMsgBox::GetSharedDispatchMetadata()
{
    return &g_CNIFSimpleMsgBoxMessageMap;
}

// 0x5917C0
int CNIFSimpleMsgBox::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pSlot = static_cast<CIFSlotWithHelpEx*>(FindChildById(CONTROL_ITEM_SLOT))->m_pSlot;
    return 1;
}

// 0x5917E0
void CNIFSimpleMsgBox::OnYesClicked()
{
    GetParent()->SendCommandMessage(CMD_MSGBOX_RESULT, (INT_PTR)this, 1);
}

// 0x591800
void CNIFSimpleMsgBox::OnNoClicked()
{
    GetParent()->SendCommandMessage(CMD_MSGBOX_RESULT, (INT_PTR)this, 0);
}
