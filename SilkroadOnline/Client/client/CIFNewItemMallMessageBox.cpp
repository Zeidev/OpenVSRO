#include "CIFNewItemMallMessageBox.h"
#include "CIFNewItemMall.h"
#include "CIFNewItemMallShopItemSlot.h"
#include "CIFNewItemMallShopSlot.h"
#include "CIFSlotView.h"
#include "CIFVScrollColumnView.h"
#include "CIFStatic.h"
#include "CIFTextBox.h"
#include "CIFButton.h"
#include "CIFSliderCtrl.h"
#include "CIFOListCtrl.h"
#include "CIFSlotWithHelp.h"
#include "CIFMainPopup.h"                       // GetInventory
#include "CIFInventory.h"                       // CountEmptySlots
#include "CGInterface.h"                        // g_pCGInterface (the basket, the silk, the buy request)
#include "SGInterfaceValuePair.h"
#include "CSOPackageItem.h"
#include "CMallItemData.h"
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "CGFXMainFrame.h"                      // g_pMainFrame (the current process)
#include "CProcess.h"                           // CProcess::DispatchToHandlers
#include "CTextStringManager.h"                 // g_TextStringManager
#include "StringConvert.h"                      // WideToLString
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer
#include "Data/CItemData.h"                     // SItemRecord
#include "Data/CRefPackageItemData.h"
#include "Data/CRefScrapOfPackageItemData.h"
#include "Data/SPackagePaymentData.h"
#include "BSLib/BSDebug.h"                      // BSDebugOutput
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC628 (registered at 0xD72CB0): "CIFNewItemMallMessageBox", sizeof 0xA08, base CIFMainFrame.
SGWndRuntimeClass g_CIFNewItemMallMessageBoxRuntimeClass("CIFNewItemMallMessageBox",
                                                         CIFNewItemMallMessageBox::CreateObject,
                                                         CIFNewItemMallMessageBox::DestroyObject,
                                                         &g_CIFMainFrameRuntimeClass,
                                                         sizeof(CIFNewItemMallMessageBox), 0);

// 0xDCC3EC: the CIFNewItemMallMessageBox message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFNewItemMallMessageBox, CIFMainFrame)
    MSGMAP_ENTRY(0x1, 0x0, 1609, 1609, MSGSIG_V, CIFNewItemMallMessageBox::OnBasketConfirm)                        // 0x7D9C10
    MSGMAP_ENTRY(0x1, 0x0, 1608, 1608, MSGSIG_V, CIFNewItemMallMessageBox::OnBasketCancel)                         // 0x7D9C90
    MSGMAP_ENTRY(0x1, 0x0, 1704, 1704, MSGSIG_V, CIFNewItemMallMessageBox::OnInfoAddToBasket)                      // 0x7D9CA0
    MSGMAP_ENTRY(0x1, 0x0, 1703, 1703, MSGSIG_V, CIFNewItemMallMessageBox::OnInfoPreview)                          // 0x7D9CD0
    MSGMAP_ENTRY(0x1, 0x0, 1702, 1702, MSGSIG_V, CIFNewItemMallMessageBox::OnInfoBuy)                              // 0x7D9D00
    MSGMAP_ENTRY(0x1, 0x0, 1818, 1818, MSGSIG_V, CIFNewItemMallMessageBox::OnPurchaseAll)                          // 0x7D9D70
    MSGMAP_ENTRY(0x1, 0x0, 1817, 1817, MSGSIG_V, CIFNewItemMallMessageBox::OnPurchaseAllCancel)                    // 0x7D9DB0
    MSGMAP_ENTRY(0x1, 0x0, 1900, 1900, MSGSIG_V, CIFNewItemMallMessageBox::OnBasketUsePoints)                      // 0x7DA850
    MSGMAP_ENTRY(0x1, 0x0, 2016, 2016, MSGSIG_V, CIFNewItemMallMessageBox::OnBasketPurchaseCancel)                 // 0x7D9D30
    MSGMAP_ENTRY(0x1, 0x0, 2017, 2017, MSGSIG_V, CIFNewItemMallMessageBox::OnBasketPurchase)                       // 0x7DB450
    MSGMAP_ENTRY(0x1, 0x0, 1804, 1804, MSGSIG_V, CIFNewItemMallMessageBox::OnUsePoints)                            // 0x7DA3B0
    MSGMAP_ENTRY(0x2, 0x806B, 1800, 1800, MSGSIG_V_MESSAGE_HWND, CIFNewItemMallMessageBox::OnListSliderScrolled)   // 0x7D9D40
    MSGMAP_ENTRY(0x102, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CIFNewItemMallMessageBox::OnKey)                 // 0x7D9E20
