#include "CIFInventory.h"
#include "CIFItemMallTrunk.h"
#include "CIFDraggedStatic.h"
#include "CIFMainPopup.h"
#include "CIFEquipment.h"
#include "CIFSlotWithHelp.h"
#include "CIFSlotWithHelpForPackage.h"
#include "CIFSelectableArea.h"
#include "CIFStatic.h"
#include "CIFEdit.h"
#include "CIFMessageBox.h"                      // the item dialog, g_CIFMessageBoxRuntimeClass
#include "CIFStoreForPackage.h"                 // the specialty store (window 15)
#include "CIFItemMall.h"                        // the item mall (window 50), its trunk
#include "CIFItemMallInventory.h"               // the trunk's inventory pane
#include "CIFStall.h"                           // the stall (window 33)
#include "CIFGhaCha.h"                          // the gacha window (140)
#include "CIFStallSlot.h"
#include "CIFCOS.h"                             // the COS window (120)
#include "CIFCOSInventory.h"
#include "CIFStorageRoom.h"                     // the storage windows (19 / 145)
#include "CIF_NPCWindow.h"                      // the NPC window (30) and its talk panel
#include "CIF_NPCTalk.h"
#include "CNIFSocketWnd.h"                      // the alchemy window's socket pane
#include "CNIFEnchantWnd.h"                     // the alchemy window (NIF 168)
#include "CNIFAlchemyWnd.h"                     // its alchemy pane
#include "CGInterface.h"                        // g_pCGInterface
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CSOItem.h"
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "Data/CItemData.h"                     // SItemRecord, SItemReferenceEntry
#include "TypeID.h"                             // STypeID
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CNInterfaceResource.h"                // g_NInterfaceResource.GetInterface
#include "CGFXMainFrame.h"                      // g_pMainFrame->GetFontHandle
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "SGWndRuntimeClass.h"
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEA7C8 (registered at 0xD6C6C0): "CIFInventory", sizeof 0x3F0, base CIFWnd.
SGWndRuntimeClass g_CIFInventoryRuntimeClass("CIFInventory", CIFInventory::CreateObject,
                                             CIFInventory::DestroyObject, &g_CIFWndRuntimeClass,
                                             sizeof(CIFInventory), 0);

// 0xDA7650: the CIFInventory message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFInventory, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 80, 80, MSGSIG_V, CIFInventory::OnTabClicked)                           // 0x6B45B0
    MSGMAP_ENTRY(0x1, 0x0, 11, 11, MSGSIG_V, CIFInventory::OnGoldButtonClicked)                    // 0x6B2E10
    MSGMAP_ENTRY(0x8074, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFInventory::OnItemDialogResult)      // 0x6B4610
    MSGMAP_ENTRY(0x8076, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFInventory::OnSplitStackConfirmed)   // 0x6B62D0
END_MSGMAP()


// --- unported callees ---
class CIFMainPopup;
class CNIFWnd;

#include "TextUtil.h"   // FormatInt / FormatInt64Grouped / WStringLessNoCase
#include "CIFGrantMagicAttributeWnd.h"
// 0x5D3DF0 (CNIFOpenMarketBalanceWnd.cpp): the colour of a gold amount (by its size).
extern DWORD GetGoldAmountColor(__int64 n64Gold);

namespace
{
    const char* const s_szLayout       = "resinfo\\ifinventory.txt";
    const char* const s_szSourceFile   = "D:\\vss-od\\Silkroad\\Client\\client\\IFInventory.cpp";
    const char* const s_szBlockedSlot  = "interface\\pet\\pt_block.ddj";
    const char* const s_szGoldIcon     = "icon\\mini_gold_icon.ddj";
    const char* const s_szTabOff       = "interface\\ifcommon\\com_tab_off.ddj";
    const char* const s_szTabOn        = "interface\\ifcommon\\com_tab_on.ddj";
    const char* const s_szShortTabOff  = "interface\\ifcommon\\com_short_tab_off.ddj";
    const char* const s_szShortTabOn   = "interface\\ifcommon\\com_short_tab_on.ddj";

    // The item dialog's parameters (CIFMessageBox::SetParam).
    const char* const s_szDraggedTab       = "DraggedTab";
    const char* const s_szDraggedPage      = "DraggedPage";
    const char* const s_szDraggedItemIndex = "DraggedItemIndex";
    const char* const s_szDroppedItemIndex = "DroppedItemIndex";
    const char* const s_szStorageRoomPage  = "StorageRoomPage";
    const char* const s_szReStoreIndex     = "ReStoreIndex";

    // The item areas of the move request (CGInterface::SendItemMovePacket) and the slot kinds.
    const int AREA_NONE           = 0;
    const int AREA_NPC_SHOP       = 15;
    const int AREA_STORAGE        = 19;
    const int AREA_EXCHANGE       = 26;
    const int AREA_STALL          = 33;
    const int AREA_SOLD_ITEMS     = 69;    // the store's buy-back slots
    const int AREA_INVENTORY      = 70;
    const int AREA_EQUIPMENT      = 71;
    const int AREA_AVATAR         = 78;
    const int AREA_UNITY_STORAGE  = 82;
    const int AREA_COS            = 122;
    const int AREA_GUILD_STORAGE  = 145;
    const int AREA_GRANT_MAGIC    = 156;
    const int AREA_ALCHEMY        = 168;

    // The interface windows (CGInterface::m_windows control ids).
    const int WND_SPECIALTY_STORE = 15;
    const int WND_STORAGE         = 19;
    const int WND_EXCHANGE        = 26;
    const int WND_STALL           = 33;
    const int WND_ITEM_MALL       = 50;
    const int WND_COS             = 120;
    const int WND_GHACHA          = 140;
    const int WND_GUILD_STORAGE   = 145;
    const int WND_GRANT_MAGIC     = 156;
    const int NIF_ALCHEMY         = 168;

    // The interface state (CGInterface::m_set4FC) of the specialty trade.
    const BYTE STATE_SPECIALTY_TRADE = 12;
    // The forced cursor (CGInterface::m_nCursorOverride) that keeps the selected slot.
    const int  CURSOR_KEEP_SELECTION = 166;

    // The stall requests (g_InterfaceNetSender.SendStallUpdate types) and the flags sent with them.
    const BYTE STALL_ADD_ITEM        = 2;
    const BYTE STALL_REMOVE_ROW      = 3;
    const WORD STALL_FLAG_ADD_NETWORK    = 2;
    const WORD STALL_FLAG_REMOVE_NETWORK = 5;

    // The store page geometry of an item dragged from a store (tab, page of 30 slots, slot).
    const int STORE_SLOTS_PER_PAGE = 30;
    const int STORE_PAGES_PER_TAB  = 8;
    // A storage page holds 30 slots too.
    const int STORAGE_SLOTS_PER_PAGE = 30;

    // The gold limits of the gold dialogs.
    const __int64 GOLD_DROP_MAX     = 100000000;
    const __int64 GOLD_TRANSFER_MAX = 1000000000;
    // The highest stall price.
    const __int64 STALL_PRICE_MAX   = 9999999999LL;

    // CIFEdit styles of the dialog edits.
    const DWORD EDIT_NUMERIC_KEYS     = CIFEdit::EDIT_STYLE_NUMERIC | CIFEdit::EDIT_STYLE_NOTIFY_KEYS;
    const DWORD EDIT_NUMERIC_READONLY = CIFEdit::EDIT_STYLE_NUMERIC | CIFEdit::EDIT_STYLE_NOTIFY_KEYS
                                      | CIFEdit::EDIT_STYLE_NO_INPUT;

    // System messages (text ids of CGInterface::ShowSystemMessage) and their colour.
    const int   SYSMSG_CANNOT_STORE_IN_COS = 6203;
    const DWORD SYSMSG_COLOR               = 0xFFDBC99B;

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    // The item's name (the text of its name key).
    const wchar_t* ItemName(SItemRecord* pRecord)
    {
        return g_TextStringManager.GetText(pRecord->strNameStrID)->c_str();
    }

    CIFWnd* InterfaceWindow(int nId)
    {
        return g_pCGInterface->m_windows.FindValueByKey(nId, true);
    }

    // The inventory through the main popup (the original asks the popup, not this window).
    CIFInventory* MainInventory()
    {
        return g_pCGInterface->GetMainPopup()->GetInventory();
    }

    // 0x799610 (inlined): the item mall's trunk (child 102) while the item mall (50) exists.
    CIFWnd* ItemMallTrunk()
    {
        if ( !InterfaceWindow(WND_ITEM_MALL) )
            return NULL;
        return static_cast<CIFItemMall*>(InterfaceWindow(WND_ITEM_MALL))->GetTrunk();
    }

    bool IsSpecialtyTradeOn()
    {
        // 0x676390 inlined: the interface state set holds STATE_SPECIALTY_TRADE.
        return g_pCGInterface->m_set4FC.find(STATE_SPECIALTY_TRADE) != g_pCGInterface->m_set4FC.end();
    }

    // A pet summon scroll with Param6 bit 1 counts as one item (its stack count is not divided).
    bool IsSingleUnitScroll(SItemRecord* pRecord)
    {
        return pRecord->IsTypeId_3_3_13_15() && (pRecord->adwParamType[5] & 2) != 0;
    }

    // The stack count the dialogs offer: 1 for a single-unit scroll.
    int OfferedCount(SItemRecord* pRecord, CSOItem* pItem)
    {
        return IsSingleUnitScroll(pRecord) ? 1 : (int)pItem->GetOverlapCount();
    }

    // The quantity a confirmed dialog moves: a single-unit scroll moves its whole stack.
    int MovedQuantity(CSOItem* pItem, __int64 nTyped)
    {
        SItemRecord* pRecord = pItem->GetRefObjData();
        if ( pRecord && IsSingleUnitScroll(pRecord) )
            return (int)pItem->GetOverlapCount();
        return (int)nTyped;
    }

    // Not in the original (fix): the original withdraw modes (0x6B4610) test the inventory item at the storage slot
    // index for the single-unit count; the storage item of that kind, page and slot is used.
    void WithdrawStorageItem(CGInterface* pInterface, int nStorage, int nPage, int nSlot,
                             int nTargetSlot, __int64 nTyped)
    {
        // The window id of a storage is its slot kind (19 / 145). As in the original the move is sent
        // with no range or validity test; only the item the single-unit count reads changes.
        CIFStorageRoom* pStorage = static_cast<CIFStorageRoom*>(InterfaceWindow(nStorage));
        pInterface->SendItemMovePacket(nStorage, nSlot + STORAGE_SLOTS_PER_PAGE * nPage, AREA_INVENTORY,
                                       nTargetSlot, MovedQuantity(pStorage->GetItem(nPage, nSlot), nTyped), 0);
    }

