#include "CNIFOpenMarketRegistrationPriceMsgBox.h"
#include "CNIFOpenMarket.h"
#include "CNIFOpenMarketRegistrationWnd.h"
#include "CNIFStatic.h"
#include "CNIFEdit.h"
#include "CIFSlotWithHelp.h"
#include "CNInterfaceResource.h"                // g_NInterfaceResource
#include "CGInterface.h"                        // g_pCGInterface
#include "CTextStringManager.h"                 // g_TextStringManager
#include "Data/CItemData.h"                     // SItemRecord
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <stdlib.h>                             // _wtoi64
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE8E30 (registered at 0xD68CA0): "CNIFOpenMarketRegistrationPriceMsgBox", sizeof 0x7A8, base CNIFFrame.
SGWndRuntimeClass g_CNIFOpenMarketRegistrationPriceMsgBoxRuntimeClass("CNIFOpenMarketRegistrationPriceMsgBox",
                                                                      CNIFOpenMarketRegistrationPriceMsgBox::CreateObject,
                                                                      CNIFOpenMarketRegistrationPriceMsgBox::DestroyObject,
                                                                      &g_CNIFFrameRuntimeClass,
                                                                      sizeof(CNIFOpenMarketRegistrationPriceMsgBox), 0);

// 0xD94BC0: the CNIFOpenMarketRegistrationPriceMsgBox message map, walked by
// CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFOpenMarketRegistrationPriceMsgBox, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFOpenMarketRegistrationPriceMsgBox::OnBindControls)    // 0x5DCB80
    MSGMAP_ENTRY(0x102, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CNIFOpenMarketRegistrationPriceMsgBox::OnKeyDown)   // 0x5E4140
    MSGMAP_ENTRY(0x1, 0x0, 3, 3, MSGSIG_V, CNIFOpenMarketRegistrationPriceMsgBox::OnConfirmClicked)                   // 0x5E3D50
    MSGMAP_ENTRY(0x1, 0x0, 4, 4, MSGSIG_V, CNIFOpenMarketRegistrationPriceMsgBox::OnCancelClicked)                    // 0x5DCC50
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

// 0x5DCB10
CNIFOpenMarketRegistrationPriceMsgBox::CNIFOpenMarketRegistrationPriceMsgBox()   // : CNIFFrame() (0x473600)
    : m_pSource(NULL)
    , m_pIcon(NULL)
    , m_pName(NULL)
    , m_pQuantityEdit(NULL)
    , m_pPriceEdit(NULL)
{
}

// 0x5DCB60: ~CNIFFrame - implicit.
CNIFOpenMarketRegistrationPriceMsgBox::~CNIFOpenMarketRegistrationPriceMsgBox()
{
}

// 0x5DDA60
CNIFOpenMarketRegistrationPriceMsgBox* CNIFOpenMarketRegistrationPriceMsgBox::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFOpenMarketRegistrationPriceMsgBox));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFOpenMarketRegistrationPriceMsgBox();
}

// 0x5DC940
void CNIFOpenMarketRegistrationPriceMsgBox::DestroyObject(CNIFOpenMarketRegistrationPriceMsgBox* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFOpenMarketRegistrationPriceMsgBox();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5DCB50)
void* CNIFOpenMarketRegistrationPriceMsgBox::GetClassMetadataAddress()
{
    return &g_CNIFOpenMarketRegistrationPriceMsgBoxRuntimeClass;
}

// slot 1 (0x5DDA50): the dword at record+0x0C (0xEE8E3C).
INT_PTR CNIFOpenMarketRegistrationPriceMsgBox::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFOpenMarketRegistrationPriceMsgBoxRuntimeClass.pParent;
}

// slot 3 (0x5DCB00)
void* CNIFOpenMarketRegistrationPriceMsgBox::GetSharedDispatchMetadata()
{
    return &g_CNIFOpenMarketRegistrationPriceMsgBoxMessageMap;
}

// slot 43 (0x5DCC40)
char CNIFOpenMarketRegistrationPriceMsgBox::CloseWindow()
{
    SetVisible(0);
    return 1;
}

