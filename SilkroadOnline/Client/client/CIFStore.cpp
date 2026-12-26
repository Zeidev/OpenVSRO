#include "CIFStore.h"
#include "CIFCOSManager.h"
#include "CIFCOSStatus.h"
#include "CIFMainPopup.h"
#include "CIFEquipment.h"
#include "CIFInventory.h"
#include "CIFCOS.h"
#include "CIFSelectableArea.h"
#include "CIFSlotWithHelp.h"
#include "CIFSpinButtonCtrl.h"
#include "CIFMessageBox.h"                      // SetNumber, MSGBOX_REPAIR_ALL
#include "CIFCOSInventory.h"                    // OpenSellItemDialog
#include "CGInterface.h"                        // g_pCGInterface
#include "CMessageBoxManager.h"                 // CreateMessageBox
#include "CICPlayer.h"                          // g_pLocalPlayer, g_dwLocalPlayerGID, GetCosDataMgr
#include "CCOSDataMgr.h"                        // FindCos, SCOSInfo
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "CGame.h"                              // g_Game.m_settings
#include "Data/CCharacterData.h"                // SCharacterRecord
#include "Data/CItemData.h"                     // SItemRecord
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEAD90 (registered at 0xD6CFB0): "CIFStore", sizeof 0x1BB30, base CIFMainFrame.
SGWndRuntimeClass g_CIFStoreRuntimeClass("CIFStore", CIFStore::CreateObject, CIFStore::DestroyObject,
                                         &g_CIFMainFrameRuntimeClass, sizeof(CIFStore), 0);

// 0xDA8B78: the CIFStore message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFStore, CIFMainFrame)
    MSGMAP_ENTRY(0x1, 0x0, 200, 200, MSGSIG_V, CIFStore::OnTabClicked)       // 0x6CF9E0
    MSGMAP_ENTRY(0x1, 0x0, 11, 11, MSGSIG_V, CIFStore::OnSellClicked)        // 0x6CEA60
    MSGMAP_ENTRY(0x1, 0x0, 12, 12, MSGSIG_V, CIFStore::OnRepairAllClicked)   // 0x6CFC00
    MSGMAP_ENTRY(0x1, 0x0, 14, 14, MSGSIG_V, CIFStore::OnPageChanged)        // 0x6CFCD0
END_MSGMAP()

// --- unported callees ---

namespace
{
    const char* const s_szLayout      = "resinfo\\ifstore.txt";
    const char* const s_szTabOff      = "interface\\ifcommon\\com_short_tab_off.ddj";
    const char* const s_szTabOn       = "interface\\ifcommon\\com_short_tab_on.ddj";

    // The slot kinds of a dropped item (CIFSlotWithHelp::m_dwSlotKind) and the store's slots.
    const DWORD SLOT_KIND_STORE       = 15;
    const DWORD SLOT_KIND_PET_SUMMON  = 39;
    const DWORD SLOT_KIND_BUYBACK     = 69;
    const DWORD SLOT_KIND_INVENTORY   = 70;
    const DWORD SLOT_KIND_EQUIPMENT   = 71;
    const DWORD SLOT_KIND_COS         = 122;

    // The interface windows (m_windows control ids).
    const int WND_COS_MANAGER = 39;      // CIFCOSManager (0x799360)
    const int WND_COS         = 120;     // CIFCOS (0x799350)

    // The interface states (CGInterface::m_set4FC): pets may be sold; the specialty trade is on.
    const BYTE STATE_PET_SALE        = 11;
    const BYTE STATE_SPECIALTY_TRADE = 12;

    const int CURSOR_SELL = 150;         // CGInterface::SetCursor

    // System messages (CGInterface::ShowSystemMessage text ids), their channels and colour.
    const int   SYSMSG_CANNOT_SELL        = 6203;
    const int   SYSMSG_CANNOT_SELL_WORN   = 6207;
    const int   SYSMSG_PET_SALE_OFF       = 6213;
    const int   SYSMSG_PET_RIDING         = 17417;
    const int   SYSMSG_PET_CANNOT_SELL    = 17418;
    const int   SYSMSG_PET_NOT_EMPTY      = 17419;
    const int   SYSMSG_CHANNEL_ITEM       = 1;
    const int   SYSMSG_CHANNEL_PET        = 12;
    const DWORD SYSMSG_COLOR              = 0xFFDBC99B;

