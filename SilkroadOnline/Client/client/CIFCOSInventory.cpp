#include "CIFCOSInventory.h"
#include "CIFSpecialtyDeal.h"
#include "CIFMainPopup.h"
#include "CIFInventory.h"
#include "CIFCOS.h"
#include "CIFSlotWithHelpForPackage.h"
#include "CIFSlotWithHelp.h"
#include "CIFStatic.h"
#include "CIFButton.h"
#include "CIFMessageBox.h"                      // GetParam / SetParam, g_CIFMessageBoxRuntimeClass
#include "CIFSpinButtonCtrl.h"
#include "CIFStoreForPackage.h"                 // the specialty store (window 15)
#include "CGInterface.h"                        // g_pCGInterface
#include "CICPlayer.h"                          // g_pLocalPlayer, GetCosDataMgr
#include "CCOSDataMgr.h"                        // FindCos, SCOSInfo
#include "CSOItem.h"
#include "CGlobalDataManager.h"                 // g_GlobalDataManager.GetItemData
#include "Data/CItemData.h"                     // SItemRecord
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "BSLib/BSDebug.h"                      // BSAssertDialog, BSDebugOutput
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC0C8 (registered at 0xD71460): "CIFCOSInventory", sizeof 0x870, base CIFFrame.
SGWndRuntimeClass g_CIFCOSInventoryRuntimeClass("CIFCOSInventory", CIFCOSInventory::CreateObject,
                                                CIFCOSInventory::DestroyObject, &g_CIFFrameRuntimeClass,
                                                sizeof(CIFCOSInventory), 0);

// 0xDBADE4: the CIFCOSInventory message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFCOSInventory, CIFWnd)
    MSGMAP_ENTRY(0x8074, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFCOSInventory::OnQuantityBoxResult)           // 0x7A6AF0
    MSGMAP_ENTRY(0x8076, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFCOSInventory::OnQuantityToInventoryResult)   // 0x7A6C40
    MSGMAP_ENTRY(0x8077, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFCOSInventory::OnSimpleMsgBoxResult)          // 0x7A7600
    MSGMAP_ENTRY(0x1, 0x0, 17, 17, MSGSIG_V, CIFCOSInventory::OnPageChanged)                                // 0x7A8050
    MSGMAP_ENTRY(0x1, 0x0, 35, 35, MSGSIG_V, CIFCOSInventory::OnSellAllClicked)                             // 0x7A79F0
END_MSGMAP()

extern SGWndRuntimeClass g_CIFSlotWithHelpRuntimeClass;   // 0x00EE9B18  CIFSlotWithHelp

// --- unported callees ---
class CIFMainPopup;
class CSOPackageItem;

namespace
{
    const char* const s_szLayout        = "resinfo\\ifcosinventory.txt";
    const char* const s_szBlockedSlot   = "interface\\pet\\pt_block.ddj";
    const char* const s_szMsgType       = "msg_type";

    // The item areas of the move request (CGInterface::SendItemMovePacket) and the slot kinds.
    const int AREA_NPC_SHOP  = 15;
    const int AREA_INVENTORY = 70;
    const int AREA_COS       = 122;

    // The interface windows (m_windows control ids) this window talks to.
    const int WND_SPECIALTY_STORE = 15;    // CIFStoreForPackage (0x7994A0 / 0x7994B0)
    const int WND_MAIN_POPUP      = 25;
    const int WND_SPECIALTY_DEAL  = 67;    // CIFSpecialtyDeal (0x7998B0)
    const int WND_COS             = 120;   // CIFCOS (0x799350)
    const int PANEL_INVENTORY     = 70;    // the main popup's inventory panel

    // The interface state (CGInterface::m_set4FC) of the specialty trade (a trader job is on).
    const BYTE STATE_SPECIALTY_TRADE = 12;

    // The sell-all boxes (the "msg_type" parameter of the simple box).
    const int MSG_TYPE_SELL_ALL_QUESTION = 1;
    const int MSG_TYPE_SELL_ALL_PROGRESS = 2;

    // The quantity box (CIFMessageBox): its quantity layout and the two total modes.
    const BYTE QUANTITY_LAYOUT   = 2;
    const int  TOTAL_MODE_BUY    = 1;
    const int  TOTAL_MODE_SELL   = 2;

