#include "CNewItemMallConfirmBuy.h"
#include "CIFNewItemMall.h"
#include "CIFNewItemMallConfirmSlot.h"
#include "CIFEdit.h"
#include "CIFInventory.h"
#include "CIFMainPopup.h"                       // GetInventory
#include "CIF_NPCWindow.h"                      // GetTalk
#include "CIF_NPCTalk.h"                        // GetDiscountedPrice
#include "CGInterface.h"                        // g_pCGInterface (the silk, the windows, the messages)
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender (the mall purchase)
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CMallItemData.h"
#include "CSOItem.h"
#include "CSOPackageItem.h"
#include "StringConvert.h"                      // WideToLString
#include "Data/CItemData.h"                     // SItemRecord
#include "Data/CRefPackageItemData.h"
#include "Data/CRefScrapOfPackageItemData.h"
#include "Data/SPackagePaymentData.h"           // GetPaymentDeviceKinds
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <stdlib.h>                             // _wtol, _wtoi
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC708 (registered at 0xD73130): "CNewItemMallConfirmBuy", sizeof 0x828, base CIFMainFrame.
SGWndRuntimeClass g_CNewItemMallConfirmBuyRuntimeClass("CNewItemMallConfirmBuy",
                                                       CNewItemMallConfirmBuy::CreateObject,
                                                       CNewItemMallConfirmBuy::DestroyObject,
                                                       &g_CIFMainFrameRuntimeClass,
                                                       sizeof(CNewItemMallConfirmBuy), 0);

// 0xDCD328: the CNewItemMallConfirmBuy message map, walked by the dispatcher.
BEGIN_MSGMAP(CNewItemMallConfirmBuy, CIFMainFrame)
    MSGMAP_ENTRY(0x1, 0x0, 61, 61, MSGSIG_V, CNewItemMallConfirmBuy::OnBuy)                        // 0x7E8320
    MSGMAP_ENTRY(0x1, 0x0, 62, 62, MSGSIG_V, CNewItemMallConfirmBuy::OnCancel)                     // 0x7E6960
    MSGMAP_ENTRY(0x1, 0x0, 60, 60, MSGSIG_V, CNewItemMallConfirmBuy::OnPointButton)                // 0x7E7500
    MSGMAP_ENTRY(0x1, 0x0, 50, 50, MSGSIG_V, CNewItemMallConfirmBuy::OnQuantityUp)                 // 0x7E8AB0
    MSGMAP_ENTRY(0x1, 0x0, 51, 51, MSGSIG_V, CNewItemMallConfirmBuy::OnQuantityDown)               // 0x7E7010
    MSGMAP_ENTRY(0x1, 0x2, 42, 42, MSGSIG_V, CNewItemMallConfirmBuy::OnQuantityChanged)            // 0x7E8D10
    MSGMAP_ENTRY(0x102, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CNewItemMallConfirmBuy::OnKey)   // 0x7E96B0
END_MSGMAP()

namespace
{
    const char* const s_szLayout      = "resinfo\\ifnewitemmallconfirmbuy.txt";
    const char* const s_szFrame       = "interface\\frame\\mall_ms_wnd_";
    const char* const s_szSourceFile  = "D:\\vss-od\\Silkroad\\Client\\client\\NewItemMallConfirmBuy.cpp";
    const int         ASSERT_LINE_DEALING = 449;
    const wchar_t* const s_szQuantityFormat = L"%u";       // off_D9B348

    const int   kTextNoSlots     = 6151;   // 0x1807
    const int   kTextNoGold      = 6159;   // 0x180F
    const int   kTextNoSilk      = 6272;   // 0x1880
    const DWORD kMessageColor    = 0xFFDBC99B;
    const int   kAreaNpcShop     = 15;
    const int   kAreaInventory   = 70;
    const int   kNpcShopPageSize = 30;     // packages per store page
    const int   kNpcShopTabPages = 8;      // pages per store tab

    const int   kRowStep         = 30;
    const RECT  kFirstRowRect    = { 0, 110, 327, 22 };
    const int   kBuyButtonX      = 62;
    const int   kCancelButtonX   = 185;
    const int   kButtonsFromBottom = 40;

    // The payment device bits of SPackagePaymentData::dwDeviceMask, one per price row kind.
    const DWORD kDeviceBit[CNewItemMallConfirmBuy::PRICE_KIND_COUNT] = { 0x01, 0x02, 0x04, 0x08, 0x10, 0x20 };
    const int   ROW_INVENTORY_SPACE = 700;

    CIFNewItemMall* NewItemMall()
    {
        return static_cast<CIFNewItemMall*>(g_pCGInterface->GetNewItemMallWnd());
    }

