#include "CIFNewItemMallShopItemSlot.h"
#include "TypeID.h"                             // STypeID
#include "CIFNewItemMallMessageBox.h"
#include "CNewItemMallConfirmBuy.h"
#include "CIFNewItemMall.h"
#include "CIFNewItemSlotPopupWnd.h"
#include "CIFButton.h"
#include "CIFStatic.h"
#include "CIFListCtrl.h"
#include "CIFSlotWithHelpForPackage.h"
#include "SIFListItem.h"
#include "CGFontTexture.h"
#include "CControler.h"                         // g_pControler (the cursor)
#include "CGInterface.h"                        // g_pCGInterface
#include "CGame.h"                              // g_Game (the server time)
#include "CGlobalDataManager.h"                 // g_GlobalDataManager (the stock tables)
#include "CMallItemData.h"
#include "CSOPackageItem.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "Data/CItemData.h"                     // SItemRecord
#include "Data/CRefPackageItemData.h"
#include "Data/CRefScrapOfPackageItemData.h"
#include "Data/SPackagePaymentData.h"
#include "Data/CShopItemStockPeriod.h"
#include "Data/CShopItemStockQuantity.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <string.h>                             // memset
#include <new>                                  // placement new
#include "WStringFormat.h"               // FormatWString (0x653A20)
#include "CIFNewItemMallShopSlot.h"         // m_pShopSlot->GetRect

// --- runtime-class record ---
// 0x00EEC668 (registered at 0xD72F10): "CIFNewItemMallShopItemSlot", sizeof 0x5E0, base CIFWnd.
SGWndRuntimeClass g_CIFNewItemMallShopItemSlotRuntimeClass("CIFNewItemMallShopItemSlot",
                                                           CIFNewItemMallShopItemSlot::CreateObject,
                                                           CIFNewItemMallShopItemSlot::DestroyObject,
                                                           &g_CIFWndRuntimeClass,
                                                           sizeof(CIFNewItemMallShopItemSlot), 0);

// 0xDCC870: the CIFNewItemMallShopItemSlot message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFNewItemMallShopItemSlot, CIFWnd)
    MSGMAP_ENTRY(0x2, 0x806D, 801, 801, MSGSIG_V_MESSAGE_HWND, CIFNewItemMallShopItemSlot::OnNameMessage)   // 0x7DDFD0
END_MSGMAP()

// --- unported callees ---

namespace
{
    const char* const s_szLayout        = "resinfo\\ifnewitemmallshopitemslot.txt";
    const char* const s_szTilePicture   = "interface\\mall\\mall_item_wnd.ddj";
    const char* const s_szFocusPicture  = "interface\\mall\\mall_item_wnd_focus.ddj";
    const DWORD       WM_HOVER_ENTER    = 0x4009;
    const int         ITEM_MALL_WINDOW_KIND = 167;     // CIFSlotWithHelpForPackage::SetParentWindowKind
    const int         NAME_ROW_HEIGHT   = 15;
    const int         NAME_WIDTH        = 128;
    const int         NAME_HEIGHT       = 12;
    const DWORD       NAME_DISABLED_COLOR = 0xFFB4B4B4;
    const int         SYSMSG_TYPE_ITEM  = 5;
    const int         POPUP_OFFSET_X    = 132;
    const int         POPUP_OFFSET_Y    = 56;
    const int         SECONDS_PER_DAY   = 86400;
    const int         SECONDS_PER_HOUR  = 3600;
    const int         SECONDS_PER_MINUTE = 60;

    const RECT  kBuyDialogRect      = { 0, 0, 338, 212 };
    const RECT  kInformationRect    = { 0, 0, 375, 355 };
    const RECT  kBasketDialogRect   = { 0, 0, 396, 252 };
    const int   CONTROL_BUY_DIALOG       = 1200;
    const int   CONTROL_PACKAGE_INFO     = 1201;
    const int   CONTROL_BASKET_ADD       = 1202;
    const int   CONTROL_BASKET_REMOVE    = 1203;
    const int   CONTROL_INFO_DOUBLECLICK = 1204;