    // An empty slot picture (or pszTexture).
    void SetSlotTexture(CIFWnd* pWnd, const char* pszTexture)
    {
        pWnd->SetPrimaryTextureName(LString(pszTexture), 0, 0);
    }
}

// 0x6B5770
CIFInventory::CIFInventory()   // : CIFWnd() (0x654520)
    : m_pNpcStoreWnd(NULL),
      m_pStorageRoom(NULL),
      m_n64Gold(0),
      m_nSelectedSlot(-1),
      m_nSplitSlot(-1),
      m_pItemDialog(NULL),
      m_byCurTab(0),
      m_pGuildStorage(NULL),
      m_pPurchasePackage(NULL),
      m_wPurchaseShopGroup(0),
      m_nPurchasePage(0),
      m_nPurchaseTab(0),
      m_nPurchaseIndex(0),
      m_nPurchasePackageIndex(0)
{
    // m_dw374, m_pGoldText, m_dw38C, m_bItemDialogOpen, m_pGoldButton and m_dw3EC are left as they
    // are (OnCreate / CreateItemDialog set the used ones).
}

// 0x6B5890 (scalar deleting 0x6B6600, CTextBoard thunk 0x6B5870): the items are deleted, the tab and
// slot windows queued for deletion; then ~CIFWnd (0x653720).
CIFInventory::~CIFInventory()
{
    for ( LVector<CSOItem*>::Type::iterator it = m_vecItems.begin(); it != m_vecItems.end(); ++it )
    {
        if ( *it )
        {
            // The deleting destructor (slot 2, flags 1): ~CSOItem, then MemCacheFree.
            (*it)->~CSOItem();
            MemCacheFree(*it);
        }
    }
    m_vecItems.clear();

    for ( LVector<CIFSelectableArea*>::Type::iterator it = m_vecTabs.begin(); it != m_vecTabs.end(); ++it )
    {
        if ( *it )
            CGWnd::ScheduleWindowDelete(*it);
    }
    m_vecTabs.clear();

    for ( LVector<CIFSlotWithHelp*>::Type::iterator it = m_vecSlots.begin(); it != m_vecSlots.end(); ++it )
    {
        if ( *it )
            CGWnd::ScheduleWindowDelete(*it);
    }
    m_vecSlots.clear();
}

// 0x6B6590
CIFInventory* CIFInventory::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFInventory));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFInventory();
}

// 0x6AEE90
void CIFInventory::DestroyObject(CIFInventory* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFInventory();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6B5860)
void* CIFInventory::GetClassMetadataAddress()
{
    return &g_CIFInventoryRuntimeClass;
}

// slot 1 (0x6B5880): the dword at record+0x0C (0xEEA7D4).
INT_PTR CIFInventory::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFInventoryRuntimeClass.pParent;
}

// slot 3 (0x6AEF10)
void* CIFInventory::GetSharedDispatchMetadata()
{
    return &g_CIFInventoryMessageMap;
}

// slot 4 (0x6AF4E0)
int CIFInventory::ReturnMinusOneForArgument(void* pId)
{
    const unsigned int nId = (unsigned int)(UINT_PTR)pId;
    const unsigned int nTabs = (unsigned int)m_vecTabs.size();
    if ( nId < CONTROL_TAB_BASE || nId >= nTabs + CONTROL_TAB_BASE )
        return -1;
    for ( unsigned int i = 0; i < nTabs; ++i )
    {
        if ( nId == i + CONTROL_TAB_BASE )
            return CONTROL_TAB_BASE;
    }
    return -1;
}

// slot 10 (0x6B2440): CIFWnd's OnCreate is not called.
char CIFInventory::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pGoldText = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_GOLD_TEXT, true));
    m_pGoldText->m_dw1EC = (DWORD_PTR)this;     // the gold line reports to the inventory
    m_pGoldButton = m_resource.FindValueByKey(CONTROL_GOLD_BUTTON, true);
    return 1;
}

// slot 12 (0x6AF5B0)
void CIFInventory::UpdateChildrenAndOrder()
{
    if ( GetSelectedSlot() != -1 && g_pCGInterface->m_nCursorOverride != CURSOR_KEEP_SELECTION )
        SetSelectedSlot(-1);
    CIFWnd::UpdateChildrenAndOrder();
}

// 0x6AEF20
void CIFInventory::DestroyItemDialog()
{
    if ( m_pItemDialog )
    {
        CGWnd::ScheduleWindowDelete(m_pItemDialog);
        m_pItemDialog = NULL;
        m_bItemDialogOpen = 0;
    }
}

// 0x6AEFA0
void CIFInventory::CacheGuildStorageWnd()
{
    m_pGuildStorage = InterfaceWindow(WND_GUILD_STORAGE);   // inlined 0x799640
}

// 0x6AF530
void CIFInventory::CreateItemDialog()
{
    DestroyItemDialog();
    RECT rcBox = { 0, 0, 308, 148 };
    m_pItemDialog = static_cast<CIFMessageBox*>(CGWnd::CreateWnd(
        reinterpret_cast<CGWnd*>(g_pCGInterface->GetMainPopup()), &g_CIFMessageBoxRuntimeClass, &rcBox, 0, 0));
    m_pItemDialog->SetNotifyTarget(this);
    g_pCGInterface->CenterWndOnScreen(m_pItemDialog, 0);
    m_bItemDialogOpen = 1;
}

// 0x6B03A0
void CIFInventory::SetGold(__int64 n64Gold)
{
    m_n64Gold = n64Gold;
    LWString strGold;
    FormatInt64Grouped(&strGold, n64Gold, 3, NULL);
    m_pGoldText->SetTextFormatted(L"%s", strGold.c_str());
    m_pGoldText->FontTexture().SetAllColorSlots(GetGoldAmountColor(n64Gold));
}

// The item dialog's icon: the picture of pItem's record (passed by value).
void CIFInventory::SetDialogItem(CSOItem* pItem)
{
    m_pItemDialog->m_pStoreIcon->SetPrimaryTextureName(LString(pItem->GetRefObjData()->strAssocFileIcon), 0, 0);
}

// 0x6B0520
void CIFInventory::OpenBuybackDialog(CSOItem* pItem, CIFSlotWithHelp* pSlot)
{
    DestroyItemDialog();
    GetParent()->RequestTailReorder();
    g_pCGInterface->RaiseOverlayWindows();
    if ( !pItem )
        return;

    CreateItemDialog();
    m_pItemDialog->SwitchBoxType(CIFMessageBox::LAYOUT_STORE_CONFIRM);
    SItemRecord* pRecord = pItem->GetRefObjData();

    // The buy-back price is the sell price, at least what the NPC's discount makes of it.
    unsigned __int64 n64Price = pRecord->qwSellPrice;
    if ( CIF_NPCTalk* pTalk = static_cast<CIF_NPCWindow*>(g_pCGInterface->GetNpcWindow())->GetTalk() )
    {
        const DWORD dwDiscounted = (DWORD)pTalk->GetDiscountedPrice((__int64)n64Price, false);
        if ( n64Price <= dwDiscounted )
            n64Price = dwDiscounted;
    }
    if ( !pItem->IsRepairable() )
        n64Price = 1;
    m_pItemDialog->SetUnitPrice((__int64)n64Price);
    m_pItemDialog->m_dwItemRefId = pItem->m_dwRefItemId;
    m_pItemDialog->SetParam(s_szReStoreIndex, pSlot->GetSlotIndex());
    m_pItemDialog->SetMessageType(CIFMessageBox::STOREMSG_REBUY);

    m_pItemDialog->m_pStoreCaption->SetText(ItemName(pRecord));
    m_pItemDialog->m_pStoreCaption->SetEnabled(0);

    wchar_t szBuffer[256];
    swprintf_s(szBuffer, 256, L"%I64d", (__int64)pSlot->GetOverlapCount() * m_pItemDialog->m_nUnitPrice);
    m_pItemDialog->m_pTotalLabel->SetText(szBuffer);
    m_pItemDialog->m_pTotalLabel->SetEnabled(0);

    SetDialogItem(pItem);
    if ( pRecord->IsTypeId_3_3_13_15() && (pRecord->adwParamType[5] & 2) )
        swprintf_s(szBuffer, 256, L"%d", 1);
    else
        swprintf_s(szBuffer, 256, L"%d", (int)pSlot->GetOverlapCount());
    m_pItemDialog->m_pQuantityEdit->SetText(szBuffer);
    m_pItemDialog->m_pQuantityEdit->SetEnabled(0);
}

// 0x6B07D0
void CIFInventory::OpenSellDialog(CIFSlotWithHelp* pSlot, int nSlotKind)
{
    DestroyItemDialog();
    GetParent()->RequestTailReorder();
    g_pCGInterface->RaiseOverlayWindows();
    CIF_NPCTalk* pTalk = static_cast<CIF_NPCWindow*>(g_pCGInterface->GetNpcWindow())->GetTalk();
    CSOItem* pItem = pSlot->GetSlotObject();
    if ( !pItem )
        return;

    CreateItemDialog();
    m_pItemDialog->SwitchBoxType(CIFMessageBox::LAYOUT_STORE_CONFIRM);
    SItemRecord* pRecord = pItem->GetRefObjData();
    const __int64 n64SellPrice = (__int64)pRecord->qwSellPrice;
    if ( pTalk )
        m_pItemDialog->m_fDiscountRate = (float)((double)(short)pTalk->GetRequest()->wField0C / 100.0);
    m_pItemDialog->SetUnitPrice(pItem->IsRepairable() ? n64SellPrice : 1);
    m_pItemDialog->m_dwItemRefId = pItem->m_dwRefItemId;

    if ( nSlotKind != AREA_INVENTORY )
    {
        DestroyItemDialog();
        return;
    }

    m_pItemDialog->SetParam(s_szDraggedItemIndex, pSlot->GetSourceIndex());
    m_pItemDialog->SetMessageType(CIFMessageBox::STOREMSG_SELL);
    m_pItemDialog->m_pStoreCaption->SetText(ItemName(pRecord));
    m_pItemDialog->m_pStoreCaption->SetEnabled(0);
    m_pItemDialog->m_pTotalLabel->SetTextFormatted(L"%I64d", n64SellPrice);
    SetDialogItem(pItem);

    CIFEdit* pEdit = m_pItemDialog->m_pQuantityEdit;
    if ( STypeID(pRecord->wTypeBits).IsExpendable() )
    {
        m_pItemDialog->SetInputMode(2);
        pEdit->SetFocusWindow();
    }
    else
    {
        pItem->SetQuantity(1);
    }

    wchar_t szBuffer[256];
    __int64 nMax;
    if ( IsSingleUnitScroll(pRecord) )
    {
        swprintf_s(szBuffer, 256, L"%d", 1);
        nMax = 1;
    }
    else
    {
        swprintf_s(szBuffer, 256, L"%d", pItem->GetOverlapCount());
        nMax = (int)pItem->GetOverlapCount();
    }
    pEdit->SetMaxNumber(nMax);
    pEdit->SetText(szBuffer);
    pEdit->SetHighlighted(1);
    pEdit->AddEditStyle(CIFEdit::EDIT_STYLE_NUMERIC | CIFEdit::EDIT_STYLE_NOTIFY_KEYS);
    pEdit->SetClampToMin(0);
    pEdit->SetClampToMax(1);
}

