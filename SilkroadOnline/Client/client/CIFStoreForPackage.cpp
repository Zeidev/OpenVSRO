#include "CIFStoreForPackage.h"
#include "TypeID.h"                             // STypeID
#include "CIFCOSManager.h"
#include "CIFCOSStatus.h"
#include "CIFMainPopup.h"
#include "CIFEquipment.h"
#include "CIFInventory.h"
#include "CIFCOS.h"
#include "CIFSlotWithHelpForPackage.h"
#include "CIFSelectableArea.h"
#include "CIFSlotWithHelp.h"
#include "CIFSpinButtonCtrl.h"
#include "CIFMessageBox.h"                      // SetParam / SetNumber / SetMessageText, MSGBOX_REPAIR_ALL
#include "CIFCOSInventory.h"                    // OpenSellItemDialog
#include "CGInterface.h"                        // g_pCGInterface
#include "CMessageBoxManager.h"                 // CreateMessageBox
#include "CICPlayer.h"                          // g_pLocalPlayer, g_dwLocalPlayerGID, GetCosDataMgr
#include "CCOSDataMgr.h"                        // FindCos, SCOSInfo
#include "CSOItem.h"
#include "SBuybackItem.h"                       // the buy-back list entries
#include "CSOPackageItem.h"
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "CGEffSoundBody.h"                     // g_pSoundBody
#include "Data/CItemData.h"                     // SItemRecord
#include "Data/CCharacterData.h"                // SCharacterRecord
#include "Data/CRefShopGroupData.h"
#include "Data/CRefShopdata.h"
#include "Data/CRefShopTabGroupData.h"
#include "Data/CRefShopTabData.h"
#include "Data/CRefPackageItemData.h"
#include "Data/SpecialItemSet.h"                // GetSpecialItemSet
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEADB0 (registered at 0xD6D080): "CIFStoreForPackage", sizeof 0x2634, base CIFMainFrame.
SGWndRuntimeClass g_CIFStoreForPackageRuntimeClass("CIFStoreForPackage", CIFStoreForPackage::CreateObject,
                                                   CIFStoreForPackage::DestroyObject, &g_CIFMainFrameRuntimeClass,
                                                   sizeof(CIFStoreForPackage), 0);

// 0xDA8D58: the CIFStoreForPackage message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFStoreForPackage, CIFMainFrame)
    MSGMAP_ENTRY(0x1, 0x0, 200, 200, MSGSIG_V, CIFStoreForPackage::OnTabClicked)       // 0x6D34D0
    MSGMAP_ENTRY(0x1, 0x0, 11, 11, MSGSIG_V, CIFStoreForPackage::OnSellClicked)        // 0x6D28D0
    MSGMAP_ENTRY(0x1, 0x0, 12, 12, MSGSIG_V, CIFStoreForPackage::OnRepairAllClicked)   // 0x6D36C0
    MSGMAP_ENTRY(0x1, 0x0, 14, 14, MSGSIG_V, CIFStoreForPackage::OnPageChanged)        // 0x6D3790
END_MSGMAP()

// --- unported callees ---
class CIFMainPopup;

namespace
{
    const char* const s_szLayout      = "resinfo\\ifstore.txt";
    const char* const s_szTabOff      = "interface\\ifcommon\\com_short_tab_off.ddj";
    const char* const s_szTabOn       = "interface\\ifcommon\\com_short_tab_on.ddj";

    // The slot kinds of a dropped item (CIFSlotWithHelp::m_dwSlotKind) and the buy-back slots.
    const DWORD SLOT_KIND_STORE       = 15;
    const DWORD SLOT_KIND_PET_SUMMON  = 39;
    const DWORD SLOT_KIND_BUYBACK     = 69;
    const DWORD SLOT_KIND_INVENTORY   = 70;
    const DWORD SLOT_KIND_EQUIPMENT   = 71;
    const DWORD SLOT_KIND_AVATAR      = 78;
    const DWORD SLOT_KIND_COS         = 122;

    // The interface windows (m_windows control ids).
    const int WND_COS_MANAGER = 39;      // CIFCOSManager (0x799360)
    const int WND_COS         = 120;     // CIFCOS (0x799350)

    // The interface states (CGInterface::m_set4FC): pets may be sold; the specialty trade is on.
    const BYTE STATE_PET_SALE        = 11;
    const BYTE STATE_SPECIALTY_TRADE = 12;
    const BYTE STATE_SPECIALTY_TRADE_2 = 13;