    // The store page geometry of a dragged store item (tab, page of 30 slots, slot).
    const int STORE_SLOTS_PER_PAGE = 30;
    const int STORE_PAGES_PER_TAB  = 8;

    // System messages (text ids of CGInterface::ShowSystemMessage) and their colour.
    const int   SYSMSG_CANNOT_STORE_IN_COS = 6203;
    const int   SYSMSG_CANNOT_STORE_ITEM   = 6211;
    const DWORD SYSMSG_COLOR               = 0xFFDBC99B;

    // The colours of the trade grade stars (grade 1 .. 5).
    const DWORD s_adwGradeColor[] = { 0, 0xFF3C9BE8, 0xFF34C97C, 0xFFFFFFFF, 0xFFFF7E00, 0xFFFA4848 };

    // 0x799xxx (inlined FindValueByKey(id, 1) on the interface's windows).
    CIFWnd* InterfaceWindow(int nId)
    {
        return g_pCGInterface->m_windows.FindValueByKey(nId, true);
    }

    bool IsSpecialtyTradeOn()
    {
        // 0x676390 inlined: the interface state set holds STATE_SPECIALTY_TRADE.
        return g_pCGInterface->m_set4FC.find(STATE_SPECIALTY_TRADE) != g_pCGInterface->m_set4FC.end();
    }

    SCOSInfo* FindCos(DWORD dwCosId)
    {
        return g_pLocalPlayer->GetCosDataMgr()->FindCos(dwCosId);
    }

    void ShowTextMessage(const wchar_t* pszKey)
    {
        g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(pszKey)->c_str());
    }

    // The slot shows pItem with its icon (NULL: empty).
    void ShowSlotItem(CIFSlotWithHelp* pSlot, CSOItem* pItem)
    {
        pSlot->SetSlotObject(pItem);
        if ( pItem )
            pSlot->SetPrimaryTextureName(pItem->GetRefObjData()->strAssocFileIcon, 0, 0);
        else
            pSlot->SetPrimaryTextureName(LString(), 0, 0);
    }
}

// 0x7A6760
CIFCOSInventory::CIFCOSInventory()   // : CIFFrame() (0x8151E0)
    : m_nPageCount(0),
      m_nCurPage(0),
      m_dwCosId(0),
      m_byCosType(0xFF),
      m_nSlotCount(0),
      m_pPageLabel(NULL),
      m_byGradeStars(0),
      m_pQuantityDialog(NULL),
      m_nDraggedSlot(-1),
      m_dwSimpleMsgBoxId(0),
      m_bSellingAll(0),
      m_nSellPage(-1),
      m_nSellIndex(-1),
      m_pTradeValue(NULL),
      m_pPageSpin(NULL)
{
    // The slot pointers are left as they are; OnCreate sets them.
    for ( int i = 0; i < GRADE_STARS; ++i )
        m_apGradeStars[i] = NULL;
}

// 0x7A6810 (scalar deleting 0x7A6DB0, CTextBoard thunk 0x7A6D20): an open sell-all box is closed; then
// ~CIFFrame (0x815210).
CIFCOSInventory::~CIFCOSInventory()
{
    if ( m_dwSimpleMsgBoxId )
    {
        g_pCGInterface->CloseSimpleMsgBox(m_dwSimpleMsgBoxId);
        m_dwSimpleMsgBoxId = 0;
    }
}

// 0x7A6D40
CIFCOSInventory* CIFCOSInventory::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFCOSInventory));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFCOSInventory();
}

// 0x7A6730
void CIFCOSInventory::DestroyObject(CIFCOSInventory* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFCOSInventory();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7A6800)
void* CIFCOSInventory::GetClassMetadataAddress()
{
    return &g_CIFCOSInventoryRuntimeClass;
}

// slot 1 (0x7A6D30): the dword at record+0x0C (0xEEC0D4).
INT_PTR CIFCOSInventory::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFCOSInventoryRuntimeClass.pParent;
}

// slot 3 (0x7A6750)
void* CIFCOSInventory::GetSharedDispatchMetadata()
{
    return &g_CIFCOSInventoryMessageMap;
}

