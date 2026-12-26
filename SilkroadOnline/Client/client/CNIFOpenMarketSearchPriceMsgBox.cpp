#include "CNIFOpenMarketSearchPriceMsgBox.h"
#include "CNIFOpenMarket.h"
#include "CNIFOpenMarketSearchWnd.h"
#include "CNIFStatic.h"
#include "CNIFEdit.h"
#include "SMarketEntry.h"
#include "CNInterfaceResource.h"                // g_NInterfaceResource
#include "CGInterface.h"                        // g_pCGInterface
#include "CGlobalDataManager.h"                 // g_GlobalDataManager.GetItemData
#include "CTextStringManager.h"                 // g_TextStringManager
#include "Data/CItemData.h"                     // SItemRecord
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE9118 (registered at 0xD69150): "CNIFOpenMarketSearchPriceMsgBox", sizeof 0x7A8, base CNIFFrame.
SGWndRuntimeClass g_CNIFOpenMarketSearchPriceMsgBoxRuntimeClass("CNIFOpenMarketSearchPriceMsgBox",
                                                                CNIFOpenMarketSearchPriceMsgBox::CreateObject,
                                                                CNIFOpenMarketSearchPriceMsgBox::DestroyObject,
                                                                &g_CNIFFrameRuntimeClass,
                                                                sizeof(CNIFOpenMarketSearchPriceMsgBox), 0);

// 0xD95434: the CNIFOpenMarketSearchPriceMsgBox message map, walked by
// CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFOpenMarketSearchPriceMsgBox, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFOpenMarketSearchPriceMsgBox::OnBindControls)    // 0x5E7A20
    MSGMAP_ENTRY(0x102, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CNIFOpenMarketSearchPriceMsgBox::OnKeyDown)   // 0x5F17F0
    MSGMAP_ENTRY(0x1, 0x0, 3, 3, MSGSIG_V, CNIFOpenMarketSearchPriceMsgBox::OnConfirmClicked)                   // 0x5F15C0
    MSGMAP_ENTRY(0x1, 0x0, 4, 4, MSGSIG_V, CNIFOpenMarketSearchPriceMsgBox::OnCancelClicked)                    // 0x5E7AF0
END_MSGMAP()

// 0x0115E0B0: the CNIFDragableArea runtime-class record (unported).
extern SGWndRuntimeClass g_CNIFDragableAreaRuntimeClass;

namespace
{
    const DWORD NIF_OPEN_MARKET_WND  = 190;
    const int   VK_RETURN_KEY        = 13;
    const DWORD STACKABLE_PARAM_FLAG = 2;               // SItemRecord::adwParamType[5] bit
    const __int64 MAX_PRICE          = 9999999999LL;

    CNIFWnd* ChildWnd(CNIFWnd* pParent, int nControlId)
    {
        return static_cast<CNIFWnd*>(pParent->FindChildById(nControlId));
    }
}

// 0x5E79B0
CNIFOpenMarketSearchPriceMsgBox::CNIFOpenMarketSearchPriceMsgBox()   // : CNIFFrame() (0x473600)
    : m_dwReserved78C(0)
    , m_pIcon(NULL)
    , m_pName(NULL)
    , m_pQuantityEdit(NULL)
    , m_pPriceEdit(NULL)
{
}

// 0x5E7A00: ~CNIFFrame - implicit.
CNIFOpenMarketSearchPriceMsgBox::~CNIFOpenMarketSearchPriceMsgBox()
{
}

// 0x5E8900
CNIFOpenMarketSearchPriceMsgBox* CNIFOpenMarketSearchPriceMsgBox::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFOpenMarketSearchPriceMsgBox));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFOpenMarketSearchPriceMsgBox();
}

// 0x5E7840
void CNIFOpenMarketSearchPriceMsgBox::DestroyObject(CNIFOpenMarketSearchPriceMsgBox* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFOpenMarketSearchPriceMsgBox();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5E79F0)
void* CNIFOpenMarketSearchPriceMsgBox::GetClassMetadataAddress()
{
    return &g_CNIFOpenMarketSearchPriceMsgBoxRuntimeClass;
}

// slot 1 (0x5E88F0): the dword at record+0x0C (0xEE9124).
INT_PTR CNIFOpenMarketSearchPriceMsgBox::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFOpenMarketSearchPriceMsgBoxRuntimeClass.pParent;
}

// slot 3 (0x5E79A0)
void* CNIFOpenMarketSearchPriceMsgBox::GetSharedDispatchMetadata()
{
    return &g_CNIFOpenMarketSearchPriceMsgBoxMessageMap;
}

