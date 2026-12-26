#include "CItemMallConfirmBuy.h"
#include "CIFItemMall.h"
#include "CIFItemMallConfirmSlot.h"
#include "CIFItemMallShopSlot.h"
#include "CIFDragableArea.h"                    // g_CIFDragableAreaRuntimeClass
#include "CIFEdit.h"
#include "CIFInventory.h"
#include "CIFMainPopup.h"                       // GetInventory
#include "CIF_NPCWindow.h"                      // GetTalk
#include "CIF_NPCTalk.h"                        // GetDiscountedPrice
#include "CGInterface.h"                        // g_pCGInterface (the silk, the windows, the messages)
#include "CGlobalDataManager.h"                 // g_GlobalDataManager (the stock quantities)
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender (the mall purchase)
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CMallItemData.h"
#include "CSOItem.h"
#include "CSOPackageItem.h"
#include "Data/CItemData.h"                     // SItemRecord
#include "Data/CRefPackageItemData.h"
#include "Data/CRefScrapOfPackageItemData.h"
#include "Data/CShopItemStockQuantity.h"
#include "Data/SPackagePaymentData.h"           // GetPaymentDeviceKinds
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <stdlib.h>                             // _wtol, _wtoi
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC348 (registered at 0xD72250): "CItemMallConfirmBuy", sizeof 0x840, base CIFFrame.
SGWndRuntimeClass g_CItemMallConfirmBuyRuntimeClass("CItemMallConfirmBuy",
                                                    CItemMallConfirmBuy::CreateObject,
                                                    CItemMallConfirmBuy::DestroyObject,
                                                    &g_CIFFrameRuntimeClass,
                                                    sizeof(CItemMallConfirmBuy), 0);

// 0xDC9554: the CItemMallConfirmBuy message map, walked by the dispatcher.
BEGIN_MSGMAP(CItemMallConfirmBuy, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 61, 61, MSGSIG_V, CItemMallConfirmBuy::OnBuy)                        // 0x7C4880
    MSGMAP_ENTRY(0x1, 0x0, 62, 62, MSGSIG_V, CItemMallConfirmBuy::OnCancel)                     // 0x7C2A10
    MSGMAP_ENTRY(0x1, 0x0, 60, 60, MSGSIG_V, CItemMallConfirmBuy::OnPointButton)                // 0x7C3630
    MSGMAP_ENTRY(0x1, 0x0, 50, 50, MSGSIG_V, CItemMallConfirmBuy::OnQuantityUp)                 // 0x7C4ED0
    MSGMAP_ENTRY(0x1, 0x0, 51, 51, MSGSIG_V, CItemMallConfirmBuy::OnQuantityDown)               // 0x7C31E0
    MSGMAP_ENTRY(0x1, 0x2, 42, 42, MSGSIG_V, CItemMallConfirmBuy::OnQuantityChanged)            // 0x7C5130
    MSGMAP_ENTRY(0x102, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CItemMallConfirmBuy::OnKey)   // 0x7C5DC0
END_MSGMAP()

namespace
{
    const char* const s_szLayout      = "resinfo\\ifitemmallconfirmbuy.txt";
    const char* const s_szSourceFile  = "D:\\vss-od\\Silkroad\\Client\\client\\ItemMallConfirmBuy.cpp";
    const int         ASSERT_LINE_DEALING = 555;
    const wchar_t* const s_szQuantityFormat = L"%u";       // off_D9B348
    const wchar_t* const s_szStockFormat    = L"%d";       // off_E18B1C

    const int   WND_ITEM_MALL    = 50;
    const int   kTextNoSlots     = 6151;   // 0x1807
    const int   kTextNoGold      = 6159;   // 0x180F
    const int   kTextNoSilk      = 6272;   // 0x1880
    const DWORD kMessageColor    = 0xFFDBC99B;
    const int   kAreaNpcShop     = 15;
    const int   kAreaInventory   = 70;
    const int   kNpcShopPageSize = 30;     // packages per store page
    const int   kNpcShopTabPages = 8;      // pages per store tab
    const DWORD kNameEditStyle   = 128;

    const RECT  kFirstRowRect    = { 0, 80, 327, 22 };
    const int   kRowStep         = 22;
    const int   kFirstRowStep    = 20;     // the gold row
    const int   kBuyButtonX      = 82;
    const int   kCancelButtonX   = 170;
    const int   kButtonsFromBottom = 40;