    const int CURSOR_SELL = 150;         // CGInterface::SetCursor
    const int COS_TYPE_TRADE = 1;

    // System messages (CGInterface::ShowSystemMessage text ids), their channels and colour.
    const int   SYSMSG_CANNOT_SELL        = 6203;
    const int   SYSMSG_CANNOT_SELL_WORN   = 6207;
    const int   SYSMSG_PET_SALE_OFF       = 6213;
    const int   SYSMSG_COS_HAS_GOLD       = 6286;
    const int   SYSMSG_PET_RIDING         = 17417;
    const int   SYSMSG_PET_CANNOT_SELL    = 17418;
    const int   SYSMSG_PET_NOT_EMPTY      = 17419;
    const int   SYSMSG_CHANNEL_ITEM       = 1;
    const int   SYSMSG_CHANNEL_PET        = 12;
    const DWORD SYSMSG_COLOR              = 0xFFDBC99B;

    // The confirmation box of a sale without buy-back (the "simple_msgbox_type" of the box).
    const DWORD SIMPLE_MSGBOX_SELL_NO_BUYBACK = 7;

    bool HasInterfaceState(BYTE byState)
    {
        // 0x676390 inlined: the interface state set holds byState.
        return g_pCGInterface->m_set4FC.find(byState) != g_pCGInterface->m_set4FC.end();
    }

    // A trade good: TypeID 3 / 3 / 8 / 2.
    bool IsTradeGoods(const SItemRecord* pRecord)
    {
        return pRecord->IsTypeId_3_3_8() && pRecord->GetTID4() == 2;
    }

    void ShowSysMsg(int nChannel, int nTextId)
    {
        g_pCGInterface->ShowSystemMessage(nChannel, nTextId, SYSMSG_COLOR, 0, 1);
    }

    // The slot's icon picture of the package (empty without one).
    LString PackageIcon(CSOPackageItem* pPackage)
    {
        return pPackage->GetPackage()->GetData()->strAssocFileIcon;
    }
}

// 0x6D53C0
CIFStoreForPackage::CIFStoreForPackage()   // : CIFMainFrame() (0x816F20)
    : m_apTabs(NULL),
      m_apPackageSlots(NULL),
      m_bSellCursor(FALSE),
      m_nCurTab(0),
      m_nCurPage(0),
      m_bCosTradeMode(0),
      m_bHasTradeGoods(FALSE),
      m_pPendingSellSlot(NULL)
{
    // The slot arrays, the package tables and the rest are set by OnCreate.
}

// 0x6D52E0 (scalar deleting 0x6D5470, CTextBoard thunk 0x6D53A0): the price map frees itself; then
// ~CIFMainFrame (0x816F60).
CIFStoreForPackage::~CIFStoreForPackage()
{
    if ( m_apTabs )
    {
        delete[] m_apTabs;      // the original frees the operator-new block with free()
        m_apTabs = NULL;
    }
    if ( m_apPackageSlots )
    {
        delete[] m_apPackageSlots;
        m_apPackageSlots = NULL;
    }
}

// 0x6D5490
CIFStoreForPackage* CIFStoreForPackage::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFStoreForPackage));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFStoreForPackage();
}

// 0x6D2710
void CIFStoreForPackage::DestroyObject(CIFStoreForPackage* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFStoreForPackage();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6D5390)
void* CIFStoreForPackage::GetClassMetadataAddress()
{
    return &g_CIFStoreForPackageRuntimeClass;
}

// slot 1 (0x6D53B0): the dword at record+0x0C (0xEEADBC).
INT_PTR CIFStoreForPackage::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFStoreForPackageRuntimeClass.pParent;
}

// slot 3 (0x6D2740)
void* CIFStoreForPackage::GetSharedDispatchMetadata()
{
    return &g_CIFStoreForPackageMessageMap;
}

// slot 4 (0x6D2750)
int CIFStoreForPackage::ReturnMinusOneForArgument(void* pId)
{
    const int nId = (int)(INT_PTR)pId;
    for ( int i = 0; i < TAB_COUNT; ++i )
    {
        if ( nId == CONTROL_TAB + i )
            return CONTROL_TAB;
    }
    return -1;
}

