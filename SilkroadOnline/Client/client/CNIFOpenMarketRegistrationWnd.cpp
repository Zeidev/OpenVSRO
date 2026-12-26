#include "CNIFOpenMarketRegistrationWnd.h"
#include "CNIFOpenMarketRegistrationSlot.h"
#include "CNIFOpenMarketRegistrationPriceMsgBox.h"
#include "CNIFOpenMarketRegistrationCancelMsgBox.h"
#include "CNIFOpenMarketRegistrationConfirmationMsgBox.h"
#include "CNIFOpenMarketBalanceWnd.h"           // MoveEntryToBalance, GetGoldAmountColor
#include "CNIFOpenMarket.h"
#include "CNIFButton.h"
#include "CNIFStatic.h"
#include "CNIFPageManager.h"
#include "CIFSlotWithHelp.h"
#include "CIFMainPopup.h"
#include "CIFInventory.h"
#include "CICPlayer.h"                          // g_dwLocalPlayerGID
#include "CNInterfaceResource.h"                // g_NInterfaceResource
#include "CGInterface.h"                        // g_pCGInterface
#include "CGlobalDataManager.h"                 // g_GlobalDataManager.GetItemData
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CGame.h"                              // BeginNetRequest / SendNetMessage
#include "Data/CItemData.h"                     // SItemRecord
#include "client/MsgStreamBuffer.h"             // CMsgStreamBuffer
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE8BB0 (registered at 0xD68AF0): "CNIFOpenMarketRegistrationWnd", sizeof 0x440, base CNIFWnd.
SGWndRuntimeClass g_CNIFOpenMarketRegistrationWndRuntimeClass("CNIFOpenMarketRegistrationWnd",
                                                              CNIFOpenMarketRegistrationWnd::CreateObject,
                                                              CNIFOpenMarketRegistrationWnd::DestroyObject,
                                                              &g_CNIFWndRuntimeClass,
                                                              sizeof(CNIFOpenMarketRegistrationWnd), 0);

// 0xD94BB8: the CNIFOpenMarketRegistrationWnd message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFOpenMarketRegistrationWnd, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFOpenMarketRegistrationWnd::OnBindControls)   // 0x5DF180
    MSGMAP_ENTRY(0x1, 0x0, 40, 40, MSGSIG_V, CNIFOpenMarketRegistrationWnd::OnSortClicked)                   // 0x5E69F0
    MSGMAP_ENTRY(0x1, 0x0, 41, 41, MSGSIG_V, CNIFOpenMarketRegistrationWnd::OnSortClicked)                   // 0x5E69F0
    MSGMAP_ENTRY(0x1, 0x0, 43, 43, MSGSIG_V, CNIFOpenMarketRegistrationWnd::OnSortClicked)                   // 0x5E69F0
    MSGMAP_ENTRY(0x1, 0x0, 44, 44, MSGSIG_V, CNIFOpenMarketRegistrationWnd::OnSortClicked)                   // 0x5E69F0
    MSGMAP_ENTRY(0x1, 0x0, 45, 45, MSGSIG_V, CNIFOpenMarketRegistrationWnd::OnSortClicked)                   // 0x5E69F0
    MSGMAP_ENTRY(0x1, 0x0, 46, 46, MSGSIG_V, CNIFOpenMarketRegistrationWnd::OnSortClicked)                   // 0x5E69F0
    MSGMAP_ENTRY(0x2, 0x8071, 61, 61, MSGSIG_V_MESSAGE_HWND, CNIFOpenMarketRegistrationWnd::OnPageChanged)   // 0x5E6A30
    MSGMAP_ENTRY(0x1, 0x0, 110, 110, MSGSIG_V, CNIFOpenMarketRegistrationWnd::OnRowClicked)                  // 0x5E17A0
    MSGMAP_ENTRY(0x1, 0x0, 53, 53, MSGSIG_V, CNIFOpenMarketRegistrationWnd::OnRegisterClicked)               // 0x5E34C0
    MSGMAP_ENTRY(0x1, 0x0, 54, 54, MSGSIG_V, CNIFOpenMarketRegistrationWnd::OnCancelClicked)                 // 0x5DFAD0
END_MSGMAP()

// --- unported callees ---
#include "TextUtil.h"   // FormatInt / FormatInt64Grouped / WStringLessNoCase
#include "FmnTidGroupMapRecord.h"               // SFmnTidGroupMapRecord

namespace
{
    // 0x00EE8BD0 (dynamic initializer 0xD68C80, destroyed at exit by 0xD7C1B0): an entry of the
    // registration source file used only by dead code (0x5E6D40).
    SMarketEntry s_unusedRegistrationEntry;

    const wchar_t* const s_szTextGold = L"UIIT_STT_GOLD";

    const DWORD SYSMSG_COLOR            = 0xFFDBC99B;
    const int   SYSMSG_NOT_TRADABLE     = 6202;     // text id: the item cannot be traded
    const int   SYSMSG_CASH_ITEM        = 28682;    // text id: a cash item cannot be registered
    const int   SYSMSG_TYPE_NOT_TRADABLE = 1;
    const int   SYSMSG_TYPE_CASH_ITEM   = 34;