    CIFInventory* Inventory()
    {
        return g_pCGInterface->GetMainPopup()->GetInventory();
    }

    // 0x799600 (inlined window 50): the old item mall.
    CIFItemMall* ItemMall()
    {
        return static_cast<CIFItemMall*>(g_pCGInterface->m_windows.FindValueByKey(WND_ITEM_MALL, true));
    }

    // A stackable ETC item (TID1 3, TID2 3) without a plus count: bought by the stack.
    bool IsStackableEntry(const SItemRecord* pItem, const CRefScrapOfPackageItemData* pScrap)
    {
        const WORD wType = pItem->wTypeBits;
        return !(wType & 0x02) && (wType & 0x1C) == 0x0C && (wType & 0x60) == 0x60 && pScrap->m_Data.nB == 0;
    }

    // The quantity typed into pEdit (0 when it is empty).
    WORD TypedQuantity(CIFEdit* pEdit)
    {
        const LWString strText(pEdit->GetText());
        return (WORD)_wtol(strText.c_str());
    }
}

// 0x7C60B0
CItemMallConfirmBuy::CItemMallConfirmBuy()   // : CIFFrame() (0x8151E0), m_mapRows
    : m_pQuantityEdit(NULL)
    , m_wQuantity(1)
    , m_dw7BC(0)
    , m_dw7C0(0)
    , m_llSelectedPoints(0)
    , m_bFromInventory(0)
    , m_wShopGroup(0)
    , m_pPackageItem(NULL)
{
    // m_pConfirmPoint is set before it is read, as in the original. The original also clears the
    // (fresh) row map once more.
    for ( int i = 0; i < PRICE_KIND_COUNT; ++i )
        m_allPrice[i] = 0;
}

// 0x7C5FB0 (scalar deleting 0x7C6220)
CItemMallConfirmBuy::~CItemMallConfirmBuy()
{
    // m_mapRows (the rows are child windows), then ~CIFFrame (0x815210) - implicit.
    m_pPackageItem = NULL;
}

// 0x7C6240
CItemMallConfirmBuy* CItemMallConfirmBuy::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CItemMallConfirmBuy));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CItemMallConfirmBuy();
}

// 0x7C2980
void CItemMallConfirmBuy::DestroyObject(CItemMallConfirmBuy* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CItemMallConfirmBuy();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7C6080)
void* CItemMallConfirmBuy::GetClassMetadataAddress()
{
    return &g_CItemMallConfirmBuyRuntimeClass;
}

// slot 1 (0x7C60A0): the dword at record+0x0C (0xEEC354).
INT_PTR CItemMallConfirmBuy::GetClassMetadataValue()
{
    return (INT_PTR)g_CItemMallConfirmBuyRuntimeClass.pParent;
}

// slot 3 (0x7C2A00)
void* CItemMallConfirmBuy::GetSharedDispatchMetadata()
{
    return &g_CItemMallConfirmBuyMessageMap;
}

// slot 10 (0x7C5E30)
char CItemMallConfirmBuy::OnCreate(int nParam)
{
    CIFFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    InitializePurchaseDetails();
    return 1;
}

// 0x7C2A10
void CItemMallConfirmBuy::OnCancel()
{
    // The parent is taken for a mall tile whichever window it is (also the inventory).
    static_cast<CIFItemMallShopSlot*>(GetParent())->ShowConfirmBuy(0);
}

// 0x7C3630
void CItemMallConfirmBuy::OnPointButton()
{
    ShowConfirmPoint(1);
}

// 0x7C5DC0
int CItemMallConfirmBuy::OnKey(int nKey, int /*nParam2*/, int /*nParam3*/)
{
    if ( nKey == VK_RETURN )
    {
        OnBuy();
        return 1;
    }
    if ( nKey == VK_ESCAPE )
    {
        OnCancel();
        return 1;
    }
    return 0;
}

// 0x7C31E0
void CItemMallConfirmBuy::OnQuantityDown()
{
    m_wQuantity = TypedQuantity(static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_QUANTITY_EDIT, true)));
    if ( m_wQuantity )
        --m_wQuantity;
    static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_QUANTITY_EDIT, true))
        ->SetTextFormatted(s_szQuantityFormat, (unsigned int)m_wQuantity);
}

