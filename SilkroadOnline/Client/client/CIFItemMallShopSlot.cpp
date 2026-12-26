#include "CIFItemMallShopSlot.h"
#include "CIFItemMallZzim.h"                    // g_CIFItemMallZzimRuntimeClass
#include "CIFItemMall.h"
#include "CIFItemMallShop.h"
#include "CIFButton.h"
#include "CIFEdit.h"
#include "CIFMessageBox.h"
#include "CIFSlotWithHelpForPackage.h"
#include "CIFStatic.h"
#include "CGInterface.h"                        // g_pCGInterface (the windows, the queued actions, the buy)
#include "CGlobalDataManager.h"                 // g_GlobalDataManager (GetItemData)
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CMallItemData.h"
#include "CSOPackageItem.h"
#include "TypeID.h"                             // STypeID
#include "WStringFormat.h"                      // FormatWString
#include "Data/CItemData.h"                     // SItemRecord
#include "Data/CRefPackageItemData.h"
#include "Data/CRefScrapOfPackageItemData.h"
#include "Data/CShopItemData.h"
#include "Data/SPackagePaymentData.h"
#include "BSLib/BSDebug.h"                      // BSDebugOutput
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC488 (registered at 0xD725D0): "CIFItemMallShopSlot", sizeof 0x578, base CIFWnd.
SGWndRuntimeClass g_CIFItemMallShopSlotRuntimeClass("CIFItemMallShopSlot",
                                                    CIFItemMallShopSlot::CreateObject,
                                                    CIFItemMallShopSlot::DestroyObject,
                                                    &g_CIFWndRuntimeClass,
                                                    sizeof(CIFItemMallShopSlot), 0);

// 0xDCAB38: the CIFItemMallShopSlot message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFItemMallShopSlot, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 3, 3, MSGSIG_V, CIFItemMallShopSlot::OnActionButtonClicked)                 // 0x7CF960
    MSGMAP_ENTRY(0x8074, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFItemMallShopSlot::OnMessageBoxResult)   // 0x7CF040
END_MSGMAP()

// --- unported classes ---

namespace
{
    const char* const s_szLayout      = "resinfo\\ifitemmallshopslot.txt";
    const char* const s_szNoPicture   = "";      // 0xE16204
    // 0xDCAC88 (CP949): "item mall normal purchase : item(RefID:%d) %d set".
    const char s_szBuyLog[] =
        "\xbe\xc6\xc0\xcc\xc5\xdb\xb8\xf4\xbf\xa1\xbc\xad \xc0\xcf\xb9\xdd\xb1\xb8\xc0\xd4 : "
        "\xbe\xc6\xc0\xcc\xc5\xdb(RefID:%d) %d \xbc\xbc\xc6\xae";

    const int   WND_ITEM_MALL       = 50;
    const int   kIconStoreKind      = 53;      // CIFSlotWithHelpForPackage::SetParentWindowKind
    const int   kMallKindBuy        = 12;      // SendBuyItemMallItem
    const int   kQuestionBuy        = 12;      // the confirmation box's m_nTotalMode
    const int   kQuestionWishAdd    = 13;
    const int   kQuestionWishRemove = 14;
    const int   kSystemMessageType  = 5;
    const BYTE  kKindHotStore       = 5;       // SetItem: the badges shown

    // 0x799600 (inlined window 50): the old item mall.
    CIFItemMall* ItemMall()
    {
        return static_cast<CIFItemMall*>(g_pCGInterface->m_windows.FindValueByKey(WND_ITEM_MALL, true));
    }
}

// 0x7CE460
CIFItemMallShopSlot::CIFItemMallShopSlot()   // : CIFWnd() (0x654520), m_PreviewItem (0x8BEF90)
{
    // Every own field is set by OnCreate / SetItem, as in the original.
}

// 0x7CE4E0 (scalar deleting 0x7CE800)
CIFItemMallShopSlot::~CIFItemMallShopSlot()
{
    // m_PreviewItem (0x8BEDD0), then ~CIFWnd (0x653720) - implicit.
}

// 0x7CE790
CIFItemMallShopSlot* CIFItemMallShopSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFItemMallShopSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFItemMallShopSlot();
}