    // The objects of the transient (buy-back) list are larger than a CSOItem: the item followed by its
    // stack count and two values (AddTransientEffect 0x78D900 allocates 0x1E0).
    struct SBuybackItemView
    {
        CSOItem item;            // +0x000
        WORD    wQuantity;       // +0x1D0
        WORD    wReserved1D2;
        DWORD   dwReserved1D4;
        DWORD   dwParam1;        // +0x1D8
        DWORD   dwParam2;        // +0x1DC
    };
    C_ASSERT(sizeof(SBuybackItemView) == 0x1E0);

    bool HasInterfaceState(BYTE byState)
    {
        // 0x676390 inlined: the interface state set holds byState.
        return g_pCGInterface->m_set4FC.find(byState) != g_pCGInterface->m_set4FC.end();
    }

    void ShowSysMsg(int nChannel, int nTextId)
    {
        g_pCGInterface->ShowSystemMessage(nChannel, nTextId, SYSMSG_COLOR, 0, 1);
    }

    // Items of TypeID 3 / 1 / 7 / 5 are not listed by a tab click while the settings byte +0x12B is 0.
    bool IsHiddenByTabClick(const SItemRecord* pRecord)
    {
        return !pRecord->Bionic() && pRecord->GetTID1() == 3 && pRecord->GetTID2() == 1
            && pRecord->GetTID3() == 7 && pRecord->GetTID4() == 5 && !g_Game.m_settings.bShardSelected;
    }
}

// 0x6D1E70
CIFStore::CIFStore()   // : CIFMainFrame() (0x816F20)
    : m_bSellCursor(FALSE),
      m_dwReserved7D0(0),
      m_pPurchaseButton1(NULL),
      m_pPurchaseButton2(NULL),
      m_pPageSpin(NULL),
      m_apTabs(NULL),
      m_nCurTab(0),
      m_nCurPage(0),
      m_byReserved7F0(1),
      m_byReserved7F1(0)
{
    // The item slot array, the tab ids and the buy-back slots are set by OnCreate.
}

// 0x6D1D50 (scalar deleting 0x6D1F60, CTextBoard thunk 0x6D1E50): the goods and the price map free
// themselves; then ~CIFMainFrame (0x816F60).
CIFStore::~CIFStore()
{
    if ( m_apTabs )
    {
        delete[] m_apTabs;      // the original frees the operator-new block with free()
        m_apTabs = NULL;
    }
    if ( m_apItemSlots )
    {
        delete[] m_apItemSlots;
        m_apItemSlots = NULL;
    }
}

// 0x6D1F80
CIFStore* CIFStore::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFStore));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFStore();
}

// 0x6CE9D0
void CIFStore::DestroyObject(CIFStore* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFStore();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6D1E40)
void* CIFStore::GetClassMetadataAddress()
{
    return &g_CIFStoreRuntimeClass;
}

// slot 1 (0x6D1E60): the dword at record+0x0C (0xEEAD9C).
INT_PTR CIFStore::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFStoreRuntimeClass.pParent;
}

// slot 3 (0x6CEA00)
void* CIFStore::GetSharedDispatchMetadata()
{
    return &g_CIFStoreMessageMap;
}

// slot 4 (0x6CEA10)
int CIFStore::ReturnMinusOneForArgument(void* pId)
{
    const int nId = (int)(INT_PTR)pId;
    for ( int i = 0; i < TAB_COUNT; ++i )
    {
        if ( nId == CONTROL_TAB + i )
            return CONTROL_TAB;
    }
    return -1;
}

// slot 12 (0x6CEAB0)
void CIFStore::UpdateChildrenAndOrder()
{
    CIFWnd::UpdateChildrenAndOrder();
}

// slot 13 (0x6CEA40)
int CIFStore::DispatchEnabledPhases()
{
    CIFFrame::DispatchEnabledPhases();
    return HasStyle(0x20);
}

// slot 17 (0x6CEAA0)
char CIFStore::DispatchInputTree(MSG* /*pMsg*/)
{
    return 1;
}

// 0x6CEA60
void CIFStore::OnSellClicked()
{
    if ( g_pCGInterface->m_nCursorOverride >= 0 )
    {
        g_pCGInterface->SetCursor(-1);
        return;
    }
    m_bSellCursor = TRUE;
    g_pCGInterface->SetCursor(CURSOR_SELL);
}

// 0x6CF4F0
void CIFStore::SetBuybackItem(CSOItem* pItem, WORD wQuantity, int nSlot, int nNumber,
                              DWORD /*dwParam1*/, DWORD /*dwParam2*/)
{
    m_apBuybackItems[nSlot] = pItem;
    CIFSlotWithHelp* pSlot = m_apBuybackSlots[nSlot];
    pSlot->SetPrimaryTextureName(pItem->GetRefObjData()->strAssocFileIcon, 0, 0);
    pSlot->SetSlotObject(pItem);
    pSlot->m_nSlotIndex = nNumber;        // 0x666780
    pSlot->m_wOverlapCount = wQuantity;   // 0x666760
}