// 0x7C4ED0
void CItemMallConfirmBuy::OnQuantityUp()
{
    m_wQuantity = (WORD)(TypedQuantity(m_pQuantityEdit) + 1);
    if ( m_pPackageItem->HasSeveralItems() )
    {
        if ( m_wQuantity > MAX_QUANTITY )
            m_wQuantity = MAX_QUANTITY;
    }
    else
    {
        // The single item's limit: its stack size, else 5.
        LVector<CRefScrapOfPackageItemData*>::Type* pScraps = m_pPackageItem->GetPackage()->GetItems();
        for ( LVector<CRefScrapOfPackageItemData*>::Type::iterator it = pScraps->begin(); it != pScraps->end(); ++it )
        {
            SItemRecord* pItem = m_pPackageItem->GetItems()->at(0)->GetRefObjData();
            if ( (*it)->m_Data.nScrapItemID != (int)pItem->dwID )
                continue;
            if ( !IsStackableEntry(pItem, *it) )
            {
                if ( m_wQuantity > MAX_QUANTITY )
                    m_wQuantity = MAX_QUANTITY;
            }
            else if ( (int)m_wQuantity > (int)pItem->dwExt1C0 )
            {
                m_wQuantity = (WORD)pItem->dwExt1C0;
            }
        }
    }
    m_pQuantityEdit->SetTextFormatted(s_szQuantityFormat, (unsigned int)m_wQuantity);
}

// 0x7C5130
void CItemMallConfirmBuy::OnQuantityChanged()
{
    if ( !m_pQuantityEdit )
        return;
    const LWString strText(m_pQuantityEdit->GetText());
    if ( strText.empty() )
    {
        m_wQuantity = 0;
        return;
    }
    wchar_t szBuffer[256];
    swprintf_s(szBuffer, _countof(szBuffer), L"%s", strText.c_str());
    m_wQuantity = (WORD)_wtoi(szBuffer);
    if ( m_pPackageItem->HasSeveralItems() )
    {
        if ( m_wQuantity > MAX_QUANTITY )
            m_wQuantity = MAX_QUANTITY;
    }
    else
    {
        LVector<CRefScrapOfPackageItemData*>::Type* pScraps = m_pPackageItem->GetPackage()->GetItems();
        for ( LVector<CRefScrapOfPackageItemData*>::Type::iterator it = pScraps->begin(); it != pScraps->end(); ++it )
        {
            SItemRecord* pItem = m_pPackageItem->GetItems()->at(0)->GetRefObjData();
            if ( (*it)->m_Data.nScrapItemID != (int)pItem->dwID )
                continue;
            if ( !IsStackableEntry(pItem, *it) )
            {
                if ( m_wQuantity > MAX_QUANTITY )
                    m_wQuantity = MAX_QUANTITY;
            }
            else if ( (int)m_wQuantity > (int)pItem->dwExt1C0 )
            {
                m_wQuantity = (WORD)pItem->dwExt1C0;
            }
        }
    }

    // The rows: the price of the quantity (the silk less the points spent; the points as they are).
    for ( RowMap::iterator it = m_mapRows.begin(); it != m_mapRows.end(); ++it )
    {
        const __int64 llQuantity = m_wQuantity;
        switch ( it->first )
        {
        case PRICE_KIND_SILK:
            it->second->SetValue(llQuantity * m_allPrice[PRICE_KIND_SILK] - m_allPrice[PRICE_KIND_SILK_POINT]);
            break;
        case PRICE_KIND_SILK_POINT:
            it->second->SetValue(m_allPrice[PRICE_KIND_SILK_POINT]);
            break;
        default:
            if ( it->first >= 0 && it->first < PRICE_KIND_COUNT )
                it->second->SetValue(llQuantity * m_allPrice[it->first]);
            break;
        }
    }
}

// 0x7C3140
void CItemMallConfirmBuy::ShowConfirmPoint(BYTE bShow)
{
    if ( bShow )
    {
        m_resource.CreateControlsFromLayout(LString("ConfirmPoint"), this);
        m_pConfirmPoint = m_resource.FindValueByKey(CONTROL_CONFIRM_POINT, true);
        m_pConfirmPoint->AddToTopLevelList();
    }
    else
    {
        m_resource.DestroyControlsFromLayout(LString("ConfirmPoint"));
        m_pConfirmPoint = NULL;
    }
}