// 0x5DCB80
int CNIFOpenMarketRegistrationPriceMsgBox::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pIcon = ChildWnd(ChildWnd(this, CONTROL_ICON_GROUP), CONTROL_ICON);
    CNIFWnd* pEditGroup = ChildWnd(this, CONTROL_EDIT_GROUP);
    m_pName         = static_cast<CNIFStatic*>(ChildWnd(pEditGroup, CONTROL_NAME));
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

// 0x5E4140
int CNIFOpenMarketRegistrationPriceMsgBox::OnKeyDown(int nKey, int /*nArg2*/, int /*nArg3*/)
{
    if ( nKey != VK_RETURN_KEY )
        return 0;
    OnConfirmClicked();
    return 1;
}

// 0x5E3D50
void CNIFOpenMarketRegistrationPriceMsgBox::OnConfirmClicked()
{
    CNIFOpenMarket* pMarket = static_cast<CNIFOpenMarket*>(g_NInterfaceResource.GetInterface(NIF_OPEN_MARKET_WND));
    CNIFOpenMarketRegistrationWnd* pRegistrationWnd = pMarket->m_pRegistrationWnd;
    __int64 n64Price = _wtoi64(m_pPriceEdit->GetText());
    pRegistrationWnd->RegisterDraggedItem(m_pSource, n64Price);
    g_NInterfaceResource.RemoveInterface(NIF_PRICE_BOX);
}

// 0x5DCC50
void CNIFOpenMarketRegistrationPriceMsgBox::OnCancelClicked()
{
    CloseWindow();
}

// 0x5DF790
void CNIFOpenMarketRegistrationPriceMsgBox::SetItem(CIFSlotWithHelp* pSource, int /*nRow*/)
{
    wchar_t szText[256];
    m_pSource = pSource;
    RequestTailReorder();
    g_pCGInterface->RaiseOverlayWindows();

    CSOItem* pItem = pSource->GetSlotObject();
    if ( !pItem )
        return;
    SItemRecord* pRecord = pItem->GetRefObjData();
    m_pIcon->SetPrimaryTextureName(m_pSource->m_slotItem.GetRefObjData()->strAssocFileIcon, 0, 0);
    m_pName->SetText(g_TextStringManager.GetText(pRecord->strNameStrID)->c_str());

    // The quantity: 1 for a stackable flagged item, else the item's count (also the edit's maximum).
    __int64 n64MaxQuantity;
    if ( pRecord && pRecord->IsTypeId_3_3_13_15() && (pRecord->adwParamType[5] & STACKABLE_PARAM_FLAG) )
    {
        swprintf_s(szText, 256, L"%d", 1);
        n64MaxQuantity = 1;
    }
    else
    {
        swprintf_s(szText, 256, L"%d", pItem->GetOverlapCount());
        n64MaxQuantity = pItem->GetOverlapCount();
    }
    m_pQuantityEdit->SetMaxNumber(n64MaxQuantity);
    if ( !pRecord->Bionic() && pRecord->GetTID1() == 3 && pRecord->GetTID2() == 3 )
        m_pQuantityEdit->SetMaxNumber((int)pItem->GetOverlapCount());
    m_pQuantityEdit->SetText(szText);
    m_pQuantityEdit->SetHighlighted(0);
    m_pQuantityEdit->AddEditStyle(35);
    m_pQuantityEdit->SetClampToMin(1);
    m_pQuantityEdit->SetClampToMax(1);
    m_pQuantityEdit->SetMinNumber(1);

    swprintf_s(szText, 256, L"%d", 1);
    m_pPriceEdit->SetText(szText);
    m_pPriceEdit->SetVisible(1);
    m_pPriceEdit->SetHighlighted(1);
    m_pPriceEdit->AddEditStyle(3);
    m_pPriceEdit->SetClampToMin(0);
    m_pPriceEdit->SetClampToMax(1);
    m_pPriceEdit->SetMinNumber(1);
    m_pPriceEdit->SetMaxNumber(MAX_PRICE);
    m_pPriceEdit->SetFocusWindow();
}