// 0x6B0E90: only while the storage is open (CGInterface::m_by7B6).
void CIFInventory::OpenStorageDepositDialog(CIFSlotWithHelp* pSlot, CIFSlotWithHelp* pTarget)
{
    if ( !g_pCGInterface->m_by7B6 )
        return;
    GetParent()->RequestTailReorder();
    g_pCGInterface->RaiseOverlayWindows();
    CSOItem* pItem = pSlot->GetSlotObject();
    if ( !pItem )
        return;

    CreateItemDialog();
    m_pItemDialog->SwitchBoxType(CIFMessageBox::LAYOUT_STORE_CONFIRM);
    SItemRecord* pRecord = pItem->GetRefObjData();
    m_pItemDialog->m_dwItemRefId = pItem->m_dwRefItemId;
    if ( pSlot->GetSlotKind() != (DWORD)AREA_INVENTORY )
    {
        DestroyItemDialog();
        return;
    }

    // The keeping fee: per item, halved (at least 1) in the guild storage.
    const int nCount = (int)pItem->GetOverlapCount() >= 1 ? (int)pItem->GetOverlapCount() : 1;
    __int64 n64Fee;
    if ( pTarget->GetSlotKind() == (DWORD)AREA_STORAGE )
    {
        CIFStorageRoom* pStorage = static_cast<CIFStorageRoom*>(InterfaceWindow(WND_STORAGE));
        m_pItemDialog->SetParam(s_szDraggedItemIndex, pSlot->GetSourceIndex());
        m_pItemDialog->SetParam(s_szStorageRoomPage, pStorage->m_nCurTab);
        m_pItemDialog->SetParam(s_szDroppedItemIndex, pTarget->GetSourceIndex());
        m_pItemDialog->SetMessageType(CIFMessageBox::STOREMSG_DEPOSIT);
        m_pItemDialog->SetUnitPrice((__int64)pRecord->qwPrice);
        m_pItemDialog->m_pStoreCaption->SetEnabled(0);
        m_pItemDialog->m_pTotalLabel->SetNumberText((__int64)(nCount * (int)pRecord->dwKeepingFee), false);
        m_pItemDialog->m_pTotalLabel->SetEnabled(0);
        n64Fee = nCount * (int)pRecord->dwKeepingFee;
    }
    else if ( pTarget->GetSlotKind() == (DWORD)AREA_GUILD_STORAGE )
    {
        CIFStorageRoom* pStorage = static_cast<CIFStorageRoom*>(InterfaceWindow(WND_GUILD_STORAGE));
        m_pItemDialog->SetParam(s_szDraggedItemIndex, pSlot->GetSourceIndex());
        m_pItemDialog->SetParam(s_szStorageRoomPage, pStorage->m_nCurTab);
        m_pItemDialog->SetParam(s_szDroppedItemIndex, pTarget->GetSourceIndex());
        m_pItemDialog->SetMessageType(CIFMessageBox::STOREMSG_DEPOSIT2);
        m_pItemDialog->SetUnitPrice((__int64)pRecord->qwPrice);
        m_pItemDialog->m_pStoreCaption->SetEnabled(0);
        int nHalfFee = nCount * (int)pRecord->dwKeepingFee / 2;
        if ( nHalfFee < 1 )
            nHalfFee = 1;
        m_pItemDialog->m_pTotalLabel->SetNumberText((__int64)nHalfFee, false);
        m_pItemDialog->m_pTotalLabel->SetEnabled(0);
        n64Fee = nHalfFee;
    }
    else
    {
        n64Fee = -1;    // no fee: the target is no storage slot
    }
    if ( n64Fee != -1 )
    {
        // 0x63BDD0 (inlined setter): the keeping fee into the box's +0x868 quadword.
        m_pItemDialog->m_dw868 = (DWORD)n64Fee;
        m_pItemDialog->m_dw86C = (DWORD)(n64Fee >> 32);
    }

    m_pItemDialog->m_pStoreCaption->SetText(ItemName(pRecord));
    SetDialogItem(pItem);

    CIFEdit* pEdit = m_pItemDialog->m_pQuantityEdit;
    const bool bExpendable = STypeID(pRecord->wTypeBits).IsExpendable();
    if ( !bExpendable )
        pItem->SetQuantity(1);
    m_pItemDialog->SetInputMode(bExpendable ? 2 : 3);

    wchar_t szBuffer[256];
    __int64 nMax;
    if ( IsSingleUnitScroll(pRecord) )
    {
        swprintf_s(szBuffer, 256, L"%d", 1);
        nMax = 1;
    }
    else
    {
        swprintf_s(szBuffer, 256, L"%d", pItem->GetOverlapCount());
        nMax = (int)pItem->GetOverlapCount();
    }
    pEdit->SetMaxNumber(nMax);
    pEdit->SetText(szBuffer);
    pEdit->SetHighlighted(0);
    pEdit->AddEditStyle(EDIT_NUMERIC_READONLY);
    pEdit->SetClampToMin(0);
    pEdit->SetClampToMax(1);
    pEdit->SetNumericLowerBound(1);

    // An expendable dropped on a stack of the same item may only fill that stack up.
    if ( !bExpendable )
        return;
    CIFWnd* pStorageWnd;
    if ( pTarget->GetSlotKind() == (DWORD)AREA_STORAGE )
        pStorageWnd = m_pStorageRoom;
    else if ( pTarget->GetSlotKind() == (DWORD)AREA_GUILD_STORAGE )
        pStorageWnd = m_pGuildStorage;
    else
        return;
    CIFStorageRoom* pStorageRoom = static_cast<CIFStorageRoom*>(pStorageWnd);
    CSOItem* pTargetItem = pStorageRoom->GetItem(pStorageRoom->m_nCurTab, pTarget->GetSourceIndex());
    if ( !pTargetItem || !pTargetItem->IsValid() || !pTargetItem->IsSameItem(pItem) )
        return;
    const int nMaxStack = (int)pRecord->dwExt1C0;
    if ( (int)pTargetItem->GetOverlapCount() >= nMaxStack )
        return;
    if ( (int)pTargetItem->GetOverlapCount() + (int)pItem->GetOverlapCount() <= nMaxStack )
        return;
    if ( IsSingleUnitScroll(pRecord) )
        pEdit->SetMaxNumber(1);
    else
        pEdit->SetMaxNumber(nMaxStack - (int)pTargetItem->GetOverlapCount());
}

// 0x6B15B0: only while the storage is open (CGInterface::m_by7B6).
void CIFInventory::OpenStorageWithdrawDialog(CIFSlotWithHelp* pSlot, CIFSlotWithHelp* pTarget)
{
    if ( !g_pCGInterface->m_by7B6 )
        return;
    // Not in the original (fix): for a slot of neither storage the original (0x6B15B0) reads the target slot as the
    // storage window; only personal and guild storage slots open the dialog, from their own window.
    const DWORD dwKind = pSlot->GetSlotKind();
    if ( dwKind != (DWORD)AREA_STORAGE && dwKind != (DWORD)AREA_GUILD_STORAGE )
        return;
    const bool bGuild = dwKind == (DWORD)AREA_GUILD_STORAGE;
    const CIFStorageRoom* pStorage = static_cast<CIFStorageRoom*>(
        InterfaceWindow(bGuild ? WND_GUILD_STORAGE : WND_STORAGE));
    GetParent()->RequestTailReorder();
    g_pCGInterface->RaiseOverlayWindows();
    CSOItem* pItem = pSlot->GetSlotObject();
    if ( !pItem )
        return;

    CreateItemDialog();
    m_pItemDialog->SwitchBoxType(CIFMessageBox::LAYOUT_STORE_CONFIRM);
    SItemRecord* pRecord = pItem->GetRefObjData();
    wchar_t szBuffer[256];
    swprintf_s(szBuffer, 256, L"%d", 0);

    m_pItemDialog->SetParam(s_szDraggedPage, pStorage->m_nDragTab);
    m_pItemDialog->SetParam(s_szDraggedItemIndex, pSlot->GetSourceIndex());
    m_pItemDialog->SetParam(s_szDroppedItemIndex, pTarget->GetSourceIndex());
    // The price is set and at once replaced by 0 (no fee to take an item out).
    m_pItemDialog->SetUnitPrice((__int64)pRecord->qwPrice);
    m_pItemDialog->SetUnitPrice(0);
    m_pItemDialog->m_dwItemRefId = pItem->m_dwRefItemId;
    m_pItemDialog->m_pTotalLabel->SetText(szBuffer);
    if ( pSlot->GetSlotKind() == (DWORD)AREA_STORAGE )
        m_pItemDialog->SetMessageType(CIFMessageBox::STOREMSG_WITHDRAW);
    else if ( pSlot->GetSlotKind() == (DWORD)AREA_GUILD_STORAGE )
        m_pItemDialog->SetMessageType(CIFMessageBox::STOREMSG_WITHDRAW2);

    m_pItemDialog->m_pStoreCaption->SetText(ItemName(pRecord));
    CIFEdit* pEdit = m_pItemDialog->m_pQuantityEdit;
    pEdit->AddEditStyle(EDIT_NUMERIC_KEYS);
    SetDialogItem(pItem);
    pEdit->SetHighlighted(1);
    if ( STypeID(pRecord->wTypeBits).IsExpendable() )
    {
        pEdit->SetMaxNumber(IsSingleUnitScroll(pRecord) ? 1 : (int)pItem->GetOverlapCount());
        swprintf_s(szBuffer, 256, L"%d", pItem->GetOverlapCount());
        m_pItemDialog->SetInputMode(2);
        pEdit->SetFocusWindow();
        pEdit->SetText(szBuffer);
    }
    else
    {
        pItem->SetQuantity(1);
        swprintf_s(szBuffer, 256, L"%d", pItem->GetOverlapCount());
        pEdit->SetText(szBuffer);
        m_pItemDialog->SetInputMode(2);
    }
    pEdit->SetClampToMin(0);
    pEdit->SetClampToMax(1);
    m_pItemDialog->SimulateAcceptKey();
}