// 0x7C3F70
void CItemMallConfirmBuy::LayoutPriceRows()
{
    RECT rcRow = kFirstRowRect;
    RECT rcDialog;
    GetRect(&rcDialog);                                 // {x, y, cx, cy}
    RECT rcFrame;
    m_resource.FindValueByKey(CONTROL_FRAME, true)->GetRect(&rcFrame);

    CIF_NPCWindow* pNpcWindow = static_cast<CIF_NPCWindow*>(g_pCGInterface->GetNpcWindow());
    CIF_NPCTalk* pTalk = pNpcWindow->GetTalk();
    int nRow = 0;
    for ( int nKind = 0; nKind < PRICE_KIND_COUNT; ++nKind )
    {
        // The original takes the device kind table on every test (built on first use).
        const DWORD dwMask = m_pPackageItem->GetPackage()->GetPaymentData().dwDeviceMask;
        GetPaymentDeviceKinds();
        if ( !(dwMask & (1u << nKind)) )
            continue;
        rcRow.top += (nKind == 0) ? kFirstRowStep : kRowStep;
        CIFItemMallConfirmSlot* pRow = static_cast<CIFItemMallConfirmSlot*>(
            CGWnd::CreateWnd(this, &g_CIFItemMallConfirmSlotRuntimeClass, &rcRow, CONTROL_ROW_FIRST + nRow, 0));
        m_allPrice[nKind] = m_pPackageItem->GetPackage()->GetPaymentData().allPrice[nKind];
        if ( nKind == 0 && pTalk )
            m_allPrice[0] = pTalk->GetDiscountedPrice(m_allPrice[0], true);
        if ( nKind < PRICE_KIND_SILK_POINT )
            pRow->SetRow(nKind, (__int64)m_wQuantity * m_allPrice[nKind]);
        else
            pRow->SetRow(nKind, m_allPrice[nKind]);     // the points / honor / token price as it is
        // The gift silk row grows the dialog by 20 pixels only.
        const int nGrow = (nKind == 2) ? 20 : kRowStep;
        rcDialog.bottom += nGrow;
        rcFrame.bottom += nGrow;
        m_mapRows.insert(RowMap::value_type(nKind, pRow));
        ++nRow;
    }

    SetExtentAlias(rcDialog.right, rcDialog.bottom);
    m_resource.FindValueByKey(CONTROL_FRAME, true)->SetExtentAlias(rcFrame.right, rcFrame.bottom);
    const int nButtonsY = rcDialog.top + rcDialog.bottom - kButtonsFromBottom;
    m_resource.FindValueByKey(CONTROL_BUY, true)->MoveTo(rcDialog.left + kBuyButtonX, nButtonsY);
    m_resource.FindValueByKey(CONTROL_CANCEL, true)->MoveTo(rcDialog.left + kCancelButtonX, nButtonsY);
}