// slot 5 (0x7A6DD0)
void CIFCOSInventory::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId == TIMER_SELL_TIMEOUT )
    {
        // The original prints a Korean line ("selling the goods ended .. waited too long! stop!!").
        BSDebugOutput("Specialty sell-all ended.. waited too long! stop!!");
        StopSellAll();
    }
}

// slot 10 (0x7A7450)
char CIFCOSInventory::OnCreate(int nParam)
{
    CIFFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pPageLabel = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_PAGE_LABEL, true));

    // The grid starts at control 15, relative to this window.
    POINT ptOrigin;
    m_resource.FindValueByKey(CONTROL_GRID_ORIGIN, true)->GetPosition(&ptOrigin);
    POINT ptSelf;
    GetPosition(&ptSelf);
    ptOrigin.x -= ptSelf.x;
    ptOrigin.y -= ptSelf.y;

    int nColumn = 0;
    int nRowOffset = 0;
    for ( int i = 0; i < SLOTS_PER_PAGE; ++i )
    {
        RECT rcSlot;
        rcSlot.left   = ptOrigin.x + 36 * nColumn;
        rcSlot.top    = ptOrigin.y + nRowOffset;
        rcSlot.right  = 32;      // width
        rcSlot.bottom = 32;      // height
        m_apSlots[i] = NULL;
        m_apSlots[i] = static_cast<CIFSlotWithHelp*>(
            CGWnd::CreateWnd(this, &g_CIFSlotWithHelpRuntimeClass, &rcSlot, CONTROL_SLOT_BASE + i, 0));
        m_apSlots[i]->SetSlotKind(AREA_COS);
        m_apSlots[i]->m_bSlotEnabled = 1;          // 0x666810
        m_apSlots[i]->SetHelpTarget(i);
        m_apSlots[i]->m_nSourceIndex = i;          // 0x6667D0
        if ( ++nColumn >= SLOTS_PER_ROW )
        {
            nColumn = 0;
            nRowOffset += 36;
        }
    }
    return 1;
}

// 0x7A6890
bool CIFCOSInventory::CreateQuantityDialog()
{
    if ( m_pQuantityDialog )
        return false;
    RECT rcBox = { 0, 0, 308, 148 };
    m_pQuantityDialog = static_cast<CIFMessageBox*>(
        CGWnd::CreateWnd(this, &g_CIFMessageBoxRuntimeClass, &rcBox, 0, 0));
    m_pQuantityDialog->SetNotifyTarget(this);
    g_pCGInterface->CenterWndOnScreen(m_pQuantityDialog, 0);
    return true;
}

// 0x7A6910
void CIFCOSInventory::DestroyQuantityDialog()
{
    if ( m_pQuantityDialog )
    {
        CGWnd::ScheduleWindowDelete(m_pQuantityDialog);
        m_pQuantityDialog = NULL;
    }
}

// 0x7A6970
void CIFCOSInventory::SetGradeStars(BYTE byGrade)
{
    // Nothing without the COS (the original reads through NULL here, in UpdateInventoryValue and in
    // SellNextItem).
    SCOSInfo* pCos = FindCos(m_dwCosId);
    if ( !pCos || pCos->byType != COS_TYPE_TRADE )
        return;

    m_byGradeStars = byGrade;
    if ( byGrade >= GRADE_STARS )
        m_byGradeStars = GRADE_STARS;
    const DWORD dwColor = s_adwGradeColor[m_byGradeStars];

    for ( int i = 0; i < GRADE_STARS; ++i )
    {
        if ( i >= m_byGradeStars )
        {
            m_apGradeStars[i]->SetVisible(0);
        }
        else
        {
            m_apGradeStars[i]->SetVisible(1);
            m_apGradeStars[i]->m_textureFactorColor = dwColor;
        }
    }
}

// 0x7A6A60
int CIFCOSInventory::BeginSellAll()
{
    m_bSellingAll = 1;
    m_nSellPage   = 0;
    m_nSellIndex  = 0;
    return 0;
}

// 0x7A6A80
void CIFCOSInventory::StopSellAll()
{
    KillTimer(TIMER_SELL_TIMEOUT);
    m_nSellPage   = -1;
    m_nSellIndex  = -1;
    m_bSellingAll = 0;
    if ( m_dwSimpleMsgBoxId )
    {
        CIFMessageBox* pBox = static_cast<CIFMessageBox*>(g_pCGInterface->GetSimpleMsgBox(m_dwSimpleMsgBoxId));
        const DWORD dwType = (DWORD)pBox->GetParam(s_szMsgType);
        if ( dwType == MSG_TYPE_SELL_ALL_QUESTION || dwType == MSG_TYPE_SELL_ALL_PROGRESS )
        {
            g_pCGInterface->CloseSimpleMsgBox(m_dwSimpleMsgBoxId);
            m_dwSimpleMsgBoxId = 0;
        }
    }
}