void CIFStore::ShowItemSlot(int nIndex, CSOItem* pItem)
{
    CIFSlotWithHelp* pSlot = m_apItemSlots[nIndex];
    if ( pItem )
    {
        pSlot->SetSlotObject(pItem);
        pSlot->SetPrimaryTextureName(pItem->GetRefObjData()->strAssocFileIcon, 0, 0);
    }
    else
    {
        pSlot->SetSlotObject(NULL);
        pSlot->SetPrimaryTextureName(LString(), 0, 0);
    }
}

void CIFStore::ShowCurrentPage()
{
    for ( int i = 0; i < SLOTS_PER_PAGE; ++i )
    {
        CSOItem& item = ItemAt(m_nCurTab, m_nCurPage, i);
        ShowItemSlot(i, item.m_bValid ? &item : NULL);
    }
}

// slot 10 (0x6CF5A0)
char CIFStore::OnCreate(int nParam)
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
                ItemAt(nTab, nPage, i).m_bValid = 0;
                ItemAt(nTab, nPage, i).SetState24(0);
            }

    m_apItemSlots = new CIFSlotWithHelp*[SLOTS_PER_PAGE];
    for ( int i = 0; i < SLOTS_PER_PAGE; ++i )
    {
        m_apItemSlots[i] = static_cast<CIFSlotWithHelp*>(m_resource.FindValueByKey(CONTROL_ITEM + i, true));
        m_apItemSlots[i]->SetSlotKind(SLOT_KIND_STORE);
        m_apItemSlots[i]->m_bSlotEnabled = 1;    // 0x666810
        m_apItemSlots[i]->m_nSourceIndex = i;    // 0x6667D0
        // The goods were just cleared: every slot starts empty.
        CSOItem& item = ItemAt(0, 0, i);
        ShowItemSlot(i, item.m_bValid ? &item : NULL);
    }

    for ( int i = 0; i < BUYBACK_SLOTS; ++i )
    {
        m_apBuybackItems[i] = NULL;
        m_apBuybackSlots[i] = static_cast<CIFSlotWithHelp*>(m_resource.FindValueByKey(CONTROL_BUYBACK + i, true));
        m_apBuybackSlots[i]->SetSlotKind(SLOT_KIND_BUYBACK);
        m_apBuybackSlots[i]->m_bSlotEnabled = 1;
        m_apBuybackSlots[i]->m_nSourceIndex = i;
        m_apBuybackSlots[i]->SetSlotObject(NULL);
        m_apBuybackSlots[i]->SetPrimaryTextureName(LString(), 0, 0);
    }
    return 1;
}

// 0x6CF9E0
void CIFStore::OnTabClicked()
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
        CSOItem& item = ItemAt(m_nCurTab, m_nCurPage, i);
        const bool bShow = item.m_bValid && !IsHiddenByTabClick(item.GetRefObjData());
        ShowItemSlot(i, bShow ? &item : NULL);
    }
}

// 0x6CFC00
void CIFStore::OnRepairAllClicked()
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

// 0x6CFCD0
void CIFStore::OnPageChanged()
{
    m_nCurPage = m_pPageSpin->GetValue();
    ShowCurrentPage();
}

// 0x6CFDF0
void CIFStore::ClearStore()
{
    for ( int nTab = 0; nTab < TAB_COUNT; ++nTab )
    {
        m_anTabIds[nTab] = -1;
        m_apTabs[nTab]->SetText(L" ");
        for ( int nPage = 0; nPage < PAGES_PER_TAB; ++nPage )
            for ( int i = 0; i < SLOTS_PER_PAGE; ++i )
            {
                ItemAt(nTab, nPage, i).m_bValid = 0;
                ItemAt(nTab, nPage, i).SetState24(0);
            }
    }
    for ( int i = 0; i < SLOTS_PER_PAGE; ++i )
        ShowItemSlot(i, NULL);
    m_mapItemPrices.clear();
}

// slot 23 (0x6CFF20)
int CIFStore::SetVisible(unsigned char bVisible)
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

        ShowCurrentPage();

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

