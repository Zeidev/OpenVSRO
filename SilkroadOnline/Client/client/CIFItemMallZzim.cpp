#include "CIFItemMallZzim.h"
#include "CIFItemMall.h"                        // the mall: its confirmation box and purchase lock
#include "CIFItemMallShopSlot.h"
#include "CIFPageManager.h"
#include "CIFSelectableArea.h"
#include "CIFMessageBox.h"
#include "CIFEdit.h"                            // SetMaxNumber / SetClampToMax of the silk-point edit
#include "CIFStatic.h"                          // SetNumberText
#include "CIFButton.h"                          // SetEnabled
#include "CIFMainPopup.h"                       // GetInventory
#include "CIFInventory.h"                       // CountEmptySlots
#include "CGInterface.h"                        // g_pCGInterface: the basket, the silk
#include "CMallItemData.h"
#include "CSOPackageItem.h"
#include "CGFXMainFrame.h"                      // g_pMainFrame (the current process)
#include "CProcess.h"                           // CProcess::DispatchToHandlers
#include "CTextStringManager.h"                 // g_TextStringManager
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer
#include "SGInterfaceValuePair.h"
#include "Data/CRefPackageItemData.h"
#include "Data/SPackagePaymentData.h"           // GetPaymentDeviceKinds
#include "SGWndRuntimeClass.h"
#include "BSLib/BSDebug.h"                      // BSDebugOutput
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC4A8 (registered at 0xD72660): "CIFItemMallZzim", sizeof 0x438, base CIFItemMallShop.
SGWndRuntimeClass g_CIFItemMallZzimRuntimeClass("CIFItemMallZzim", CIFItemMallZzim::CreateObject,
                                                CIFItemMallZzim::DestroyObject, &g_CIFItemMallShopRuntimeClass,
                                                sizeof(CIFItemMallZzim), 0);

// 0xDCACE4: the CIFItemMallZzim message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFItemMallZzim, CIFItemMallShop)
    MSGMAP_ENTRY(0x1, 0x0, 42, 42, MSGSIG_V, CIFItemMallZzim::OnLumpBuyClicked)                      // 0x7D0650
    MSGMAP_ENTRY(0x8074, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFItemMallZzim::OnConfirmationResult)   // 0x7D0660
END_MSGMAP()

namespace
{
    const int   WND_ITEM_MALL          = 50;       // CIFItemMall (0x799600)
    const BYTE  SHOP_TYPE_ZZIM         = 7;
    const BYTE  ACTION_STATES_ZZIM     = 7;        // CIFItemMallShopSlot::SetDefaultActionStates
    const BYTE  PAGE_BUTTONS           = 5;
    const int   PAGE_BUTTON_WIDTH      = 20;
    const WORD  kOpItemOperationResult = 0xB034;   // the client-side item operation error {2, WORD text}
    const WORD  kTextMallNoSilk        = 0x1880;
    const WORD  kTextMallNoSlots       = 0x1807;
    const int   kMallKindItemMall      = 12;       // SendBuyItemMallItem handles only this kind
    const int   kSilkDevice            = 1;        // SPackagePaymentData::allPrice[1]: the silk price
    const DWORD kPointDeviceMask       = 0x10;     // device 4: the silk points may pay the package
    const int   kSysMsgUiBlocked       = 6196;
    const DWORD kSysMsgColor           = 0xFFDBC99B;
    const DWORD kTotalColor            = 0xFFFFD953;

    const char* const s_szTabDisabled  = "interface\\ifcommon\\com_tab2_disable.ddj";
    const char* const s_szTabOff       = "interface\\ifcommon\\com_tab2_off.ddj";
    const char* const s_szTabOn        = "interface\\ifcommon\\com_tab2_on.ddj";

    // 0xDCAE28 (EUC-KR): "wish list lump buy : %d sets in total".
    const char s_szLumpBuyLog[] =
        "\xbe\xc6\xc0\xcc\xc5\xdb\xb8\xf4\xbf\xa1\xbc\xad \xc2\xf2 \xb8\xf1\xb7\xcf \xc0\xcf\xb0\xfd"
        "\xb1\xb8\xb8\xc5 : \xc3\xd1 %d \xbc\xbc\xc6\xae";

    CIFItemMall* ItemMall()
    {
        return static_cast<CIFItemMall*>(g_pCGInterface->m_windows.FindValueByKey(WND_ITEM_MALL, true));
    }

    const LWString& Text(const wchar_t* pszKey)
    {
        return *g_TextStringManager.GetText(pszKey);
    }

    // The mall goods record of a basket entry (its second value).
    CMallItemData* BasketItem(const SGInterfaceValuePair& entry)
    {
        return reinterpret_cast<CMallItemData*>(entry.nSecond);
    }