END_MSGMAP()

namespace
{
    const char* const s_szLayout       = "resinfo\\ifnewitemmallmessagebox.txt";
    const char* const s_szFrame        = "interface\\frame\\mall_ms_wnd_";
    const char* const s_szSubFrame     = "interface\\mall\\mall_sub_frame.ddj";
    const char* const s_szScrollUp     = "interface\\mall\\mall_scroll_up.ddj";
    const char* const s_szScrollDown   = "interface\\mall\\mall_scroll_down.ddj";
    const char* const s_szScrollBar    = "interface\\mall\\mall_scroll_bar.ddj";
    // "Basket purchase: total %d sets / %d pieces" (only the first %d gets an argument).
    const char* const s_szBasketDebug  = "\xBE\xC6\xC0\xCC\xC5\xDB\xB8\xF4\xBF\xA1\xBC\xAD \xC2\xF2 \xB8\xF1\xB7\xCF "
                                         "\xC0\xCF\xB0\xFD\xB1\xB8\xB8\xC5 : \xC3\xD1 %d \xBC\xBC\xC6\xAE/ %d pieces";

    const int   KEY_ESCAPE             = 27;
    const WORD  kOpItemOperationResult = 0xB034;   // the client-side item operation error {2, WORD text}
    const WORD  kTextMallNoSilk        = 0x1880;   // 6272
    const WORD  kTextMallNoSlots       = 0x1807;   // 6151
    const int   kMallKindItemMall      = 12;
    const int   kSilkDevice            = 1;        // SPackagePaymentData::allPrice[1]: the silk price
    const int   kPointDevice           = 4;        // allPrice[4]: the price in silk points
    const DWORD kPointDeviceBit        = 1 << kPointDevice;
    const int   kMallWindowKind        = 167;      // CIFSlotWithHelp::SetSlotKind: the new item mall
    const DWORD kRowColor              = 0xFFFFFFFF;

    const RECT  kRemoveNoteRect        = { 9, 118, 385, 80 };
    const RECT  kInfoViewRect          = { 12, 42, 347, 263 };
    const RECT  kItemSlotViewRect      = { 0, 0, 53, 0 };
    const RECT  kInfoColumnRect        = { 0, 0, 280, 0 };
    const RECT  kInfoPanelRect         = { 0, 0, 263, 103 };
    const RECT  kItemSlotRect          = { 0, 0, 45, 45 };
    const int   kItemSlotColumnWidth   = 62;
    const int   kInfoColumnWidth       = 280;
    const int   kInfoLineWidth         = 259;
    const int   kInfoLineHeight        = 22;
    const int   kInfoLineStep          = 24;
    const int   kInfoPriceLines        = 4;        // the price sits at least this many lines down
    const int   kInfoDescriptionGap    = 40;
    const int   kInfoDescriptionHeight = 120;
    const int   kListVisibleRows       = 3;

    // Post the client-side item operation error wTextId (0xB034) to the current process's handlers.
    void PostItemOperationError(WORD wTextId)
    {
        CMsgStreamBuffer msg(kOpItemOperationResult);
        msg.BeginWrite();
        BYTE byType = 2;
        msg << byType << wTextId;
        msg.BeginRead();
        g_pMainFrame->m_pProcess->DispatchToHandlers(&msg);
    }

    CIFNewItemMall* NewItemMall()
    {
        return static_cast<CIFNewItemMall*>(g_pCGInterface->GetNewItemMallWnd());
    }

    // The new item mall basket: CGInterface's queued actions hold {package id, CMallItemData*}.
    CMallItemData* BasketItem(const SGInterfaceValuePair& entry)
    {
        return reinterpret_cast<CMallItemData*>(entry.nSecond);
    }

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    const wchar_t* Text(const LWString& strKey)
    {
        return g_TextStringManager.GetText(strKey)->c_str();
    }

    // "icon\xxx.ddj" -> "icon64\xxx.ddj"
    LString Icon64Path(const LString& strIcon)
    {
        return LString("icon64") + strIcon.substr(4);
    }

    // The number of a "%d" text: the original passes the 64-bit value, %d prints its low dword.
    void SetNumberText(CIFWnd* pWnd, __int64 llValue)
    {
        wchar_t szText[256];
        swprintf_s(szText, 256, L"%d", (int)llValue);
        pWnd->SetText(szText);
    }