// slot 28 (0x6D1400): the target and the depth are not used.
char CIFStore::DefaultReject(CGWnd* pSource, INT_PTR /*arg2*/, int /*nDepth*/)
{
    CIFSlotWithHelp* pSlot = static_cast<CIFSlotWithHelp*>(pSource);

    if ( pSlot->GetSlotKind() == SLOT_KIND_INVENTORY && !HasInterfaceState(STATE_SPECIALTY_TRADE) )
    {
        g_pCGInterface->GetMainPopup()->GetInventory()->OpenSellDialog(pSlot, pSlot->GetSlotKind());
        return 1;
    }
    if ( pSlot->GetSlotKind() == SLOT_KIND_COS && HasInterfaceState(STATE_SPECIALTY_TRADE) )
    {
        CIFWnd* pCosWnd = g_pCGInterface->m_windows.FindValueByKey(WND_COS, true);
        if ( pCosWnd && static_cast<CIFCOS*>(pCosWnd)->IsInventoryWindowVisible() )
            static_cast<CIFCOS*>(pCosWnd)->GetInventoryWnd()->OpenSellItemDialog(pSlot, pSlot->GetSlotKind());
        return 1;
    }
    if ( pSlot->GetSlotKind() == SLOT_KIND_INVENTORY )
    {
        // An inventory item during the specialty trade.
        ShowSysMsg(SYSMSG_CHANNEL_ITEM, SYSMSG_CANNOT_SELL);
        return 1;
    }
    if ( pSlot->GetSlotKind() == SLOT_KIND_COS )
    {
        const LWString strKey(L"UIIT_MSG_COSPETERR_CANT_TRADE_SHOP");
        g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(strKey)->c_str());
        g_pCGInterface->ShowNotificationIfNonEmpty(g_TextStringManager.GetText(strKey));
        return 1;
    }
    if ( pSlot->GetSlotKind() == SLOT_KIND_EQUIPMENT )
    {
        ShowSysMsg(SYSMSG_CHANNEL_ITEM, SYSMSG_CANNOT_SELL_WORN);
        return 1;
    }

    if ( pSlot->GetSlotKind() == SLOT_KIND_PET_SUMMON )
    {
        // Sell the summoned pet.
        CCOSDataMgr* pCosMgr = g_pLocalPlayer->GetCosDataMgr();
        SCOSInfo* pCos = pCosMgr->FindCos(pCosMgr->m_dwCurrentCosId);   // 0x99DE40
        if ( !HasInterfaceState(STATE_PET_SALE) )
            ShowSysMsg(SYSMSG_CHANNEL_ITEM, SYSMSG_PET_SALE_OFF);
        else if ( g_pLocalPlayer->m_bMovementFrozen == 1 )
            ShowSysMsg(SYSMSG_CHANNEL_PET, SYSMSG_PET_RIDING);
        else if ( pCos && !pCos->IsInventoryEmpty() )
            ShowSysMsg(SYSMSG_CHANNEL_PET, SYSMSG_PET_NOT_EMPTY);
        else
        {
            if ( pCos )
            {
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
        }
    }
    pSlot->SetAlpha(255);
    return 1;
}

// 0x6D18B0
__int64 CIFStore::FindItemPrice(DWORD dwRefItemId)
{
    LMap<DWORD, __int64>::Type::iterator it = m_mapItemPrices.find(dwRefItemId);
    if ( it == m_mapItemPrices.end() )
        return -1;
    return it->second;
}

// 0x6D1970
void CIFStore::RefreshBuybackItems()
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

    // 0x78B710: a copy of the interface's buy-back list, read from the last sold item.
    LList<CSOItem*>::Type listItems = g_pCGInterface->m_listTransientItems;
    int nSlot   = 0;
    int nNumber = (int)listItems.size() - 1;
    for ( LList<CSOItem*>::Type::reverse_iterator it = listItems.rbegin(); it != listItems.rend();
          ++it, ++nSlot, --nNumber )
    {
        if ( nSlot < BUYBACK_SLOTS )
        {
            SBuybackItemView* pEntry = reinterpret_cast<SBuybackItemView*>(*it);
            SetBuybackItem(&pEntry->item, pEntry->wQuantity, nSlot, nNumber, pEntry->dwParam1, pEntry->dwParam2);
        }
    }
}

// 0x6D1FF0: the item's id is set again from the source and the item goes to an empty function.
void CIFStore::SetItem(int nTab, int nPage, int nIndex, const CSOItem* pItem)
{
    CSOItem& item = ItemAt(nTab, nPage, nIndex);
    item = *pItem;                              // 0x579DA0
    item.m_bValid = 1;
    item.SetRefItemId(pItem->GetRefItemId());
    if ( nTab == m_nCurTab && nPage == m_nCurPage )
    {
        CIFSlotWithHelp* pSlot = m_apItemSlots[nIndex];
        pSlot->SetPrimaryTextureName(item.GetRefObjData()->strAssocFileIcon, 0, 0);
        pSlot->SetSlotObject(&item);
    }
}