// 0x6B1980: only while the exchange is open (CGInterface::m_by508). The dialog is created before the
// item is checked; without an item it stays empty.
void CIFInventory::OpenExchangeDialog(CIFSlotWithHelp* pSlot, int /*nUnused*/)
{
    if ( !g_pCGInterface->m_by508 )
        return;
    CreateItemDialog();
    m_pItemDialog->SwitchBoxType(CIFMessageBox::LAYOUT_STORE);
    GetParent()->RequestTailReorder();
    g_pCGInterface->RaiseOverlayWindows();
    CSOItem* pItem = pSlot->GetSlotObject();
    if ( !pItem )
        return;

    m_pItemDialog->SetParam(s_szDraggedItemIndex, pSlot->GetSourceIndex());
    SItemRecord* pRecord = pItem->GetRefObjData();
    m_pItemDialog->m_dwItemRefId = pItem->m_dwRefItemId;
    wchar_t szBuffer[256];
    swprintf_s(szBuffer, 256, L"%d", 0);
    m_pItemDialog->m_pTotalLabel->SetText(szBuffer);
    m_pItemDialog->SetUnitPrice((__int64)pRecord->qwPrice);
    m_pItemDialog->SetUnitPrice(0);
    m_pItemDialog->SetMessageType(CIFMessageBox::STOREMSG_CONFIRM);
    m_pItemDialog->m_pStoreCaption->SetText(ItemName(pRecord));
    SetDialogItem(pItem);

    CIFEdit* pEdit = m_pItemDialog->m_pQuantityEdit;
    pEdit->AddEditStyle(CIFEdit::EDIT_STYLE_NUMERIC);
    pEdit->AddEditStyle(CIFEdit::EDIT_STYLE_NOTIFY_KEYS);
    pEdit->SetHighlighted(1);
    pEdit->SetClampToMin(0);
    pEdit->SetClampToMax(1);
    if ( STypeID(pRecord->wTypeBits).IsExpendable() )
    {
        // (the original tests the single-unit scroll kind here and drops the result)
        pEdit->SetMaxNumber((int)pItem->GetOverlapCount());
        swprintf_s(szBuffer, 256, L"%d", pItem->GetOverlapCount());
        m_pItemDialog->SetInputMode(2);
        pEdit->SetFocusWindow();
        pEdit->SetText(szBuffer);
        m_pItemDialog->m_nQuantity = (int)pItem->GetOverlapCount();
    }
    else
    {
        m_pItemDialog->m_nQuantity = 1;
        pEdit->SetText(L"1");
    }
    m_pItemDialog->SimulateAcceptKey();
}

// 0x6B1CE0: only while the stall is shown.
void CIFInventory::OpenStallSellDialog(CIFSlotWithHelp* pSlot, int /*nUnused*/, BYTE byRow)
{
    CIFWnd* pStall = InterfaceWindow(WND_STALL);
    if ( !pStall || !pStall->IsVisible() )
        return;

    CreateItemDialog();
    m_pItemDialog->SwitchBoxType(CIFMessageBox::LAYOUT_STORE_MONEY);
    m_pItemDialog->m_by8D8 = byRow;          // 0x63BE00
    GetParent()->RequestTailReorder();
    g_pCGInterface->RaiseOverlayWindows();
    CSOItem* pItem = pSlot->GetSlotObject();
    if ( !pItem )
    {
        DestroyItemDialog();
        return;
    }
    SItemRecord* pRecord = pItem->GetRefObjData();
    m_pItemDialog->m_dwItemRefId = pItem->m_dwRefItemId;
    if ( pSlot->GetSlotKind() != (DWORD)AREA_INVENTORY )
    {
        DestroyItemDialog();
        return;
    }

    m_pItemDialog->SetParam(s_szDraggedItemIndex, pSlot->GetSourceIndex());
    m_pItemDialog->m_pTotalLabel->SetVisible(0);
    m_pItemDialog->SetMessageType(CIFMessageBox::STOREMSG_STALL_REGISTER);
    m_pItemDialog->m_pStoreCaption->SetText(ItemName(pRecord));
    SetDialogItem(pItem);
    m_pItemDialog->SetInputMode(2);

    // The quantity: the stack (one for a single-unit scroll), read-only.
    wchar_t szBuffer[256];
    const int nCount = (pRecord && IsSingleUnitScroll(pRecord)) ? 1 : (int)pItem->GetOverlapCount();
    swprintf_s(szBuffer, 256, L"%d", nCount);
    CIFEdit* pQuantity = m_pItemDialog->m_pQuantityEdit;
    pQuantity->SetMaxNumber(nCount);
    pQuantity->AddEditStyle(EDIT_NUMERIC_READONLY);
    pQuantity->SetText(szBuffer);
    pQuantity->SetHighlighted(0);
    pQuantity->SetClampToMin(1);
    pQuantity->SetClampToMax(1);
    pQuantity->SetNumericLowerBound(1);

    // The price: from 1, typed.
    swprintf_s(szBuffer, 256, L"%d", 1);
    CIFEdit* pPrice = m_pItemDialog->m_pSecondEdit;
    pPrice->SetText(szBuffer);
    pPrice->SetVisible(1);
    pPrice->SetHighlighted(1);
    pPrice->AddEditStyle(EDIT_NUMERIC_KEYS);
    pPrice->SetClampToMin(0);
    pPrice->SetClampToMax(1);
    pPrice->SetNumericLowerBound(1);
    pPrice->SetMaxNumber(STALL_PRICE_MAX);
    pPrice->SetFocusWindow();

    // An expendable may be put on the stall in part.
    if ( STypeID(pRecord->wTypeBits).IsExpendable() )
        pQuantity->SetMaxNumber((int)pItem->GetOverlapCount());
}

// 0x6B2070: only while the stall is shown.
void CIFInventory::OpenStallBuyDialog(CIFSlotWithHelp* pSlot)
{
    CIFStall* pStall = static_cast<CIFStall*>(InterfaceWindow(WND_STALL));
    if ( !pStall || !pStall->IsVisible() )
        return;

    CreateItemDialog();
    m_pItemDialog->SwitchBoxType(CIFMessageBox::LAYOUT_STORE_MONEY);
    GetParent()->RequestTailReorder();
    g_pCGInterface->RaiseOverlayWindows();
    CSOItem* pItem = pSlot->GetSlotObject();
    if ( !pItem )
    {
        DestroyItemDialog();
        return;
    }
    SItemRecord* pRecord = pItem->GetRefObjData();
    m_pItemDialog->m_dwItemRefId = pItem->m_dwRefItemId;
    CIFStallSlot* pRow = pStall->m_apRows[pSlot->GetSourceIndex()];   // 0x6B9840
    m_pItemDialog->SetParam(s_szDraggedItemIndex, pSlot->GetSourceIndex());
    m_pItemDialog->m_dw8D0 = pSlot->GetSourceIndex();                  // 0x63BDB0: the stall row
    m_pItemDialog->m_pTotalLabel->SetVisible(0);
    m_pItemDialog->SetMessageType(CIFMessageBox::STOREMSG_STALL_BUY);
    m_pItemDialog->m_pStoreCaption->SetText(ItemName(pRecord));
    SetDialogItem(pItem);
    m_pItemDialog->SetInputMode(2);

    wchar_t szBuffer[256];
    const int nCount = (pRecord && IsSingleUnitScroll(pRecord)) ? 1 : (int)pItem->GetOverlapCount();
    swprintf_s(szBuffer, 256, L"%d", nCount);
    CIFEdit* pQuantity = m_pItemDialog->m_pQuantityEdit;
    pQuantity->SetMaxNumber(nCount);
    pQuantity->AddEditStyle(EDIT_NUMERIC_READONLY);
    pQuantity->SetText(szBuffer);
    pQuantity->SetHighlighted(0);
    pQuantity->SetClampToMin(0);
    pQuantity->SetClampToMax(1);
    pQuantity->SetNumericLowerBound(1);

    // The price of the row, limited by the gold the player has (at most 0xFFFFFFFF).
    CIFEdit* pPrice = m_pItemDialog->m_pSecondEdit;
    pPrice->SetNumberText(pRow->GetPrice(), false);
    pPrice->SetVisible(1);
    pPrice->SetHighlighted(1);
    pPrice->AddEditStyle(EDIT_NUMERIC_READONLY);
    pPrice->SetClampToMin(0);
    pPrice->SetClampToMax(1);
    pPrice->SetNumericLowerBound(0);
    __int64 n64Max = m_n64Gold;
    if ( (unsigned __int64)n64Max >= 0xFFFFFFFFULL )
        n64Max = 0xFFFFFFFF;
    pPrice->SetMaxNumber(n64Max);
    pPrice->SetFocusWindow();

    if ( STypeID(pRecord->wTypeBits).IsExpendable() )
        pQuantity->SetMaxNumber(nCount);
}

// The common part of the gold dialogs (0x6B2620 / 0x6B2800 / 0x6B29F0 / 0x6B2C30, inlined in each).
namespace
{
    void SetupGoldDialog(CIFInventory* pInventory, int nMessageType, const wchar_t* pszStart)
    {
        CIFMessageBox* pBox = pInventory->m_pItemDialog;
        pBox->SetAlpha(255);
        pBox->SetMessageType(nMessageType);
        pBox->SetInputMode(2);
        pBox->m_pQuantityFrame->SetVisible(0);
        CIFEdit* pEdit = pBox->m_pQuantityEdit;
        pEdit->SetFocusWindow();
        pEdit->SetText(pszStart);
        pEdit->SetHighlighted(1);
        pEdit->AddEditStyle(CIFEdit::EDIT_STYLE_NUMERIC);
        pEdit->AddEditStyle(CIFEdit::EDIT_STYLE_NOTIFY_KEYS);
        pEdit->SetClampToMin(0);
        pEdit->SetClampToMax(1);
    }

    __int64 LimitGold(__int64 n64Gold, __int64 n64Max)
    {
        return (unsigned __int64)n64Gold >= (unsigned __int64)n64Max ? n64Max : n64Gold;
    }
}