    // The badge pictures, in the order of the sale tag bits.
    const char* const s_szBadgeNew       = "interface\\mall\\mall_icon_new.ddj";
    const char* const s_szBadgeLimited   = "interface\\mall\\mall_icon_limited.ddj";
    const char* const s_szBadgeSale      = "interface\\mall\\mall_icon_sale.ddj";
    const char* const s_szBadgePopular   = "interface\\mall\\mall_icon_popular.ddj";
    const char* const s_szBadgeRecommend = "interface\\mall\\mall_icon_recommendation .ddj";

    CIFNewItemMall* ItemMall()   // 0x7995E0 (inline)
    {
        return static_cast<CIFNewItemMall*>(g_pCGInterface->GetNewItemMallWnd());
    }

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    // A dialog of the item mall: created on the item mall window, centred and on top.
    CIFWnd* CreateMallDialog(SGWndRuntimeClass* pClass, const RECT* pRect, int nControlId)
    {
        CIFWnd* pDialog = static_cast<CIFWnd*>(CGWnd::CreateWnd(ItemMall(), pClass, pRect, nControlId, 0));
        g_pCGInterface->CenterWndOnScreen(pDialog, 0);
        return pDialog;
    }
}

// 0x7DD9E0
CIFNewItemMallShopItemSlot::CIFNewItemMallShopItemSlot()   // : CIFWnd() (0x654520), m_displayItem (0x8BEF90)
    : m_bHasSaleInfo(0)
    , m_bCanPreview(0)
    , m_bBasketMode(0)
    , m_bSoldOut(0)
    , m_bCountdownActive(0)
    , m_bIsPackage(0)
    , m_bReserved(0)
    , m_tSaleBegin(0)
    , m_tSaleEnd(0)
    , m_tNow(0)
    , m_nRemainDays(0)
    , m_nRemainHours(0)
    , m_nRemainMinutes(0)
{
    m_bConsumeMouse = FALSE;
    memset(&m_tmSaleBegin, 0, sizeof(m_tmSaleBegin));
    memset(&m_tmSaleEnd, 0, sizeof(m_tmSaleEnd));
    // The pointers +0x540 .. +0x57F are set by SetItem / OnCreate.
}

// 0x7DDB20 (scalar deleting 0x7DE0B0): m_displayItem (0x8BEDD0), ~CIFWnd (0x653720).
CIFNewItemMallShopItemSlot::~CIFNewItemMallShopItemSlot()
{
}

// 0x7DE040
CIFNewItemMallShopItemSlot* CIFNewItemMallShopItemSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFNewItemMallShopItemSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFNewItemMallShopItemSlot();
}

// 0x7DD960
void CIFNewItemMallShopItemSlot::DestroyObject(CIFNewItemMallShopItemSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFNewItemMallShopItemSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7DDB10)
void* CIFNewItemMallShopItemSlot::GetClassMetadataAddress()
{
    return &g_CIFNewItemMallShopItemSlotRuntimeClass;
}

// slot 1 (0x7DE030): the dword at record+0x0C (0xEEC674).
INT_PTR CIFNewItemMallShopItemSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFNewItemMallShopItemSlotRuntimeClass.pParent;
}

// slot 3 (0x7DD9D0)
void* CIFNewItemMallShopItemSlot::GetSharedDispatchMetadata()
{
    return &g_CIFNewItemMallShopItemSlotMessageMap;
}

// slot 10 (0x7DE3B0)
char CIFNewItemMallShopItemSlot::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_resource.CreateControlsFromLayout(LString("NewShopSlotIconForPackage"), this);
    m_pNameList = static_cast<CIFListCtrl*>(m_resource.FindValueByKey(CONTROL_NAME, true));
    m_pNameList->SetRowHeight(NAME_ROW_HEIGHT);
    m_pSaleLine = m_resource.FindValueByKey(CONTROL_SALE_LINE, true);
    m_pSaleLine->SetVisible(0);
    m_pPriceText = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_PRICE, true));
    m_pOldPriceText = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_OLD_PRICE, true));
    m_pStatusText = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_STATUS, true));
    m_pIconSlot = static_cast<CIFSlotWithHelpForPackage*>(m_resource.FindValueByKey(CONTROL_ICON, true));
    m_pIconSlot->SetFlag64(0);
    m_pIconSlot->SetParentWindowKind(ITEM_MALL_WINDOW_KIND);
    m_pIconSlot->SetSlotMode(1);
    m_pIconSlot->SetItemId(0);
    m_pIconSlot->SetPrimaryTextureName(LString(""), 0, 0);
    m_pIconSlot->SetPackage(NULL);
    return 1;
}