// slot 12 (0x6D2780)
void CIFStoreForPackage::UpdateChildrenAndOrder()
{
    CIFWnd::UpdateChildrenAndOrder();
}

// slot 13 (0x6D2790)
int CIFStoreForPackage::DispatchEnabledPhases()
{
    CIFFrame::DispatchEnabledPhases();
    return HasStyle(0x20);
}

// slot 43 (0x6D2800)
char CIFStoreForPackage::CloseWindow()
{
    if ( !g_pCGInterface->m_by7B4 )
        return 1;
    g_pSoundBody->PlayUiSound(L"snd_window_close");
    g_pCGInterface->ToggleNpcTradeWnd(0, 0);
    return 0;
}

// 0x6D2840
void CIFStoreForPackage::SetPurchaseButtonsVisible(int nFlags)
{
    if ( !nFlags )
    {
        m_pPurchaseButton1->SetVisible(0);
        m_pPurchaseButton2->SetVisible(0);
    }
    if ( nFlags & 1 )
    {
        m_pPurchaseButton1->SetVisible(1);
        m_pPurchaseButton2->SetVisible(1);
    }
}

// 0x6D28A0
void CIFStoreForPackage::SetGoodsSlot(int nTab, int nPage, int nIndex, CSOPackageItem* pPackage)
{
    m_apGoods[nTab][nPage][nIndex] = pPackage;
}

// 0x6D28D0
void CIFStoreForPackage::OnSellClicked()
{
    if ( g_pCGInterface->m_nCursorOverride >= 0 )
    {
        g_pCGInterface->SetCursor(-1);
        return;
    }
    m_bSellCursor = TRUE;
    g_pCGInterface->SetCursor(CURSOR_SELL);
}

// 0x6D2910
int CIFStoreForPackage::FindPackageIndex(int nTab, int nPage, CSOPackageItem* pPackage)
{
    for ( int i = 0; i < SLOTS_PER_PAGE; ++i )
    {
        if ( m_apGoods[nTab][nPage][i] == pPackage )
            return i;
    }
    return -1;
}

// 0x6D2950
CSOPackageItem* CIFStoreForPackage::GetGoodsSlot(int nTabId, int nPage, int nIndex)
{
    int nTab = 0;
    for ( int i = 0; i < TAB_COUNT; ++i )
    {
        if ( m_anTabIds[i] == nTabId )
        {
            nTab = i;
            break;
        }
    }
    return m_apGoods[nTab][nPage][nIndex];
}

// 0x6D2A90
void CIFStoreForPackage::SetTitleText(const LWString& strTitle)
{
    m_pTitle->SetText(strTitle.c_str());
}

// 0x6D2B00: the item's id is set again (no effect) and the two values go to an empty function.
void CIFStoreForPackage::SetBuybackSlotItem(CSOItem* pItem, WORD wQuantity, int nSlot, int nNumber,
                                            DWORD /*dwParam1*/, DWORD /*dwParam2*/)
{
    m_apBuybackItems[nSlot] = pItem;
    pItem->m_bValid = 1;
    pItem->SetRefItemId(pItem->GetRefItemId());
    CIFSlotWithHelp* pSlot = m_apBuybackSlots[nSlot];
    pSlot->SetPrimaryTextureName(pItem->GetRefObjData()->strAssocFileIcon, 0, 0);
    pSlot->SetSlotObject(pItem);
    pSlot->m_nSlotIndex = nNumber;        // 0x666780
    pSlot->m_wOverlapCount = wQuantity;   // 0x666760
}

// 0x6D2BC0
void CIFStoreForPackage::SetShopItem(int nTab, int nPage, int nIndex, CSOPackageItem* pPackage)
{
    m_apPackages[nTab][nPage][nIndex] = pPackage;
    pPackage->RefreshItems();
    if ( nTab == m_nCurTab && nPage == m_nCurPage )
    {
        CIFSlotWithHelpForPackage* pSlot = m_apPackageSlots[nIndex];
        pSlot->SetPrimaryTextureName(PackageIcon(pPackage), 0, 0);
        pSlot->SetPackage(pPackage);
    }
}

void CIFStoreForPackage::ShowPackageSlot(int nIndex, CSOPackageItem* pPackage)
{
    CIFSlotWithHelpForPackage* pSlot = m_apPackageSlots[nIndex];
    if ( pPackage )
    {
        pSlot->SetPackage(pPackage);
        pSlot->SetPrimaryTextureName(PackageIcon(pPackage), 0, 0);
    }
    else
    {
        pSlot->SetPackage(NULL);
        pSlot->SetPrimaryTextureName(LString(), 0, 0);
    }
}