// 0x7A6AF0
int CIFCOSInventory::OnQuantityBoxResult(CIFMessageBox* /*pBox*/, int nResult)
{
    if ( !m_pQuantityDialog )
        return 0;

    const int nTab   = (int)m_pQuantityDialog->GetParam("DraggedTab");
    const int nPage  = (int)m_pQuantityDialog->GetParam("DraggedPage");
    const int nIndex = (int)m_pQuantityDialog->GetParam("DraggedItemIndex");

    if ( m_pQuantityDialog->m_byLayout == QUANTITY_LAYOUT )   // 0x63B5D0
    {
        if ( nResult == 1 && m_pQuantityDialog->m_nQuantity > 0 )
        {
            const int nQuantity = (int)m_pQuantityDialog->m_nQuantity;
            if ( m_pQuantityDialog->m_nTotalMode == TOTAL_MODE_BUY )      // 0x63BD20
            {
                const int nStoreSlot = nIndex + STORE_SLOTS_PER_PAGE * (nPage + STORE_PAGES_PER_TAB * nTab);
                g_pCGInterface->SendItemMovePacket(AREA_NPC_SHOP, nStoreSlot, AREA_COS, -1, nQuantity, 0);
                DestroyQuantityDialog();
                return 1;
            }
            if ( m_pQuantityDialog->m_nTotalMode == TOTAL_MODE_SELL )
            {
                g_pCGInterface->SendItemMovePacket(AREA_COS, nIndex + SLOTS_PER_PAGE * GetCurrentPage(),
                                                   AREA_NPC_SHOP, -1, nQuantity, 0);
                DestroyQuantityDialog();
                return 1;
            }
        }
        else
        {
            CIFSlotWithHelp::ResetAllSlotAlpha();
        }
    }
    DestroyQuantityDialog();
    return 1;
}

// 0x7A6C40
int CIFCOSInventory::OnQuantityToInventoryResult(CIFMessageBox* /*pBox*/, int nResult)
{
    if ( !m_pQuantityDialog )
        return 0;

    if ( nResult == 1 )
    {
        CIFInventory* pInventory = g_pCGInterface->GetMainPopup()->GetInventory();
        if ( pInventory
             && g_pCGInterface->IsWndVisible(WND_MAIN_POPUP)
             && g_pCGInterface->GetMainPopup()->IsPanelShown(PANEL_INVENTORY) )
        {
            CIFWnd* pCosWnd = InterfaceWindow(WND_COS);
            if ( pCosWnd && static_cast<CIFCOS*>(pCosWnd)->IsInventoryWindowVisible() )
            {
                const int nFreeSlot = pInventory->FindFirstEmptySlotIndex();
                if ( nFreeSlot != -1 )
                    g_pCGInterface->SendItemMovePacket(AREA_COS, m_nDraggedSlot, AREA_INVENTORY, nFreeSlot,
                                                       (int)m_pQuantityDialog->m_nQuantity, 0);
            }
        }
    }
    DestroyQuantityDialog();
    return 1;
}

// 0x7A6D00
char CIFCOSInventory::CanStoreItem(CSOItem* pItem)
{
    if ( !pItem )
        return 0;
    return (char)(pItem->GetRefObjData()->byCanBorrow >> 7);
}