// slot 12 (0x7DE3A0)
void CIFNewItemMallShopItemSlot::UpdateChildrenAndOrder()
{
    if ( m_bCountdownActive )
        RefreshSaleCountdown();
}

// slot 19 (0x7DEB80)
void CIFNewItemMallShopItemSlot::OnWndMessage(const MSG* pMsg)
{
    if ( pMsg->message != WM_HOVER_ENTER )
        return;
    CIFNewItemMall* pMall = ItemMall();
    if ( !pMall || pMall->m_pOpenHistoryWnd )
        return;
    CIFNewItemSlotPopupWnd* pPopup = static_cast<CIFNewItemSlotPopupWnd*>(pMall->m_pSlotPopup);
    if ( !pPopup )
        return;
    if ( !IsMouseInside() )
    {
        m_pIconSlot->SetInteractionEnabled(0);
        return;
    }
    if ( pPopup->m_pSourceSlot == this )
    {
        if ( !pPopup->IsVisible() )
            ConfigurePopup(pPopup);
        return;
    }
    POINT ptTile;
    GetPosition(&ptTile);
    pPopup->SetSourceSlot(this);
    pPopup->MoveTo(ptTile.x + POPUP_OFFSET_X, ptTile.y + POPUP_OFFSET_Y);
    ConfigurePopup(pPopup);
}

// slot 30 (0x7DE170)
int CIFNewItemMallShopItemSlot::StubReturnZero30(int /*nArg1*/, int /*nArg2*/, int /*nArg3*/)
{
    if ( !m_bIsPackage || !IsMouseInside() )
        return 0;
    CIFNewItemMall* pMall = ItemMall();
    if ( pMall->m_bModalActive || pMall->m_dwPendingPurchase )
        return 0;
    CIFNewItemMallMessageBox* pDialog = static_cast<CIFNewItemMallMessageBox*>(
        CreateMallDialog(&g_CIFNewItemMallMessageBoxRuntimeClass, &kInformationRect, CONTROL_INFO_DOUBLECLICK));
    pDialog->RequestTailReorder();
    pDialog->ShowItemInformation(m_pSlotData);
    pDialog->m_pSourceSlot = this;
    ItemMall()->m_bModalActive = 1;
    return 1;
}

// --- the item ---

// 0x7DF6C0
void CIFNewItemMallShopItemSlot::SetItem(int /*nUnused*/, CMallItemData* pSlotData, BYTE bBasketMode)
{
    m_pSlotData = pSlotData;
    m_bBasketMode = bBasketMode;
    m_pPackageItem = pSlotData->GetPackageItem();
    // The original tests the icon path's buffer pointer (never NULL), so this always runs.
    if ( m_pPackageItem->GetPackage()->GetData()->strAssocFileIcon.c_str() )
    {
        UpdateItemFlags();
        RefreshItemDisplay();
        SetPrimaryTextureName(LString(s_szTilePicture), 0, 0);
    }
}

// 0x7DF430
void CIFNewItemMallShopItemSlot::UpdateItemFlags()
{
    CSOPackageItem::ItemVec* pItems = m_pPackageItem->GetItems();
    if ( pItems->size() >= 2 )
        m_bIsPackage = 1;
    CSOItem* pFirst = pItems->front();
    const SItemRecord* pRecord = pFirst->GetRefObjData();
    // An avatar item (TypeID 3 / 1 / 13) other than TypeID4 3.
    if ( !pRecord->Bionic() && pRecord->GetTID1() == 3 && pRecord->GetTID2() == 1 && pRecord->GetTID3() == 13
         && pRecord->GetTID4() != 3 )
    {
        m_bCanPreview = 1;
        return;
    }
    // An avatar attachment (TypeID 3 / 2 / 1) whose Param1 names a COS of kind 3 or 4.
    if ( pRecord->Bionic() || pRecord->GetTID1() != 3 || pRecord->GetTID2() != 2 || pRecord->GetTID3() != 1 )
        return;
    const SObjectDefinition* pLinked = g_GlobalDataManager.FindObjectRecordByCodeName(pRecord->astrParam[0]);
    if ( !pLinked )
        return;
    const STypeID linkedType(pLinked->wTypeBits);
    if ( (linkedType.IsCos() && pLinked->GetTID4() == 3) || linkedType.IsTypeId_1_2_3_4() )
        m_bCanPreview = 1;
}