// 0x7CFD50
void CIFItemMallShopSlot::DestroyObject(CIFItemMallShopSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFItemMallShopSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7CE4D0)
void* CIFItemMallShopSlot::GetClassMetadataAddress()
{
    return &g_CIFItemMallShopSlotRuntimeClass;
}

// slot 1 (0x7CE780): the dword at record+0x0C (0xEEC494).
INT_PTR CIFItemMallShopSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFItemMallShopSlotRuntimeClass.pParent;
}

// slot 3 (0x7CE420)
void* CIFItemMallShopSlot::GetSharedDispatchMetadata()
{
    return &g_CIFItemMallShopSlotMessageMap;
}

// slot 4 (0x7CE430)
int CIFItemMallShopSlot::ReturnMinusOneForArgument(void* pId)
{
    const int nId = (int)(INT_PTR)pId;
    for ( int i = 0; i < ACTION_COUNT; ++i )
    {
        if ( nId == CONTROL_ACTION_FIRST + i )
            return CONTROL_ACTION_FIRST;
    }
    return -1;
}

// slot 10 (0x7CEEA0)
char CIFItemMallShopSlot::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_resource.CreateControlsFromLayout(LString("ShopSlotIconForPackage"), this);
    m_pIcon  = static_cast<CIFSlotWithHelpForPackage*>(m_resource.FindValueByKey(CONTROL_ICON, true));
    m_pName  = m_resource.FindValueByKey(CONTROL_NAME, true);
    m_pPrice = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_PRICE, true));
    m_pName->SetShadow(1);
    m_pPrice->SetShadow(1);
    m_pIcon->SetFlag64(0);
    m_pIcon->SetParentWindowKind(kIconStoreKind);
    m_pIcon->SetSlotMode(1);
    m_pIcon->SetItemId(0);
    m_pIcon->SetPrimaryTextureName(LString(s_szNoPicture), 0, 0);
    m_pIcon->SetPackage(NULL);
    for ( int i = 0; i < ACTION_COUNT; ++i )
    {
        m_apActionButtons[i] = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_ACTION_FIRST + i, true));
        m_apActionButtons[i]->SetShadow(1);
        m_abyActionState[i] = ACTION_ENABLED;
    }
    m_byKind = 0xFF;
    return 1;
}

// slot 23 (0x7CE550)
int CIFItemMallShopSlot::SetVisible(unsigned char bVisible)
{
    static const int s_anContent[] = { 2, 8, 9, CONTROL_ICON, CONTROL_PRICE, CONTROL_NAME };
    int nResult = 0;
    for ( int i = 0; i < _countof(s_anContent); ++i )
        nResult = m_resource.FindValueByKey(s_anContent[i], true)->SetVisible(bVisible ? 1 : 0);
    for ( int i = 0; i < ACTION_COUNT; ++i )
    {
        CIFButton* pButton = m_apActionButtons[i];
        if ( !bVisible || m_abyActionState[i] == ACTION_HIDDEN )
        {
            nResult = pButton->SetVisible(0);
        }
        else if ( m_abyActionState[i] == ACTION_DISABLED )
        {
            pButton->SetVisible(1);
            pButton->SetEnabled(false);
        }
        else if ( m_abyActionState[i] == ACTION_ENABLED )
        {
            pButton->SetVisible(1);
            pButton->SetEnabled(true);
        }
    }
    return nResult;
}

// 0x7CE700
char CIFItemMallShopSlot::SetDefaultActionStates(BYTE byKind)
{
    if ( byKind > 7 )
        return 0;   // the original leaves AL as it was
    m_abyActionState[0] = ACTION_DISABLED;
    m_abyActionState[1] = ACTION_ENABLED;
    m_abyActionState[2] = ACTION_DISABLED;
    m_abyActionState[3] = ACTION_ENABLED;
    m_abyActionState[4] = ACTION_DISABLED;
    return 1;
}

// 0x7CE730
void CIFItemMallShopSlot::SetActionStates(BYTE byState0, BYTE byState1, BYTE byState2, BYTE byState3,
                                          BYTE byState4)
{
    m_abyActionState[0] = byState0;
    m_abyActionState[1] = byState1;
    m_abyActionState[2] = byState2;
    m_abyActionState[3] = byState3;
    m_abyActionState[4] = byState4;
}