    CNIFWnd* ChildWnd(CNIFWnd* pParent, int nControlId)
    {
        return static_cast<CNIFWnd*>(pParent->FindChildById(nControlId));
    }

    CIFInventory* GetInventory()
    {
        return g_pCGInterface->GetMainPopup()->GetInventory();
    }

    // A row that holds a waiting item (an item in its slot but no registration).
    bool HoldsWaitingItem(CNIFOpenMarketRegistrationSlot* pRow)
    {
        return pRow->GetItemSlot()->m_pItem && !pRow->HasEntry();
    }

    // A window of the interface resource, loaded from pszFile (parent: the interface) when missing.
    CNIFWnd* GetOrLoadInterface(DWORD dwId, const char* pszFile)
    {
        if ( !g_NInterfaceResource.GetInterface(dwId) )
            g_NInterfaceResource.LoadInterfaceFile(pszFile, g_pCGInterface, false);
        return g_NInterfaceResource.GetInterface(dwId);
    }
}

// 0x5E74B0
CNIFOpenMarketRegistrationWnd::CNIFOpenMarketRegistrationWnd()   // : CNIFWnd() (0x46C3D0)
    : m_pSelectedSlot(NULL)
    , m_pPriceBox(NULL)
    , m_pCancelBox(NULL)
    , m_pConfirmBox(NULL)
    , m_byCurrentPage(0)
    , m_byPageCount(0)
    , m_bRegistrationLocked(0)
    , m_n64TotalDeposit(0)
{
    // (The pages vector is cleared once more here - it is empty already.)
    m_vecPages.clear();
    m_pCurrentPage = NULL;
}

// 0x5E4D10: the vectors, the pages, the row list, then ~CNIFWnd (0x46C690) - implicit.
CNIFOpenMarketRegistrationWnd::~CNIFOpenMarketRegistrationWnd()
{
}

// 0x5E7750
CNIFOpenMarketRegistrationWnd* CNIFOpenMarketRegistrationWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFOpenMarketRegistrationWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFOpenMarketRegistrationWnd();
}

// 0x5DC920
void CNIFOpenMarketRegistrationWnd::DestroyObject(CNIFOpenMarketRegistrationWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFOpenMarketRegistrationWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5E4EB0)
void* CNIFOpenMarketRegistrationWnd::GetClassMetadataAddress()
{
    return &g_CNIFOpenMarketRegistrationWndRuntimeClass;
}

// slot 1 (0x5E4ED0): the dword at record+0x0C (0xEE8BBC).
INT_PTR CNIFOpenMarketRegistrationWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFOpenMarketRegistrationWndRuntimeClass.pParent;
}

// slot 3 (0x5DC9F0)
void* CNIFOpenMarketRegistrationWnd::GetSharedDispatchMetadata()
{
    return &g_CNIFOpenMarketRegistrationWndMessageMap;
}

// slot 4 (0x5DCA00)
int CNIFOpenMarketRegistrationWnd::ReturnMinusOneForArgument(void* pId)
{
    unsigned int nId = (unsigned int)(UINT_PTR)pId;
    if ( nId < CONTROL_FIRST_ROW || nId > CONTROL_FIRST_ROW + SLOT_COUNT - 1 )
        return -1;
    return CONTROL_FIRST_ROW;
}

// slot 10 (0x5DCA20)
char CNIFOpenMarketRegistrationWnd::OnCreate(int /*nParam*/)
{
    return 1;
}

// slot 28 (0x5E3FF0)
char CNIFOpenMarketRegistrationWnd::DefaultReject(CGWnd* pSource, INT_PTR arg2, int /*nDepth*/)
{
    CObj* pTarget = reinterpret_cast<CObj*>(arg2);
    if ( pTarget && pTarget->IsKindOf(&g_CNIFOpenMarketRegistrationSlotRuntimeClass) )
    {
        CNIFOpenMarketRegistrationSlot* pRow = static_cast<CNIFOpenMarketRegistrationSlot*>(pTarget);
        OpenRegistrationDialog(static_cast<CIFSlotWithHelp*>(pSource), pRow->m_nSlotIndex);
    }
    return 1;
}

// 0x5DF180
int CNIFOpenMarketRegistrationWnd::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    static const int s_anSortButtonIds[SORT_KEY_COUNT] = { 40, 41, 43, 44, 45 };

    CNIFWnd* pSortGroup = ChildWnd(this, CONTROL_SORT_GROUP);
    m_dwReserved3D0 = 0;
    for ( int nKey = 0; nKey < SORT_KEY_COUNT; ++nKey )
        m_apSortButtons[nKey] = static_cast<CNIFButton*>(pSortGroup->FindChildById(s_anSortButtonIds[nKey]));
    m_pPageManager = static_cast<CNIFPageManager*>(FindChildById(CONTROL_PAGES));
    m_pPageManager->SetPages(4, 1);
    m_pPageManager->SetVisible(0);

    m_pGoldLabel  = static_cast<CNIFStatic*>(ChildWnd(ChildWnd(this, CONTROL_INFO_GROUP), CONTROL_GOLD_GROUP)->FindChildById(CONTROL_GOLD));
    m_pTotalLabel = static_cast<CNIFStatic*>(ChildWnd(ChildWnd(this, CONTROL_INFO_GROUP), CONTROL_TOTAL_GROUP)->FindChildById(CONTROL_TOTAL));
    UpdateGold();
    m_dwOwnerGID = g_dwLocalPlayerGID;

    for ( int nRow = 0; nRow < SLOT_COUNT; ++nRow )
    {
        m_apRows[nRow] = static_cast<CNIFOpenMarketRegistrationSlot*>(ChildWnd(this, CONTROL_SORT_GROUP)->FindChildById(CONTROL_FIRST_ROW + nRow));   // the rows sit in group 121
        m_apRows[nRow]->SetSlotIndex(nRow);
    }
    ResetRows();
    return 0;
}

