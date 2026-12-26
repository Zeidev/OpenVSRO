#include "CItemMallUsePoint.h"
#include "SGWndRuntimeClass.h"
#include "CIFEdit.h"
#include "CIFItemMallConfirmSlot.h"              // g_CIFItemMallConfirmSlotRuntimeClass, OnPointAmountSelected (0x7C20D0)
#include "CIFMessageBox.h"                      // g_CIFMessageBoxRuntimeClass (0x00EE95A0), SetMaximumQuantity
#include "CIFNewItemMallMessageBox.h"           // g_CIFNewItemMallMessageBoxRuntimeClass (0x00EEC628), SetPointsToUse
#include "CIFDragableArea.h"                    // g_CIFDragableAreaRuntimeClass (0x00EEA6BC)
#include "CIFItemMallConfirmSlot.h"             // g_CIFItemMallConfirmSlotRuntimeClass (0x00EEC308), OnPointAmountSelected
#include "CIFNewItemMallConfirmSlot.h"          // g_CIFNewItemMallConfirmSlotRuntimeClass (0x00EEC608), ConfirmPoints
#include "CGInterface.h"                        // g_pCGInterface (0x0110F80C)
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdlib.h>                             // _wtol
#include <string.h>                             // wcslen
#include <new>                                  // placement new

// --- runtime-class record and unported data ---
// 0x00EEC368 (registered at 0xD72370): "CItemMallUsePoint", sizeof 0x7B4, base CIFFrame.
SGWndRuntimeClass g_CItemMallUsePointRuntimeClass("CItemMallUsePoint", CItemMallUsePoint::CreateObject,
                                                  CItemMallUsePoint::DestroyObject, &g_CIFFrameRuntimeClass,
                                                  sizeof(CItemMallUsePoint), 0);

// 0x00DC96F0 (off_DC96F0): the CItemMallUsePoint message map.
BEGIN_MSGMAP(CItemMallUsePoint, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 50, 50, MSGSIG_V, CItemMallUsePoint::OnConfirm)   // 0x7C63E0
END_MSGMAP()


namespace
{
    const char* const kLayoutFile       = "resinfo\\ifitemmallusepoint.txt";
    const char* const kCreateSection    = "Create";
    const wchar_t* const kPointsFormat  = L"%u";           // off_D9B348
    const int   kDragAreaMarginRight    = 21;              // the drag area is 21 pixels narrower than the window
    const int   kDragAreaLeft           = 10;
    const int   kDragAreaHeight         = 34;
    const DWORD kOwnedPointsEditStyle   = 0x80;
    const DWORD kUsePointsEditStyle     = 1;
}

// 0x7C62E0
CItemMallUsePoint::CItemMallUsePoint()
{
    // The CIFFrame base ctor (0x8151E0) runs first, then both vptrs; m_pDragArea is set by OnCreate.
}

// 0x7C6310 (scalar deleting 0x7C63C0): ~CIFFrame (0x815210).
CItemMallUsePoint::~CItemMallUsePoint()
{
}

// 0x7C6350
CItemMallUsePoint* CItemMallUsePoint::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CItemMallUsePoint));
    if (!pBlock)
        return NULL;
    return new (pBlock) CItemMallUsePoint();
}

// 0x7C62B0
void CItemMallUsePoint::DestroyObject(CItemMallUsePoint* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1: virtual destruction,
    // then MemCacheFree of the block (0x7C63C0).
    if (pObject)
    {
        pObject->~CItemMallUsePoint();
        MemCacheFree(pObject);
    }
}

// 0x7C6300 (slot 0)
void* CItemMallUsePoint::GetClassMetadataAddress()
{
    return &g_CItemMallUsePointRuntimeClass;
}

// 0x7C6340 (slot 1)
INT_PTR CItemMallUsePoint::GetClassMetadataValue()
{
    return (INT_PTR)g_CItemMallUsePointRuntimeClass.pParent;
}

// 0x7C62D0 (slot 3)
void* CItemMallUsePoint::GetSharedDispatchMetadata()
{
    return &g_CItemMallUsePointMessageMap;
}

// 0x7C6560 (slot 10)
char CItemMallUsePoint::OnCreate(int nParam)
{
    CIFFrame::OnCreate(nParam);                                // 0x815230
    m_resource.SetResourceNameAndHash(kLayoutFile);
    m_resource.CreateControlsFromLayout(LString(kCreateSection), this);

    // The drag area over the title: {10, 0, cx - 21, 34}.
    RECT rcWindow;
    GetRect(&rcWindow);
    RECT rcDragArea;
    rcDragArea.left   = kDragAreaLeft;
    rcDragArea.top    = 0;
    rcDragArea.right  = rcWindow.right - kDragAreaMarginRight;
    rcDragArea.bottom = kDragAreaHeight;
    m_pDragArea = static_cast<CIFWnd*>(CGWnd::CreateWnd(this, &g_CIFDragableAreaRuntimeClass, &rcDragArea,
                                                        CONTROL_DRAG_AREA, 0));

    // The owned silk points are shown ...
    CIFEdit* pOwnedPoints = static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_OWNED_POINTS, true));
    pOwnedPoints->SetTextFormatted(kPointsFormat, g_pCGInterface->m_dw4B4);
    static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_OWNED_POINTS, true))->SetEditStyle(kOwnedPointsEditStyle);

    // ... and the amount to spend starts at 0, limited to them.
    static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_USE_POINTS, true))->SetEditStyle(kUsePointsEditStyle);
    static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_USE_POINTS, true))->SetMaxNumber((int)g_pCGInterface->m_dw4B4);
    static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_USE_POINTS, true))->SetClampToMax(1);
    static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_USE_POINTS, true))->SetTextFormatted(kPointsFormat, 0);
    m_resource.FindValueByKey(CONTROL_USE_POINTS, true)->SetFocusWindow();

    RequestTailReorder();                                      // slot 20
    g_pCGInterface->CenterWndOnScreen(this, 0);
    return 1;
}

// 0x7C63E0
void CItemMallUsePoint::OnConfirm()
{
    const wchar_t* pszTyped = m_resource.FindValueByKey(CONTROL_USE_POINTS, true)->GetText();   // slot 46
    const LWString strTyped(pszTyped, wcslen(pszTyped));
    const int nPoints = _wtol(strTyped.c_str());

    CGWnd* pParent = GetParent();
    if (pParent->IsKindOf(&g_CIFItemMallConfirmSlotRuntimeClass))
    {
        static_cast<CIFItemMallConfirmSlot*>(pParent)->OnPointAmountSelected(nPoints);
    }
    else if (pParent->IsKindOf(&g_CIFMessageBoxRuntimeClass))
    {
        static_cast<CIFMessageBox*>(pParent)->SetMaximumQuantity(nPoints);
    }
    else if (pParent->IsKindOf(&g_CIFNewItemMallMessageBoxRuntimeClass))
    {
        static_cast<CIFNewItemMallMessageBox*>(pParent)->SetPointsToUse(nPoints);
    }
    else if (pParent->IsKindOf(&g_CIFNewItemMallConfirmSlotRuntimeClass))
    {
        static_cast<CIFNewItemMallConfirmSlot*>(pParent)->ConfirmPoints(nPoints);
    }
}
