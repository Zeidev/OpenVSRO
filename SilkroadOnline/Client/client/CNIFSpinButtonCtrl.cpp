#include "CNIFSpinButtonCtrl.h"
#include "CNIFButton.h"                         // the arrows (g_CNIFButtonRuntimeClass)
#include "CNIFStatic.h"                         // the label (g_CNIFStaticRuntimeClass)
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x0115E368 (registered at 0xD65010): "CNIFSpinButtonCtrl", sizeof 0x360, base CNIFWnd.
SGWndRuntimeClass g_CNIFSpinButtonCtrlRuntimeClass("CNIFSpinButtonCtrl", CNIFSpinButtonCtrl::CreateObject,
                                                   CNIFSpinButtonCtrl::DestroyObject, &g_CNIFWndRuntimeClass,
                                                   sizeof(CNIFSpinButtonCtrl), 0);

// 0xE15EB8: the CNIFSpinButtonCtrl message map {base map 0xE15F38 (CNIFWnd's), entries 0xEE63B8}:
// control 1 code 1 command 0 MSGSIG_V: OnLeftArrow; control 2 code 1 command 0: OnRightArrow; the end
// entry. The handler pointers are stored by the dynamic initializer 0xD65020; the dispatcher is
// CObjChild::DispatchMessageToHandlers (0xB92790).
BEGIN_MSGMAP(CNIFSpinButtonCtrl, CNIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 1, 1, MSGSIG_V, CNIFSpinButtonCtrl::OnLeftArrow)    // 0x49D580
    MSGMAP_ENTRY(0x1, 0x0, 2, 2, MSGSIG_V, CNIFSpinButtonCtrl::OnRightArrow)   // 0x49D5C0
END_MSGMAP()

namespace
{
    enum
    {
        CONTROL_LABEL       = 0,
        CONTROL_LEFT_ARROW  = 1,
        CONTROL_RIGHT_ARROW = 2
    };

    const char* const kLeftArrowTexture  = "interface\\ifcommon\\com_left_arrow.ddj";
    const char* const kRightArrowTexture = "interface\\ifcommon\\com_right_arrow.ddj";
    const char* const kBackgroundTexture = "interface\\store\\str_slot_02.ddj";
    const size_t      kLabelChars        = 8;
}

// (inlined into 0x49D170)
CNIFSpinButtonCtrl::CNIFSpinButtonCtrl()   // : CNIFWnd() (0x46C3D0)
    : m_pLeftButton(NULL)
    , m_pRightButton(NULL)
    , m_nMax(1)
    , m_nMin(0)
    , m_nValue(0)
{
    // m_pLabel is not initialised by the original.
}

// (inlined into the scalar deleting destructor 0x49D290; CNIFTextBoard thunk 0x49D600)
CNIFSpinButtonCtrl::~CNIFSpinButtonCtrl()
{
    // ~CNIFWnd (0x46C690) - implicit.
}

// 0x49D170
CNIFSpinButtonCtrl* CNIFSpinButtonCtrl::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFSpinButtonCtrl));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFSpinButtonCtrl();
}

// 0x49D220
void CNIFSpinButtonCtrl::DestroyObject(CNIFSpinButtonCtrl* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFSpinButtonCtrl();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x49D150)
void* CNIFSpinButtonCtrl::GetClassMetadataAddress()
{
    return &g_CNIFSpinButtonCtrlRuntimeClass;
}

// slot 1 (0x49D160): the dword at record+0x0C (0x115E374).
INT_PTR CNIFSpinButtonCtrl::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFSpinButtonCtrlRuntimeClass.pParent;
}

// slot 3 (0x49D240)
void* CNIFSpinButtonCtrl::GetSharedDispatchMetadata()
{
    return &g_CNIFSpinButtonCtrlMessageMap;
}

// slot 10 (0x49D2E0)
char CNIFSpinButtonCtrl::OnCreate(int /*nParam*/)
{
    RECT rcLabel = { 16, 4, 18, 12 };   // {x, y, cx, cy}
    m_pLabel = static_cast<CNIFStatic*>(CGWnd::CreateWnd(this, &g_CNIFStaticRuntimeClass, &rcLabel,
                                                         CONTROL_LABEL, 0));
    RECT rcArrow = { 0, 0, 16, 16 };
    m_pLeftButton = static_cast<CNIFButton*>(CGWnd::CreateWnd(this, &g_CNIFButtonRuntimeClass, &rcArrow,
                                                              CONTROL_LEFT_ARROW, 0));
    rcArrow.left = 34;
    m_pRightButton = static_cast<CNIFButton*>(CGWnd::CreateWnd(this, &g_CNIFButtonRuntimeClass, &rcArrow,
                                                               CONTROL_RIGHT_ARROW, 0));
    m_pLeftButton->SetPrimaryTextureName(LString(kLeftArrowTexture), 0, 0);
    m_pRightButton->SetPrimaryTextureName(LString(kRightArrowTexture), 0, 0);
    SetPrimaryTextureName(LString(kBackgroundTexture), 0, 0);
    wchar_t szValue[kLabelChars];
    swprintf_s(szValue, kLabelChars, L"%d", m_nValue + 1);
    m_pLabel->SetText(szValue);
    UpdateLabel();
    return 1;
}

// slot 17 (0x49D4C0)
char CNIFSpinButtonCtrl::DispatchInputTree(MSG* /*pMsg*/)
{
    return 0;
}

// 0x49D4D0
void CNIFSpinButtonCtrl::UpdateLabel()
{
    wchar_t szValue[kLabelChars];
    swprintf_s(szValue, kLabelChars, L"%d", m_nValue + 1);
    m_pLabel->SetText(szValue);
}

// 0x49D580
void CNIFSpinButtonCtrl::OnLeftArrow()
{
    if ( m_nValue > m_nMin )
    {
        --m_nValue;
        UpdateLabel();
        s_pMessageSender = NULL;
        BubbleMessageToParent(GetControlId(), 0, NULL, NULL);
    }
}

// 0x49D5C0
void CNIFSpinButtonCtrl::OnRightArrow()
{
    if ( m_nValue < m_nMax )
    {
        ++m_nValue;
        UpdateLabel();
        s_pMessageSender = NULL;
        BubbleMessageToParent(GetControlId(), 0, NULL, NULL);
    }
}