// 0x7A6E00: the second argument is not used.
void CIFCOSInventory::OpenSellItemDialog(CIFSlotWithHelp* pSlot, int /*nSlotKind*/)
{
    GetParent()->RequestTailReorder();
    g_pCGInterface->RaiseOverlayWindows();
    if ( m_pQuantityDialog && IsSellingAll() )
        return;

    SCOSInfo* pCos  = FindCos(m_dwCosId);
    CSOItem*  pItem = pSlot->GetSlotObject();
    if ( !pCos || !pItem )
        return;

    // The original looks the specialty store (window 15) up here and drops the result.
    CIFWnd* pDeal = g_pCGInterface->ShowSpecialtyDeal(1);
    if ( !pDeal && !BSAssertDialog(578, "D:\\vss-od\\Silkroad\\Client\\client\\IFCOSInventory.cpp", "pDealWnd") )
        __debugbreak();
    static_cast<CIFSpecialtyDeal*>(pDeal)->SetupItemSale(pItem, pCos->dwRefId);
    static_cast<CIFSpecialtyDeal*>(pDeal)->SetTransactionValues(AREA_COS, SLOTS_PER_PAGE * GetCurrentPage() + pSlot->GetSourceIndex(),
                                          AREA_NPC_SHOP, -1);
}

// 0x7A6EE0: pSlot is a CIFSlotWithHelpForPackage of the specialty store; the kind is not used.
void CIFCOSInventory::OpenBuyItemDialog(CGWnd* pSlot, int /*nSlotKind*/)
{
    GetParent()->RequestTailReorder();
    g_pCGInterface->RaiseOverlayWindows();
    if ( m_pQuantityDialog && IsSellingAll() )
        return;

    SCOSInfo*       pCos     = FindCos(m_dwCosId);
    CSOPackageItem* pPackage = static_cast<CIFSlotWithHelpForPackage*>(pSlot)->GetPackage();
    if ( !pCos || !pPackage )
        return;

    CIFStoreForPackage* pStore = static_cast<CIFStoreForPackage*>(InterfaceWindow(WND_SPECIALTY_STORE));
    CIFWnd* pDeal = g_pCGInterface->ShowSpecialtyDeal(1);
    if ( !pDeal && !BSAssertDialog(599, "D:\\vss-od\\Silkroad\\Client\\client\\IFCOSInventory.cpp", "pDealWnd") )
        __debugbreak();
    static_cast<CIFSpecialtyDeal*>(pDeal)->SetupSpecialtyPurchase(pPackage, pCos->dwRefId);

    const int nTab  = pStore->m_anTabIds[pStore->m_nCurTab];
    const int nPage = pStore->m_nCurPage;
    const int nStoreSlot = static_cast<CIFSlotWithHelpForPackage*>(pSlot)->GetItemId()
                         + STORE_SLOTS_PER_PAGE * (nPage + STORE_PAGES_PER_TAB * nTab);
    static_cast<CIFSpecialtyDeal*>(pDeal)->SetTransactionValues(AREA_NPC_SHOP, nStoreSlot, AREA_COS, -1);
}

// 0x7A70E0
bool CIFCOSInventory::SellNextItem()
{
    if ( !m_bSellingAll )
        return false;

    SCOSInfo* pCos = FindCos(m_dwCosId);
    // No COS ends the selling; with a COS it always goes on, whatever its type, as in the original
    // (whose test "no COS and not a trade pet" reads the type of the missing COS).
    if ( !pCos )
        return false;

    int nPage  = m_nSellPage;
    int nIndex = m_nSellIndex;
    if ( nPage >= m_nPageCount )
    {
        // Every page is done (the original stores the COS pointer as the slot cursor here, so the "all
        // sold" test below never matches and only the timeout ends the sell-all).
        nIndex = SLOTS_PER_PAGE;
    }
    else
    {
        for ( ;; )
        {
            nIndex = m_nSellIndex;
            for ( ; nIndex < SLOTS_PER_PAGE; ++nIndex )
            {
                if ( pCos->m_items[nPage * SLOTS_PER_PAGE + nIndex].IsValid() )
                    break;
            }
            if ( nIndex < SLOTS_PER_PAGE )
            {
                CSOItem& item = pCos->m_items[nPage * SLOTS_PER_PAGE + nIndex];
                g_pCGInterface->SendItemMovePacket(AREA_COS, nPage * SLOTS_PER_PAGE + nIndex, AREA_NPC_SHOP, -1,
                                                   item.GetOverlapCount(), 0);
                // The original prints a Korean line ("selling all goods ..").
                BSDebugOutput("Send selling all goods.. [Page(%d), Index(%d), Count(%d)]", nPage, nIndex,
                              item.GetOverlapCount());
                break;
            }
            ++nPage;
            m_nSellIndex = 0;
            if ( nPage >= m_nPageCount )
                break;
        }
    }

    m_nSellPage  = nPage;
    m_nSellIndex = nIndex;
    if ( nPage == m_nPageCount && nIndex == SLOTS_PER_PAGE )
    {
        StopSellAll();
        return false;
    }
    KillTimer(TIMER_SELL_TIMEOUT);
    AddTimer(TIMER_SELL_TIMEOUT, SELL_TIMEOUT_MS);
    return true;
}