void CIFStoreForPackage::ResetBuybackSlots()
{
    for ( int i = 0; i < BUYBACK_SLOTS; ++i )
    {
        m_apBuybackItems[i] = NULL;
        m_apBuybackSlots[i] = static_cast<CIFSlotWithHelp*>(m_resource.FindValueByKey(CONTROL_BUYBACK + i, true));
        m_apBuybackSlots[i]->SetSlotKind(SLOT_KIND_BUYBACK);
        m_apBuybackSlots[i]->m_bSlotEnabled = 1;    // 0x666810
        m_apBuybackSlots[i]->m_nSourceIndex = i;    // 0x6667D0
        m_apBuybackSlots[i]->SetSlotObject(NULL);
        m_apBuybackSlots[i]->SetPrimaryTextureName(LString(), 0, 0);
    }
}

// slot 10 (0x6D2C70)
char CIFStoreForPackage::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pPurchaseButton1 = m_resource.FindValueByKey(CONTROL_PURCHASE_1, true);
    m_pPurchaseButton2 = m_resource.FindValueByKey(CONTROL_PURCHASE_2, true);
    m_pPageSpin = static_cast<CIFSpinButtonCtrl*>(m_resource.FindValueByKey(CONTROL_PAGE_SPIN, true));

    // The tabs: 56 x 24 at y 38 from x 16, the text inset 4 / 4 / 7 / 4.
    m_apTabs = new CIFSelectableArea*[TAB_COUNT];
    for ( int i = 0; i < TAB_COUNT; ++i )
    {
        m_anTabIds[i] = -1;
        RECT rcTab = { 16 + 56 * i, 38, 56, 24 };
        m_apTabs[i] = static_cast<CIFSelectableArea*>(
            CGWnd::CreateWnd(this, &g_CIFSelectableAreaRuntimeClass, &rcTab, CONTROL_TAB + i, 0));
        RECT rcMargins = { 4, 4, 7, 4 };
        m_apTabs[i]->SetClientMargins(&rcMargins);
        m_apTabs[i]->SetFontHandle((int)m_fontContextHandle);
        m_apTabs[i]->SetLayoutValue1(1);
        m_apTabs[i]->SetLayoutValue2(1);
        m_apTabs[i]->SetStateTextures(LString(s_szTabOn), LString(s_szTabOff), LString());
    }
    m_apTabs[0]->SetSelected(1);

    for ( int nTab = 0; nTab < TAB_COUNT; ++nTab )
        for ( int nPage = 0; nPage < PAGES_PER_TAB; ++nPage )
            for ( int i = 0; i < SLOTS_PER_PAGE; ++i )
            {
                m_apPackages[nTab][nPage][i] = NULL;
                m_apGoods[nTab][nPage][i]    = NULL;
            }

    m_apPackageSlots = new CIFSlotWithHelpForPackage*[SLOTS_PER_PAGE];
    for ( int i = 0; i < SLOTS_PER_PAGE; ++i )
    {
        m_apPackageSlots[i] = static_cast<CIFSlotWithHelpForPackage*>(m_resource.FindValueByKey(CONTROL_PACKAGE + i, true));
        m_apPackageSlots[i]->SetParentWindowKind(SLOT_KIND_STORE);
        m_apPackageSlots[i]->SetSlotMode(1);
        m_apPackageSlots[i]->SetItemId(i);
        // The tables were just cleared: every slot starts empty.
        ShowPackageSlot(i, m_apPackages[0][0][i]);
    }

    ResetBuybackSlots();
    m_pPendingSellSlot = NULL;
    return 1;
}