// 0x5E69F0
void CNIFOpenMarketRegistrationWnd::OnSortClicked()
{
    int nSenderId = CGWnd::GetMessageSenderId();
    for ( int nKey = 1; nKey <= SORT_KEY_COUNT; ++nKey )
    {
        if ( (int)m_apSortButtons[nKey - 1]->GetWindowId() == nSenderId )
        {
            RefreshPage((BYTE)nKey);
            return;
        }
    }
}

// 0x5E6A30
void CNIFOpenMarketRegistrationWnd::OnPageChanged(const int* pInfo, const void* /*pArgument*/)
{
    // pInfo[3]: the page the control moved to.
    int nPage = pInfo[3];
    if ( m_byCurrentPage == nPage )
        return;
    if ( nPage >= m_byPageCount )
    {
        m_byCurrentPage = (BYTE)nPage;
        ClearRows();
        return;
    }
    // A later page is only reachable while the pages before it are filled.
    if ( m_byCurrentPage < nPage && (BYTE)(RecountEntries() / 10 + 1) <= nPage )
    {
        g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(L"UIIT_STT_OPEN_MARKET_ENTER_PAGE_ERROR")->c_str());
        m_pPageManager->SetPages(m_byCurrentPage, m_byPageCount);
        return;
    }
    if ( !m_pPageManager )
        return;

    m_byCurrentPage = (BYTE)nPage;
    // (The original also computes a shortened last group here; it is only used when the next page
    // is not a group start, where SetPages is not called.)
    if ( (nPage + 1) % 4 == 0 && m_byPageCount )
        m_pPageManager->SetPages((BYTE)nPage, m_byPageCount);
    RefreshPage(0);
}

// 0x5E17A0
void CNIFOpenMarketRegistrationWnd::OnRowClicked()
{
    int nSenderId = CGWnd::GetMessageSenderControlId();
    for ( int nRow = 0; nRow < SLOT_COUNT; ++nRow )
    {
        CNIFOpenMarketRegistrationSlot* pRow = m_vecSlots[nRow];
        if ( pRow->GetControlId() != nSenderId )
            continue;
        if ( m_pSelectedSlot )
        {
            m_pSelectedSlot->SetSelected(0);
            if ( m_pSelectedSlot == pRow )
            {
                // A click on the selected row deselects it.
                m_pSelectedSlot = NULL;
                return;
            }
        }
        m_pSelectedSlot = pRow;
        if ( !pRow->SetSelected(1) )
        {
            m_pSelectedSlot = NULL;
            return;
        }
    }
}

// 0x5E34C0
void CNIFOpenMarketRegistrationWnd::OnRegisterClicked()
{
    if ( !g_pCGInterface )
        return;
    CNIFWnd* pEnchant = g_NInterfaceResource.GetInterface(NIF_ENCHANT);   // inlined 0x799580
    if ( pEnchant && pEnchant->IsVisible() == 1 )
    {
        g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(L"UIIT_STT_OPEN_MARKET_SELL_IMPOSSIBLE")->c_str());
        return;
    }

    int nRow = 0;
    while ( !HoldsWaitingItem(m_apRows[nRow]) )
    {
        if ( ++nRow >= SLOT_COUNT )
            return;
    }

    // The fee: 1 % of every waiting price of at least 1 000 000.
    __int64 n64Fee = 0;
    for ( LVector<CNIFOpenMarketRegistrationSlot*>::Type::iterator it = m_vecSlots.begin(); it != m_vecSlots.end(); ++it )
    {
        CNIFOpenMarketRegistrationSlot* pRow = *it;
        if ( pRow->GetItemSlot()->m_pItem && !pRow->m_bHasEntry && pRow->GetPrice() >= FEE_MIN_PRICE )
            n64Fee += pRow->GetPrice() / FEE_DIVISOR;
    }

    m_pConfirmBox = static_cast<CNIFOpenMarketRegistrationConfirmationMsgBox*>(GetOrLoadInterface(NIF_CONFIRM_BOX, "res_ui\\open_market_1_3.2dt"));
    m_pConfirmBox->AddToTopLevelList();
    m_pConfirmBox->ShowEnterMessage(n64Fee);
    m_pConfirmBox->SetVisible(1);
    g_pCGInterface->CenterWndOnScreen(m_pConfirmBox, 0);
}