// 0x7CE820
void CIFItemMallShopSlot::SetActionLabels(const LWString& strLabel0, const LWString& strLabel1,
                                          const LWString& strLabel2, const LWString& strLabel3,
                                          const LWString& strLabel4)
{
    m_apActionButtons[0]->SetText(strLabel0.c_str());
    m_apActionButtons[1]->SetText(strLabel1.c_str());
    m_apActionButtons[2]->SetText(strLabel2.c_str());
    m_apActionButtons[3]->SetText(strLabel3.c_str());
    m_apActionButtons[4]->SetText(strLabel4.c_str());
}

// 0x7CF2C0
void CIFItemMallShopSlot::SetItem(BYTE byKind, CMallItemData* pItem)
{
    m_byKind = byKind;
    m_pItem = pItem;
    m_pPackageItem = pItem->GetPackageItem();

    // The 64-pixel icon: "icon64" and the icon path past its "icon" folder.
    const SRefPackageItemData* pPackage = m_pPackageItem->GetPackage()->GetData();
    const LString strIcon = LString("icon64") + pPackage->strAssocFileIcon.substr(4);
    const BYTE bySelectedTab = static_cast<CIFItemMallShop*>(GetParent())->GetSelectedTab();
    if ( !m_pPackageItem )
    {
        // Unreachable (the package was read above).
        m_pIcon->SetSlotFlags(bySelectedTab, 0);
        m_pIcon->SetPackage(NULL);
        m_pIcon->SetPrimaryTextureName(LString(s_szNoPicture), 0, 0);
    }
    else
    {
        m_pIcon->SetSlotFlags(bySelectedTab, byKind == kKindHotStore);
        m_pIcon->SetPackage(m_pPackageItem);
        m_pIcon->SetPrimaryTextureName(LString(strIcon.c_str()), 0, 0);
    }

    // The name and its count: " (1)" for a package of several items, a stackable item or a COS item,
    // " (n)" for a single item with a scrap count n (1 for a TypeID 3/3/13/15 item with param 5 bit 2).
    LWString strName(g_TextStringManager.GetText(pPackage->strNameStrID)->c_str());
    if ( m_pPackageItem->HasSeveralItems() )
    {
        LWString strCount;
        strName += *FormatWString(&strCount, L" (%d)", 1);
    }
    else
    {
        CRefScrapOfPackageItemData* pScrap = m_pPackageItem->GetPackage()->GetItems()->at(0);
        if ( pScrap->m_Data.nB )
        {
            SItemRecord* pRecord = m_pPackageItem->GetItems()->at(0)->GetRefObjData();
            LWString strCount;
            if ( pRecord && pRecord->IsTypeId_3_3_13_15() && (pRecord->adwParamType[5] & 2) != 0 )
                FormatWString(&strCount, L" (%d)", 1);
            else
                FormatWString(&strCount, L" (%d)", pScrap->m_Data.nB);
            strName += strCount;
        }
        else
        {
            SItemRecord* pRecord = g_GlobalDataManager.GetItemData(pScrap->m_Data.nScrapItemID);
            const WORD wType = pRecord->wTypeBits;
            const bool bStackable = !(wType & 0x02) && (wType & 0x1C) == 0x0C && (wType & 0x60) == 0x60;
            if ( bStackable || STypeID(g_GlobalDataManager.GetItemData(pScrap->m_Data.nScrapItemID)->wTypeBits).IsCosItem() )
            {
                LWString strCount;
                strName += *FormatWString(&strCount, L" (%d)", 1);
            }
        }
    }
    m_pName->SetText(strName.c_str());
    m_pPrice->SetNumberText(pItem->GetPackageItem()->GetPackage()->GetPaymentData().allPrice[1], false);
}

// 0x7CF210
void CIFItemMallShopSlot::ShowConfirmBuy(BYTE bShow)
{
    if ( bShow )
    {
        if ( m_resource.FindValueByKey(CONTROL_CONFIRM_BUY, true) )
            return;
        m_resource.CreateControlsFromLayout(LString("ConfirmBuy"), this);
        m_resource.FindValueByKey(CONTROL_CONFIRM_BUY, true)->AddToTopLevelList();
    }
    else
    {
        m_resource.DestroyControlsFromLayout(LString("ConfirmBuy"));
    }
}