// 0x7DF690
void CIFNewItemMallShopItemSlot::RefreshItemDisplay()
{
    RefreshItemName();
    RefreshItemIcon();
    RefreshPrice();
    RefreshItemQuantity();
    CreateItemBadges();
}

// 0x7DE530
void CIFNewItemMallShopItemSlot::RefreshItemName()
{
    const SRefPackageItemData* pPackage = m_pPackageItem->GetPackage()->GetData();
    const LWString strName(g_TextStringManager.GetText(pPackage->strNameStrID)->c_str());
    m_pNameList->SetExtentAlias(NAME_WIDTH, NAME_HEIGHT);
    CGFontTexture& font = m_pNameList->FontTexture();
    font.ClearGlyphs();
    SIZE size;
    m_pNameList->GetSize(&size);
    if ( size.cx == -1 )
        return;

    // One list row per wrapped line.
    font.SetMaxWidth(size.cx);
    const wchar_t* pszRest = strName.c_str();
    LWString strLine;
    strLine.clear();
    while ( pszRest && *pszRest )
    {
        const wchar_t* pszNext = font.SetWrappedText(pszRest);
        font.GetText(&strLine);
        SIFListItem item;
        item.CreateText(m_pNameList->m_fontContextHandle, 0xFFFFFFFF, strLine, 1);
        item.dw08 = 0;
        item.byId = SIFListItem::ID_GROUP_START;
        item.pFont->SetColorSlot(0, 0xFFFFFFFF);
        item.pFont->SetColorSlot(1, 0xFFFFFFFF);
        item.pFont->SetColorSlot(2, 0xFFFFFFFF);
        item.pFont->SetColorSlot(3, NAME_DISABLED_COLOR);
        m_pNameList->InsertItem(-1, &item);
        pszRest = pszNext;
    }
}

// 0x7DEA00
void CIFNewItemMallShopItemSlot::RefreshItemIcon()
{
    // "icon\xxx.ddj" -> "icon64\xxx.ddj"
    const SRefPackageItemData* pPackage = m_pPackageItem->GetPackage()->GetData();
    const LString strIcon = LString("icon64") + pPackage->strAssocFileIcon.substr(4);
    if ( m_pPackageItem )
    {
        m_pIconSlot->SetPackage(m_pPackageItem);
        m_pIconSlot->SetPrimaryTextureName(strIcon, 0, 0);
    }
    else
    {
        m_pIconSlot->SetPackage(NULL);
        m_pIconSlot->SetPrimaryTextureName(LString(""), 0, 0);
    }
}

// 0x7DE0D0
void CIFNewItemMallShopItemSlot::RefreshPrice()
{
    const SPackagePaymentData payment = m_pSlotData->GetPackageItem()->GetPackage()->GetPaymentData();
    m_pPriceText->SetNumberText(payment.allPrice[1], false);
}

// 0x7DF1F0
void CIFNewItemMallShopItemSlot::RefreshItemQuantity()
{
    if ( m_bHasSaleInfo )
        return;
    LWString strCount;
    if ( m_pPackageItem->HasSeveralItems() )
    {
        FormatWString(&strCount, L" %d", 1);
    }
    else
    {
        CRefScrapOfPackageItemData* pScrap = m_pPackageItem->GetPackage()->GetItems()->front();
        if ( !pScrap->m_Data.nB )
        {
            FormatWString(&strCount, L" %d", 1);
        }
        else
        {
            // Stackable items count their stack; an item of TypeID 3 / 3 / 13 / 15 with the second
            // bit of its sixth parameter type counts 1.
            const SItemRecord* pRecord = m_pPackageItem->GetItems()->front()->GetRefObjData();
            if ( pRecord && pRecord->IsTypeId_3_3_13_15() && (pRecord->adwParamType[5] & 2) )
                FormatWString(&strCount, L" %d", 1);
            else
                FormatWString(&strCount, L" %d", pScrap->m_Data.nB);
        }
    }
    m_pStatusText->SetTextFormatted(L"%s%s", strCount.c_str(), Text(L"UIIT_STT_UNIT"));
}