// 0x6B2620: not while a store is open (CGInterface::m_by7B4).
void CIFInventory::OpenGoldDropDialog()
{
    if ( g_pCGInterface->m_by7B4 )
        return;
    CreateItemDialog();
    m_pItemDialog->SwitchBoxType(CIFMessageBox::LAYOUT_STORE_MONEY);
    GetParent()->RequestTailReorder();
    g_pCGInterface->RaiseOverlayWindows();
    SetupGoldDialog(this, CIFMessageBox::STOREMSG_AMOUNT_MONEY2, L"0");
    m_pItemDialog->m_pQuantityEdit->SetMaxNumber(LimitGold(m_n64Gold, GOLD_DROP_MAX));
    SetSlotTexture(m_pItemDialog->m_pStoreIcon, s_szGoldIcon);
}

// 0x6B2800: only while the storage is open.
void CIFInventory::OpenGoldDepositDialog()
{
    if ( !g_pCGInterface->m_by7B6 )
        return;
    CreateItemDialog();
    m_pItemDialog->SwitchBoxType(CIFMessageBox::LAYOUT_STORE_MONEY);
    GetParent()->RequestTailReorder();
    g_pCGInterface->RaiseOverlayWindows();
    SetupGoldDialog(this, InterfaceWindow(WND_GUILD_STORAGE) ? CIFMessageBox::STOREMSG_DEPOSIT_MONEY2
                                                             : CIFMessageBox::STOREMSG_DEPOSIT_MONEY, L"0");
    m_pItemDialog->m_pQuantityEdit->SetMaxNumber(LimitGold(m_n64Gold, GOLD_TRANSFER_MAX));
    SetSlotTexture(m_pItemDialog->m_pStoreIcon, s_szGoldIcon);
}

// 0x6B29F0: only while the storage is open; the limit is the gold kept in the storage.
void CIFInventory::OpenGoldWithdrawDialog()
{
    if ( !g_pCGInterface->m_by7B6 )
        return;
    CreateItemDialog();
    m_pItemDialog->SwitchBoxType(CIFMessageBox::LAYOUT_STORE_MONEY);
    GetParent()->RequestTailReorder();
    g_pCGInterface->RaiseOverlayWindows();
    SetupGoldDialog(this, InterfaceWindow(WND_GUILD_STORAGE) ? CIFMessageBox::STOREMSG_WITHDRAW_MONEY2
                                                             : CIFMessageBox::STOREMSG_WITHDRAW_MONEY, L"0");
    SetSlotTexture(m_pItemDialog->m_pStoreIcon, s_szGoldIcon);
    CIFWnd* pStorage = InterfaceWindow(WND_GUILD_STORAGE) ? m_pGuildStorage : m_pStorageRoom;
    m_pItemDialog->m_pQuantityEdit->SetMaxNumber(
        LimitGold(static_cast<CIFStorageRoom*>(pStorage)->m_n64Gold, GOLD_TRANSFER_MAX));
}

// 0x6B2C30 (CIFExchange): only while the exchange is open.
void CIFInventory::OpenExchangeGoldDialog()
{
    if ( !g_pCGInterface->m_by508 )
        return;
    CreateItemDialog();
    m_pItemDialog->SwitchBoxType(CIFMessageBox::LAYOUT_STORE_MONEY);
    GetParent()->RequestTailReorder();
    g_pCGInterface->RaiseOverlayWindows();
    SetupGoldDialog(this, CIFMessageBox::STOREMSG_AMOUNT_MONEY, L"1");
    m_pItemDialog->m_pQuantityEdit->SetMaxNumber(LimitGold(m_n64Gold, GOLD_TRANSFER_MAX));
    SetSlotTexture(m_pItemDialog->m_pStoreIcon, s_szGoldIcon);
}

// 0x6B2E10
void CIFInventory::OnGoldButtonClicked()
{
    // The exchange window is read without a NULL check.
    if ( InterfaceWindow(WND_EXCHANGE)->IsVisible() )
        return;
    CIFWnd* pStall = InterfaceWindow(WND_STALL);
    if ( pStall && pStall->IsVisible() )
        return;
    if ( g_pCGInterface->m_by7B5 )
        return;
    if ( g_pCGInterface->m_by7B6 )
        OpenGoldDepositDialog();
    else
        OpenGoldDropDialog();
}

// 0x6B3FA0
void CIFInventory::OpenSplitStackDialog(int nSlot)
{
    if ( nSlot < 0 || nSlot >= (int)m_vecItems.size() )
        return;
    CSOItem* pItem = GetItemAt(nSlot);
    if ( !pItem || !pItem->IsValid() )
        return;
    SItemRecord* pRecord = pItem->GetRefObjData();
    const STypeID type(pRecord->wTypeBits);
    if ( pRecord->IsTypeId_3_3_13_15() && IsSingleUnitScroll(pRecord) )
        return;

    int nShown;
    __int64 nMax;
    if ( type.IsTypeId_3_2_3_1() )
    {
        // A COS item: its amount (0 / -1: nothing to split).
        if ( !pItem->m_dwGoldAmount || pItem->m_dwGoldAmount == (DWORD)-1 )
            return;
        nShown = (int)pItem->m_dwGoldAmount;
        nMax = 1;
    }
    else if ( type.IsExpendable() && (int)pItem->GetOverlapCount() > 1 )
    {
        nShown = (int)pItem->GetOverlapCount();
        nMax = (int)pItem->GetOverlapCount() - 1;
    }
    else
    {
        return;
    }

    CreateItemDialog();
    m_pItemDialog->SwitchBoxType(CIFMessageBox::LAYOUT_DIVIDE_COUNT);
    GetParent()->RequestTailReorder();
    g_pCGInterface->RaiseOverlayWindows();
    static_cast<CIFStatic*>(m_pItemDialog->m_pDivideCtl904)->SetTextFormatted(L"%d", nShown);
    SetDialogItem(pItem);
    CIFEdit* pEdit = m_pItemDialog->m_pDivideCtl900;
    pEdit->AddEditStyle(EDIT_NUMERIC_KEYS);
    pEdit->SetText(L"1");
    pEdit->SetHighlighted(1);
    pEdit->SetClampToMin(0);
    pEdit->SetClampToMax(1);
    pEdit->SetNumericLowerBound(0);
    pEdit->SetMaxNumber(nMax);
    pEdit->SetFocusWindow();
    m_pItemDialog->m_pStoreCaption->SetText(ItemName(pRecord));
    m_nSplitSlot = nSlot;
}

// 0x6B2570
void CIFInventory::PreparePackagePurchase(CGWnd* pPackageSlot, int /*nSlotKind*/)
{
    GetParent()->RequestTailReorder();
    g_pCGInterface->RaiseOverlayWindows();
    CIFSlotWithHelpForPackage* pSlot = static_cast<CIFSlotWithHelpForPackage*>(pPackageSlot);
    m_pPurchasePackage = pSlot->GetPackage();
    CIFStoreForPackage* pStore = static_cast<CIFStoreForPackage*>(InterfaceWindow(WND_SPECIALTY_STORE));
    m_wPurchaseShopGroup = pStore->m_wShopGroupId;
    m_nPurchasePage = pStore->m_nCurPage;
    m_nPurchaseTab = pStore->m_anTabIds[pStore->m_nCurTab];
    m_nPurchasePackageIndex = pStore->FindPackageIndex(pStore->m_nCurTab, m_nPurchasePage, m_pPurchasePackage);
    m_nPurchaseIndex = pSlot->GetItemId();
    ShowBuyConfirmation(true);
}

// 0x6B24C0
void CIFInventory::ShowBuyConfirmation(bool bShow)
{
    if ( bShow )
    {
        if ( m_resource.FindValueByKey(CONTROL_CONFIRM_BUY, true) )
            return;
        m_resource.CreateControlsFromLayout(LString("ConfirmBuy"), this);
        m_resource.FindValueByKey(CONTROL_CONFIRM_BUY, true);   // looked up twice by the original
        m_resource.FindValueByKey(CONTROL_CONFIRM_BUY, true)->AddToTopLevelList();
    }
    else
    {
        m_resource.DestroyControlsFromLayout(LString("ConfirmBuy"));
    }
}

// 0x6B3D00
void CIFInventory::SetCurrentTab(BYTE byTab)
{
    m_vecTabs.at(m_byCurTab)->SetSelected(0);
    m_vecTabs.at(byTab)->SetSelected(1);
    m_byCurTab = byTab;

    const unsigned int nFirst = SLOTS_PER_TAB * byTab;
    for ( unsigned int i = 0; i < m_vecSlots.size(); ++i )
        m_vecSlots.at(i)->SetVisible(i >= nFirst && i < nFirst + SLOTS_PER_TAB ? 1 : 0);
}

// 0x6B3DF0
void CIFInventory::SetSlotTooltipContext(int nContext)
{
    for ( unsigned int i = 0; i < m_vecItems.size(); ++i )
        m_vecSlots.at(i)->SetTooltipContext(nContext);
}

// 0x6B3E50
CSOItem* CIFInventory::GetItemAt(int nSlot)
{
    if ( nSlot >= (int)m_vecItems.size() || nSlot < 0 )
        return NULL;
    return m_vecItems.at(nSlot);
}

// 0x6B3EA0
CIFSlotWithHelp* CIFInventory::GetSlotWnd(int nSlot)
{
    if ( nSlot >= (int)m_vecItems.size() || nSlot < 0 )
        return NULL;
    return m_vecSlots.at(nSlot);
}

// 0x6B3F00
void CIFInventory::SetSlotEnabled(int nSlot, BYTE bEnabled)
{
    m_vecSlots.at(nSlot)->m_bSlotEnabled = bEnabled;   // 0x666810
}

// 0x6B3F40
void CIFInventory::SetAllSlotsEnabled(BYTE bEnabled)
{
    for ( unsigned int i = 0; i < m_vecItems.size(); ++i )
        m_vecSlots.at(i)->m_bSlotEnabled = bEnabled;
}

// 0x6B4390
void CIFInventory::ApplySlotStateAt(int nSlot, BYTE byState)
{
    if ( GetItemAt(nSlot) )
        m_vecSlots.at(nSlot)->ApplySlotState(byState);
}

// 0x6B43E0
void CIFInventory::SetPetItemInfo(int nSlot, DWORD dwCosUniqueId, DWORD dwCosRefObjId, LWString strName)
{
    if ( CSOItem* pItem = GetItemAt(nSlot) )
    {
        pItem->SetCosUniqueId(dwCosUniqueId);
        pItem->SetCosRefObjId(dwCosRefObjId);
        pItem->m_strName = strName;          // 0x8BC050 (the name taken by value)
    }
}

// 0x6B44A0
void CIFInventory::FlashSlot1(int nSlot)
{
    m_vecSlots.at(nSlot)->StartFlash1();
}

// 0x6B44D0
void CIFInventory::FlashSlot2(int nSlot)
{
    m_vecSlots.at(nSlot)->StartFlash2();
}