// 0x7A75A0
void CIFCOSInventory::ClearSlots()
{
    for ( int i = 0; i < SLOTS_PER_PAGE; ++i )
        ShowSlotItem(m_apSlots[i], NULL);
}

// 0x7A7600
int CIFCOSInventory::OnSimpleMsgBoxResult(DWORD wParam, int nResult)
{
    if ( wParam != m_dwSimpleMsgBoxId
         && !BSAssertDialog(1077, "D:\\vss-od\\Silkroad\\Client\\client\\IFCOSInventory.cpp",
                            "wParam == m_dwSimpleMsgBoxID") )
        __debugbreak();

    CIFMessageBox* pBox = static_cast<CIFMessageBox*>(g_pCGInterface->GetSimpleMsgBox(wParam));
    const DWORD dwType = (DWORD)pBox->GetParam(s_szMsgType);
    bool bStarted = false;
    if ( dwType == MSG_TYPE_SELL_ALL_QUESTION )
    {
        if ( nResult == 1 )
        {
            BeginSellAll();
            bStarted = SellNextItem();
        }
    }
    else if ( dwType == MSG_TYPE_SELL_ALL_PROGRESS && nResult == 0 )
    {
        StopSellAll();
        return 1;
    }

    g_pCGInterface->CloseSimpleMsgBox(wParam);
    m_dwSimpleMsgBoxId = 0;
    if ( bStarted )
    {
        const LWString* pText = g_TextStringManager.GetText(L"UIIT_MSG_SPECIALTY_ALLSELL_PROGRESS_WINDOW");
        CIFMessageBox* pProgress = g_pCGInterface->CreateSimpleMsgBox(
            g_pCGInterface, LWString(pText->c_str()), LWString(L"UIIT_STT_EVENTGUIDE"), 2, this);
        pProgress->SetParam(s_szMsgType, MSG_TYPE_SELL_ALL_PROGRESS);
        pProgress->AddToTopLevelList();
        m_dwSimpleMsgBoxId = pProgress->m_dwPayloadWndId;
    }
    return 1;
}

// slot 28 (0x7A7780): arg2 is the slot the item was dropped on.
char CIFCOSInventory::DefaultReject(CGWnd* pSource, INT_PTR arg2, int /*nDepth*/)
{
    CIFSlotWithHelp* pTarget = reinterpret_cast<CIFSlotWithHelp*>(arg2);
    if ( !pTarget || IsSellingAll() )
        return 1;

    // The source is a slot; a store's package slot keeps its slot number where a CIFSlotWithHelp
    // keeps its kind (the original reads both through the CIFSlotWithHelp getter).
    CIFSlotWithHelp* pSlot = static_cast<CIFSlotWithHelp*>(pSource);
    if ( pSlot->GetSlotKind() != (DWORD)AREA_COS
         && static_cast<CIFSlotWithHelpForPackage*>(pSource)->GetParentWindowKind() == AREA_NPC_SHOP
         && IsSpecialtyTradeOn() )
    {
        if ( m_byCosType == COS_TYPE_TRADE )
        {
            OpenBuyItemDialog(pSource, pSlot->GetSlotKind());
            return 1;
        }
        ShowTextMessage(L"UIIT_MSG_COS_CANNOT_BUY_SPECIALTY_TO_INVENTORY");
    }
    else
    {
        if ( pSlot->GetSlotKind() == (DWORD)AREA_NPC_SHOP && m_byCosType == COS_TYPE_TRADE )
        {
            g_pCGInterface->ShowSystemMessage(1, SYSMSG_CANNOT_STORE_IN_COS, SYSMSG_COLOR, 0, 1);
            return 1;
        }
        if ( pSlot->GetSlotKind() == (DWORD)AREA_COS )
        {
            const int nPageBase = SLOTS_PER_PAGE * GetCurrentPage();
            g_pCGInterface->SendItemMovePacket(pSlot->GetSlotKind(), nPageBase + pSlot->GetSourceIndex(),
                                               pTarget->GetSlotKind(), nPageBase + pTarget->GetSourceIndex(), -1, 0);
            return 1;
        }
        if ( pSlot->GetSlotKind() == (DWORD)AREA_INVENTORY )
        {
            // CanBorrow bit 7 of the record: the item may be stored in a pet.
            if ( pSlot->GetSlotObject()->GetRefObjData()->byCanBorrow & 0x80 )
            {
                const int nPageBase = SLOTS_PER_PAGE * GetCurrentPage();
                g_pCGInterface->SendItemMovePacket(pSlot->GetSlotKind(), pSlot->GetSourceIndex(),
                                                   pTarget->GetSlotKind(), nPageBase + pTarget->GetSourceIndex(),
                                                   -1, 0);
                return 1;
            }
            g_pCGInterface->ShowSystemMessage(1, SYSMSG_CANNOT_STORE_ITEM, SYSMSG_COLOR, 0, 1);
        }
    }
    pSlot->SetAlpha(255);
    return 1;
}