// 0x5DFAD0
void CNIFOpenMarketRegistrationWnd::OnCancelClicked()
{
    m_pCancelBox = static_cast<CNIFOpenMarketRegistrationCancelMsgBox*>(GetOrLoadInterface(NIF_CANCEL_BOX, "res_ui\\open_market_1_2.2dt"));
    if ( m_pSelectedSlot )
    {
        if ( m_pSelectedSlot->HasEntry() )
        {
            SItemRecord* pRecord = g_GlobalDataManager.GetItemData(m_pSelectedSlot->m_pEntry->dwRefItemId);
            m_pCancelBox->AddToTopLevelList();
            m_pCancelBox->SetMode(CNIFOpenMarketRegistrationCancelMsgBox::MODE_CANCEL_ENTERED,
                                  LWString(*g_TextStringManager.GetText(pRecord->strNameStrID)));
        }
        else
        {
            m_pCancelBox->AddToTopLevelList();
            SItemRecord* pRecord = m_pSelectedSlot->GetItemSlot()->m_slotItem.GetRefObjData();
            m_pCancelBox->SetMode(CNIFOpenMarketRegistrationCancelMsgBox::MODE_CANCEL_WAITING,
                                  LWString(*g_TextStringManager.GetText(pRecord->strNameStrID)));
        }
    }
    else
    {
        BYTE byMode = CNIFOpenMarketRegistrationCancelMsgBox::MODE_CANCEL_ALL_ENTERED;
        for ( int nRow = 0; nRow < SLOT_COUNT; ++nRow )
        {
            if ( HoldsWaitingItem(m_apRows[nRow]) )
            {
                byMode = CNIFOpenMarketRegistrationCancelMsgBox::MODE_CANCEL_ALL_WAITING;
                break;
            }
        }
        m_pCancelBox->AddToTopLevelList();
        m_pCancelBox->SetMode(byMode, LWString(L""));
    }
    m_pCancelBox->SetVisible(1);
    g_pCGInterface->CenterWndOnScreen(m_pCancelBox, 0);
}

// 0x5DCA70
void CNIFOpenMarketRegistrationWnd::ResetWaitingItems()
{
    for ( int nRow = 0; nRow < SLOT_COUNT; ++nRow )
        m_apRows[nRow]->ResetWaitingItem();
}

// 0x5DDBD0
void CNIFOpenMarketRegistrationWnd::ResetRows()
{
    for ( int nRow = 0; nRow < SLOT_COUNT; ++nRow )
        m_apRows[nRow]->ResetWaitingItem();
    ResetWaitingItems();
    GetInventory()->SetAllSlotsEnabled(1);
}

// 0x5DEC30
void CNIFOpenMarketRegistrationWnd::UpdateGold()
{
    CIFInventory* pInventory = GetInventory();
    __int64 n64Gold = pInventory->m_n64Gold;
    LWString strGold;
    FormatInt64Grouped(&strGold, n64Gold, 3, NULL);
    m_pGoldLabel->SetTextFormatted(L"%s %s", strGold.c_str(), g_TextStringManager.GetText(s_szTextGold)->c_str());
    m_pGoldLabel->m_font.SetAllColorSlots(GetGoldAmountColor(n64Gold));
}

// 0x5DF2A0
void CNIFOpenMarketRegistrationWnd::ExecuteEnterCancelAction(BYTE byMode)
{
    switch ( byMode )
    {
    case CNIFOpenMarketRegistrationCancelMsgBox::MODE_CANCEL_ALL_WAITING:
        for ( int nRow = 0; nRow < SLOT_COUNT; ++nRow )
        {
            CNIFOpenMarketRegistrationSlot* pRow = m_apRows[nRow];
            if ( HoldsWaitingItem(pRow) )
            {
                pRow->ClearEntry();
                GetInventory()->SetSlotEnabled(pRow->GetSourceSlot(), 1);
            }
        }
        break;
    case CNIFOpenMarketRegistrationCancelMsgBox::MODE_CANCEL_ALL_ENTERED:
        if ( BeginNetRequest(OPCODE_CANCEL, FALSE) )
        {
            CMsgStreamBuffer msg((WORD)OPCODE_CANCEL);
            msg.BeginWrite();
            BYTE byAll = 0;
            msg.WriteBytes(&byAll, 1);
            msg.BeginRead();
            SendNetMessage(&msg);
        }
        break;
    case CNIFOpenMarketRegistrationCancelMsgBox::MODE_CANCEL_ENTERED:
        if ( BeginNetRequest(OPCODE_CANCEL, FALSE) )
        {
            CMsgStreamBuffer msg((WORD)OPCODE_CANCEL);
            msg.BeginWrite();
            DWORD dwId = m_pSelectedSlot->m_pEntry->dwId;
            BYTE byOne = 1;
            msg.WriteBytes(&byOne, 1);
            msg.WriteBytes(&dwId, 4);
            msg.BeginRead();
            SendNetMessage(&msg);
        }
        break;
    case CNIFOpenMarketRegistrationCancelMsgBox::MODE_CANCEL_WAITING:
        if ( m_pSelectedSlot->GetItemSlot()->m_pItem )
        {
            GetInventory()->SetSlotEnabled(m_pSelectedSlot->GetSourceSlot(), 1);
            m_pSelectedSlot->ClearEntry();
            m_pSelectedSlot = NULL;
        }
        break;
    }
    UpdateGold();
}