    // The silk price of the package a basket goods record sells.
    __int64 GetSilkPrice(CMallItemData* pItem)
    {
        return pItem->GetPackageItem()->GetPackage()->GetPaymentData().allPrice[kSilkDevice];
    }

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

    // The buy request of the basket goods pItem; the silk points pay what *pllPoints covers (the rest is
    // kept for the next request). FALSE when the request was not sent.
    BOOL SendBuyRequest(CMallItemData* pItem, __int64 llPoints, __int64* pllRemaining)
    {
        const SMallItemSlotKey* pKey = pItem->GetSlotKey();
        const __int64 llPrice = GetSilkPrice(pItem);
        __int64 llPointPrice;
        if ( llPoints <= llPrice )
        {
            llPointPrice = llPoints;
        }
        else
        {
            llPointPrice = llPrice;
            *pllRemaining = llPoints - llPrice;
        }
        return g_pCGInterface->SendBuyItemMallItem(kMallKindItemMall, pKey->dwShopId, pKey->byTab, pKey->bySlot,
                                                   llPrice, 1, 0, llPointPrice, LString(""));
    }
}

// 0x7CFD80
CIFItemMallZzim::CIFItemMallZzim()   // : CIFItemMallShop() (0x7CE1E0)
{
    // The purchase state is set by OnCreate.
}

// 0x7D0B30 (scalar deleting 0x7D0E80): the goods table is emptied without deleting the records (the
// basket owns them); then ~CIFItemMallShop (0x7CDFE0).
CIFItemMallZzim::~CIFItemMallZzim()
{
    m_mapShopItems.clear();
    m_vecTabIndices.clear();
    m_vecPages.clear();
    ReleaseTabArray();
    m_pConfirmBox = NULL;
    m_llRemainingPoints = 0;
}

// 0x7CFDF0
CIFItemMallZzim* CIFItemMallZzim::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFItemMallZzim));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFItemMallZzim();
}

// (0x7CFD50, folded)
void CIFItemMallZzim::DestroyObject(CIFItemMallZzim* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFItemMallZzim();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7CFDA0)
void* CIFItemMallZzim::GetClassMetadataAddress()
{
    return &g_CIFItemMallZzimRuntimeClass;
}

// slot 1 (0x7CFDE0): the dword at record+0x0C (0xEEC4B4).
INT_PTR CIFItemMallZzim::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFItemMallZzimRuntimeClass.pParent;
}

// slot 3 (0x7CFD70)
void* CIFItemMallZzim::GetSharedDispatchMetadata()
{
    return &g_CIFItemMallZzimMessageMap;
}

// slot 49 (0x7CFDB0)
BYTE CIFItemMallZzim::HasShopItems()
{
    return 1;
}

// slot 51 (0x7CFED0)
void CIFItemMallZzim::ResetPages()
{
    for ( int i = 0; i < 1; ++i )
        m_vecPages.at(i).nCurrentPage = 0;
    SelectTab(m_byFirstTabWithItems);
}

// slot 10 (0x7D08B0)
char CIFItemMallZzim::OnCreate(int nParam)
{
    CIFItemMallShop::OnCreate(nParam);
    SetShopType(SHOP_TYPE_ZZIM);
    m_resource.CreateControlsFromLayout(LString("ShopSlot"), this);
    CreateDescription();
    CreateWishListButton();
    CreatePageManager();
    m_pDescription->SetLayoutValue1(0);
    m_pDescription->SetLayoutValue2(1);

    CIFItemMallShopSlot** ppSlots = static_cast<CIFItemMallShopSlot**>(::operator new(sizeof(CIFItemMallShopSlot*) * SLOT_COUNT));
    m_p390 = ppSlots;
    for ( int i = 0; i < SLOT_COUNT; ++i )
    {
        ppSlots[i] = static_cast<CIFItemMallShopSlot*>(m_resource.FindValueByKey(CONTROL_SLOT_FIRST + i, true));
        ppSlots[i]->SetActionLabels(Text(L"UIIT_STT_SILKMALL_PUT_ON"), Text(L"UIIT_STT_SILKMALL_BUY"),
                                    Text(L"UIIT_STT_SILKMALL_PRESENT"), Text(L"UIIT_STT_SILKMALL_DEL"),   // 0xD9B56C
                                    Text(L"UIIT_STT_SILKMALL_BOOK_MARK"));
        ppSlots[i]->SetDefaultActionStates(ACTION_STATES_ZZIM);
    }

    CreateLabeledTabs(1, Text(L"UIIT_STT_SILKMALL_ZZIM").c_str());                                       // 0xD9B5D8
    m_ppTabs[0]->SetStateTextures(LString(s_szTabOn), LString(s_szTabOff), LString(s_szTabDisabled));
    SPageState page = { 0, 0 };
    m_vecPages.push_back(page);
    m_byFirstTabWithItems = 0;
    m_nPendingPackages = 0;
    m_llRemainingPoints = 0;
    if ( m_pPageManager )
    {
        m_pPageManager->ConfigurePageButtons(m_vecPages.at(0).nPageCount, PAGE_BUTTONS, PAGE_BUTTON_WIDTH);
        m_pPageManager->AlignButtons(CIFPageManager::ALIGN_CENTER);
    }
    return 1;
}