// 0x7CF2B0
void CIFItemMallShopSlot::OnBuyButton()
{
    ShowConfirmBuy(1);
}

// 0x7CF960
void CIFItemMallShopSlot::OnActionButtonClicked()
{
    const DWORD dwSender = (DWORD)CGWnd::GetMessageSenderId();
    for ( int i = 0; i < ACTION_COUNT; ++i )
    {
        if ( m_apActionButtons[i]->GetWindowId() == dwSender )
        {
            OnActionButton((BYTE)i);
            return;
        }
    }
}

// 0x7CF8E0
void CIFItemMallShopSlot::OnActionButton(BYTE nAction)
{
    if ( ItemMall()->m_dwPendingPurchase )
        return;
    switch ( nAction )
    {
    case ACTION_PREVIEW:
        OnPreviewButton();
        break;
    case ACTION_BUY:
        OnBuyButton();
        break;
    case ACTION_WISH_LIST:
        if ( m_byKind == KIND_WISH_LIST )
            AskRemoveFromWishList();
        else
            AskAddToWishList(1);
        break;
    default:
        break;
    }
}

// 0x7CF7E0
void CIFItemMallShopSlot::OnPreviewButton()
{
    if ( m_pPackageItem->HasSeveralItems() )
        return;
    m_pPackageItem->GetPackage()->GetItems()->at(0);       // read and dropped (checked)
    CSOItem* pItem = m_pPackageItem->GetItems()->at(0);
    // A wearable equipment item (TID1 3, TID2 1, not bionic) that the player may wear.
    bool bWearable = false;
    if ( pItem->CheckRequirements(0xFFFF) )
    {
        const WORD wType = pItem->GetRefObjData()->wTypeBits;
        bWearable = !(wType & 0x02) && (wType & 0x1C) == 0x0C && (wType & 0x60) == 0x20;
    }
    if ( bWearable )
    {
        if ( ItemMall() )
            ItemMall()->AddSelectedItem(pItem, m_pItem);
    }
    else
    {
        g_pCGInterface->ShowSystemMessageByType(kSystemMessageType,
                                                g_TextStringManager.GetText(L"UIIT_MSG_STRGERR_EQUIPITEM")->c_str());
    }
}

// 0x7CE8E0
void CIFItemMallShopSlot::AskAddToWishList(int /*nUnused*/)
{
    CIFItemMall* pMall = ItemMall();
    CIFMessageBox* pBox = pMall->m_pConfirmBox;
    if ( pMall->m_bConfirmBoxShown )
        return;
    pBox->SetNotifyTarget(this);
    RequestTailReorder();
    g_pCGInterface->RaiseOverlayWindows();
    pMall->m_bConfirmBoxShown = 1;
    pBox->SwitchBoxType(CIFMessageBox::LAYOUT_STORE);
    CSOPackageItem* pPriced = m_pItem->GetPackageItem();
    const SRefPackageItemData* pPackage = m_pPackageItem->GetPackage()->GetData();
    pBox->m_dwItemRefId = (DWORD)pPackage->nID;
    pBox->SetVisible(1);
    pBox->SetMessageType(kQuestionWishAdd);
    pBox->m_pStoreCaption->SetText(g_TextStringManager.GetText(pPackage->strNameStrID)->c_str());
    pBox->m_pQuantityEdit->AddEditStyle(3);
    pBox->SetInputMode(3);
    pBox->m_pQuantityEdit->SetMaxNumber(1);
    const __int64 llSilkPrice = pPriced->GetPackage()->GetPaymentData().allPrice[1];
    pBox->m_pTotalLabel->SetNumberText(llSilkPrice, false);
    pBox->SetUnitPrice(pPriced->GetPackage()->GetPaymentData().allPrice[1]);
    wchar_t szQuantity[256];
    swprintf_s(szQuantity, _countof(szQuantity), L"%d", 1);
    pBox->m_pQuantityEdit->SetText(szQuantity);
    pBox->m_pStoreIcon->SetPrimaryTextureName(LString(m_pPackageItem->GetPackage()->GetData()->strAssocFileIcon.c_str()),
                                              0, 0);
    pBox->m_pQuantityEdit->SetHighlighted(1);
    pBox->m_pQuantityEdit->SetClampToMin(0);
    pBox->m_pQuantityEdit->SetClampToMax(1);
}