// slot 23 (0x6D30F0)
int CIFStoreForPackage::SetVisible(unsigned char bVisible)
{
    if ( bVisible )
    {
        m_nCurTab  = 0;
        m_nCurPage = 0;
        m_apTabs[0]->SetSelected(1);
        for ( int i = 1; i < TAB_COUNT; ++i )
            m_apTabs[i]->SetSelected(0);
        m_pPageSpin->SetValue(0);
        m_pPageSpin->UpdateValueText();
        m_nCurPage = m_pPageSpin->GetValue();

        for ( int i = 0; i < SLOTS_PER_PAGE; ++i )
            ShowPackageSlot(i, m_apPackages[m_nCurTab][m_nCurPage][i]);

        for ( int i = 0; i < BUYBACK_SLOTS; ++i )
        {
            if ( CSOItem* pItem = m_apBuybackItems[i] )
            {
                m_apBuybackSlots[i]->SetSlotObject(pItem);
                m_apBuybackSlots[i]->SetPrimaryTextureName(pItem->GetRefObjData()->strAssocFileIcon, 0, 0);
            }
            else
            {
                m_apBuybackSlots[i]->SetSlotObject(NULL);
                m_apBuybackSlots[i]->SetPrimaryTextureName(LString(), 0, 0);
            }
        }
    }
    else
    {
        m_bSellCursor = FALSE;
        g_pCGInterface->SetCursor(-1);
    }
    return CIFWnd::SetVisible(bVisible);
}

// 0x6D3390
void CIFStoreForPackage::ClearStore()
{
    for ( int nTab = 0; nTab < TAB_COUNT; ++nTab )
        for ( int nPage = 0; nPage < PAGES_PER_TAB; ++nPage )
            for ( int i = 0; i < SLOTS_PER_PAGE; ++i )
            {
                m_apPackages[nTab][nPage][i] = NULL;
                m_apGoods[nTab][nPage][i]    = NULL;
            }
    for ( int i = 0; i < TAB_COUNT; ++i )
    {
        m_anTabIds[i] = -1;
        m_apTabs[i]->SetText(L" ");
    }
    for ( int i = 0; i < SLOTS_PER_PAGE; ++i )
        ShowPackageSlot(i, NULL);
    m_mapItemPrices.clear();
    m_pPendingSellSlot = NULL;
}

// 0x6D34D0
void CIFStoreForPackage::OnTabClicked()
{
    const int nSenderId = CGWnd::GetMessageSenderId();
    int nTab = 0;
    for ( ; nTab < TAB_COUNT; ++nTab )
    {
        if ( nSenderId == (int)m_apTabs[nTab]->GetWindowId() && m_anTabIds[nTab] != -1 )
            break;
    }
    if ( nTab >= TAB_COUNT )
        return;

    for ( int i = 0; i < TAB_COUNT; ++i )
        m_apTabs[i]->SetSelected(i == nTab);

    if ( nTab != m_nCurTab )
    {
        m_nCurTab  = nTab;
        m_nCurPage = 0;
        m_pPageSpin->SetValue(m_pPageSpin->GetMinimum());
        m_pPageSpin->UpdateValueText();
    }
    m_nCurPage = m_pPageSpin->GetValue();

    for ( int i = 0; i < SLOTS_PER_PAGE; ++i )
    {
        CSOPackageItem* pPackage = m_apPackages[m_nCurTab][m_nCurPage][i];
        ShowPackageSlot(i, pPackage && pPackage->GetPackage() ? pPackage : NULL);
    }
}

// 0x6D36C0
void CIFStoreForPackage::OnRepairAllClicked()
{
    CIFMainPopup* pPopup = g_pCGInterface->GetMainPopup();
    const int nCost = pPopup->GetEquipment()->SumEquipmentRepairCost()
                    + g_pCGInterface->GetMainPopup()->GetInventory()->SumRepairCost();
    if ( nCost )
    {
        // 0x77F0A0: the interface's message box manager.
        CIFMessageBox* pBox = g_pCGInterface->GetMessageBoxManager()->CreateMessageBox(
            this, CIFMessageBox::MSGBOX_REPAIR_ALL, 0, g_dwLocalPlayerGID, LWString(L""));
        if ( pBox )
            pBox->SetNumber(nCost);
    }
    else
    {
        g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(L"UIIT_MSG_STRGERR_THERE_IS_NO_ITEM_TO_REPAIR")->c_str());
    }
}

// 0x6D3790
void CIFStoreForPackage::OnPageChanged()
{
    m_nCurPage = m_pPageSpin->GetValue();
    for ( int i = 0; i < SLOTS_PER_PAGE; ++i )
        ShowPackageSlot(i, m_apPackages[m_nCurTab][m_nCurPage][i]);
}