// 0x5E1830
void CNIFOpenMarketRegistrationWnd::ClearRows()
{
    for ( unsigned int nRow = 0; nRow < SLOT_COUNT && nRow < m_vecSlots.size(); ++nRow )
    {
        CNIFOpenMarketRegistrationSlot* pRow = m_apRows[nRow];
        if ( HoldsWaitingItem(pRow) )
        {
            // A waiting item goes back to the inventory.
            pRow->ClearEntry();
            GetInventory()->SetSlotEnabled(pRow->GetSourceSlot(), 1);
        }
        m_vecSlots[nRow]->ClearEntry();
    }
    if ( m_pSelectedSlot )
        m_pSelectedSlot->ClearEntry();
    m_byEntryCount = 0;
    m_pSelectedSlot = NULL;
}

// 0x5E1920
void CNIFOpenMarketRegistrationWnd::SetWaitingRow(int nRow, __int64 n64Price, CSOItem* pItem)
{
    CNIFOpenMarketRegistrationSlot* pRow = m_apRows[nRow];
    pRow->SetPrice(n64Price);
    pRow->SetQuantity(pItem->GetOverlapCount());
    pRow->ShowWaitingText();
    pRow->SetItem(pItem);
    pRow->RefreshItemName();
    pRow->SetSourceSlot((BYTE)pItem->GetSlot());
    m_vecSlots[nRow] = pRow;
}

// 0x5E19C0
void CNIFOpenMarketRegistrationWnd::UpdateEntryItem(CMsgStreamBuffer* pMsg)
{
    CSOItem unusedItem;
    LString strUnused;
    DWORD dwId;
    *pMsg >> strUnused;
    pMsg->ReadBytes(&dwId, 4);
    if ( m_vecPages.empty() )
        return;
    for ( int nRow = 0; nRow < SLOT_COUNT; ++nRow )
    {
        SMarketEntry* pEntry = m_vecSlots[nRow]->m_pEntry;
        if ( pEntry->dwId == dwId )
        {
            pEntry->item.Read(pMsg, 1);
            m_vecSlots[nRow]->SetEntry(pEntry);
            return;
        }
    }
}

// 0x5E3100
int CNIFOpenMarketRegistrationWnd::GetFirstFreeRow()
{
    m_pCurrentPage = &m_vecPages[m_byCurrentPage];
    int nRow = (int)m_pCurrentPage->size();
    while ( nRow < SLOT_COUNT && HoldsWaitingItem(m_apRows[nRow]) )
        ++nRow;
    return nRow;
}

// 0x5E31B0
void CNIFOpenMarketRegistrationWnd::RegisterDraggedItem(CIFSlotWithHelp* pSource, __int64 n64Price)
{
    CSOItem item;
    item.SetRefItemId(pSource->GetSlotObject()->GetRefObjData()->dwID);
    item.SetSlot(pSource->GetSourceIndex());
    item.SetQuantity(pSource->GetSlotObject()->GetOverlapCount());
    int nRow = GetFirstFreeRow();
    if ( nRow < SLOT_COUNT )
    {
        SetWaitingRow(nRow, n64Price, &item);
        CIFInventory* pInventory = GetInventory();
        pInventory->SetFlag64(0);
        pInventory->SetSlotEnabled(pSource->GetSourceIndex(), 0);
    }
}

// 0x5E3300
bool CNIFOpenMarketRegistrationWnd::OpenRegistrationDialog(CIFSlotWithHelp* pSource, int nRow)
{
    if ( m_dwOwnerGID != g_dwLocalPlayerGID )
        return false;
    if ( GetFirstFreeRow() >= SLOT_COUNT )
    {
        g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(L"UIIT_STT_OPEN_MARKET_ADD_ENTERD_ERROR")->c_str());
        return true;
    }
    if ( pSource->GetSlotKind() != SLOT_KIND_INVENTORY || IsRegistrationLocked() )
        return true;
    SItemRecord* pRecord = pSource->GetSlotObject()->GetRefObjData();
    if ( !pRecord->byCanTrade || pSource->ReadSlotState() != 1 )
    {
        g_pCGInterface->ShowSystemMessage(SYSMSG_TYPE_NOT_TRADABLE, SYSMSG_NOT_TRADABLE, SYSMSG_COLOR, 0, 1);
        return true;
    }
    if ( pRecord->IsCashTypeId1_3() )
    {
        g_pCGInterface->ShowSystemMessage(SYSMSG_TYPE_CASH_ITEM, SYSMSG_CASH_ITEM, SYSMSG_COLOR, 0, 1);
        return true;
    }
    if ( m_apRows[nRow]->HasWaitingItem() )
        return true;

    GetInventory();   // (the original fetches the inventory here without using it)
    m_pPriceBox = static_cast<CNIFOpenMarketRegistrationPriceMsgBox*>(GetOrLoadInterface(NIF_PRICE_BOX, "res_ui\\open_market_1_1.2dt"));
    m_pPriceBox->AddToTopLevelList();
    m_pPriceBox->SetItem(pSource, nRow);
    m_pPriceBox->SetVisible(1);
    g_pCGInterface->CenterWndOnScreen(m_pPriceBox, 0);
    return true;
}