// 0x7DEC60
void CIFNewItemMallShopItemSlot::CreateItemBadges()
{
    const WORD wTag = m_pPackageItem->GetPackage()->GetData()->wSaleTag;
    if ( !wTag )
        return;
    RECT rcBadge = { 9, 60, 12, 12 };
    BYTE nBadge = 0;

    // The next badge window with the picture pszPicture.
    struct SBadgeMaker
    {
        CIFNewItemMallShopItemSlot* pSlot;
        RECT*                       pRect;
        BYTE*                       pnBadge;
        void Add(const char* pszPicture)
        {
            CIFStatic* pBadge = static_cast<CIFStatic*>(CGWnd::CreateWnd(pSlot, &g_CIFStaticRuntimeClass, pRect,
                CIFNewItemMallShopItemSlot::CONTROL_BADGE_BASE + *pnBadge, 0));
            pRect->left += 13;
            // A sixth badge is not kept (the original writes its pointer past the five badge slots,
            // over m_tmSaleBegin.tm_sec).
            if ( *pnBadge < CIFNewItemMallShopItemSlot::BADGE_SLOT_COUNT )
                pSlot->m_apBadges[*pnBadge] = pBadge;
            pBadge->SetPrimaryTextureName(LString(pszPicture), 0, 0);
            ++*pnBadge;
        }
    } maker = { this, &rcBadge, &nBadge };

    if ( wTag & TAG_NEW )
        maker.Add(s_szBadgeNew);
    if ( wTag & TAG_LIMITED )
        maker.Add(s_szBadgeLimited);
    if ( wTag & TAG_SALE )
    {
        // The old price struck through above the sale price.
        m_pSaleLine->SetVisible(1);
        m_pOldPriceText->SetNumberText(m_pSlotData->GetPackageItem()->GetPackage()->m_llPreviousCost, false);
        const SPackagePaymentData payment = m_pSlotData->GetPackageItem()->GetPackage()->GetPaymentData();
        m_pPriceText->SetNumberText(payment.allPrice[1], false);
        maker.Add(s_szBadgeSale);
    }
    if ( wTag & TAG_POPULAR )
        maker.Add(s_szBadgePopular);
    if ( wTag & TAG_RECOMMENDED )
    {
        // The stock of the package in its shop group: the remaining quantity, or sold out.
        LMap<WORD, CShopItemStockQuantity*>::Type& mapStock = g_GlobalDataManager.m_mapStockQuantity;
        for ( LMap<WORD, CShopItemStockQuantity*>::Type::iterator it = mapStock.begin(); it != mapStock.end(); ++it )
        {
            const SShopItemStockQuantity& stock = it->second->m_Data;
            if ( stock.wQuantity
                 && stock.wGroupID == (DWORD)m_pSlotData->m_value14
                 && stock.nPackageID == m_pPackageItem->GetPackage()->GetData()->nID )
            {
                LWString strStock;
                FormatWString(&strStock, L" %d", stock.wQuantity);
                m_pStatusText->SetText(strStock.c_str());
                m_bHasSaleInfo = 1;
                break;
            }
            if ( !stock.wQuantity )
            {
                m_bSoldOut = 1;
                m_pStatusText->SetText(Text(L"UIIT_STT_SILKMALL_ITEM_SOLDOUT"));
                m_bHasSaleInfo = 1;
            }
        }
        maker.Add(s_szBadgeRecommend);
    }
    if ( wTag & TAG_COUNTDOWN )
    {
        m_bCountdownActive = 1;
        RefreshSaleCountdown();
        // The game data has one "limited sale" category and picture for the limited quantity and the
        // limited period. Not in the original (fix): a package with both tags shows the badge once.
        if ( !(wTag & TAG_RECOMMENDED) )
            maker.Add(s_szBadgeRecommend);
    }
}