    CIFInventory* Inventory()
    {
        return g_pCGInterface->GetMainPopup()->GetInventory();
    }

    // A stackable ETC item (TID1 3, TID2 3) without a plus count: bought by the stack.
    bool IsStackableEntry(const SItemRecord* pItem, const CRefScrapOfPackageItemData* pScrap)
    {
        const WORD wType = pItem->wTypeBits;
        return !(wType & 0x02) && (wType & 0x1C) == 0x0C && (wType & 0x60) == 0x60 && pScrap->m_Data.nB == 0;
    }
}

// 0x7E9940
CNewItemMallConfirmBuy::CNewItemMallConfirmBuy()   // : CIFMainFrame() (0x816F20), m_mapRows
    : m_pConfirmPoint(NULL)
    , m_wQuantity(1)
    , m_dw7CC(0)
    , m_dw7D0(0)
    , m_llSelectedPoints(0)
    , m_nFreeSlots(0)
    , m_b814(0)
    , m_wShopGroup(0)
    , m_pPackageItem(NULL)
{
    // m_pItem and m_pQuantityEdit are set before they are read, as in the original.
    for ( int i = 0; i < PRICE_KIND_COUNT; ++i )
        m_allPrice[i] = 0;
}

// 0x7E9840 (scalar deleting 0x7E9A80)
CNewItemMallConfirmBuy::~CNewItemMallConfirmBuy()
{
    // m_mapRows (the rows are child windows), then ~CIFMainFrame (0x816F60) - implicit.
    m_pPackageItem = NULL;
}

// 0x7E9AA0
CNewItemMallConfirmBuy* CNewItemMallConfirmBuy::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNewItemMallConfirmBuy));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNewItemMallConfirmBuy();
}

// 0x7E6930
void CNewItemMallConfirmBuy::DestroyObject(CNewItemMallConfirmBuy* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNewItemMallConfirmBuy();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7E9910)
void* CNewItemMallConfirmBuy::GetClassMetadataAddress()
{
    return &g_CNewItemMallConfirmBuyRuntimeClass;
}

// slot 1 (0x7E9930): the dword at record+0x0C (0xEEC714).
INT_PTR CNewItemMallConfirmBuy::GetClassMetadataValue()
{
    return (INT_PTR)g_CNewItemMallConfirmBuyRuntimeClass.pParent;
}

// slot 3 (0x7E6950)
void* CNewItemMallConfirmBuy::GetSharedDispatchMetadata()
{
    return &g_CNewItemMallConfirmBuyMessageMap;
}

// slot 10 (0x7E72D0)
char CNewItemMallConfirmBuy::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    SetPrimaryTextureName(LString(s_szFrame), 0, 0);
    NewItemMall()->m_pActiveDialog = this;
    return 1;
}

// slot 43 (0x7E69F0)
char CNewItemMallConfirmBuy::CloseWindow()
{
    NewItemMall()->m_bModalActive = 0;
    CGWnd::ScheduleWindowDelete(this);
    return 1;
}

// 0x7E6960
void CNewItemMallConfirmBuy::OnCancel()
{
    CloseWindow();
}

// 0x7E7500
void CNewItemMallConfirmBuy::OnPointButton()
{
    ShowConfirmPoint(1);
}

// 0x7E96B0
int CNewItemMallConfirmBuy::OnKey(int nKey, int /*nParam2*/, int /*nParam3*/)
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

// 0x7E7010
void CNewItemMallConfirmBuy::OnQuantityDown()
{
    CIFEdit* pEdit = static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_QUANTITY_EDIT, true));
    const LWString strText(pEdit->GetText());
    m_wQuantity = (WORD)_wtol(strText.c_str());
    if ( m_wQuantity )
        --m_wQuantity;
    static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_QUANTITY_EDIT, true))
        ->SetTextFormatted(s_szQuantityFormat, (unsigned int)m_wQuantity);
}

// 0x7E8AB0
void CNewItemMallConfirmBuy::OnQuantityUp()
{
    const LWString strText(m_pQuantityEdit->GetText());
    m_wQuantity = (WORD)(_wtol(strText.c_str()) + 1);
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

// 0x7E8D10
void CNewItemMallConfirmBuy::OnQuantityChanged()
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
        case 0:
        case 2:
        case 3:
        case 5:
            it->second->SetValue(llQuantity * m_allPrice[it->first]);
            break;
        case 1:
            it->second->SetValue(llQuantity * m_allPrice[1] - m_allPrice[4]);
            break;
        case 4:
            it->second->SetValue(m_allPrice[4]);
            break;
        case ROW_INVENTORY_SPACE:
            it->second->SetValue((unsigned int)m_nFreeSlots);
            break;
        default:
            break;
        }
    }
}