// 0x6B4500
void CIFInventory::StartSlotTimer5(int nSlot)
{
    m_vecSlots.at(nSlot)->StartTimer5();
}

// 0x6B4530
void CIFInventory::RefreshChangedItems()
{
    for ( unsigned int i = 0; i < m_vecItems.size(); ++i )
    {
        if ( m_vecItems[i]->ConsumeReinforceCharge() )
            m_vecSlots.at(i)->RefreshQuantityState();
    }
}

// 0x6B45B0
void CIFInventory::OnTabClicked()
{
    const int nSenderId = CGWnd::GetMessageSenderId();
    for ( unsigned int i = 0; i < m_vecTabs.size(); ++i )
    {
        if ( (int)m_vecTabs[i]->GetWindowId() == nSenderId )
        {
            SetCurrentTab((BYTE)i);
            return;
        }
    }
}

// 0x6B6050
int CIFInventory::SumRepairCost()
{
    int nTotal = 0;
    for ( LVector<CSOItem*>::Type::iterator it = m_vecItems.begin(); it != m_vecItems.end(); ++it )
    {
        CSOItem* pItem = *it;
        if ( !pItem->IsValid() )
            continue;
        if ( !pItem->GetRefObjData()->IsEquipment() )
            continue;
        if ( STypeID(pItem->GetRefObjData()->wTypeBits).IsAccessory() )
            continue;
        if ( pItem->IsRepairable() )
            nTotal += pItem->GetRepairCost();
    }
    return nTotal;
}

// 0x6B6130
int CIFInventory::CountItemQuantity(DWORD dwRefItemId)
{
    int nTotal = 0;
    for ( LVector<CSOItem*>::Type::iterator it = m_vecItems.begin(); it != m_vecItems.end(); ++it )
    {
        if ( (*it)->IsValid() && (*it)->GetRefItemId() == dwRefItemId )
            nTotal += (int)(*it)->GetOverlapCount();
    }
    return nTotal;
}

// 0x6B61B0
CSOItem* CIFInventory::FindItemByCosUniqueId(DWORD dwCosUniqueId)
{
    for ( LVector<CSOItem*>::Type::iterator it = m_vecItems.begin(); it != m_vecItems.end(); ++it )
    {
        if ( (*it)->IsValid() && (*it)->GetCosUniqueId() == dwCosUniqueId )
            return *it;
    }
    return NULL;
}

// 0x6B6230
int CIFInventory::CountEmptySlots()
{
    int nEmpty = 0;
    for ( LVector<CSOItem*>::Type::iterator it = m_vecItems.begin(); it != m_vecItems.end(); ++it )
    {
        if ( !(*it)->IsValid() )
            ++nEmpty;
    }
    return nEmpty;
}

// 0x6B6280
int CIFInventory::FindFirstEmptySlotIndex()
{
    int nSlot = 0;
    for ( LVector<CSOItem*>::Type::iterator it = m_vecItems.begin(); it != m_vecItems.end(); ++it, ++nSlot )
    {
        if ( !(*it)->IsValid() )
            return nSlot;
    }
    return -1;
}

// 0x6B62D0
int CIFInventory::OnSplitStackConfirmed(CIFMessageBox* /*pBox*/, int nResult)
{
    if ( !m_pItemDialog )
        return 0;
    if ( nResult == 1 )
    {
        const int nFreeSlot = FindFirstEmptySlotIndex();
        if ( nFreeSlot != -1 )
        {
            g_pCGInterface->SendItemMovePacket(AREA_INVENTORY, m_nSplitSlot, AREA_INVENTORY, nFreeSlot,
                                               (int)m_pItemDialog->m_nQuantity, 0);
            m_nSplitSlot = -1;
        }
    }
    DestroyItemDialog();
    return 1;
}

// The tab button nTab (inlined in 0x6B6620 / 0x6B7020).
CIFSelectableArea* CIFInventory::CreateTab(int nTab)
{
    CIFSelectableArea* pTab;
    const wchar_t* pszKey;
    if ( nTab == 0 )
    {
        RECT rcTab = { 4, -23, 60, 24 };
        pTab = static_cast<CIFSelectableArea*>(
            CGWnd::CreateWnd(this, &g_CIFSelectableAreaRuntimeClass, &rcTab, CONTROL_TAB_BASE, 0));
        pTab->SetStateTextures(LString(s_szTabOn), LString(s_szTabOff), LString());
        pszKey = L"UIIT_CTL_BELOINGING";
        pTab->SetSelected(1);
    }
    else
    {
        if ( nTab == 1 )
        {
            RECT rcTab = { 64, -23, 56, 24 };
            pTab = static_cast<CIFSelectableArea*>(
                CGWnd::CreateWnd(this, &g_CIFSelectableAreaRuntimeClass, &rcTab, CONTROL_TAB_BASE + 1, 0));
            pszKey = L"UIIT_STT_INVENTORY_EXTENSION_TEB";
        }
        else
        {
            RECT rcTab = { 118, -23, 57, 24 };
            pTab = static_cast<CIFSelectableArea*>(
                CGWnd::CreateWnd(this, &g_CIFSelectableAreaRuntimeClass, &rcTab, CONTROL_TAB_BASE + nTab, 0));
            pszKey = L"UIIT_STT_INVENTORY_EXTENSION_TEB2";
        }
        pTab->SetStateTextures(LString(s_szShortTabOn), LString(s_szShortTabOff), LString());
        pTab->SetSelected(0);
    }
    if ( !pTab )
        return NULL;

    RECT rcMargins = { 0, 0, 0, 0 };
    pTab->SetClientMargins(&rcMargins);
    pTab->SetFontHandle(g_pMainFrame->GetFontHandle(0));
    pTab->SetFontOption(0);
    pTab->SetLayoutValue1(1);
    pTab->SetLayoutValue2(1);
    pTab->SetText(g_TextStringManager.GetText(LWString(pszKey))->c_str());
    return pTab;
}

// The slot window nSlot (inlined in 0x6B6620 / 0x6B7020): 4 per row, 36 apart, from (18, 13) on
// every tab.
CIFSlotWithHelp* CIFInventory::CreateSlot(int nSlot, bool bBlocked)
{
    const int nOnTab = nSlot % SLOTS_PER_TAB;
    RECT rcSlot;
    rcSlot.left   = 36 * (nOnTab % SLOTS_PER_ROW) + 18;
    rcSlot.top    = 36 * (nOnTab / SLOTS_PER_ROW) + 13;
    rcSlot.right  = 32;      // width
    rcSlot.bottom = 32;      // height
    CIFSlotWithHelp* pSlot = static_cast<CIFSlotWithHelp*>(
        CGWnd::CreateWnd(this, &g_CIFSlotWithHelpRuntimeClass, &rcSlot, CONTROL_SLOT_BASE + nSlot, 0));
    RECT rcMargins = { 0, 0, 0, 0 };
    pSlot->SetClientMargins(&rcMargins);
    pSlot->SetHelpTarget(nSlot);
    pSlot->SetSlotKind(AREA_INVENTORY);
    pSlot->m_bSlotEnabled = 1;               // 0x666810
    pSlot->m_nSourceIndex = nSlot;           // 0x6667D0
    pSlot->SetSlotObject(NULL);
    if ( bBlocked )
    {
        SetSlotTexture(pSlot, s_szBlockedSlot);
        pSlot->SetEnabled(0);
    }
    return pSlot;
}

// 0x6B6620
void CIFInventory::InitializeInventory(BYTE byInventorySize, __int64 n64Gold)
{
    const BYTE byTabCount = (BYTE)((byInventorySize - 1 <= 0 ? 0 : byInventorySize - 1) / SLOTS_PER_TAB + 1);
    if ( byTabCount > TAB_COUNT_MAX
         && !BSAssertDialog(167, s_szSourceFile, "byTabNum <= MAX_INVENTORY_TAB_NUM") )
        __debugbreak();

    // The old items: reset, taken off their slots and deleted; every slot loses its picture.
    for ( unsigned int i = 0; i < m_vecItems.size(); ++i )
    {
        m_vecItems[i]->Reset();
        SetSlotTexture(m_vecSlots.at(i), "");
        m_vecSlots.at(i)->SetSlotObject(NULL);
        if ( CSOItem* pItem = m_vecItems.at(i) )
        {
            // The deleting destructor (slot 2, flags 1): ~CSOItem, then MemCacheFree.
            pItem->~CSOItem();
            MemCacheFree(pItem);
        }
    }
    for ( unsigned int i = (unsigned int)m_vecItems.size(); i < m_vecSlots.size(); ++i )
        SetSlotTexture(m_vecSlots[i], "");
    m_vecItems.clear();

    for ( LVector<CIFSelectableArea*>::Type::iterator it = m_vecTabs.begin(); it != m_vecTabs.end(); ++it )
    {
        if ( *it )
            CGWnd::DestroyWnd(*it);
    }
    m_vecTabs.clear();
    for ( LVector<CIFSlotWithHelp*>::Type::iterator it = m_vecSlots.begin(); it != m_vecSlots.end(); ++it )
    {
        if ( *it )
            CGWnd::DestroyWnd(*it);
    }
    m_vecSlots.clear();

    for ( int nTab = 0; nTab < byTabCount; ++nTab )
    {
        if ( CIFSelectableArea* pTab = CreateTab(nTab) )
            m_vecTabs.push_back(pTab);
    }
    const BYTE bySlotCount = (BYTE)(SLOTS_PER_TAB * byTabCount);
    for ( int nSlot = 0; nSlot < bySlotCount; ++nSlot )
        m_vecSlots.push_back(CreateSlot(nSlot, nSlot >= byInventorySize));

    SetCurrentTab(0);
    m_vecItems.reserve(byInventorySize);
    for ( int i = 0; i < byInventorySize; ++i )
    {
        void* pMemory = MemCacheAlloc(sizeof(CSOItem));
        m_vecItems.push_back(pMemory ? new (pMemory) CSOItem : NULL);
    }
    SetGold(n64Gold);
}