// 0x7CFE60
void CIFItemMallZzim::FinishWishlistPurchase()
{
    m_nPendingPackages = 0;
    g_pCGInterface->m_listQueuedActions.clear();
    SelectTab(m_bySelectedTab);
}

// 0x7CFF20
void CIFItemMallZzim::BeginWishlistPurchase()
{
    CIFItemMall* pMall = ItemMall();
    LList<SGInterfaceValuePair>::Type& basket = g_pCGInterface->m_listQueuedActions;
    m_nPendingPackages = 0;
    __int64 llTotal = 0;
    for ( LList<SGInterfaceValuePair>::Type::iterator it = basket.begin(); it != basket.end(); ++it )
    {
        llTotal += GetSilkPrice(BasketItem(*it));
        ++m_nPendingPackages;
    }

    // The silk, the gift silk and the silk points of the account (inline getters 0x778E20 / 30 / 40).
    const DWORD dwBalance = g_pCGInterface->m_dw4AC + g_pCGInterface->m_dw4B0 + g_pCGInterface->m_dw4B4;
    if ( (__int64)dwBalance < llTotal )
    {
        m_nPendingPackages = 0;
        PostItemOperationError(kTextMallNoSilk);
        return;
    }
    if ( g_pCGInterface->GetMainPopup()->GetInventory()->CountEmptySlots() < m_nPendingPackages )
    {
        m_nPendingPackages = 0;
        PostItemOperationError(kTextMallNoSlots);
        return;
    }
    pMall->TryLockPendingId((DWORD)m_nPendingPackages);
    BSDebugOutput(s_szLumpBuyLog, m_nPendingPackages);

    // The first package; the silk points typed in the box pay as much of it as they cover.
    if ( !SendBuyRequest(BasketItem(basket.front()), m_pConfirmBox->m_nMaximumQuantity, &m_llRemainingPoints) )
    {
        pMall->EndPendingTransaction(1);
        FinishWishlistPurchase();
    }
}

// 0x7D0350
void CIFItemMallZzim::ProcessNextWishlistItem()
{
    CMallItemData* pItem = BasketItem(g_pCGInterface->m_listQueuedActions.front());
    if ( !pItem )
        return;
    if ( !SendBuyRequest(pItem, m_llRemainingPoints, &m_llRemainingPoints) )
    {
        ItemMall()->EndPendingTransaction(1);
        FinishWishlistPurchase();
    }
}

// 0x7D0460
void CIFItemMallZzim::ShowWishlistPurchaseConfirm()
{
    CIFItemMall* pMall = ItemMall();
    m_pConfirmBox = pMall->m_pConfirmBox;
    if ( pMall->m_bConfirmBoxShown )
        return;
    m_pConfirmBox->SetNotifyTarget(this);
    RequestTailReorder();
    g_pCGInterface->RaiseOverlayWindows();
    pMall->m_bConfirmBoxShown = 1;
    m_pConfirmBox->SwitchBoxType(CIFMessageBox::LAYOUT_STORE);

    __int64 llTotal = 0;
    LList<SGInterfaceValuePair>::Type& basket = g_pCGInterface->m_listQueuedActions;
    for ( LList<SGInterfaceValuePair>::Type::iterator it = basket.begin(); it != basket.end(); ++it )
    {
        CRefPackageItemData* pPackage = BasketItem(*it)->GetPackageItem()->GetPackage();
        llTotal += pPackage->GetPaymentData().allPrice[kSilkDevice];
        const DWORD dwDeviceMask = pPackage->GetPaymentData().dwDeviceMask;
        GetPaymentDeviceKinds();   // called and dropped (the table's first-use initialisation)
        if ( dwDeviceMask & kPointDeviceMask )
            m_pConfirmBox->m_bShowMaximum = 1;          // inline setter 0x63BC30
        m_pConfirmBox->SetUserParams((DWORD)llTotal, (DWORD)(llTotal >> 32));
        m_pConfirmBox->m_pMaximumEdit->SetClampToMax(1);
        m_pConfirmBox->m_pMaximumEdit->SetMaxNumber(llTotal);
    }
    m_pConfirmBox->SetVisible(1);
    m_pConfirmBox->SetMessageType(CIFMessageBox::STOREMSG_SILKMALL_LUMP_BUY);

    // The total sits right of the box's question line, in yellow.
    POINT ptBox;
    m_pConfirmBox->GetPosition(&ptBox);
    CIFStatic* pTotal = m_pConfirmBox->m_pTotalLabel;
    pTotal->MoveTo(ptBox.x + 148, ptBox.y + 74);
    pTotal->SetExtentAlias(28, 14);
    pTotal->FontTexture().SetAllColorSlots(kTotalColor);
    pTotal->SetNumberText(llTotal, false);
}