// 0x7A7970
void CIFCOSInventory::UpdateSellAllButton(bool bForceDisable)
{
    SCOSInfo*  pCos    = FindCos(m_dwCosId);
    CIFButton* pButton = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_SELL_ALL, true));
    if ( !pCos || !pButton )
        return;
    if ( bForceDisable || !IsSpecialtyTradeOn() || pCos->IsInventoryEmpty() )
        pButton->SetEnabled(false);
    else
        pButton->SetEnabled(true);
}

// 0x7A79F0
void CIFCOSInventory::OnSellAllClicked()
{
    if ( InterfaceWindow(WND_SPECIALTY_DEAL) )
        return;
    if ( !IsSpecialtyTradeOn() || m_dwSimpleMsgBoxId )
        return;

    const LWString* pText = g_TextStringManager.GetText(L"UIIT_MSG_SPECIALTY_ALLSELL_WINDOW");
    CIFMessageBox* pBox = g_pCGInterface->CreateSimpleMsgBox(
        GetParent(), LWString(pText->c_str()), LWString(L"UIIT_STT_CONFIRM_BOX"), 1, this);
    pBox->SetParam(s_szMsgType, MSG_TYPE_SELL_ALL_QUESTION);
    pBox->AddToTopLevelList();
    m_dwSimpleMsgBoxId = pBox->m_dwPayloadWndId;
}

// 0x7A7B40
void CIFCOSInventory::UpdateInventoryValue()
{
    SCOSInfo* pCos = FindCos(m_dwCosId);
    if ( !pCos || pCos->byType != COS_TYPE_TRADE )
        return;

    unsigned __int64 qwTotal = 0;
    for ( int nSlot = 0; nSlot < PAGE_COUNT_MAX * SLOTS_PER_PAGE; ++nSlot )
    {
        CSOItem& item = pCos->m_items[nSlot];
        if ( !item.IsValid() )
            continue;
        if ( SItemRecord* pRecord = g_GlobalDataManager.GetItemData(item.GetRefItemId()) )
            qwTotal += (unsigned __int64)item.GetOverlapCount() * pRecord->qwPrice;
    }
    // The whole 64-bit total is printed (the original prints its low half with "%d").
    m_pTradeValue->SetTextFormatted(L"%I64u", qwTotal);
    UpdateSellAllButton(false);
}

// 0x7A7C10
void CIFCOSInventory::RefreshSlot(int nPage, int nIndex, bool bRefreshValue)
{
    SCOSInfo* pCos = FindCos(m_dwCosId);
    if ( !pCos || nPage >= (int)pCos->dwField60 || nIndex >= SLOTS_PER_PAGE )   // dwField60: the page count
        return;

    if ( nPage == m_nCurPage )
    {
        CSOItem& item = pCos->m_items[nPage * SLOTS_PER_PAGE + nIndex];
        ShowSlotItem(m_apSlots[nIndex], item.IsValid() ? &item : NULL);
    }
    if ( bRefreshValue )
        UpdateInventoryValue();
}

// 0x7A7D20
void CIFCOSInventory::RefreshSlotByIndex(int nSlot, bool bRefreshValue)
{
    RefreshSlot(nSlot / SLOTS_PER_PAGE, nSlot % SLOTS_PER_PAGE, bRefreshValue);
}