// 0x5E36A0
void CNIFOpenMarketRegistrationWnd::SendRegistrations()
{
    BYTE byCount = 0;
    for ( LVector<CNIFOpenMarketRegistrationSlot*>::Type::iterator it = m_vecSlots.begin(); it != m_vecSlots.end(); ++it )
    {
        if ( (*it)->GetItemSlot()->m_pItem && !(*it)->m_bHasEntry )
            ++byCount;
    }

    if ( byCount && BeginNetRequest(OPCODE_REGISTER, FALSE) )
    {
        CMsgStreamBuffer msg((WORD)OPCODE_REGISTER);
        msg.BeginWrite();
        msg.WriteBytes(&byCount, 1);
        for ( LVector<CNIFOpenMarketRegistrationSlot*>::Type::iterator it = m_vecSlots.begin(); it != m_vecSlots.end(); ++it )
        {
            CNIFOpenMarketRegistrationSlot* pRow = *it;
            if ( !pRow->GetItemSlot()->m_pItem || pRow->m_bHasEntry )
                continue;
            CSOItem& slotItem = pRow->GetItemSlot()->m_slotItem;
            BYTE    byItemSlot  = (BYTE)(slotItem.GetSlot() + INVENTORY_SLOT_OFFSET);
            DWORD   dwQuantity  = pRow->GetQuantity();
            DWORD   dwRefItemId = pRow->GetWaitingItemRefId();
            // Not in the original (fix): the original (0x5E36A0) writes the address of the type group record as the
            // 4-byte type group; the record's nTidGroupID is sent (0 without a mapping).
            const SFmnTidGroupMapRecord* pGroup = g_GlobalDataManager.FindFmnTidGroup(slotItem.GetRefObjData()->wTypeBits);
            DWORD   dwTypeGroup = pGroup ? static_cast<DWORD>(pGroup->nTidGroupID) : 0;
            __int64 n64Price    = pRow->GetPrice();
            msg.WriteBytes(&byItemSlot, 1);
            msg.WriteBytes(&dwQuantity, 4);
            msg.WriteBytes(&dwRefItemId, 4);
            msg.WriteBytes(&dwTypeGroup, 4);
            msg.WriteBytes(&n64Price, 8);
        }
        msg.BeginRead();
        SendNetMessage(&msg);
    }
    UpdateGold();
}

// 0x5E3980
void CNIFOpenMarketRegistrationWnd::UpdateEntry(SMarketEntry info)
{
    if ( m_vecPages.empty() )
        return;
    for ( int nPage = 0; nPage < m_byPageCount; ++nPage )
    {
        m_pCurrentPage = &m_vecPages[nPage];
        for ( MarketPage::iterator it = m_pCurrentPage->begin(); it != m_pCurrentPage->end(); ++it )
        {
            if ( it->dwId == info.dwId )
            {
                it->dwRefItemId   = info.dwRefItemId;
                it->byState       = info.byState;
                it->n64Commission = info.n64Commission;
                it->tExpire       = info.tExpire;
            }
        }
    }
}

// 0x5E3AE0
void CNIFOpenMarketRegistrationWnd::UpdateTotalDepositText()
{
    m_n64TotalDeposit = 0;
    if ( m_vecPages.empty() )
        return;
    for ( int nPage = 0; nPage < m_byPageCount; ++nPage )
    {
        m_pCurrentPage = &m_vecPages[nPage];
        for ( MarketPage::iterator it = m_pCurrentPage->begin(); it != m_pCurrentPage->end(); ++it )
            m_n64TotalDeposit += it->n64Deposit;
    }
    LWString strTotal;
    FormatInt64Grouped(&strTotal, m_n64TotalDeposit, 3, NULL);
    m_pTotalLabel->SetTextFormatted(L"%s %s", strTotal.c_str(), g_TextStringManager.GetText(s_szTextGold)->c_str());
}

// 0x5E3CA0
BYTE CNIFOpenMarketRegistrationWnd::RecountEntries()
{
    m_byEntryCount = 0;
    for ( int nPage = 0; nPage < m_byPageCount; ++nPage )
    {
        m_pCurrentPage = &m_vecPages[nPage];
        m_byEntryCount = (BYTE)(m_byEntryCount + m_pCurrentPage->size());
    }
    return m_byEntryCount;
}

// 0x5E4030
void CNIFOpenMarketRegistrationWnd::RegisterSlot(CNIFOpenMarketRegistrationSlot* pSlot)
{
    m_listSlots.push_front(pSlot);
    m_vecSlots.clear();
    for ( LList<CNIFOpenMarketRegistrationSlot*>::Type::iterator it = m_listSlots.begin(); it != m_listSlots.end(); ++it )
        m_vecSlots.push_back(*it);
}

