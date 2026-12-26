#include "CNIFFreeBattlePvp.h"
#include "CNIFDragableArea.h"                   // g_CNIFDragableAreaRuntimeClass (0x0115E0B0)
#include "CNIFFreeBattlePvpSlot.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EE8610: "CNIFFreeBattlePvp", sizeof 0x358, base CNIFWnd (registered at 0xD67520).
SGWndRuntimeClass g_CNIFFreeBattlePvpRuntimeClass("CNIFFreeBattlePvp", CNIFFreeBattlePvp::CreateObject,
                                                  CNIFFreeBattlePvp::DestroyObject, &g_CNIFWndRuntimeClass,
                                                  sizeof(CNIFFreeBattlePvp), 0);

// 0xD912E4: the CNIFFreeBattlePvp message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFFreeBattlePvp, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFFreeBattlePvp::OnBindControls)   // 0x5A4DE0
    MSGMAP_ENTRY(0x1, 0x0, 8, 8, MSGSIG_V, CNIFFreeBattlePvp::OnToggleClicked)                   // 0x5A4F10
END_MSGMAP()


// 0x5A4D40
CNIFFreeBattlePvp::CNIFFreeBattlePvp()   // : CNIFWnd() (0x46C3D0)
    : m_pCapeButtons(NULL)
    , m_bCapeRowHidden(0)
{
}

// 0x5A4D80: ~CNIFWnd (0x46C690).
CNIFFreeBattlePvp::~CNIFFreeBattlePvp()
{
}

// 0x5A4E80
CNIFFreeBattlePvp* CNIFFreeBattlePvp::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFFreeBattlePvp));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFFreeBattlePvp();
}

// 0x5A4D10
void CNIFFreeBattlePvp::DestroyObject(CNIFFreeBattlePvp* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFFreeBattlePvp();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5A4D70)
void* CNIFFreeBattlePvp::GetClassMetadataAddress()
{
    return &g_CNIFFreeBattlePvpRuntimeClass;
}

// slot 1 (0x5A4E70): the dword at record+0x0C (0xEE861C).
INT_PTR CNIFFreeBattlePvp::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFFreeBattlePvpRuntimeClass.pParent;
}

// slot 3 (0x5A4D30)
void* CNIFFreeBattlePvp::GetSharedDispatchMetadata()
{
    return &g_CNIFFreeBattlePvpMessageMap;
}

// slot 10 (0x5A4DA0)
char CNIFFreeBattlePvp::OnCreate(int /*nParam*/)
{
    return 1;
}

// slot 43 (0x5A4DC0)
char CNIFFreeBattlePvp::CloseWindow()
{
    SetVisible(0);
    g_pCGInterface->ToggleFrPvpWnd(0);
    return 1;
}

// 0x5A4DE0
int CNIFFreeBattlePvp::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    // The drag area covers the window ({0, 0, cx, cy}); the same rectangle is its content margins.
    RECT rc;
    GetRect(&rc);
    rc.left = 0;
    rc.top = 0;
    m_pCapeButtons = static_cast<CNIFFreeBattlePvpSlot*>(FindChildById(CONTROL_CAPE_ROW));
    m_pToggleButton = static_cast<CNIFWnd*>(FindChildById(CONTROL_TOGGLE));
    m_pDragArea = static_cast<CNIFWnd*>(CGWnd::CreateWnd(this, &g_CNIFDragableAreaRuntimeClass, &rc,
                                                         CONTROL_DRAG_AREA, 0));
    m_pDragArea->SetContentMargins(&rc);
    return 0;
}

// 0x5A4F10
void CNIFFreeBattlePvp::OnToggleClicked()
{
    // The row's visibility follows the flag; the button shows what the next click does.
    m_pCapeButtons->SetVisible(m_bCapeRowHidden);
    const char* pszPicture;
    if ( m_bCapeRowHidden )
    {
        m_bCapeRowHidden = 0;
        pszPicture = "interface\\frpvp\\frpvp_button.ddj";
    }
    else
    {
        m_bCapeRowHidden = 1;
        pszPicture = "interface\\frpvp\\frpvp_button2.ddj";
    }
    m_pToggleButton->SetPrimaryTextureName(LString(pszPicture), 0, 0);
}