    // The free slots of the inventory.
    int EmptyInventorySlots()
    {
        return g_pCGInterface->GetMainPopup()->GetInventory()->CountEmptySlots();
    }

    // The silk, the gift silk and the silk points of the account (inline getters 0x778E20 / 30 / 40).
    DWORD SilkBalance()
    {
        return g_pCGInterface->m_dw4AC + g_pCGInterface->m_dw4B0 + g_pCGInterface->m_dw4B4;
    }
}

// 0x7D9AC0
CIFNewItemMallMessageBox::CIFNewItemMallMessageBox()   // : CIFMainFrame() (0x816F20), m_item (0x8BEF90)
    : m_bAddToBasket(0)
    , m_bBasketPurchase(0)
    , m_pSourceSlot(NULL)
    , m_pInfoView(NULL)
    , m_pItemSlotView(NULL)
    , m_pInfoPage(NULL)
    , m_pInfoColumn(NULL)
    , m_dw9E0(0)
    , m_dw9E4(0)
    , m_llPointPrice(0)
    , m_llRemainingPoints(0)
    , m_llPointsToUse(0)
    , m_nPendingCount(0)
{
    // The other pointers are set by the use that needs them, as in the original.
}

// 0x7D9BA0 (scalar deleting 0x7D9FB0)
CIFNewItemMallMessageBox::~CIFNewItemMallMessageBox()
{
    // ~CSOItem of m_item (0x8BEDD0), then ~CIFMainFrame (0x816F60) - implicit.
}

// 0x7D9F40
CIFNewItemMallMessageBox* CIFNewItemMallMessageBox::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFNewItemMallMessageBox));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFNewItemMallMessageBox();
}

// 0x7D9A60
void CIFNewItemMallMessageBox::DestroyObject(CIFNewItemMallMessageBox* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFNewItemMallMessageBox();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7D9B90)
void* CIFNewItemMallMessageBox::GetClassMetadataAddress()
{
    return &g_CIFNewItemMallMessageBoxRuntimeClass;
}

// slot 1 (0x7D9F30): the dword at record+0x0C (0xEEC634).
INT_PTR CIFNewItemMallMessageBox::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFNewItemMallMessageBoxRuntimeClass.pParent;
}

// slot 3 (0x7D9AB0)
void* CIFNewItemMallMessageBox::GetSharedDispatchMetadata()
{
    return &g_CIFNewItemMallMessageBoxMessageMap;
}

// slot 10 (0x7DA170)
char CIFNewItemMallMessageBox::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    SetPrimaryTextureName(LString(s_szFrame), 0, 0);
    NewItemMall()->m_pActiveDialog = this;
    return 1;
}

// slot 12 (0x7DBC90)
void CIFNewItemMallMessageBox::UpdateChildrenAndOrder()
{
    if ( m_nPendingCount <= 0 )
        return;
    CIFNewItemMall* pMall = NewItemMall();
    if ( (int)pMall->m_dwPendingPurchase > 0 )
        return;
    --m_nPendingCount;
    // The answered item (the mall keeps its package id) leaves the basket.
    g_pCGInterface->RemoveQueuedAction(pMall->m_dwSelectedItemId);
    if ( m_nPendingCount )
        PurchaseNextBasketItem();
    else
        EndBasketPurchase();
}

// slot 43 (0x7D9DC0)
char CIFNewItemMallMessageBox::CloseWindow()
{
    if ( m_nPendingCount > 0 || (m_bBasketPurchase && NewItemMall()->m_dwPendingPurchase) )
        return 0;
    NewItemMall()->m_bModalActive = 0;
    m_bBasketPurchase = 0;
    CGWnd::ScheduleWindowDelete(this);
    return 1;
}

// --- the uses ---