// 0x6B7020
void CIFInventory::SetSlotCount(BYTE bySlotCount)
{
    if ( bySlotCount > SLOT_COUNT_MAX )
        return;
    if ( bySlotCount <= m_vecItems.size() )
        return;

    const BYTE byTabCount = (BYTE)((bySlotCount - 1 <= 0 ? 0 : bySlotCount - 1) / SLOTS_PER_TAB + 1);
    if ( byTabCount > TAB_COUNT_MAX
         && !BSAssertDialog(698, s_szSourceFile, "byTabNum <= MAX_INVENTORY_TAB_NUM") )
        __debugbreak();

    for ( int nTab = (int)m_vecTabs.size(); nTab < byTabCount; ++nTab )
    {
        if ( CIFSelectableArea* pTab = CreateTab(nTab) )
            m_vecTabs.push_back(pTab);
    }

    const int nSlotWnds = SLOTS_PER_TAB * byTabCount;
    if ( (int)bySlotCount > (int)m_vecSlots.size() )
    {
        for ( int nSlot = 0; nSlot < nSlotWnds; ++nSlot )
        {
            if ( nSlot >= (int)m_vecSlots.size() )
                m_vecSlots.push_back(CreateSlot(nSlot, nSlot >= bySlotCount));
        }
    }
    SetCurrentTab(m_byCurTab);

    // The new slots get an empty item and are opened.
    unsigned int nSlot = (unsigned int)m_vecItems.size();
    m_vecItems.reserve(bySlotCount);
    for ( ; nSlot < bySlotCount; ++nSlot )
    {
        void* pMemory = MemCacheAlloc(sizeof(CSOItem));
        m_vecItems.push_back(pMemory ? new (pMemory) CSOItem : NULL);
        SetSlotTexture(m_vecSlots.at(nSlot), "");
        m_vecSlots.at(nSlot)->SetEnabled(1);
    }

    if ( CIFWnd* pTrunk = ItemMallTrunk() )
        static_cast<CIFItemMallTrunk*>(pTrunk)->GetInventoryWindow()->RefreshInventoryCapacity();
}

// 0x6B7770
void CIFInventory::RefreshSlot(int nSlot, CSOItem* pItem)
{
    if ( nSlot == -1 )
    {
        for ( unsigned int i = 0; i < m_vecItems.size(); ++i )
        {
            if ( !m_vecItems[i]->IsValid() )
            {
                nSlot = (int)i;
                break;
            }
        }
    }

    CSOItem* pSlotItem = m_vecItems.at(nSlot);
    *pSlotItem = *pItem;                     // 0x579DA0
    if ( !pSlotItem || !pSlotItem->IsValid() )
    {
        CIFSlotWithHelp* pSlot = m_vecSlots.at(nSlot);
        pSlot->SetFlag64(0);
        SetSlotTexture(pSlot, "");
        pSlot->SetSlotObject(NULL);
        pSlot->SetHelpTarget(0);
    }
    else
    {
        pSlotItem->SetRefItemId(pItem->GetRefItemId());
        CIFSlotWithHelp* pSlot = m_vecSlots.at(nSlot);
        pSlot->SetFlag64(1);
        pSlot->SetPrimaryTextureName(LString(pSlotItem->GetRefObjData()->strAssocFileIcon), 0, 0);
        pSlot->SetSlotObject(m_vecItems.at(nSlot));
        pSlot->SetHelpTarget(pSlotItem->GetRefItemId());

        SItemRecord* pRecord = pItem->GetRefObjData();
        if ( pRecord )
        {
            g_GlobalDataManager.RequestItemGuide(pItem->GetRefItemId());

            // An avatar item without its kind's options gets them collected (when it has room).
            if ( pRecord->IsEquipment() )
            {
                const int nFreeOptions = (int)pRecord->byExt534 - (int)pItem->GetPositiveParamNum();
                if ( pRecord->GetTID3() == 13 && pSlotItem->GetCategoryOptions()->empty() && nFreeOptions )
                    pSlotItem->CollectCategoryOptions();
            }

            // A COS summon scroll: the COS record of the player's level is loaded.
            if ( pRecord->IsTypeId_3_3_3_2() )
            {
                SItemRecord* pScroll = g_GlobalDataManager.GetItemData(pItem->GetRefItemId());
                // Not without a record (the original walks the references of the NULL record).
                if ( pScroll && pScroll->astrParam[1] != L"" )
                {
                    const LVector<SItemReferenceEntry>::Type& refs = *pScroll->pSpecialItemRefs;
                    DWORD dwRefObjId = 0;
                    int nEntry = 0;
                    for ( LVector<SItemReferenceEntry>::Type::const_iterator it = refs.begin(); it != refs.end();
                          ++it, ++nEntry )
                    {
                        if ( it->byReqLevel <= g_pLocalPlayer->m_byLevel || !nEntry )
                            dwRefObjId = it->dwRefObjId;
                    }
                    g_GlobalDataManager.GetCharacterData(dwRefObjId);
                }
                else
                {
                    g_GlobalDataManager.GetCharacterData(pScroll->pSpecialItemRefs->at(0).dwRefObjId);
                }
            }
        }
    }

    if ( CIFWnd* pTrunk = ItemMallTrunk() )
        static_cast<CIFItemMallTrunk*>(pTrunk)->GetInventoryWindow()->SetInventorySlot(nSlot, pSlotItem);
    if ( CIFWnd* pGhaCha = InterfaceWindow(WND_GHACHA) )
        static_cast<CIFGhaCha*>(pGhaCha)->RefreshInventorySlot(nSlot);
}

// 0x6B8020
void CIFInventory::RefreshInventory()
{
    for ( unsigned int i = 0; i < m_vecItems.size(); ++i )
    {
        m_vecItems[i]->Reset();
        SetSlotTexture(m_vecSlots.at(i), "");
        m_vecSlots.at(i)->SetSlotObject(NULL);
    }
    CICPlayer::ItemMap& items = g_pLocalPlayer->m_mapTempInvenItem;
    for ( CICPlayer::ItemMap::iterator it = items.begin(); it != items.end(); ++it )
        RefreshSlot(it->first, it->second);
    g_pLocalPlayer->ClearTemporaryInventory();
}

// slot 28 (0x6B5B80): arg2 is the inventory slot the window pSource was dropped on.
char CIFInventory::DefaultReject(CGWnd* pSource, INT_PTR arg2, int /*nDepth*/)
{
    CIFSlotWithHelp* pTarget = reinterpret_cast<CIFSlotWithHelp*>(arg2);
    if ( !pTarget )
        return 1;

    // The kind of the dropped window: a store package slot, an item slot or a dragged picture.
    CIFSlotWithHelp* pSlot = static_cast<CIFSlotWithHelp*>(pSource);
    int nKind = -1;
    if ( pSource->IsExactKindOf(&g_CIFSlotWithHelpForPackageRuntimeClass) )
        nKind = static_cast<CIFSlotWithHelpForPackage*>(pSource)->GetParentWindowKind();
    if ( pSource->IsExactKindOf(&g_CIFSlotWithHelpRuntimeClass) )
        nKind = (int)pSlot->GetSlotKind();
    else if ( pSource->IsExactKindOf(&g_CIFDraggedStaticRuntimeClass) )
        nKind = static_cast<CIFDraggedStatic*>(pSource)->GetDragId();

    // Not in the original (fix): an equipment / avatar slot without an item (or an avatar item whose slot has no
    // parent) has no source slot, so nothing is sent for it (the original sent the unset stack value as
    // the source slot of 0x7034).
    int nSrcSlot = 0;
    bool bSourceKnown = true;
    if ( nKind == AREA_EQUIPMENT || nKind == AREA_AVATAR )
    {
        bSourceKnown = false;
        if ( CSOItem* pItem = pSlot->GetSlotObject() )
        {
            SItemRecord* pRecord = pItem->GetRefObjData();
            if ( pRecord->IsEquipment() && pRecord->GetTID3() == 13 )
            {
                // An avatar item goes back from its avatar slot.
                if ( CGWnd* pEquipment = pSource->GetParent() )
                {
                    const int nAvatarSlot = static_cast<CIFEquipment*>(pEquipment)->GetAvatarItemIndex(pItem);
                    if ( nAvatarSlot != -1 )
                        g_pCGInterface->SendItemMovePacket(AREA_AVATAR, nAvatarSlot, pTarget->GetSlotKind(),
                                                           pTarget->m_nSourceIndex, 1, 0);
                    return 1;
                }
            }
            else
            {
                nSrcSlot = g_pLocalPlayer->m_abyEquipSlotIndex[pSlot->m_nSourceIndex];
                bSourceKnown = true;
                if ( pSlot->m_nSourceIndex == 6 )
                    pSlot->GetSlotObject();    // read and dropped by the original
            }
        }
    }
    else
    {
        nSrcSlot = pSlot->m_nSourceIndex;
    }

    switch ( nKind )
    {
    case AREA_INVENTORY:
        g_pCGInterface->SendItemMovePacket(AREA_INVENTORY, nSrcSlot, AREA_INVENTORY, pTarget->m_nSourceIndex, -1, 0);
        return 1;

    case AREA_NPC_SHOP:
        if ( !IsSpecialtyTradeOn() )
        {
            MainInventory()->PreparePackagePurchase(pSource, AREA_NPC_SHOP);
            return 1;
        }
        g_pCGInterface->ShowSystemMessage(1, SYSMSG_CANNOT_STORE_IN_COS, SYSMSG_COLOR, 0, 1);
        g_pCGInterface->ShowSystemMessageByType(0, Text(L"UIIT_MSG_COS_CANNOT_BUY_SPECIALTY_TO_INVENTORY"));
        pSlot->SetAlpha(255);
        return 1;

    case AREA_STORAGE:
    case AREA_GUILD_STORAGE:
        MainInventory()->OpenStorageWithdrawDialog(pSlot->m_pDragOrigin, pTarget);
        return 1;

    case AREA_EXCHANGE:
        g_pCGInterface->SendItemMovePacket(AREA_EXCHANGE, nSrcSlot, AREA_INVENTORY, -1, 1, 0);
        return 1;

    case AREA_ALCHEMY:
    {
        CNIFEnchantWnd* pAlchemy = static_cast<CNIFEnchantWnd*>(g_NInterfaceResource.GetInterface(NIF_ALCHEMY));   // inlined 0x799580
        if ( !pAlchemy->m_by7A0 )
        {
            CNIFAlchemyWnd* pEnchantPane = pAlchemy->m_pTabWnd;      // 0x5914E0
            if ( pEnchantPane->m_bBusy == 1 )
                return 1;
            pEnchantPane->OnItemUpdated(static_cast<CIFSlotWithHelp*>(pSource));
            pSlot->ClearSlot();
            pSlot->SetAlpha(255);
        }
        if ( pAlchemy->m_by7A0 == 1 )
        {
            CNIFSocketWnd* pSocketPane = static_cast<CNIFSocketWnd*>(pAlchemy->m_pSocketWnd);     // 0x5914F0
            if ( pSocketPane->m_bBusy )
                return 1;
            pSocketPane->ResetUi();
        }
        break;
    }

    case AREA_STALL:
        if ( CIFStall* pStall = static_cast<CIFStall*>(InterfaceWindow(WND_STALL)) )
        {
            if ( pStall->IsOwnStall() )
            {
                const WORD wFlags = static_cast<CIFStall*>(InterfaceWindow(WND_STALL))->m_bNetworkStall
                                  ? STALL_FLAG_REMOVE_NETWORK : 0;
                g_InterfaceNetSender.SendStallUpdate(STALL_REMOVE_ROW, (BYTE)pSlot->GetSourceIndex(), 0, 0, 0,
                                                     0, 0, NULL, NULL, wFlags);
            }
            else
            {
                MainInventory()->OpenStallBuyDialog(pSlot);
            }
        }
        return 1;

    case AREA_UNITY_STORAGE:
        g_pCGInterface->ShowSystemMessageByType(0,
            LWString(Text(L"UIIT_STT_UNITY_SERVER_USE_STORAGEROOM_ERROR_MOVE")).c_str());
        return 1;

    case AREA_COS:
    {
        // A COS slot counts on its page.
        CIFCOS* pCos = static_cast<CIFCOS*>(InterfaceWindow(WND_COS));
        if ( pCos && pCos->GetInventoryWnd() )
            nSrcSlot += CIFCOSInventory::SLOTS_PER_PAGE * pCos->GetInventoryWnd()->GetCurrentPage();
        break;
    }

    case AREA_SOLD_ITEMS:
        // A sold item: the buy-back dialog opens, and the move below is sent as well.
        if ( CSOItem* pItem = pSlot->GetSlotObject() )
        {
            if ( !pItem->GetRefObjData()->IsTypeId_3_3_8() )
                OpenBuybackDialog(pItem, pSlot);
        }
        break;

    case AREA_GRANT_MAGIC:
        static_cast<CIFGrantMagicAttributeWnd*>(InterfaceWindow(WND_GRANT_MAGIC))->OnItemRemoved(pSource);
        pSlot->ClearSlot();
        pSlot->SetAlpha(255);
        return 1;

    default:
        pSlot->SetAlpha(255);
        pSlot->SetFrontColor(0);
        break;
    }

    if ( !bSourceKnown )   // Not in the original (fix): no source slot, nothing to move
        return 1;
    g_pCGInterface->SendItemMovePacket(nKind, nSrcSlot, pTarget->GetSlotKind(), pTarget->m_nSourceIndex, 1, 0);
    return 1;
}