// 0x6D4360
void CIFStoreForPackage::RefreshBuybackSlots()
{
    ResetBuybackSlots();

    // 0x78B710: a copy of the interface's buy-back list, read from the last sold item.
    LList<CSOItem*>::Type listItems = g_pCGInterface->m_listTransientItems;
    int nSlot   = 0;
    int nNumber = (int)listItems.size() - 1;
    for ( LList<CSOItem*>::Type::reverse_iterator it = listItems.rbegin(); it != listItems.rend();
          ++it, ++nSlot, --nNumber )
    {
        if ( nSlot < BUYBACK_SLOTS )
        {
            SBuybackItem* pEntry = static_cast<SBuybackItem*>(*it);   // the buy-back list holds SBuybackItem
            SetBuybackSlotItem(pEntry, pEntry->wQuantity, nSlot, nNumber, pEntry->dwParam1, pEntry->dwParam2);
        }
    }
}

// 0x6D4510
void CIFStoreForPackage::SetItemPrice(DWORD dwRefItemId, __int64 n64Price)
{
    LMap<DWORD, __int64>::Type::iterator it = m_mapItemPrices.find(dwRefItemId);
    if ( it == m_mapItemPrices.end() )
        m_mapItemPrices.insert(std::make_pair(dwRefItemId, n64Price));
    else
        it->second = n64Price;
}

// 0x6D45A0
__int64 CIFStoreForPackage::FindItemPrice(DWORD dwRefItemId)
{
    LMap<DWORD, __int64>::Type::iterator it = m_mapItemPrices.find(dwRefItemId);
    if ( it == m_mapItemPrices.end() )
        return -1;
    return it->second;
}

// 0x6D4600
__int64 CIFStoreForPackage::GetItemPrice(DWORD dwRefItemId)
{
    SItemRecord* pRecord = g_GlobalDataManager.GetItemData(dwRefItemId);
    if ( pRecord->IsTypeId_3_3_8() && FindItemPrice(dwRefItemId) >= 0 )
        return FindItemPrice(dwRefItemId);
    return (__int64)pRecord->qwSellPrice;
}

// 0x6D4670: the window itself is not used.
void CIFStoreForPackage::UpdateSellAllButtonForCos()
{
    if ( !HasInterfaceState(STATE_SPECIALTY_TRADE) && !HasInterfaceState(STATE_SPECIALTY_TRADE_2) )
        return;

    CIFWnd*   pCosWnd = g_pCGInterface->m_windows.FindValueByKey(WND_COS, true);
    SCOSInfo* pCos    = g_pLocalPlayer->GetCosDataMgr()->FindCosByType(COS_TYPE_TRADE);
    if ( !pCos )
        return;
    pCos->byField163D4 = 0;       // 0x99DDC0: the pet no longer trades at the store
    if ( pCosWnd && static_cast<CIFCOS*>(pCosWnd)->IsInventoryWindowVisible() )
        static_cast<CIFCOS*>(pCosWnd)->GetInventoryWnd()->UpdateSellAllButton(true);
}