// 0x7DA4B0
void CIFNewItemMallMessageBox::ShowBasketItem(CMallItemData* pItem, BYTE bAdd)
{
    m_resource.CreateControlsFromLayout(LString("Zzim"), this);
    m_pTitle->SetText(Text(L"UIIT_STT_SILKMALL_DO_ZZIM"));
    m_pNameText = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_NAME, true));
    m_pPriceText = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_PRICE, true));
    m_pIcon = m_resource.FindValueByKey(CONTROL_ICON, true);
    m_pMessageText = m_resource.FindValueByKey(CONTROL_MESSAGE, true);
    m_pItem = pItem;
    m_pPackageItem = pItem->GetPackageItem();

    CRefPackageItemData* pPackage = pItem->GetPackageItem()->GetPackage();
    m_pNameText->SetText(Text(m_pPackageItem->GetPackage()->GetData()->strNameStrID));
    m_pPriceText->SetNumberText(pPackage->GetPaymentData().allPrice[kSilkDevice], false);
    m_pIcon->SetPrimaryTextureName(Icon64Path(m_pPackageItem->GetPackage()->GetData()->strAssocFileIcon), 0, 0);

    m_bAddToBasket = bAdd;
    if ( bAdd )
    {
        m_pMessageText->SetText(Text(L"UIIT_MSG_SILKMALL_ZZIM_CONFIRM"));
        return;
    }
    m_resource.FindValueByKey(CONTROL_BASKET_OK, true)->SetText(Text(L"UIIT_STT_SILKMALL_DEL"));
    m_pTitle->SetText(Text(L"UIIT_CTL_SILKMALL_DELETE_BASKET_ITEM"));
    CIFWnd* pNote = static_cast<CIFWnd*>(CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &kRemoveNoteRect,
                                                          CONTROL_REMOVE_NOTE, 0));
    pNote->SetText(Text(L"UIIT_MSG_SILKMALL_ZZIM_DELITE"));
}