// slot 43 (0x5E7AE0)
char CNIFOpenMarketSearchPriceMsgBox::CloseWindow()
{
    SetVisible(0);
    return 1;
}

// 0x5E7A20
int CNIFOpenMarketSearchPriceMsgBox::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pIcon = ChildWnd(ChildWnd(this, CONTROL_ICON_GROUP), CONTROL_ICON);
    m_pName         = static_cast<CNIFStatic*>(ChildWnd(ChildWnd(this, CONTROL_EDIT_GROUP), CONTROL_NAME));
    m_pQuantityEdit = static_cast<CNIFEdit*>(ChildWnd(ChildWnd(this, CONTROL_EDIT_GROUP), CONTROL_QUANTITY));
    m_pPriceEdit    = static_cast<CNIFEdit*>(ChildWnd(ChildWnd(this, CONTROL_EDIT_GROUP), CONTROL_PRICE));

    // The drag area covers the top 30 pixels ({0, 0, cx, 30}); the same rectangle is its content margins.
    RECT rc;
    GetRect(&rc);
    rc.left = 0;
    rc.top = 0;
    rc.bottom = DRAG_AREA_HEIGHT;
    m_pDragArea = static_cast<CNIFWnd*>(CGWnd::CreateWnd(this, &g_CNIFDragableAreaRuntimeClass, &rc,
                                                         CONTROL_DRAG_AREA, 0));
    m_pDragArea->SetContentMargins(&rc);
    return 1;
}

// 0x5F17F0
int CNIFOpenMarketSearchPriceMsgBox::OnKeyDown(int nKey, int /*nArg2*/, int /*nArg3*/)
{
    if ( nKey != VK_RETURN_KEY )
        return 0;
    OnConfirmClicked();
    return 1;
}

// 0x5F15C0
void CNIFOpenMarketSearchPriceMsgBox::OnConfirmClicked()
{
    CNIFOpenMarket* pMarket = static_cast<CNIFOpenMarket*>(g_NInterfaceResource.GetInterface(NIF_OPEN_MARKET_WND));
    pMarket->m_pSearchWnd->SendBuyRequest();
    g_NInterfaceResource.RemoveInterface(NIF_PURCHASE_BOX);
}

// 0x5E7AF0
void CNIFOpenMarketSearchPriceMsgBox::OnCancelClicked()
{
    CloseWindow();
}

// 0x5EA440
void CNIFOpenMarketSearchPriceMsgBox::SetItem(const SMarketEntry* pEntry)
{
    wchar_t szText[256];
    RequestTailReorder();
    g_pCGInterface->RaiseOverlayWindows();

    SItemRecord* pRecord = g_GlobalDataManager.GetItemData(pEntry->dwRefItemId);
    m_pIcon->SetPrimaryTextureName(pRecord->strAssocFileIcon, 0, 0);
    m_pName->SetText(g_TextStringManager.GetText(pRecord->strNameStrID)->c_str());

    // The quantity: 1 for a stackable flagged item, else the entry's count (also the edit's maximum).
    __int64 n64MaxQuantity;
    if ( pRecord && pRecord->IsTypeId_3_3_13_15() && (pRecord->adwParamType[5] & STACKABLE_PARAM_FLAG) )
    {
        swprintf_s(szText, 256, L"%d", 1);
        n64MaxQuantity = 1;
    }
    else
    {
        swprintf_s(szText, 256, L"%d", pEntry->dwQuantity);
        n64MaxQuantity = pEntry->dwQuantity;
    }
    m_pQuantityEdit->SetMaxNumber(n64MaxQuantity);
    if ( !pRecord->Bionic() && pRecord->GetTID1() == 3 && pRecord->GetTID2() == 3 )
        m_pQuantityEdit->SetMaxNumber(pEntry->dwQuantity);
    m_pQuantityEdit->SetText(szText);
    m_pQuantityEdit->SetHighlighted(0);
    m_pQuantityEdit->AddEditStyle(35);
    m_pQuantityEdit->SetClampToMin(1);
    m_pQuantityEdit->SetClampToMax(1);
    m_pQuantityEdit->SetMinNumber(1);

    swprintf_s(szText, 256, L"%I64d", pEntry->n64Price);
    m_pPriceEdit->SetText(szText);
    m_pPriceEdit->SetVisible(1);
    m_pPriceEdit->AddEditStyle(35);
    m_pPriceEdit->SetClampToMin(0);
    m_pPriceEdit->SetClampToMax(1);
    m_pPriceEdit->SetMinNumber(1);
    m_pPriceEdit->SetMaxNumber(MAX_PRICE);
    ChildWnd(ChildWnd(this, CONTROL_EDIT_GROUP), CONTROL_PRICE)->SetFocusWindow();
}