// 0x5E43C0
void CNIFOpenMarketRegistrationWnd::SortEntries(BYTE byKey)
{
    typedef LMultiMap<unsigned __int64, SMarketEntry*>::Type NumberOrder;
    typedef LMultiMap<LWString, SMarketEntry*>::Type         NameOrder;

    m_vecSortedEntries.clear();
    if ( !m_pCurrentPage )
        return;

    NumberOrder mapByNumber;
    NameOrder   mapByName;
    bool        bReverse = (m_byLastSortKey == byKey);
    if ( byKey == 3 )
    {
        for ( MarketPage::iterator it = m_pCurrentPage->begin(); it != m_pCurrentPage->end(); ++it )
            mapByName.insert(NameOrder::value_type(it->strItemName, &*it));
        if ( bReverse )
        {
            for ( NameOrder::reverse_iterator it = mapByName.rbegin(); it != mapByName.rend(); ++it )
                m_vecSortedEntries.push_back(it->second);
        }
        else
        {
            for ( NameOrder::iterator it = mapByName.begin(); it != mapByName.end(); ++it )
                m_vecSortedEntries.push_back(it->second);
        }
    }
    else if ( byKey >= 1 && byKey <= SORT_KEY_COUNT )
    {
        for ( MarketPage::iterator it = m_pCurrentPage->begin(); it != m_pCurrentPage->end(); ++it )
        {
            unsigned __int64 qwKey;
            switch ( byKey )
            {
            case 1:  qwKey = it->dwRowNumber;                    break;
            case 2:  qwKey = it->byReserved49;                   break;
            case 4:  qwKey = it->dwQuantity;                     break;
            default: qwKey = (unsigned __int64)it->n64Price;     break;
            }
            mapByNumber.insert(NumberOrder::value_type(qwKey, &*it));
        }
        if ( bReverse )
        {
            for ( NumberOrder::reverse_iterator it = mapByNumber.rbegin(); it != mapByNumber.rend(); ++it )
                m_vecSortedEntries.push_back(it->second);
        }
        else
        {
            for ( NumberOrder::iterator it = mapByNumber.begin(); it != mapByNumber.end(); ++it )
                m_vecSortedEntries.push_back(it->second);
        }
    }
    // A repeated key sorts descending once and forgets the key; another key is remembered.
    m_byLastSortKey = bReverse ? 0 : byKey;
}

// 0x5E55A0
void CNIFOpenMarketRegistrationWnd::MoveEntryToBalance(SMarketEntry info)
{
    if ( m_vecPages.empty() )
        return;
    CNIFOpenMarketBalanceWnd* pBalanceWnd =
        static_cast<CNIFOpenMarket*>(g_NInterfaceResource.GetInterface(NIF_OPEN_MARKET_WND))->m_pBalanceWnd;
    BYTE byBalanceCount = pBalanceWnd->RecountEntries();
    for ( int nPage = 0; nPage < m_byPageCount; ++nPage )
    {
        m_pCurrentPage = &m_vecPages[nPage];
        for ( MarketPage::iterator it = m_pCurrentPage->begin(); it != m_pCurrentPage->end(); ++it )
        {
            if ( it->dwId != info.dwId )
                continue;
            it->dwId        = info.dwId;
            it->dwRefItemId = info.dwRefItemId;
            it->byState     = info.byState;
            it->tExpire     = info.tExpire;

            // The settlement row: the plain fields and the price only.
            SMarketEntry balanceEntry;
            balanceEntry.dwId          = it->dwId;
            balanceEntry.byState       = it->byState;
            balanceEntry.dwRefItemId   = it->dwRefItemId;
            balanceEntry.dwQuantity    = it->dwQuantity;
            balanceEntry.n64Deposit    = it->n64Deposit;
            balanceEntry.n64Commission = it->n64Commission;
            balanceEntry.tExpire       = info.tExpire;
            balanceEntry.bValid        = it->bValid;
            balanceEntry.n64Price      = it->n64Price;
            pBalanceWnd->AddEntry(balanceEntry, ++byBalanceCount);
            m_pCurrentPage->erase(it);
            break;
        }
    }
}

// 0x5E6360
void CNIFOpenMarketRegistrationWnd::AddEntry(SMarketEntry entry, DWORD dwRowNumber)
{
    BYTE byPage = (BYTE)((dwRowNumber - 1) / 10);
    entry.dwRowNumber = dwRowNumber;
    entry.bValid = 1;
    for ( LVector<CNIFOpenMarketRegistrationSlot*>::Type::iterator it = m_vecSlots.begin(); it != m_vecSlots.end(); ++it )
    {
        CNIFOpenMarketRegistrationSlot* pRow = *it;
        if ( pRow->GetItemSlot()->m_pItem && !pRow->m_bHasEntry )
        {
            // The first waiting item became this registration.
            entry.n64Price   = pRow->GetPrice();
            entry.dwQuantity = pRow->GetQuantity();
            pRow->SetHasEntry(1);
            break;
        }
    }
    m_vecPages[byPage].push_back(entry);
}