// 0x7DCB10
void CIFNewItemMallMessageBox::ShowItemInformation(CMallItemData* pItem)
{
    m_resource.CreateControlsFromLayout(LString("ItemInfo"), this);
    m_pTitle->SetText(Text(L"UIIT_STT_SILKMALL_ITEM_INFO"));
    static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_INFO_PREVIEW, true))->SetEnabled(false);
    m_pPackageItem = NULL;
    m_pItem = pItem;
    m_pPackageItem = pItem->GetPackageItem();
    CSOPackageItem* pPackageItem = pItem->GetPackageItem();

    // The column view: the item slots (62 wide) and the information column (280 wide).
    m_pInfoView = static_cast<CIFVScrollColumnView*>(CGWnd::CreateWnd(this, &g_CIFVScrollColumnViewRuntimeClass,
                                                                      &kInfoViewRect, CONTROL_INFO_VIEW, 0));
    m_pInfoView->SetScrollBarTexture("");
    m_pInfoView->SetScrollBarTextures(s_szScrollUp, s_szScrollDown, s_szScrollBar);
    m_pItemSlotView = static_cast<CIFSlotView*>(CGWnd::CreateWnd(m_pInfoView, &g_CIFSlotViewRuntimeClass,
                                                                 &kItemSlotViewRect, CONTROL_INFO_ITEM_SLOTS, 0));
    m_pInfoView->AddColumnControl(m_pInfoView->AddColumn(kItemSlotColumnWidth), m_pItemSlotView, FALSE);
    m_pInfoView->AddColumn(kInfoColumnWidth);
    m_pInfoColumn = static_cast<CIFSlotView*>(CGWnd::CreateWnd(m_pInfoView, &g_CIFSlotViewRuntimeClass,
                                                               &kInfoColumnRect, CONTROL_INFO_COLUMN, 0));
    m_pInfoView->AddColumnControl(1, m_pInfoColumn, FALSE);
    m_pInfoColumn->LayoutSlots();
    m_pInfoPage = static_cast<CIFSlotView*>(CGWnd::CreateWnd(m_pInfoColumn, &g_CIFSlotViewRuntimeClass,
                                                             &kInfoColumnRect, CONTROL_INFO_PAGE, 0));

    // The panel: one line per item of the package, the price below them (at least four lines down),
    // the description below the price.
    CIFWnd* pPanel = static_cast<CIFWnd*>(CGWnd::CreateWnd(m_pInfoPage, &g_CIFStaticRuntimeClass, &kInfoPanelRect,
                                                           CONTROL_INFO_PANEL, 0));
    pPanel->SetPrimaryTextureName(LString(s_szSubFrame), 0, 0);
    RECT rcLine = { 0, 0, kInfoLineWidth, kInfoLineHeight };
    int nLines = 0;
    int nLineTop = 0;
    LVector<CRefScrapOfPackageItemData*>::Type* pScraps = pPackageItem->GetPackage()->GetItems();
    for ( LVector<CRefScrapOfPackageItemData*>::Type::iterator it = pScraps->begin(); it != pScraps->end(); ++it )
    {
        rcLine.top = nLineTop;
        CIFWnd* pLine = static_cast<CIFWnd*>(CGWnd::CreateWnd(pPanel, &g_CIFStaticRuntimeClass, &rcLine,
                                                              CONTROL_INFO_FIRST_LINE + nLines, 0));
        pLine->SetText(Text(g_GlobalDataManager.GetItemData((*it)->m_Data.nScrapItemID)->strNameStrID));
        ++nLines;
        nLineTop += kInfoLineStep;
    }
    if ( nLines >= kInfoPriceLines - 1 )
        rcLine.top += kInfoLineStep;
    else
        rcLine.top += kInfoLineStep * (kInfoPriceLines - nLines);

    ++nLines;
    const int nPriceId = CONTROL_INFO_FIRST_LINE + nLines;
    CIFStatic* pPrice = static_cast<CIFStatic*>(CGWnd::CreateWnd(pPanel, &g_CIFStaticRuntimeClass, &rcLine,
                                                                 nPriceId, 0));
    pPrice->SetLayoutValue2(2);
    pPrice->SetLayoutValue1(2);
    pPrice->SetTextFormatted(L"%I64d %s  ", pPackageItem->GetPackage()->GetPaymentData().allPrice[kSilkDevice],
                             Text(L"UIIT_STT_ROLL_OF_CLOTH"));
    if ( nLines >= kInfoPriceLines )
    {
        const int nPanelHeight = kInfoPanelRect.bottom + kInfoLineStep * (nLines - (kInfoPriceLines - 1));
        pPanel->SetExtentAlias(kInfoPanelRect.right, nPanelHeight);
    }
    const RECT rcDescription = { rcLine.left, rcLine.top + kInfoDescriptionGap, kInfoLineWidth,
                                 kInfoDescriptionHeight };
    CIFTextBox* pDescription = static_cast<CIFTextBox*>(CGWnd::CreateWnd(pPanel, &g_CIFTextBoxRuntimeClass,
                                                                         &rcDescription, CONTROL_INFO_DESCRIPTION, 0));
    pDescription->SetLayoutValue2(1);
    pDescription->SetLayoutValue1(0);
    pDescription->SetText(Text(m_pPackageItem->GetPackage()->GetData()->str98));
    m_pInfoColumn->InsertStackedWindow(pPanel, NULL, FALSE);
    m_pInfoView->SelectColumnPage(1, CONTROL_INFO_COLUMN);
    m_pInfoView->RefreshLayout();

    // The item slots, one under the other at the right edge of their column.
    int nSlotId = nPriceId;
    CIFWnd* pPrevious = NULL;
    CSOPackageItem::ItemVec* pItems = m_pPackageItem->GetItems();
    for ( CSOPackageItem::ItemVec::iterator it = pItems->begin(); it != pItems->end(); ++it )
    {
        ++nSlotId;
        CSOItem* pSlotItem = *it;
        CIFSlotWithHelp* pSlot = static_cast<CIFSlotWithHelp*>(CGWnd::CreateWnd(m_pItemSlotView,
                                                                                &g_CIFSlotWithHelpRuntimeClass,
                                                                                &kItemSlotRect, nSlotId, 0));
        m_pItemSlotView->InsertStackedWindow(pSlot, pPrevious, TRUE);
        pSlot->SetFlag64(0);
        pSlot->SetSlotKind(kMallWindowKind);
        pSlot->m_bSlotEnabled = 1;
        pSlot->m_nSourceIndex = 0;
        const LString strIcon = Icon64Path(pSlotItem->GetRefObjData()->strAssocFileIcon);
        pSlot->SetSlotObject(pSlotItem);
        pSlot->SetPrimaryTextureName(strIcon, 0, 0);
        pPrevious = pSlot;
    }
    m_pInfoView->RefreshLayout();
}