// 0x7CED10
void CIFItemMallShopSlot::AskRemoveFromWishList()
{
    CIFItemMall* pMall = ItemMall();
    CIFMessageBox* pBox = pMall->m_pConfirmBox;
    if ( pMall->m_bConfirmBoxShown )
        return;
    pBox->SetNotifyTarget(this);
    RequestTailReorder();
    g_pCGInterface->RaiseOverlayWindows();
    pMall->m_bConfirmBoxShown = 1;
    pBox->SwitchBoxType(CIFMessageBox::LAYOUT_STORE);
    m_pItem->GetShopItem()->GetData();                     // read and dropped
    CSOPackageItem* pPriced = m_pItem->GetPackageItem();
    pBox->m_dwItemRefId = (DWORD)m_pPackageItem->GetPackage()->GetData()->nID;
    pBox->SetVisible(1);
    pBox->SetMessageType(kQuestionWishRemove);
    const SRefPackageItemData* pPackage = pPriced->GetPackage()->GetData();
    pBox->m_pStoreCaption->SetText(g_TextStringManager.GetText(pPackage->strNameStrID)->c_str());
    pBox->SetInputMode(3);
    pBox->m_pTotalLabel->SetNumberText(pPriced->GetPackage()->GetPaymentData().allPrice[1], false);
    pBox->SetUnitPrice(pPriced->GetPackage()->GetPaymentData().allPrice[1]);
    pBox->m_pStoreIcon->SetPrimaryTextureName(LString(pPackage->strAssocFileIcon.c_str()), 0, 0);
}

// 0x7CF040
int CIFItemMallShopSlot::OnMessageBoxResult(int /*nParam*/, int nAnswer)
{
    CIFItemMall* pMall = ItemMall();
    CIFMessageBox* pBox = pMall->m_pConfirmBox;
    if ( pBox->m_byLayout != CIFMessageBox::LAYOUT_STORE )
        return 1;
    if ( nAnswer == 1 )
    {
        if ( pBox->m_nTotalMode == kQuestionBuy )
        {
            // Buy the typed quantity of the goods for its shop price.
            const SMallItemSlotKey* pKey = m_pItem->GetSlotKey();
            const int nPrice = m_pItem->GetShopItem()->GetData()->anValue08[1];   // +0x0C the price
            pMall->TryLockPendingId((DWORD)pBox->m_nQuantity);
            BSDebugOutput(s_szBuyLog, (int)m_pItem->m_shopItemRef->GetItem()->GetRefItemId(),
                          (int)pBox->m_nQuantity);
            if ( !g_pCGInterface->SendBuyItemMallItem(kMallKindBuy, pKey->dwShopId, pKey->byTab, pKey->bySlot,
                                                      (__int64)nPrice, 1, 0, 0, LString(s_szNoPicture)) )
            {
                pMall->EndPendingTransaction(1);
                pMall->CreateConfirmationWindow();
                return 1;
            }
        }
        else if ( pBox->m_nTotalMode == kQuestionWishAdd )
        {
            g_pCGInterface->AddQueuedAction(m_pPackageItem->GetPackage()->GetData()->nID, (INT_PTR)m_pItem);
            pMall->CreateConfirmationWindow();
            return 1;
        }
        else if ( pBox->m_nTotalMode == kQuestionWishRemove )
        {
            g_pCGInterface->RemoveQueuedAction(m_pPackageItem->GetPackage()->GetData()->nID);
            if ( GetParent()->IsKindOf(&g_CIFItemMallZzimRuntimeClass) )
            {
                CIFItemMallShop* pWishList = static_cast<CIFItemMallShop*>(GetParent());
                pWishList->SelectTab(pWishList->GetSelectedTab());
            }
        }
    }
    pMall->CreateConfirmationWindow();
    return 1;
}