// 0x6D4750
void CIFStoreForPackage::LoadStoreData(DWORD dwNpcId, int nTabGroupId, int /*nUnused*/)
{
    ClearStore();
    CRefShopGroupData* pGroup = g_GlobalDataManager.FindShopGroupByNpcId(dwNpcId);
    if ( !pGroup )
        return;
    m_wShopGroupId = pGroup->GetData()->wGroupID;

    int nTab = 0;
    int nMostPlaced = 0;    // the most packages of a tab so far (not reset per tab)
    LVector<CRefShopdata*>::Type* pShops = pGroup->GetShops();
    for ( LVector<CRefShopdata*>::Type::iterator itShop = pShops->begin(); itShop != pShops->end(); ++itShop )
    {
        LVector<CRefShopTabGroupData*>::Type* pTabGroups = (*itShop)->GetTabGroups();
        int nGroupIndex = 0;
        for ( LVector<CRefShopTabGroupData*>::Type::iterator itGroup = pTabGroups->begin();
              itGroup != pTabGroups->end(); ++itGroup, ++nGroupIndex )
        {
            SRefShopTabGroupData* pTabGroup = (*itGroup)->GetData();
            if ( pTabGroup->nID != nTabGroupId )
                continue;

            LVector<CRefShopTabData*>::Type& vecTabs = pTabGroup->vecTabs;
            for ( LVector<CRefShopTabData*>::Type::iterator itTab = vecTabs.begin(); itTab != vecTabs.end();
                  ++itTab, ++nTab )
            {
                SRefShopTabData* pTab = (*itTab)->GetData();
                m_anTabIds[nTab] = nTab + nGroupIndex * (int)vecTabs.size();
                m_apTabs[nTab]->SetVisible(1);
                m_apTabs[nTab]->SetText(g_TextStringManager.GetText(pTab->strNameStrID)->c_str());

                int nPlaced = 0;
                LVector<CSOPackageItem*>::Type& vecGoods = pTab->vecGoods;
                for ( int nGoods = 0; nGoods < (int)vecGoods.size(); ++nGoods )
                {
                    CSOPackageItem* pPackage = vecGoods[nGoods];
                    if ( !pPackage || pPackage->GetItems()->empty() )
                        continue;

                    CSOItem* pFirst = pPackage->GetItems()->front();
                    if ( m_bCosTradeMode )
                        m_bHasTradeGoods = IsTradeGoods(pFirst->GetRefObjData());
                    else if ( IsTradeGoods(pFirst->GetRefObjData()) )
                        continue;   // trade goods only in a selling store

                    SetShopItem(nTab, nPlaced / SLOTS_PER_PAGE, nPlaced % SLOTS_PER_PAGE, pPackage);
                    SetGoodsSlot(nTab, nGoods / SLOTS_PER_PAGE, nGoods % SLOTS_PER_PAGE, pPackage);
                    if ( pFirst->GetRefObjData()->IsTypeId_3_3_8() )
                        m_mapItemPrices.insert(std::make_pair(pFirst->GetRefItemId(),
                                                              (__int64)pFirst->GetRefObjData()->qwSellPrice));
                    ++nPlaced;
                    if ( nMostPlaced < nPlaced )
                        nMostPlaced = nPlaced;
                }
                if ( nMostPlaced )
                    m_pPageSpin->SetMaximum((nMostPlaced - 1) / SLOTS_PER_PAGE);
            }
        }
    }
    for ( ; nTab < TAB_COUNT; ++nTab )
        m_apTabs[nTab]->SetVisible(0);
    RefreshBuybackSlots();
}