// 0x7DB490
void CIFNewItemMallMessageBox::ShowPurchaseAllSummary(LList<CMallItemData*>::Type* pList)
{
    m_resource.CreateControlsFromLayout(LString("AllBuy"), this);
    m_resource.CreateControlsFromLayout(LString("AllBuyItemListSlider"),
                                        m_resource.FindValueByKey(CONTROL_LIST_SLIDER, true));
    m_pTitle->SetText(Text(L"UIIT_STT_SILKMALL_PUT_ON_CLOSE_BUY"));
    int nSliderMax = (int)pList->size() - kListVisibleRows;
    if ( nSliderMax < 0 )
        nSliderMax = 0;

    CIFSliderCtrl* pSlider = static_cast<CIFSliderCtrl*>(m_resource.FindValueByKey(CONTROL_LIST_SLIDER, true));
    pSlider->SetHorizontal(0);
    pSlider->BindSliderControls(static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_SLIDER_DEC, true)),
                                static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_SLIDER_INC, true)),
                                static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_SLIDER_THUMB, true)));
    pSlider->SetTrackLength(37);
    pSlider->SetRange(0, nSliderMax, 1, TRUE);

    CIFOListCtrl* pListCtrl = static_cast<CIFOListCtrl*>(m_resource.FindValueByKey(CONTROL_LIST, true));
    pListCtrl->SetMaxVisibleRows(kListVisibleRows);
    pListCtrl->AddColumn(27, 147);
    pListCtrl->AddColumn(174, 80);
    pListCtrl->AddColumn(258, 15);
    pListCtrl->SetHighlightRect(0, 0, 0, 0);
    pListCtrl->SetRowHeight(28);

    m_nRowCount = 0;
    m_llTotalPrice = 0;
    for ( LList<CMallItemData*>::Type::iterator it = pList->begin(); it != pList->end(); ++it, ++m_nRowCount )
    {
        m_pCurrentPackage = (*it)->GetPackageItem()->GetPackage();
        const LWString strName(Text(m_pCurrentPackage->GetData()->strNameStrID));
        const __int64 llPrice = m_pCurrentPackage->GetPaymentData().allPrice[kSilkDevice];
        m_llTotalPrice += llPrice;
        wchar_t szPrice[256];
        swprintf_s(szPrice, 256, L"%d", (int)llPrice);   // %d of the 64-bit price: its low dword
        const LWString strPrice(szPrice);
        pListCtrl->InsertRow(m_nRowCount, strName, 0, kRowColor);
        pListCtrl->SetCellText(m_nRowCount, 1, strPrice, 1, kRowColor);
        pListCtrl->SetCellText(m_nRowCount, 2, LWString(Text(L"UIIT_STT_ROLL_OF_CLOTH")), 1, kRowColor);
        pListCtrl->SetColumnAlignment(0, 2);
        pListCtrl->SetColumnAlignment(1, 2);
    }

    m_pTotalText = m_resource.FindValueByKey(CONTROL_TOTAL, true);
    SetNumberText(m_pTotalText, m_llTotalPrice);
    SetNumberText(m_resource.FindValueByKey(CONTROL_EMPTY_SLOTS, true), EmptyInventorySlots());
    m_pPointPriceText = m_resource.FindValueByKey(CONTROL_POINT_PRICE, true);
    SetNumberText(m_pPointPriceText, m_pCurrentPackage->GetPaymentData().allPrice[kPointDevice]);
    pListCtrl->SetFirstVisibleRow(0);
}

// 0x7DA950
void CIFNewItemMallMessageBox::ShowBasketPurchaseSummary()
{
    m_resource.CreateControlsFromLayout(LString("AllBuyZzim"), this);
    m_pTitle->SetText(Text(L"UIIT_STT_SILKMALL_ZZIM_LUMP_BUY"));
    m_llTotalPrice = 0;
    LList<SGInterfaceValuePair>::Type& basket = g_pCGInterface->m_listQueuedActions;
    for ( LList<SGInterfaceValuePair>::Type::iterator it = basket.begin(); it != basket.end(); ++it )
    {
        m_pCurrentPackage = BasketItem(*it)->GetPackageItem()->GetPackage();
        m_llTotalPrice += m_pCurrentPackage->GetPaymentData().allPrice[kSilkDevice];
    }
    SetNumberText(m_resource.FindValueByKey(CONTROL_BASKET_COUNT, true), (int)basket.size());
    m_pTotalText = m_resource.FindValueByKey(CONTROL_BASKET_TOTAL, true);
    SetNumberText(m_pTotalText, m_llTotalPrice);
    SetNumberText(m_resource.FindValueByKey(CONTROL_BASKET_EMPTY_SLOTS, true), EmptyInventorySlots());
    // The last basket item's package (the original reads it even with an empty basket).
    m_llPointPrice = m_pCurrentPackage->GetPaymentData().allPrice[kPointDevice];
    m_pPointPriceText = m_resource.FindValueByKey(CONTROL_BASKET_POINT_PRICE, true);
    SetNumberText(m_pPointPriceText, m_llPointPrice);
}