// 0x7C4880
void CItemMallConfirmBuy::OnBuy()
{
    CIFInventory* pInventory = Inventory();
    const int nSilk = (int)(g_pCGInterface->m_dw4AC + g_pCGInterface->m_dw4B0 + g_pCGInterface->m_dw4B4);
    const __int64 n64Gold = Inventory()->m_n64Gold;

    // The free inventory slots: one per stack of a stackable item, else one per item bought.
    if ( !m_pPackageItem->HasSeveralItems() )
    {
        LVector<CRefScrapOfPackageItemData*>::Type* pScraps = m_pPackageItem->GetPackage()->GetItems();
        for ( LVector<CRefScrapOfPackageItemData*>::Type::iterator it = pScraps->begin(); it != pScraps->end(); ++it )
        {
            SItemRecord* pItem = m_pPackageItem->GetItems()->at(0)->GetRefObjData();
            if ( (*it)->m_Data.nScrapItemID != (int)pItem->dwID )
                continue;
            const int nNeeded = IsStackableEntry(pItem, *it) ? 1 : m_wQuantity;
            if ( pInventory->CountEmptySlots() < nNeeded )
            {
                g_pCGInterface->ShowSystemMessage(1, kTextNoSlots, kMessageColor, 0, 1);
                return;
            }
        }
    }
    else if ( pInventory->CountEmptySlots() < m_wQuantity )
    {
        g_pCGInterface->ShowSystemMessage(1, kTextNoSlots, kMessageColor, 0, 1);
        return;
    }

    if ( GetParent()->IsExactKindOf(&g_CIFItemMallShopSlotRuntimeClass) )
    {
        // The item mall: the silk (own, gift, points) for the quantity, then the purchase.
        const __int64 llSilkPrice = m_pPackageItem->GetPackage()->GetPaymentData().allPrice[PRICE_KIND_SILK];
        const WORD wQuantity = m_wQuantity;
        if ( (__int64)nSilk < (__int64)wQuantity * llSilkPrice )
        {
            g_pCGInterface->ShowSystemMessage(1, kTextNoSilk, kMessageColor, 0, 1);
            OnCancel();
            return;
        }
        if ( !wQuantity )
        {
            OnCancel();
            return;
        }
        ItemMall()->TryLockPendingId(wQuantity);
        if ( (int)ItemMall()->m_dwPendingPurchase <= 0 )
        {
            if ( !BSAssertDialog(ASSERT_LINE_DEALING, s_szSourceFile, "ItemMallDealing[%d] <= 0",
                                 ItemMall()->m_dwPendingPurchase) )
                __debugbreak();
            return;
        }
        CIFItemMallShopSlot* pTile = static_cast<CIFItemMallShopSlot*>(GetParent());
        const SMallItemSlotKey* pKey = pTile->m_pItem->GetSlotKey();
        g_pCGInterface->SetItemMovePending(1);
        g_InterfaceNetSender.SendItemMallPurchase(m_pPackageItem->GetPackage()->GetData()->nID,
                                                  (WORD)pKey->dwShopId, pKey->byTab, pKey->bySlot, m_wQuantity, 0,
                                                  m_allPrice[PRICE_KIND_SILK_POINT], LString(""));
        OnCancel();
        return;
    }

    if ( GetParent()->IsExactKindOf(&g_CIFInventoryRuntimeClass) )
    {
        // The NPC shop (the inventory's package store): the gold for the quantity, then the item move
        // from the store slot into the inventory.
        const __int64 llGoldPrice = m_pPackageItem->GetPackage()->GetPaymentData().allPrice[0];
        if ( n64Gold >= llGoldPrice * (__int64)m_wQuantity )
        {
            CIFInventory* pStore = static_cast<CIFInventory*>(GetParent());
            const int nSlot = pStore->m_nPurchasePackageIndex
                              + kNpcShopPageSize * (pStore->m_nPurchasePage + kNpcShopTabPages * pStore->m_nPurchaseTab);
            g_pCGInterface->SendItemMovePacket(kAreaNpcShop, nSlot, kAreaInventory, -1, m_wQuantity, 0);
        }
        else
        {
            g_pCGInterface->ShowSystemMessage(1, kTextNoGold, kMessageColor, 0, 1);
        }
    }
    OnCancel();
}

// 0x7C4D20
void CItemMallConfirmBuy::SetSelectedPoints(__int64 llPoints)
{
    const DWORD dwMask = m_pPackageItem->GetPackage()->GetPaymentData().dwDeviceMask;
    GetPaymentDeviceKinds();
    if ( !(dwMask & (1u << PRICE_KIND_SILK_POINT)) )
        return;
    const __int64 llMax = m_pPackageItem->GetPackage()->GetPaymentData().allPrice[PRICE_KIND_SILK]
                          * (__int64)m_wQuantity;
    const __int64 llSpent = (llMax > llPoints) ? llPoints : llMax;
    m_llSelectedPoints = llSpent;
    m_allPrice[PRICE_KIND_SILK_POINT] = llSpent;
    RowMap::iterator it = m_mapRows.find(PRICE_KIND_SILK);
    if ( it != m_mapRows.end() )
        it->second->SetValue(m_allPrice[PRICE_KIND_SILK] * (__int64)m_wQuantity - m_allPrice[PRICE_KIND_SILK_POINT]);
    it = m_mapRows.find(PRICE_KIND_SILK_POINT);
    if ( it != m_mapRows.end() )
        it->second->SetValue(m_allPrice[PRICE_KIND_SILK_POINT]);
    m_pQuantityEdit->SetEnabled(0);
    m_resource.FindValueByKey(CONTROL_POINT_UP, true)->SetEnabled(0);
    m_resource.FindValueByKey(CONTROL_POINT_DOWN, true)->SetEnabled(0);
}