// slot 28 (0x6D4D10): the target and the depth are not used.
char CIFStoreForPackage::DefaultReject(CGWnd* pSource, INT_PTR /*arg2*/, int /*nDepth*/)
{
    CIFSlotWithHelp* pSlot = static_cast<CIFSlotWithHelp*>(pSource);

    if ( pSlot->GetSlotKind() == SLOT_KIND_INVENTORY && !HasInterfaceState(STATE_SPECIALTY_TRADE) )
    {
        // Sell an inventory item.
        CSOItem* pItem = pSlot->GetSlotObject();
        if ( !pItem )
            return 1;
        SItemRecord* pRecord = pItem->GetRefObjData();
        if ( !pItem->GetRefObjData() )
        {
            ShowSysMsg(SYSMSG_CHANNEL_ITEM, SYSMSG_CANNOT_SELL);
            pSlot->SetAlpha(255);
            return 1;
        }
        if ( STypeID(pRecord->wTypeBits).IsTypeId_3_2_3_1() && pItem->m_dwGoldAmount != 0 && pItem->m_dwGoldAmount != (DWORD)-1 )
        {
            ShowSysMsg(SYSMSG_CHANNEL_ITEM, SYSMSG_COS_HAS_GOLD);
            pSlot->SetAlpha(255);
            return 1;
        }

        // 0x67B3D0 on the special item set: a rented or special item cannot be bought back.
        const DWORD dwRentFlags = pItem->GetRentInfo()->GetFlags();
        const DWORD dwRefItemId = pItem->GetRefItemId();
        SpecialItemIdSet& setSpecial = GetSpecialItemSet();
        if ( dwRentFlags || setSpecial.find(dwRefItemId) != setSpecial.end() )
        {
            CIFMessageBox* pBox = g_pCGInterface->CreateSimpleMsgBox(
                g_pCGInterface, LWString(L""), LWString(L"UIIT_STT_CONFIRM_BOX"), 1, NULL);
            if ( !pBox )
                return 1;
            wchar_t szText[256];
            swprintf_s(szText, 256, g_TextStringManager.GetText(L"UIIT_MSG_CANNOT_BUYBACK_ITEM_SELL")->c_str(),
                       g_TextStringManager.GetText(pItem->GetRefObjData()->strNameStrID)->c_str());
            pBox->SetMessageText(LWString(szText), (DWORD)-1, 1);
            m_pPendingSellSlot = pSource;
            pBox->SetParam("simple_msgbox_type", SIMPLE_MSGBOX_SELL_NO_BUYBACK);
            pBox->SetParam("is_quick_sell", 0);
            pBox->AddToTopLevelList();
        }
        else
        {
            g_pCGInterface->GetMainPopup()->GetInventory()->OpenSellDialog(pSlot, pSlot->GetSlotKind());
        }
        return 1;
    }

    if ( pSlot->GetSlotKind() == SLOT_KIND_COS )
    {
        if ( HasInterfaceState(STATE_SPECIALTY_TRADE) )
        {
            CIFWnd* pCosWnd = g_pCGInterface->m_windows.FindValueByKey(WND_COS, true);
            DWORD dwCosId;
            dwCosId = *static_cast<CIFCOS*>(pCosWnd)->GetCosId(&dwCosId);
            // The COS is not checked for NULL.
            if ( g_pLocalPlayer->GetCosDataMgr()->FindCos(dwCosId)->byType == COS_TYPE_TRADE )
            {
                if ( pCosWnd && static_cast<CIFCOS*>(pCosWnd)->IsInventoryWindowVisible() )
                    static_cast<CIFCOS*>(pCosWnd)->GetInventoryWnd()->OpenSellItemDialog(pSlot, pSlot->GetSlotKind());
                return 1;
            }
        }
        const LWString strKey(L"UIIT_MSG_COSPETERR_CANT_TRADE_SHOP");
        g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(strKey)->c_str());
        g_pCGInterface->ShowNotificationIfNonEmpty(g_TextStringManager.GetText(strKey));
        return 1;
    }

    if ( pSlot->GetSlotKind() == SLOT_KIND_INVENTORY )
    {
        // An inventory item during the specialty trade.
        ShowSysMsg(SYSMSG_CHANNEL_ITEM, SYSMSG_CANNOT_SELL);
        return 1;
    }
    if ( pSlot->GetSlotKind() == SLOT_KIND_EQUIPMENT || pSlot->GetSlotKind() == SLOT_KIND_AVATAR )
    {
        ShowSysMsg(SYSMSG_CHANNEL_ITEM, SYSMSG_CANNOT_SELL_WORN);
        return 1;
    }
    if ( pSlot->GetSlotKind() != SLOT_KIND_PET_SUMMON )
    {
        pSlot->SetAlpha(255);
        return 1;
    }

    // Sell the summoned pet.
    CCOSDataMgr* pCosMgr = g_pLocalPlayer->GetCosDataMgr();
    SCOSInfo* pCos = pCosMgr->FindCos(pCosMgr->m_dwCurrentCosId);   // 0x99DE40
    if ( !HasInterfaceState(STATE_PET_SALE) )
    {
        ShowSysMsg(SYSMSG_CHANNEL_ITEM, SYSMSG_PET_SALE_OFF);
        pSlot->SetAlpha(255);
        return 1;
    }
    if ( g_pLocalPlayer->m_bMovementFrozen == 1 )
    {
        ShowSysMsg(SYSMSG_CHANNEL_PET, SYSMSG_PET_RIDING);
        pSlot->SetAlpha(255);
        return 1;
    }
    if ( pCos )
    {
        if ( !pCos->IsInventoryEmpty() )
        {
            ShowSysMsg(SYSMSG_CHANNEL_PET, SYSMSG_PET_NOT_EMPTY);
            pSlot->SetAlpha(255);
            return 1;
        }
        CIFWnd* pStatus = static_cast<CIFCOSManager*>(g_pCGInterface->m_windows.FindValueByKey(WND_COS_MANAGER, true))->FindCOSWindowByCOSId(pCos->dwCosId);
        if ( !pStatus )
            return 1;
        SCharacterRecord* pChar = g_GlobalDataManager.GetCharacterData(pCos->dwRefId);
        if ( pChar && pChar->byCanSell )
        {
            static_cast<CIFCOSStatus*>(pStatus)->ShowPetDetails();
            return 1;
        }
    }
    ShowSysMsg(SYSMSG_CHANNEL_PET, SYSMSG_PET_CANNOT_SELL);
    pSlot->SetAlpha(255);
    return 1;
}