// 0x7DA210
void CIFNewItemMallMessageBox::ShowConfirmPoint(BYTE bShow)
{
    if ( bShow )
    {
        m_resource.CreateControlsFromLayout(LString("ConfirmPoint"), this);
        m_pConfirmPoint = m_resource.FindValueByKey(CONTROL_CONFIRM_POINT, true);
    }
    else
    {
        m_resource.DestroyControlsFromLayout(LString("ConfirmPoint"));
        m_pConfirmPoint = NULL;
    }
}

// 0x7DA2A0
void CIFNewItemMallMessageBox::SetPointsToUse(__int64 llPoints)
{
    const DWORD dwDeviceMask = m_pCurrentPackage->GetPaymentData().dwDeviceMask;
    GetPaymentDeviceKinds();   // the device kind table is built here; the test is on the fixed bit
    if ( !(dwDeviceMask & kPointDeviceBit) )
        return;
    m_llPointsToUse = (m_llTotalPrice < llPoints) ? m_llTotalPrice : llPoints;
    SetNumberText(m_pTotalText, m_llTotalPrice - m_llPointsToUse);
    SetNumberText(m_pPointPriceText, m_llPointsToUse);
    ShowConfirmPoint(0);
}

// --- the basket purchase ---

// 0x7DABC0
void CIFNewItemMallMessageBox::PurchaseBasketItems()
{
    CIFNewItemMall* pMall = NewItemMall();
    m_nPendingCount = 0;
    LList<SGInterfaceValuePair>::Type& basket = g_pCGInterface->m_listQueuedActions;
    __int64 llTotal = 0;
    for ( LList<SGInterfaceValuePair>::Type::iterator it = basket.begin(); it != basket.end(); ++it )
    {
        llTotal += BasketItem(*it)->GetPackageItem()->GetPackage()->GetPaymentData().allPrice[kSilkDevice];
        ++m_nPendingCount;
    }
    if ( (__int64)SilkBalance() < llTotal )
    {
        m_nPendingCount = 0;
        PostItemOperationError(kTextMallNoSilk);
        return;
    }

    // The original reads the first entry unchecked (the library asserts on an empty basket).
    CMallItemData* pItem = BasketItem(basket.front());
    const int nItemCount = (int)pItem->GetPackageItem()->GetPackage()->GetItems()->size();
    if ( EmptyInventorySlots() < nItemCount )
    {
        m_nPendingCount = 0;
        PostItemOperationError(kTextMallNoSlots);
        return;
    }
    pMall->m_bBuyFromBasket = 1;
    pMall->TryLockPendingId((DWORD)nItemCount);
    // The sets and the pieces (the original passes only the sets).
    BSDebugOutput(s_szBasketDebug, m_nPendingCount, nItemCount);

    const SMallItemSlotKey* pKey = pItem->GetSlotKey();
    CRefPackageItemData* pPackage = pItem->GetPackageItem()->GetPackage();
    const __int64 llPrice = pPackage->GetPaymentData().allPrice[kSilkDevice];
    __int64 llPointPrice;
    if ( m_llPointsToUse <= llPrice )
    {
        llPointPrice = m_llPointsToUse;
    }
    else
    {
        llPointPrice = llPrice;
        m_llRemainingPoints = m_llPointsToUse - llPrice;
    }
    const LString strItemCode = WideToLString(pPackage->GetData()->strCodeName);
    if ( !g_pCGInterface->SendBuyItemMallItem(kMallKindItemMall, pKey->dwShopId, pKey->byTab, pKey->bySlot,
                                              llPrice, 1, 0, llPointPrice, strItemCode) )
    {
        pMall->EndPendingTransaction(1);
        EndBasketPurchase();
    }
}