// 0x5E64B0
void CNIFOpenMarketRegistrationWnd::CompactPages()
{
    if ( m_vecPages.empty() || GetFirstFreeRow() >= SLOT_COUNT )
        return;

    SMarketEntry moved;
    int nLastPage = m_byPageCount - 1;
    for ( int nAhead = 1; m_byCurrentPage + nAhead <= nLastPage; ++nAhead )
    {
        MarketPage& source = m_vecPages[m_byCurrentPage + nAhead];
        if ( source.empty() )
            continue;
        // The first entry of the page moves to the page before it, unless it is there already.
        moved = source.front();
        MarketPage& target = m_vecPages[m_byCurrentPage + nAhead - 1];
        bool bPresent = false;
        for ( MarketPage::iterator it = target.begin(); it != target.end(); ++it )
        {
            if ( it->dwId == moved.dwId )
            {
                bPresent = true;
                break;
            }
        }
        if ( bPresent )
            continue;
        target.push_back(moved);
        source.erase(source.begin());
    }
}

// 0x5E6850
void CNIFOpenMarketRegistrationWnd::RefreshPage(BYTE bySortKey)
{
    ClearRows();
    if ( !m_byPageCount )
        m_byPageCount = 1;
    if ( static_cast<CNIFOpenMarket*>(g_NInterfaceResource.GetInterface(NIF_OPEN_MARKET_WND))->m_bAlarmPending )
        CompactPages();
    if ( m_vecPages.empty() )
        return;
    m_pCurrentPage = &m_vecPages[m_byCurrentPage];

    unsigned int nRow = 0;
    if ( !bySortKey )
    {
        for ( MarketPage::iterator it = m_pCurrentPage->begin(); it != m_pCurrentPage->end(); ++it, ++nRow )
        {
            it->dwRowNumber = nRow + 10 * m_byCurrentPage + 1;
            m_vecSlots[nRow]->SetEntry(&*it);
            if ( nRow >= SLOT_COUNT )   // (exact: checked after the row was filled)
                return;
        }
        return;
    }

    SortEntries(bySortKey);
    for ( LVector<SMarketEntry*>::Type::iterator it = m_vecSortedEntries.begin();
          it != m_vecSortedEntries.end(); ++it, ++nRow )
    {
        m_vecSlots[nRow]->SetEntry(*it);
        if ( nRow >= SLOT_COUNT )
            return;
    }
}

// 0x5E6B90
void CNIFOpenMarketRegistrationWnd::ResetPages()
{
    m_pPageManager->SetPages(0, m_byPageCount);
    m_byCurrentPage = 0;
    RefreshPage(0);
}

// 0x5E6CE0
void CNIFOpenMarketRegistrationWnd::SetEntryCount(BYTE byCount)
{
    m_byPageCount = byCount / 10;
    m_byCurrentPage = 0;
    m_pPageManager->SetPages(0, m_byPageCount);
    m_pPageManager->SetVisible(1);
    RefreshPage(0);
}

// 0x5E6EA0
void CNIFOpenMarketRegistrationWnd::OnEntryRemoved(CMsgStreamBuffer* pMsg)
{
    if ( !m_pCurrentPage )
        return;
    DWORD dwId;
    BYTE  byItemSlot;
    pMsg->ReadBytes(&dwId, 4);
    pMsg->ReadBytes(&byItemSlot, 1);

    for ( unsigned int nRow = 0; nRow < m_vecSlots.size(); ++nRow )
    {
        CNIFOpenMarketRegistrationSlot* pRow = m_vecSlots[nRow];
        if ( pRow->HasEntry() && pRow->m_pEntry->dwId == dwId )
        {
            m_pSelectedSlot = pRow;
            pRow->GetItemSlot()->m_slotItem.Read(pMsg, 1);
            break;
        }
    }
    if ( !m_pSelectedSlot )
        return;

    for ( int nPage = 0; nPage < m_byPageCount; ++nPage )
    {
        m_pCurrentPage = &m_vecPages[nPage];
        for ( MarketPage::iterator it = m_pCurrentPage->begin(); it != m_pCurrentPage->end(); ++it )
        {
            if ( m_pSelectedSlot->m_pEntry != &*it )
                continue;
            // The item goes back to its inventory slot.
            CIFInventory* pInventory = GetInventory();
            int nInventorySlot = (BYTE)(byItemSlot - INVENTORY_SLOT_OFFSET);
            pInventory->RefreshSlot(nInventorySlot, &m_pSelectedSlot->GetItemSlot()->m_slotItem);
            pInventory->SetSlotEnabled(nInventorySlot, 1);
            m_pSelectedSlot->ClearEntry();
            m_pSelectedSlot = NULL;
            m_pCurrentPage->erase(it);
            break;
        }
        if ( !m_pSelectedSlot )
            break;
    }
    RefreshPage(0);
    UpdateGold();
}

// 0x5E77F0
void CNIFOpenMarketRegistrationWnd::ResizePages(BYTE byPageCount)
{
    m_vecPages.resize(byPageCount);
}