// 0x6B4610: the message-map entry points straight at code the analysis left outside a function.
int CIFInventory::OnItemDialogResult(CIFMessageBox* pBox, int nResult)
{
    if ( !m_pItemDialog )
        return 0;

    const int  nDraggedTab   = (int)pBox->GetParam(s_szDraggedTab);
    const int  nDraggedPage  = (int)pBox->GetParam(s_szDraggedPage);
    const int  nDraggedIndex = (int)pBox->GetParam(s_szDraggedItemIndex);
    const int  nDroppedIndex = (int)pBox->GetParam(s_szDroppedItemIndex);
    const int  nStoragePage  = (int)pBox->GetParam(s_szStorageRoomPage);
    const BYTE byRestoreIdx  = (BYTE)pBox->GetParam(s_szReStoreIndex);
    const __int64 nQuantity  = m_pItemDialog->m_nQuantity;
    const int  nMode         = m_pItemDialog->m_nTotalMode;
    CGInterface* pInterface  = g_pCGInterface;

    switch ( pBox->m_byLayout )
    {
    case CIFMessageBox::LAYOUT_STORE:
        if ( nResult != 1 || nQuantity <= 0 )
        {
            CIFSlotWithHelp::ResetAllSlotAlpha();
            break;
        }
        switch ( nMode )
        {
        case CIFMessageBox::STOREMSG_BUY:
            pInterface->SendItemMovePacket(AREA_NPC_SHOP,
                nDraggedIndex + STORE_SLOTS_PER_PAGE * (nDraggedPage + STORE_PAGES_PER_TAB * nDraggedTab),
                AREA_INVENTORY, -1, (int)nQuantity, 0);
            break;
        case CIFMessageBox::STOREMSG_SELL:
            pInterface->SendItemMovePacket(AREA_INVENTORY, nDraggedIndex, AREA_NPC_SHOP, -1,
                MovedQuantity(MainInventory()->GetItemAt(nDraggedIndex), nQuantity), 0);
            break;
        case CIFMessageBox::STOREMSG_DEPOSIT:
            pInterface->SendItemMovePacket(AREA_INVENTORY, nDraggedIndex, AREA_STORAGE,
                nDroppedIndex + STORAGE_SLOTS_PER_PAGE * nStoragePage,
                MovedQuantity(MainInventory()->GetItemAt(nDraggedIndex), nQuantity), 0);
            break;
        case CIFMessageBox::STOREMSG_DEPOSIT2:
            // Not in the original (fix): the original works the single-unit count out and sends the typed quantity.
            pInterface->SendItemMovePacket(AREA_INVENTORY, nDraggedIndex, AREA_GUILD_STORAGE,
                nDroppedIndex + STORAGE_SLOTS_PER_PAGE * nStoragePage,
                MovedQuantity(MainInventory()->GetItemAt(nDraggedIndex), nQuantity), 0);
            break;
        case CIFMessageBox::STOREMSG_WITHDRAW:
            WithdrawStorageItem(pInterface, AREA_STORAGE, nDraggedPage, nDraggedIndex, nDroppedIndex, nQuantity);
            break;
        case CIFMessageBox::STOREMSG_WITHDRAW2:
            WithdrawStorageItem(pInterface, AREA_GUILD_STORAGE, nDraggedPage, nDraggedIndex, nDroppedIndex, nQuantity);
            break;
        case CIFMessageBox::STOREMSG_CONFIRM:
            pInterface->SendItemMovePacket(AREA_INVENTORY, nDraggedIndex, AREA_EXCHANGE, -1,
                MovedQuantity(MainInventory()->GetItemAt(nDraggedIndex), nQuantity), 0);
            break;
        }
        break;

    case CIFMessageBox::LAYOUT_STORE_MONEY:
        if ( nResult != 1 || nQuantity <= 0 )
        {
            CIFSlotWithHelp::ResetAllSlotAlpha();
            break;
        }
        switch ( nMode )
        {
        case CIFMessageBox::STOREMSG_DEPOSIT_MONEY:
            g_InterfaceNetSender.SendItemMoveByKinds(AREA_INVENTORY, AREA_STORAGE, nQuantity);
            break;
        case CIFMessageBox::STOREMSG_WITHDRAW_MONEY:
            g_InterfaceNetSender.SendItemMoveByKinds(AREA_STORAGE, AREA_INVENTORY, nQuantity);
            break;
        case CIFMessageBox::STOREMSG_DEPOSIT_MONEY2:
            g_InterfaceNetSender.SendItemMoveByKinds(AREA_INVENTORY, AREA_GUILD_STORAGE, nQuantity);
            break;
        case CIFMessageBox::STOREMSG_WITHDRAW_MONEY2:
            g_InterfaceNetSender.SendItemMoveByKinds(AREA_GUILD_STORAGE, AREA_INVENTORY, nQuantity);
            break;
        case CIFMessageBox::STOREMSG_AMOUNT_MONEY:
            g_InterfaceNetSender.SendItemMoveByKinds(AREA_INVENTORY, AREA_EXCHANGE, nQuantity);
            break;
        case CIFMessageBox::STOREMSG_AMOUNT_MONEY2:
            g_InterfaceNetSender.SendItemMoveByKinds(AREA_INVENTORY, AREA_NONE, nQuantity);
            break;
        case CIFMessageBox::STOREMSG_STALL_REGISTER:
        {
            CIFStall* pStall = static_cast<CIFStall*>(InterfaceWindow(WND_STALL));
            if ( !pStall )
                return 1;   // the dialog stays
            const WORD wFlags = pStall->m_bNetworkStall ? STALL_FLAG_ADD_NETWORK : 0;
            g_InterfaceNetSender.SendStallUpdate(STALL_ADD_ITEM, m_pItemDialog->m_by8D8, (BYTE)nDraggedIndex,
                                                 (WORD)nQuantity, m_pItemDialog->m_nSecondValue, 0, 0, NULL, NULL,
                                                 wFlags);
            break;
        }
        case CIFMessageBox::STOREMSG_STALL_BUY:
        {
            CIFStall* pStall = static_cast<CIFStall*>(InterfaceWindow(WND_STALL));
            if ( pStall && !pStall->IsOwnStall() )
                g_InterfaceNetSender.SendStallBuy((BYTE)m_pItemDialog->m_dw8D0);   // 0x63BDC0: the row
            CIFSlotWithHelp::ResetAllSlotAlpha();
            break;
        }
        }
        break;

    case CIFMessageBox::LAYOUT_STORE_CONFIRM:
        if ( nResult != 1 || nQuantity <= 0 )
            break;
        switch ( nMode )
        {
        case CIFMessageBox::STOREMSG_SELL:
            pInterface->SendItemMovePacket(AREA_INVENTORY, nDraggedIndex, AREA_NPC_SHOP, -1,
                MovedQuantity(MainInventory()->GetItemAt(nDraggedIndex), nQuantity), 0);
            break;
        case CIFMessageBox::STOREMSG_REBUY:
            pInterface->SendItemBuyBack(byRestoreIdx);
            break;
        case CIFMessageBox::STOREMSG_DEPOSIT:
            pInterface->SendItemMovePacket(AREA_INVENTORY, nDraggedIndex, AREA_STORAGE,
                nDroppedIndex + STORAGE_SLOTS_PER_PAGE * nStoragePage,
                MovedQuantity(MainInventory()->GetItemAt(nDraggedIndex), nQuantity), 0);
            break;
        case CIFMessageBox::STOREMSG_DEPOSIT2:
            // Not in the original (fix): the original works the single-unit count out and sends the typed quantity.
            pInterface->SendItemMovePacket(AREA_INVENTORY, nDraggedIndex, AREA_GUILD_STORAGE,
                nDroppedIndex + STORAGE_SLOTS_PER_PAGE * nStoragePage,
                MovedQuantity(MainInventory()->GetItemAt(nDraggedIndex), nQuantity), 0);
            break;
        case CIFMessageBox::STOREMSG_WITHDRAW:
            WithdrawStorageItem(pInterface, AREA_STORAGE, nDraggedPage, nDraggedIndex, nDroppedIndex, nQuantity);
            break;
        case CIFMessageBox::STOREMSG_WITHDRAW2:
            WithdrawStorageItem(pInterface, AREA_GUILD_STORAGE, nDraggedPage, nDraggedIndex, nDroppedIndex, nQuantity);
            break;
        }
        break;
    }

    DestroyItemDialog();
    return 1;
}