// 0x7DB160
void CIFNewItemMallMessageBox::PurchaseNextBasketItem()
{
    // The original reads the first entry unchecked (the library asserts on an empty basket).
    CMallItemData* pItem = BasketItem(g_pCGInterface->m_listQueuedActions.front());
    if ( !pItem )
        return;
    const SMallItemSlotKey* pKey = pItem->GetSlotKey();
    CRefPackageItemData* pPackage = pItem->GetPackageItem()->GetPackage();
    const __int64 llPrice = pPackage->GetPaymentData().allPrice[kSilkDevice];
    __int64 llPointPrice;
    if ( m_llRemainingPoints <= llPrice )
    {
        // Not in the original (fix): the points spent here are taken off (the original left them, so the next item
        // spent them again).
        llPointPrice = m_llRemainingPoints;
        m_llRemainingPoints = 0;
    }
    else
    {
        llPointPrice = llPrice;
        m_llRemainingPoints -= llPrice;
    }
    const LString strItemCode = WideToLString(pPackage->GetData()->strCodeName);
    const int nItemCount = (int)pItem->GetPackageItem()->GetPackage()->GetItems()->size();
    NewItemMall()->TryLockPendingId((DWORD)nItemCount);
    if ( !g_pCGInterface->SendBuyItemMallItem(kMallKindItemMall, pKey->dwShopId, pKey->byTab, pKey->bySlot,
                                              llPrice, 1, 0, llPointPrice, strItemCode) )
    {
        NewItemMall()->EndPendingTransaction(1);
        EndBasketPurchase();
    }
}

// 0x7D9FE0
void CIFNewItemMallMessageBox::EndBasketPurchase()
{
    m_nPendingCount = 0;
    g_pCGInterface->m_listQueuedActions.clear();
    CIFNewItemMall* pMall = NewItemMall();
    pMall->m_pShopSlot->RefreshBasket();
    pMall->m_bBuyFromBasket = 0;
    CloseWindow();
}

// --- message-map handlers ---

// 0x7D9C10
void CIFNewItemMallMessageBox::OnBasketConfirm()
{
    const int nPackageId = m_pPackageItem->GetPackage()->GetData()->nID;
    if ( m_bAddToBasket )
    {
        g_pCGInterface->AddQueuedAction(nPackageId, reinterpret_cast<INT_PTR>(m_pItem));
    }
    else
    {
        g_pCGInterface->RemoveQueuedAction(nPackageId);
        NewItemMall()->m_pShopSlot->RefreshBasket();
    }
    CloseWindow();
}

// 0x7D9C90
void CIFNewItemMallMessageBox::OnBasketCancel()
{
    CloseWindow();
}

// 0x7D9DB0
void CIFNewItemMallMessageBox::OnPurchaseAllCancel()
{
    CloseWindow();
}

// 0x7D9D30
void CIFNewItemMallMessageBox::OnBasketPurchaseCancel()
{
    CloseWindow();
}

// 0x7D9CA0
void CIFNewItemMallMessageBox::OnInfoAddToBasket()
{
    NewItemMall()->m_bModalActive = 0;
    if ( m_pSourceSlot )
        m_pSourceSlot->ShowAddToBasketDialog();
    CGWnd::ScheduleWindowDelete(this);
}

// 0x7D9CD0
void CIFNewItemMallMessageBox::OnInfoPreview()
{
    NewItemMall()->m_bModalActive = 0;
    if ( m_pSourceSlot )
        m_pSourceSlot->PreviewItem();
    CGWnd::ScheduleWindowDelete(this);
}

// 0x7D9D00
void CIFNewItemMallMessageBox::OnInfoBuy()
{
    NewItemMall()->m_bModalActive = 0;
    if ( m_pSourceSlot )
        m_pSourceSlot->ShowBuyDialog();
    CGWnd::ScheduleWindowDelete(this);
}

// 0x7D9D70
void CIFNewItemMallMessageBox::OnPurchaseAll()
{
    NewItemMall()->PurchaseItems(m_nRowCount, m_llTotalPrice);
    CloseWindow();
}

// 0x7DB450
void CIFNewItemMallMessageBox::OnBasketPurchase()
{
    if ( m_nPendingCount > 0 || NewItemMall()->m_dwPendingPurchase )
        return;
    m_bBasketPurchase = 1;
    PurchaseBasketItems();
}

// 0x7DA3B0
void CIFNewItemMallMessageBox::OnUsePoints()
{
    ShowConfirmPoint(1);
}

// 0x7DA850
void CIFNewItemMallMessageBox::OnBasketUsePoints()
{
    ShowConfirmPoint(1);
}

// 0x7D9D40
void CIFNewItemMallMessageBox::OnListSliderScrolled(const SControlNotify* pNotify, int /*nUnused*/)
{
    static_cast<CIFOListCtrl*>(m_resource.FindValueByKey(CONTROL_LIST, true))->SetFirstVisibleRow(pNotify->nValue);
}

// 0x7D9E20
int CIFNewItemMallMessageBox::OnKey(int nKey, int /*nParam2*/, int /*nParam3*/)
{
    if ( nKey != KEY_ESCAPE )
        return 0;
    CloseWindow();
    return 1;
}