// 0x7D0650
void CIFItemMallZzim::OnLumpBuyClicked()
{
    if ( m_pWishListButton )
        ShowWishlistPurchaseConfirm();
}

// 0x7D0660
int CIFItemMallZzim::OnConfirmationResult(int /*wParam*/, int lParam)
{
    CIFItemMall* pMall = ItemMall();
    CIFMessageBox* pBox = pMall->m_pConfirmBox;
    if ( pBox->m_byLayout != CIFMessageBox::LAYOUT_STORE )   // inline getter 0x63B5D0
        return 1;
    if ( lParam == 1 && pBox->m_nTotalMode == CIFMessageBox::STOREMSG_SILKMALL_LUMP_BUY )   // inline 0x63BD20
    {
        if ( g_pCGInterface->IsUiBlockingInput(FALSE) )
        {
            g_pCGInterface->ShowSystemMessage(1, kSysMsgUiBlocked, kSysMsgColor, 0, 1);
            pMall->CreateConfirmationWindow();
            return 1;
        }
        BeginWishlistPurchase();
    }
    pMall->CreateConfirmationWindow();
    return 1;
}

// slot 12 (0x7D0700)
void CIFItemMallZzim::UpdateChildrenAndOrder()
{
    if ( m_nPendingPackages <= 0 )
        return;
    const int nLocked = (int)ItemMall()->m_dwPendingPurchase;
    const int nPending = m_nPendingPackages;
    if ( nPending <= nLocked )
        return;
    if ( nLocked <= 0 )
    {
        FinishWishlistPurchase();
        return;
    }
    m_nPendingPackages = nPending - 1;
    if ( nPending == 1 )
        FinishWishlistPurchase();
    else
        ProcessNextWishlistItem();
}

// slot 54 (0x7D0750)
void CIFItemMallZzim::RefreshPage()
{
    const int nFirstSlot = GOODS_PER_PAGE * m_vecPages.at(m_bySelectedTab).nCurrentPage;
    ShopItemMap::iterator itTab = m_mapShopItems.find(m_bySelectedTab);
    if ( itTab == m_mapShopItems.end() )
    {
        for ( int i = 0; i < SLOT_COUNT; ++i )
            GetSlot(i)->SetVisible(0);
        return;
    }
    SlotItemMap& slots = itTab->second;
    SlotItemMap::iterator itSlot = slots.find(nFirstSlot);
    for ( int i = 0; i < SLOT_COUNT; ++i )
    {
        if ( itSlot == slots.end() )
        {
            GetSlot(i)->SetVisible(0);
            continue;
        }
        GetSlot(i)->SetVisible(1);
        GetSlot(i)->SetItem(m_byShopType, itSlot->second);
        ++itSlot;
    }
}

// 0x7D0C40
void CIFItemMallZzim::RebuildBookmarks()
{
    if ( !m_mapShopItems.empty() )
        m_mapShopItems.clear();     // the records belong to the basket

    SlotItemMap slots;
    int nCount = 0;
    LList<SGInterfaceValuePair>::Type& basket = g_pCGInterface->m_listQueuedActions;
    for ( LList<SGInterfaceValuePair>::Type::iterator it = basket.begin(); it != basket.end(); ++it, ++nCount )
        slots.insert(std::make_pair(nCount, BasketItem(*it)));
    m_mapShopItems.insert(std::make_pair(0, slots));

    int nPageCount = nCount / GOODS_PER_PAGE;
    if ( nCount % GOODS_PER_PAGE )
        ++nPageCount;
    m_vecPages.at(0).nPageCount = nPageCount;
    if ( m_vecPages.at(0).nCurrentPage >= nPageCount )
        m_vecPages.at(0).nCurrentPage = nPageCount ? nPageCount - 1 : 0;
}

// slot 50 (0x7D0EA0)
void CIFItemMallZzim::SelectTab(BYTE byTab)
{
    if ( !byTab )
        m_pDescription->SetText(Text(L"UIIT_STT_SILKMALL_MAIN_ZZIM_SUB_TITLE_ZZIM").c_str());
    RebuildBookmarks();
    static_cast<CIFButton*>(m_pWishListButton)->SetEnabled(!g_pCGInterface->m_listQueuedActions.empty());
    CIFItemMallShop::SelectTab(byTab);
}