// 0x7E7370
void CNewItemMallConfirmBuy::ShowConfirmPoint(BYTE bShow)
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

// 0x7E7C30
void CNewItemMallConfirmBuy::LayoutPriceRows()
{
    RECT rcRow = kFirstRowRect;
    RECT rcDialog;
    GetRect(&rcDialog);                                 // {x, y, cx, cy}
    RECT rcFrame;
    m_resource.FindValueByKey(CONTROL_FRAME, true)->GetRect(&rcFrame);
    RECT rcRowsFrame;
    m_resource.FindValueByKey(CONTROL_ROWS_FRAME, true)->GetRect(&rcRowsFrame);
    RECT rcRowsBack;
    m_resource.FindValueByKey(CONTROL_ROWS_BACK, true)->GetRect(&rcRowsBack);

    CIF_NPCWindow* pNpcWindow = static_cast<CIF_NPCWindow*>(g_pCGInterface->GetNpcWindow());
    CIF_NPCTalk* pTalk = pNpcWindow->GetTalk();
    const SPackagePaymentData payment = m_pPackageItem->GetPackage()->GetPaymentData();
    int nRow = 0;
    for ( int nKind = 0; nKind < PRICE_KIND_COUNT; ++nKind )
    {
        // The free inventory slots row goes between the guild point and the silk point rows.
        if ( nKind == 4 )
        {
            rcRow.top += kRowStep;
            m_nFreeSlots = Inventory()->CountEmptySlots();
            CIFNewItemMallConfirmSlot* pSpace = static_cast<CIFNewItemMallConfirmSlot*>(
                CGWnd::CreateWnd(this, &g_CIFNewItemMallConfirmSlotRuntimeClass, &rcRow, CONTROL_ROW_FIRST + nRow, 0));
            pSpace->SetRow(ROW_INVENTORY_SPACE, (unsigned int)m_nFreeSlots);
            rcDialog.bottom += kRowStep;
            rcFrame.bottom += kRowStep;
            rcRowsFrame.bottom += kRowStep;
            rcRowsBack.bottom += kRowStep;
            m_mapRows.insert(RowMap::value_type(ROW_INVENTORY_SPACE, pSpace));
            ++nRow;
        }
        // The original takes the device kind table on every test (built on first use).
        const DWORD dwMask = m_pPackageItem->GetPackage()->GetPaymentData().dwDeviceMask;
        GetPaymentDeviceKinds();
        if ( !(dwMask & kDeviceBit[nKind]) )
            continue;
        rcRow.top += kRowStep;
        CIFNewItemMallConfirmSlot* pRow = static_cast<CIFNewItemMallConfirmSlot*>(
            CGWnd::CreateWnd(this, &g_CIFNewItemMallConfirmSlotRuntimeClass, &rcRow, CONTROL_ROW_FIRST + nRow, 0));
        m_allPrice[nKind] = payment.allPrice[nKind];
        if ( nKind == 0 && pTalk )
            m_allPrice[0] = pTalk->GetDiscountedPrice(m_allPrice[0], true);
        if ( nKind < 4 )
            pRow->SetRow(nKind, (__int64)m_wQuantity * m_allPrice[nKind]);
        else
            pRow->SetRow(nKind, m_allPrice[nKind]);     // the points / honor price as it is
        rcDialog.bottom += kRowStep;
        rcFrame.bottom += kRowStep;
        rcRowsFrame.bottom += kRowStep;
        rcRowsBack.bottom += kRowStep;
        m_mapRows.insert(RowMap::value_type(nKind, pRow));
        ++nRow;
    }

    SetExtentAlias(rcDialog.right, rcDialog.bottom);
    m_resource.FindValueByKey(CONTROL_FRAME, true)->SetExtentAlias(rcFrame.right, rcFrame.bottom);
    m_resource.FindValueByKey(CONTROL_ROWS_FRAME, true)->SetExtentAlias(rcRowsFrame.right, rcRowsFrame.bottom);
    m_resource.FindValueByKey(CONTROL_ROWS_BACK, true)->SetExtentAlias(rcRowsBack.right, rcRowsBack.bottom);
    const int nButtonsY = rcDialog.top + rcDialog.bottom - kButtonsFromBottom;
    m_resource.FindValueByKey(CONTROL_BUY, true)->MoveTo(rcDialog.left + kBuyButtonX, nButtonsY);
    m_resource.FindValueByKey(CONTROL_CANCEL, true)->MoveTo(rcDialog.left + kCancelButtonX, nButtonsY);
}