// 0x7A7D60: slots without an item keep what they show.
void CIFCOSInventory::RefreshAllSlots(bool bRefreshValue)
{
    SCOSInfo* pCos = FindCos(m_dwCosId);
    if ( !pCos )
        return;

    for ( int i = 0; i < SLOTS_PER_PAGE; ++i )
    {
        CSOItem& item = pCos->m_items[m_nCurPage * SLOTS_PER_PAGE + i];
        if ( item.IsValid() && m_apSlots[i]->m_bEnabled )   // 0xB8F560
            ShowSlotItem(m_apSlots[i], &item);
    }
    m_nPageCount = pCos->dwField60;
    if ( bRefreshValue )
        UpdateInventoryValue();
}

// 0x7A7E90
void CIFCOSInventory::UpdatePageLayout()
{
    int nOpen = 0;
    const int nPageStart = SLOTS_PER_PAGE * m_nCurPage;
    if ( m_nSlotCount > nPageStart )
    {
        nOpen = m_nSlotCount - nPageStart;
        if ( (unsigned)nOpen >= SLOTS_PER_PAGE )
            nOpen = SLOTS_PER_PAGE;
    }

    for ( int i = 0; i < nOpen; ++i )
    {
        ShowSlotItem(m_apSlots[i], NULL);
        m_apSlots[i]->SetFlag64(1);
        m_apSlots[i]->SetEnabled(1);
    }
    for ( int i = nOpen; i < SLOTS_PER_PAGE; ++i )
    {
        m_apSlots[i]->SetSlotObject(NULL);
        m_apSlots[i]->SetPrimaryTextureName(LString(s_szBlockedSlot), 0, 0);
        m_apSlots[i]->SetFlag64(0);
        m_apSlots[i]->SetEnabled(0);
    }

    RefreshAllSlots(false);
    const wchar_t* pszTitleKey = m_byCosType == COS_TYPE_TRADE ? L"UIIT_STT_SPECIALTY_INVENTORY"
                                                                : L"UIIT_STT_SILKMALL_PET";
    wchar_t szLabel[128];
    swprintf_s(szLabel, 128, L"%s (%d/%d)", g_TextStringManager.GetText(pszTitleKey)->c_str(),
               m_nCurPage + 1, m_nPageCount);
    m_pPageLabel->SetText(szLabel);
}

// 0x7A8050
void CIFCOSInventory::OnPageChanged()
{
    if ( m_pPageSpin )
    {
        m_nCurPage = m_pPageSpin->GetValue();
        UpdatePageLayout();
        RefreshAllSlots(false);
    }
}

// 0x7A8080
void CIFCOSInventory::SetSlotCount(int nSlotCount)
{
    if ( FindCos(m_dwCosId) && m_pPageSpin )
    {
        m_pPageSpin->SetMaximum(PAGE_COUNT_MAX - 1);
        m_nSlotCount = nSlotCount;
        UpdatePageLayout();
    }
}

// 0x7A80D0
void CIFCOSInventory::SetPet(DWORD dwCosId)
{
    m_dwCosId = dwCosId;
    SCOSInfo* pCos = FindCos(dwCosId);
    if ( !pCos )
        return;

    m_byCosType = pCos->byType;
    if ( pCos->byType == COS_TYPE_TRADE )
    {
        m_resource.CreateControlsFromLayout(LString("TradeInfo"), this);
        m_pTradeValue = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_TRADE_VALUE, true));
        m_pTradeValue->SetText(L"0");
        for ( int i = 0; i < GRADE_STARS; ++i )
        {
            m_apGradeStars[i] = m_resource.FindValueByKey(CONTROL_GRADE_STAR + i, true);
            m_apGradeStars[i]->SetVisible(0);
        }
        SetGradeStars(g_pLocalPlayer->m_byUnknown50E);   // 0x9C7A80: the player's trade grade
    }
    else
    {
        SetGradeStars(0);
    }
    m_pPageSpin = static_cast<CIFSpinButtonCtrl*>(m_resource.FindValueByKey(CONTROL_PAGE_SPIN, true));
    ClearSlots();
    SetSlotCount(pCos->dwItemCount);
    RefreshAllSlots(true);
}