// 0x7DE250
void CIFNewItemMallShopItemSlot::RefreshSaleCountdown()
{
    if ( IsSalePeriodActive() )
    {
        CalculateRemainingSaleTime();
        m_bHasSaleInfo = 1;
        wchar_t szBuffer[256];
        swprintf_s(szBuffer, 256, Text(L"UIIT_STT_SILKMALL_ITEM_DATE"), m_nRemainDays, m_nRemainHours,
                   m_nRemainMinutes);
        m_pStatusText->SetText(szBuffer);
        return;
    }
    m_bSoldOut = 1;
    m_pStatusText->SetText(Text(L"UIIT_STT_SILKMALL_ITEM_SOLDOUT"));
    if ( g_pCGInterface->HasPendingAction(m_pPackageItem->GetPackage()->GetData()->nID) )
        m_bCountdownActive = ItemMall()->RefreshPreview() != 1;
    else
        m_bCountdownActive = 0;
}

// 0x7DDE60
bool CIFNewItemMallShopItemSlot::IsSalePeriodActive()
{
    CShopItemStockPeriod* pPeriod = g_GlobalDataManager.FindStockPeriod(m_pPackageItem->GetPackage()->GetData()->nID);
    // The record's times are converted when they are copied (the original converts the kept times on
    // every call, so without a stock period they drift back further each time).
    if ( pPeriod )
    {
        m_tmSaleBegin = pPeriod->GetData()->tmBegin;
        m_tmSaleEnd = pPeriod->GetData()->tmEnd;
        m_tmSaleBegin.tm_year -= 1900;
        m_tmSaleEnd.tm_year -= 1900;
        --m_tmSaleBegin.tm_mon;
        --m_tmSaleEnd.tm_mon;
    }
    struct tm tmNow;
    memset(&tmNow, 0, sizeof(tmNow));
    g_Game.GetCurrentServerTime(&tmNow);
    m_tSaleBegin = _mktime32(&m_tmSaleBegin);
    m_tSaleEnd = _mktime32(&m_tmSaleEnd);
    m_tNow = _mktime32(&tmNow);
    return m_tNow > m_tSaleBegin && m_tNow < m_tSaleEnd;
}

// 0x7DDF70
void CIFNewItemMallShopItemSlot::CalculateRemainingSaleTime()
{
    const int nSeconds = m_tSaleEnd - m_tNow;
    m_nRemainDays = nSeconds / SECONDS_PER_DAY;
    m_nRemainHours = nSeconds % SECONDS_PER_DAY / SECONDS_PER_HOUR;
    m_nRemainMinutes = nSeconds % SECONDS_PER_DAY % SECONDS_PER_HOUR / SECONDS_PER_MINUTE;
}

// --- the popup and the dialogs ---

// 0x7DE110
bool CIFNewItemMallShopItemSlot::IsMouseInside()
{
    if ( !ItemMall() )
        return false;
    RECT rcTile;
    ItemMall()->m_pShopSlot->GetRect(&rcTile);   // 0x7DE110: the shop list area, not the tile
    const POINT ptCursor = { g_pControler->m_nMouseX, g_pControler->m_nMouseY };
    return IsPointInRect(&ptCursor, &rcTile);
}

// 0x7DE900
void CIFNewItemMallShopItemSlot::ConfigurePopup(CIFWnd* pPopupWnd)
{
    CIFNewItemSlotPopupWnd* pPopup = static_cast<CIFNewItemSlotPopupWnd*>(pPopupWnd);
    pPopup->SetVisible(1);
    pPopup->m_pInfoButton->SetEnabled(m_bIsPackage != 0);
    pPopup->m_pBuyButton->SetEnabled(m_bSoldOut == 0);
    pPopup->m_pPreviewButton->SetEnabled(m_bCanPreview && !m_bIsPackage);
    pPopup->m_pBasketButton->SetText(Text(m_bBasketMode ? L"UIIT_STT_SILKMALL_DEL" : L"UIIT_STT_SILKMALL_DO_ZZIM"));
    m_pIconSlot->SetInteractionEnabled(1);
    SetPrimaryTextureName(LString(s_szFocusPicture), 0, 0);
}

// 0x7DDB90
void CIFNewItemMallShopItemSlot::ShowBuyDialog()
{
    CIFNewItemMall* pMall = ItemMall();
    if ( m_bBasketMode )
        pMall->m_bBuyFromBasket = 1;
    if ( pMall->m_bModalActive || pMall->m_dwPendingPurchase )
        return;
    CIFWnd* pDialog = CreateMallDialog(&g_CNewItemMallConfirmBuyRuntimeClass, &kBuyDialogRect, CONTROL_BUY_DIALOG);
    pDialog->RequestTailReorder();
    static_cast<CNewItemMallConfirmBuy*>(pDialog)->SetItem(m_pSlotData);
    ItemMall()->m_bModalActive = 1;
}