// 0x7E8320
void CNewItemMallConfirmBuy::OnBuy()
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

    if ( GetParent()->IsExactKindOf(&g_CIFNewItemMallRuntimeClass) )
    {
        // The item mall: the silk (own, gift, points) for the quantity, then the purchase.
        const __int64 llSilkPrice = m_pPackageItem->GetPackage()->GetPaymentData().allPrice[1];
        const WORD wQuantity = m_wQuantity;
        if ( (__int64)nSilk < (__int64)wQuantity * llSilkPrice )
        {
            g_pCGInterface->ShowSystemMessage(1, kTextNoSilk, kMessageColor, 0, 1);
            CloseWindow();
            return;
        }
        if ( !wQuantity )
        {
            CloseWindow();
            return;
        }
        NewItemMall()->TryLockPendingId(wQuantity);
        if ( (int)NewItemMall()->m_dwPendingPurchase <= 0 )
        {
            if ( !BSAssertDialog(ASSERT_LINE_DEALING, s_szSourceFile, "ItemMallDealing[%d] <= 0",
                                 NewItemMall()->m_dwPendingPurchase) )
                __debugbreak();
            return;
        }
        const SMallItemSlotKey* pKey = m_pItem->GetSlotKey();
        const SRefPackageItemData* pPackage = m_pPackageItem->GetPackage()->GetData();
        const LString strItemCode(WideToLString(pPackage->strCodeName).c_str());
        g_pCGInterface->SetItemMovePending(1);
        g_InterfaceNetSender.SendItemMallPurchase(pPackage->nID, (WORD)pKey->dwShopId, pKey->byTab, pKey->bySlot,
                                                  m_wQuantity, 0, m_allPrice[4], strItemCode);
        CloseWindow();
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
    CloseWindow();
}

// 0x7E8900
void CNewItemMallConfirmBuy::SetSelectedPoints(__int64 llPoints)
{
    const DWORD dwMask = m_pPackageItem->GetPackage()->GetPaymentData().dwDeviceMask;
    GetPaymentDeviceKinds();
    if ( !(dwMask & kDeviceBit[4]) )
        return;
    const __int64 llMax = m_pPackageItem->GetPackage()->GetPaymentData().allPrice[1] * (__int64)m_wQuantity;
    const __int64 llSpent = (llMax > llPoints) ? llPoints : llMax;
    m_llSelectedPoints = llSpent;
    m_allPrice[4] = llSpent;
    RowMap::iterator it = m_mapRows.find(1);
    if ( it != m_mapRows.end() )
        it->second->SetValue(m_allPrice[1] * (__int64)m_wQuantity - m_allPrice[4]);
    it = m_mapRows.find(4);
    if ( it != m_mapRows.end() )
        it->second->SetValue(m_allPrice[4]);
    m_pQuantityEdit->SetEnabled(0);
    m_resource.FindValueByKey(CONTROL_POINT_UP, true)->SetEnabled(0);
    m_resource.FindValueByKey(CONTROL_POINT_DOWN, true)->SetEnabled(0);
}

// 0x7E91C0
void CNewItemMallConfirmBuy::SetItem(CMallItemData* pItem)
{
    RECT rcDialog;
    GetRect(&rcDialog);
    m_pQuantityEdit = static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_QUANTITY_EDIT, true));
    m_pQuantityEdit->AddEditStyle(3);
    if ( GetParent()->IsExactKindOf(&g_CIFNewItemMallRuntimeClass) )
    {
        m_pItem = pItem;
        m_pPackageItem = pItem->GetPackageItem();
    }
    else if ( GetParent()->IsExactKindOf(&g_CIFInventoryRuntimeClass) )
    {
        CIFInventory* pStore = static_cast<CIFInventory*>(GetParent());
        m_pPackageItem = pStore->m_pPurchasePackage;
        m_wShopGroup = pStore->m_wPurchaseShopGroup;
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

    // The name, the 64-pixel icon, the rows; the quantity text back to 1.
    const SRefPackageItemData* pPackage = m_pPackageItem->GetPackage()->GetData();
    const LWString strName = pPackage->strNameStrID;
    const LString strIcon = LString("icon64") + pPackage->strAssocFileIcon.substr(4);
    LayoutPriceRows();
    m_pQuantityEdit->SetTextFormatted(s_szQuantityFormat, 1u);
    m_resource.FindValueByKey(CONTROL_NAME, true)->SetText(g_TextStringManager.GetText(strName)->c_str());
    m_resource.FindValueByKey(CONTROL_ICON, true)->SetPrimaryTextureName(LString(strIcon.c_str()), 0, 0);
    g_pCGInterface->CenterWndOnScreen(this, 0);
}