// 0x7C5650
void CItemMallConfirmBuy::InitializePurchaseDetails()
{
    RECT rcDialog;
    GetRect(&rcDialog);
    RECT rcDrag = { 10, 0, rcDialog.right - 21, 34 };
    CGWnd::CreateWnd(this, &g_CIFDragableAreaRuntimeClass, &rcDrag, CONTROL_DRAG_AREA, 0);
    m_pQuantityEdit = static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_QUANTITY_EDIT, true));
    m_pQuantityEdit->AddEditStyle(3);
    if ( GetParent()->IsExactKindOf(&g_CIFItemMallShopSlotRuntimeClass) )
    {
        m_pPackageItem = static_cast<CIFItemMallShopSlot*>(GetParent())->m_pItem->GetPackageItem();
    }
    else if ( GetParent()->IsExactKindOf(&g_CIFInventoryRuntimeClass) )
    {
        CIFInventory* pStore = static_cast<CIFInventory*>(GetParent());
        m_pPackageItem = pStore->m_pPurchasePackage;
        m_wShopGroup = pStore->m_wPurchaseShopGroup;
        m_bFromInventory = 1;
    }
    m_pQuantityEdit->SetClampToMin(0);
    m_pQuantityEdit->SetClampToMax(1);

    // The quantity limit: 5, or the stack size of a stackable single item (whose text starts full).
    if ( m_pPackageItem->HasSeveralItems() )
    {
        m_pQuantityEdit->SetFocusWindow();
        m_pQuantityEdit->SetMaxNumber(MAX_QUANTITY);
        m_pQuantityEdit->SetTextFormatted(s_szQuantityFormat, 1u);
        m_pQuantityEdit->SetHighlighted(1);
    }
    else
    {
        LVector<CRefScrapOfPackageItemData*>::Type* pScraps = m_pPackageItem->GetPackage()->GetItems();
        for ( LVector<CRefScrapOfPackageItemData*>::Type::iterator it = pScraps->begin(); it != pScraps->end(); ++it )
        {
            SItemRecord* pRecord = m_pPackageItem->GetItems()->at(0)->GetRefObjData();
            if ( (*it)->m_Data.nScrapItemID != (int)pRecord->dwID )
                continue;
            m_pQuantityEdit->SetFocusWindow();
            if ( !IsStackableEntry(pRecord, *it) )
            {
                m_pQuantityEdit->SetMaxNumber(MAX_QUANTITY);
                m_pQuantityEdit->SetTextFormatted(s_szQuantityFormat, 1u);
            }
            else
            {
                m_pQuantityEdit->SetMaxNumber((int)pRecord->dwExt1C0);
                m_pQuantityEdit->SetTextFormatted(s_szQuantityFormat, (unsigned int)pRecord->dwExt1C0);
            }
            m_pQuantityEdit->SetHighlighted(1);
        }
    }

    const SRefPackageItemData* pPackage = m_pPackageItem->GetPackage()->GetData();
    const LWString strName = pPackage->strNameStrID;
    const LString strIcon = pPackage->strAssocFileIcon;

    // The stock left of the package in its shop group ("StockQuantity", control 7). Every record is
    // tested; each match recreates the layout.
    LMap<WORD, CShopItemStockQuantity*>::Type& mapStock = g_GlobalDataManager.m_mapStockQuantity;
    for ( LMap<WORD, CShopItemStockQuantity*>::Type::iterator it = mapStock.begin(); it != mapStock.end(); ++it )
    {
        const SShopItemStockQuantity& stock = it->second->m_Data;
        if ( !stock.wQuantity )
            continue;
        bool bMatch;
        if ( m_bFromInventory )
        {
            bMatch = stock.wGroupID == m_wShopGroup;
        }
        else
        {
            const CMallItemData* pItem = static_cast<CIFItemMallShopSlot*>(GetParent())->m_pItem;
            bMatch = (int)stock.wGroupID == pItem->m_value14;
        }
        if ( !bMatch || stock.nPackageID != pPackage->nID )
            continue;
        m_resource.CreateControlsFromLayout(LString("StockQuantity"), this);
        static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_STOCK_QUANTITY, true))->AddEditStyle(kNameEditStyle);
        static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_STOCK_QUANTITY, true))
            ->SetTextFormatted(s_szStockFormat, (unsigned int)stock.wQuantity);
    }

    // The rows, the quantity text back to 1, the name, the icon; centred.
    LayoutPriceRows();
    m_pQuantityEdit->SetTextFormatted(s_szQuantityFormat, 1u);
    static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_NAME, true))->AddEditStyle(kNameEditStyle);
    m_resource.FindValueByKey(CONTROL_NAME, true)->SetText(g_TextStringManager.GetText(strName)->c_str());
    m_resource.FindValueByKey(CONTROL_ICON, true)->SetPrimaryTextureName(LString(strIcon.c_str()), 0, 0);
    g_pCGInterface->CenterWndOnScreen(this, 0);
}