// 0x7DDC40
void CIFNewItemMallShopItemSlot::ShowPackageInformation()
{
    if ( !m_bIsPackage )
        return;
    CIFNewItemMall* pMall = ItemMall();
    if ( pMall->m_bModalActive || pMall->m_dwPendingPurchase )
        return;
    CIFNewItemMallMessageBox* pDialog = static_cast<CIFNewItemMallMessageBox*>(
        CreateMallDialog(&g_CIFNewItemMallMessageBoxRuntimeClass, &kInformationRect, CONTROL_PACKAGE_INFO));
    pDialog->RequestTailReorder();
    pDialog->ShowItemInformation(m_pSlotData);
    pDialog->m_pSourceSlot = this;
    ItemMall()->m_bModalActive = 1;
}

// 0x7DDD00
void CIFNewItemMallShopItemSlot::ShowAddToBasketDialog()
{
    CIFNewItemMall* pMall = ItemMall();
    if ( pMall->m_bModalActive || pMall->m_dwPendingPurchase )
        return;
    CIFNewItemMallMessageBox* pDialog = static_cast<CIFNewItemMallMessageBox*>(
        CreateMallDialog(&g_CIFNewItemMallMessageBoxRuntimeClass, &kBasketDialogRect, CONTROL_BASKET_ADD));
    pDialog->RequestTailReorder();   // the original brings the tile to the front
    pDialog->ShowBasketItem(m_pSlotData, 1);
    ItemMall()->m_bModalActive = 1;
}

// 0x7DDDB0
void CIFNewItemMallShopItemSlot::ShowRemoveFromBasketDialog()
{
    CIFNewItemMall* pMall = ItemMall();
    if ( pMall->m_bModalActive || pMall->m_dwPendingPurchase )
        return;
    CIFNewItemMallMessageBox* pDialog = static_cast<CIFNewItemMallMessageBox*>(
        CreateMallDialog(&g_CIFNewItemMallMessageBoxRuntimeClass, &kBasketDialogRect, CONTROL_BASKET_REMOVE));
    pDialog->RequestTailReorder();
    pDialog->ShowBasketItem(m_pSlotData, 0);
    ItemMall()->m_bModalActive = 1;
}

// 0x7DE840
void CIFNewItemMallShopItemSlot::ShowBuyConfirmation(char bShow)
{
    if ( bShow )
    {
        if ( m_resource.FindValueByKey(CONTROL_CONFIRM_BUY, true) )
            return;
        m_resource.CreateControlsFromLayout(LString("ConfirmBuy"), this);
        m_resource.FindValueByKey(CONTROL_CONFIRM_BUY, true)->AddToTopLevelList();
        return;
    }
    m_resource.DestroyControlsFromLayout(LString("ConfirmBuy"));
    ItemMall()->m_bModalActive = 0;
}

// 0x7DF560
void CIFNewItemMallShopItemSlot::PreviewItem()
{
    CIFNewItemMall* pMall = ItemMall();
    if ( pMall->m_bModalActive || pMall->m_dwPendingPurchase )
        return;
    if ( m_pPackageItem->HasSeveralItems() )
        return;
    CSOItem* pFirst = m_pPackageItem->GetItems()->front();
    const SItemRecord* pRecord = pFirst->GetRefObjData();
    // Anything but an equipment, or an equipment the player may wear.
    if ( pRecord->Bionic() || pRecord->GetTID1() != 3 || pRecord->GetTID2() != 1
         || (pFirst->CheckRequirements(0xFFFF) && pFirst->GetRefObjData()->IsEquipment()) )
    {
        if ( ItemMall() )
            ItemMall()->AddSelectedItem(pFirst, m_pSlotData);
        return;
    }
    g_pCGInterface->ShowSystemMessageByType(SYSMSG_TYPE_ITEM, Text(L"UIIT_MSG_STRGERR_EQUIPITEM"));
}

// 0x7DDFD0
void CIFNewItemMallShopItemSlot::OnNameMessage(const int* /*pInfo*/, const void* /*pArgument*/)
{
}
