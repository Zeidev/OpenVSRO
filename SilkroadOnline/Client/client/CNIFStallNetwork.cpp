#include "CNIFStallNetwork.h"
#include "Data/CItemData.h"                     // SItemRecord
#include "CIFChatViewer.h"
#include "CNIFStallNetworkSlot.h"
#include "CNIFStallNetworkMsgBox.h"
#include "CNIFComboBox.h"
#include "CNIFStatic.h"
#include "CNIFButton.h"
#include "CNIFPageManager.h"
#include "CNInterfaceResource.h"                // g_NInterfaceResource
#include "CGInterface.h"                        // g_pCGInterface
#include "CGlobalDataManager.h"                 // g_GlobalDataManager.m_mapFmnCategoryTree
#include "Data/StallNetworkData.h"              // CStallNetworkData, SFmnCategoryTreeRecord
#include "FmnCategoryTreeRecord.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "CIFInventory.h"
#include "CIFMainPopup.h"
#include "StringConvert.h"                      // MultiToLWString
#include "client/MsgStreamBuffer.h"             // CMsgStreamBuffer
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEA82C (registered at 0xD6C940): "CNIFStallNetwork", sizeof 0x850, base CNIFMainFrame.
SGWndRuntimeClass g_CNIFStallNetworkRuntimeClass("CNIFStallNetwork", CNIFStallNetwork::CreateObject,
                                                 CNIFStallNetwork::DestroyObject, &g_CNIFMainFrameRuntimeClass,
                                                 sizeof(CNIFStallNetwork), 0);

// 0xDA8090: the CNIFStallNetwork message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFStallNetwork, CNIFMainFrame)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFStallNetwork::OnBindControls)        // 0x6C5140
    MSGMAP_ENTRY(0x2, 0x8070, 6, 6, MSGSIG_V_MESSAGE_HWND, CNIFStallNetwork::OnCategoryChanged)      // 0x6C4830
    MSGMAP_ENTRY(0x2, 0x8070, 7, 7, MSGSIG_V_MESSAGE_HWND, CNIFStallNetwork::OnSubcategoryChanged)   // 0x6C2050
    MSGMAP_ENTRY(0x2, 0x8070, 8, 8, MSGSIG_V_MESSAGE_HWND, CNIFStallNetwork::OnClassChanged)         // 0x6BC660
    MSGMAP_ENTRY(0x2, 0x8071, 16, 16, MSGSIG_V_MESSAGE_HWND, CNIFStallNetwork::OnPageChanged)        // 0x6C70D0
    MSGMAP_ENTRY(0x1, 0x0, 120, 120, MSGSIG_V, CNIFStallNetwork::OnRowClicked)                       // 0x6C20D0
    MSGMAP_ENTRY(0x1, 0x0, 18, 18, MSGSIG_V, CNIFStallNetwork::OnBuyClicked)                         // 0x6C83B0
    MSGMAP_ENTRY(0x1, 0x0, 4, 4, MSGSIG_V, CNIFStallNetwork::OnSearchClicked)                        // 0x6C9D70
    MSGMAP_ENTRY(0x1, 0x0, 17, 17, MSGSIG_V, CNIFStallNetwork::OnWhisperClicked)                     // 0x6BF560
    MSGMAP_ENTRY(0x1, 0x0, 1397, 1397, MSGSIG_V, CNIFStallNetwork::OnSortClicked)                    // 0x6C71F0
    MSGMAP_ENTRY(0x1, 0x0, 1393, 1393, MSGSIG_V, CNIFStallNetwork::OnSortClicked)                    // 0x6C71F0
    MSGMAP_ENTRY(0x1, 0x0, 1394, 1394, MSGSIG_V, CNIFStallNetwork::OnSortClicked)                    // 0x6C71F0
    MSGMAP_ENTRY(0x1, 0x0, 1398, 1398, MSGSIG_V, CNIFStallNetwork::OnSortClicked)                    // 0x6C71F0
    MSGMAP_ENTRY(0x1, 0x0, 1395, 1395, MSGSIG_V, CNIFStallNetwork::OnSortClicked)                    // 0x6C71F0
END_MSGMAP()

// 0x00EEA828
BYTE CNIFStallNetwork::s_bSearchRequested = 0;
// 0x00EEA850 (dynamic initializer 0xD6CB00, atexit destructor 0xD7C320)
SStallNetworkEntry CNIFStallNetwork::s_buyEntry;

// --- unported callees ---
#include "TextUtil.h"   // FormatInt / FormatInt64Grouped / WStringLessNoCase

namespace
{
    const wchar_t* const s_szTextSelect    = L"UIIT_CTL_WARENETWORK_SCAN_SELECT";   // 0xD955D0
    const wchar_t* const s_szTextAll       = L"UIIT_CTL_WARENETWORK_SCAN_END";      // 0xD95568
    const wchar_t* const s_szTextClass     = L"UIIT_STT_CLASS";
    const wchar_t* const s_szTextGold      = L"UIIT_STT_GOLD";                       // 0xD9209C
    const wchar_t* const s_szTextSearchTip = L"UIIT_MSG_WARENETWORK_SCAN_TOOLTIP";
    const char*    const s_szBuyBoxLayout  = "res_ui\\nifstallnetworkmsgbox.2dt";

    const int   COMBO_VISIBLE_ROWS = 12;

    // The sort button ids in key order (1 .. 5).
    const int   s_anSortButtonIds[CNIFStallNetwork::SORT_KEY_COUNT] = { 1397, 1393, 1394, 1398, 1395 };

    CNIFWnd* ChildWnd(CNIFWnd* pParent, int nControlId)
    {
        return static_cast<CNIFWnd*>(pParent->FindChildById(nControlId));
    }

    CNIFButton* ChildButton(CNIFWnd* pParent, int nControlId)
    {
        return static_cast<CNIFButton*>(pParent->FindChildById(nControlId));
    }
}

// 0x6C7790
CNIFStallNetwork::CNIFStallNetwork()   // : CNIFMainFrame() (0x4799C0)
    : m_pSelectedSlot(NULL)
    , m_pBuyBox(NULL)
    , m_byCurrentPage(0)
    , m_byLastSortKey(0)
    , m_byPageCount(0)
    , m_dwSearchGroupId(0)
    , m_bSearchPending(0)
{
    // m_pCurrentPage and the control pointers are set by OnBindControls / RefreshPage.
}

// 0x6C7260: the buy box interface goes first (NIF 300, as in the original), then the containers.
CNIFStallNetwork::~CNIFStallNetwork()
{
    g_NInterfaceResource.RemoveInterface(NIF_REMOVED_ON_DESTROY);
}

// 0x6C7940
CNIFStallNetwork* CNIFStallNetwork::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFStallNetwork));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFStallNetwork();
}

// 0x6BC510
void CNIFStallNetwork::DestroyObject(CNIFStallNetwork* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFStallNetwork();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6C7410)
void* CNIFStallNetwork::GetClassMetadataAddress()
{
    return &g_CNIFStallNetworkRuntimeClass;
}

// slot 1 (0x6C7430): the dword at record+0x0C (0xEEA838).
INT_PTR CNIFStallNetwork::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFStallNetworkRuntimeClass.pParent;
}

// slot 3 (0x6BC590)
void* CNIFStallNetwork::GetSharedDispatchMetadata()
{
    return &g_CNIFStallNetworkMessageMap;
}

// slot 4 (0x6BC5A0)
int CNIFStallNetwork::ReturnMinusOneForArgument(void* pId)
{
    switch ( (int)(INT_PTR)pId )
    {
    case 120: case 129: case 137: case 145: case 154:
    case 162: case 170: case 178: case 186: case 194:
    case 202: case 210: case 218: case 226: case 234:
        return ROW_MESSAGE_ID;
    default:
        return -1;
    }
}

// slot 5 (0x6BC6E0)
void CNIFStallNetwork::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId == TIMER_SEARCH_DELAY )
    {
        ChildButton(this, CONTROL_SEARCH)->SetEnabled(true);
        KillTimer(TIMER_SEARCH_DELAY);
    }
}

// slot 10 (0x6BC650)
char CNIFStallNetwork::OnCreate(int nParam)
{
    CNIFMainFrame::OnCreate(nParam);
    return 1;
}

// slot 43 (0x6BC6B0)
char CNIFStallNetwork::CloseWindow()
{
    CNIFWnd::CloseWindow();
    g_pCGInterface->ToggleStallNetworkWnd(0);
    return 0;
}

// 0x6C5140
int CNIFStallNetwork::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pCategoryCombo    = static_cast<CNIFComboBox*>(FindChildById(CONTROL_CATEGORY));
    m_pSubcategoryCombo = static_cast<CNIFComboBox*>(FindChildById(CONTROL_SUBCATEGORY));
    m_pClassCombo       = static_cast<CNIFComboBox*>(FindChildById(CONTROL_CLASS));
    m_dwReserved820     = 0;
    for ( int nKey = 0; nKey < SORT_KEY_COUNT; ++nKey )
        m_apSortButtons[nKey] = ChildButton(this, s_anSortButtonIds[nKey]);
    m_pGoldLabel   = static_cast<CNIFStatic*>(FindChildById(CONTROL_GOLD));
    m_pPageManager = static_cast<CNIFPageManager*>(FindChildById(CONTROL_PAGES));
    m_pPageManager->SetPages(4, 1);
    m_pPageManager->SetVisible(0);

    // The combos: layout value 2 on their text boards, a first row, 12 visible rows.
    m_pCategoryCombo->SetLayoutValue1(2);
    m_pSubcategoryCombo->SetLayoutValue1(2);
    m_pClassCombo->SetLayoutValue1(2);
    m_pCategoryCombo->InsertItem(0, g_TextStringManager.GetText(s_szTextSelect)->c_str());
    m_pSubcategoryCombo->InsertItem(0, g_TextStringManager.GetText(s_szTextAll)->c_str());
    m_pClassCombo->InsertItem(0, g_TextStringManager.GetText(s_szTextAll)->c_str());
    m_pCategoryCombo->SetMaxVisibleItems(COMBO_VISIBLE_ROWS);
    m_pSubcategoryCombo->SetMaxVisibleItems(COMBO_VISIBLE_ROWS);
    m_pClassCombo->SetMaxVisibleItems(COMBO_VISIBLE_ROWS);

    LWString strTooltip = *g_TextStringManager.GetText(s_szTextSearchTip);
    ChildWnd(this, CONTROL_SEARCH)->SetTooltipText(&strTooltip);
    ChildWnd(this, CONTROL_SEARCH)->AddStyle(STYLE_TOOLTIP);

    PopulateCategories();
    UpdateGold();
    // The own stall window (CGInterface control 33) is open: no stall button.
    if ( g_pCGInterface->m_windows.FindValueByKey(33, true) )
        ChildButton(this, CONTROL_STALL)->SetEnabled(false);
    ChildButton(this, CONTROL_WHISPER)->SetEnabled(false);

    m_pSellerCaption = static_cast<CNIFStatic*>(FindChildById(CONTROL_SELLER_CAPTION));
    m_pSellerCaption->m_font.AddMaskSlot(CNGFontTexture::SLOT_ALL, CNGFontTexture::STYLE_BOLD);
    m_pSellerCaption->SetVisible(0);
    m_pSellerName = static_cast<CNIFStatic*>(FindChildById(CONTROL_SELLER_NAME));

    if ( !g_NInterfaceResource.GetInterface(NIF_BUY_BOX) )
        g_NInterfaceResource.LoadInterfaceFile(s_szBuyBoxLayout, this, false);
    m_pBuyBox = static_cast<CNIFStallNetworkMsgBox*>(g_NInterfaceResource.GetInterface(NIF_BUY_BOX));
    m_pBuyBox->SetVisible(0);
    return 0;
}

// 0x6C4830
void CNIFStallNetwork::OnCategoryChanged(const int* /*pInfo*/, const void* /*pArgument*/)
{
    if ( m_pCategoryCombo->GetSelection() == -1 )
        m_pCategoryCombo->SetCurrentSelection(0);
    PopulateSubcategories();
    RefreshClassList(false);
}

// 0x6C2050
void CNIFStallNetwork::OnSubcategoryChanged(const int* /*pInfo*/, const void* /*pArgument*/)
{
    int nSelection = m_pSubcategoryCombo->GetSelection();
    if ( nSelection == -1 )
    {
        m_pSubcategoryCombo->SetCurrentSelection(0);
        return;
    }
    if ( nSelection )
    {
        CStallNetworkData* pData = m_vecSubcategories[m_pSubcategoryCombo->GetSelection() - 1];
        if ( pData->GetCategoryData()->byClassCount )
        {
            RefreshClassList(true);
            return;
        }
    }
    RefreshClassList(false);
}

// 0x6BC660
void CNIFStallNetwork::OnClassChanged(const int* /*pInfo*/, const void* /*pArgument*/)
{
    if ( m_pClassCombo->GetSelection() <= 0 )
        m_pClassCombo->SetCurrentSelection(0);
}

// 0x6C70D0
void CNIFStallNetwork::OnPageChanged(const int* pInfo, const void* /*pArgument*/)
{
    // pInfo[3]: the page the control moved to.
    if ( m_bSearchPending || m_byCurrentPage == pInfo[3] || !m_pPageManager )
        return;

    m_byCurrentPage = (BYTE)pInfo[3];
    if ( (m_byCurrentPage + 1) % 4 == 0 && m_byPageCount )
        m_pPageManager->SetPages(m_byCurrentPage, m_byPageCount);

    bool bRequested = false;
    for ( unsigned int i = 0; i < m_vecRequestedPages.size(); ++i )
    {
        if ( m_vecRequestedPages[i] == m_byCurrentPage )
            bRequested = true;
    }
    if ( !m_vecPages[m_byCurrentPage].empty() || bRequested )
        RefreshPage(0);
    else
        SendSearch(SEARCH_PAGE);
}

// 0x6C20D0
void CNIFStallNetwork::OnRowClicked()
{
    int nSenderId = CGWnd::GetMessageSenderControlId();
    for ( int nRow = 0; nRow < SLOT_COUNT; ++nRow )
    {
        CNIFStallNetworkSlot* pSlot = m_vecSlots[nRow];
        if ( pSlot->GetControlId() != nSenderId )
            continue;
        if ( m_pSelectedSlot )
            m_pSelectedSlot->SetSelected(0);
        m_pSelectedSlot = pSlot;
        if ( pSlot->SetSelected(1) )
        {
            ChildButton(this, CONTROL_WHISPER)->SetEnabled(true);
            ShowSellerInfo(true);
        }
        else
        {
            m_pSelectedSlot = NULL;
            ChildButton(this, CONTROL_WHISPER)->SetEnabled(false);
            ShowSellerInfo(false);
        }
    }
}

// 0x6C83B0
void CNIFStallNetwork::OnBuyClicked()
{
    if ( !m_pSelectedSlot )
        return;
    for ( StallNetworkPage::iterator it = m_pCurrentPage->begin(); it != m_pCurrentPage->end(); ++it )
    {
        if ( m_pSelectedSlot->m_pEntry == &*it )
        {
            s_buyEntry = *it;
            break;
        }
    }
    // (The original also fetches the inventory panel here and drops it.)
    g_pCGInterface->CenterWndOnScreen(m_pBuyBox, 0);
    m_pBuyBox->SetVisible(1);
    m_pBuyBox->ShowBuyEntry();
}

// 0x6C9D70
void CNIFStallNetwork::OnSearchClicked()
{
    int nSubcategory = m_pSubcategoryCombo->GetSelection();
    int nClass       = m_pClassCombo->GetSelection();
    int nIndex       = m_pSubcategoryCombo->GetSelection() - 1;
    if ( m_vecSubcategories.empty() || nIndex == -1 )
        return;
    CStallNetworkData* pData = m_vecSubcategories[nIndex];
    // A sub category with classes needs a class too.
    if ( pData->GetCategoryData()->byClassCount )
    {
        if ( nSubcategory <= 0 || nClass <= 0 )
            return;
    }
    else if ( nSubcategory <= 0 )
    {
        return;
    }

    ChildButton(this, CONTROL_SEARCH)->SetEnabled(false);
    AddTimer(TIMER_SEARCH_DELAY, SEARCH_DELAY_MS);
    ClearRows();
    for ( LVector<StallNetworkPage>::Type::iterator it = m_vecPages.begin(); it != m_vecPages.end(); ++it )
        it->clear();
    m_vecPages.clear();
    m_pCurrentPage = NULL;
    m_vecRequestedPages.clear();
    m_byCurrentPage = 0;
    if ( s_bSearchRequested )
    {
        SendSearch(SEARCH_NEW);
    }
    else
    {
        SendSearch(SEARCH_FIRST);
        s_bSearchRequested = 1;
    }
}

// 0x6BF560
void CNIFStallNetwork::OnWhisperClicked()
{
    if ( !m_pSelectedSlot )
        return;
    LWString strSeller = MultiToLWString(m_pSelectedSlot->m_pEntry->strSellerName);
    CIFChatViewer* pChatViewer = static_cast<CIFChatViewer*>(g_pCGInterface->GetChatViewer());
    pChatViewer->SetWhisperPrefix(&strSeller);   // inlined 0x777D10
    pChatViewer->FocusInput();                   // 0x7A9A70
}

// 0x6C71F0
void CNIFStallNetwork::OnSortClicked()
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

// 0x6BECB0
void CNIFStallNetwork::UpdateGold()
{
    CIFInventory* pInventory = g_pCGInterface->GetMainPopup()->GetInventory();
    LWString strGold;
    FormatInt64Grouped(&strGold, pInventory->m_n64Gold, 3, NULL);
    m_pGoldLabel->SetTextFormatted(L"%s %s", strGold.c_str(), g_TextStringManager.GetText(s_szTextGold)->c_str());
}

// 0x6BF690
void CNIFStallNetwork::ShowSellerInfo(bool bShow)
{
    if ( !bShow )
    {
        m_pSellerCaption->SetVisible(0);
        m_pSellerName->SetVisible(0);
        return;
    }
    m_pSellerCaption->SetVisible(1);
    LWString strSeller = MultiToLWString(m_pSelectedSlot->m_pEntry->strSellerName);
    m_pSellerName->SetTextFormatted(L"%s", strSeller.c_str());
    m_pSellerName->SetVisible(1);
}

// 0x6C1ED0
void CNIFStallNetwork::RefreshClassList(bool bHasClasses)
{
    for ( int nRow = m_pClassCombo->GetItemCount(); nRow >= 0; --nRow )
        m_pClassCombo->RemoveItem(nRow);

    BYTE byClassCount = 0;
    if ( bHasClasses )
    {
        int nIndex = m_pSubcategoryCombo->GetSelection() - 1;
        if ( nIndex < 0 )
            return;   // the combo stays empty (exact)
        byClassCount = m_vecSubcategories[nIndex]->GetCategoryData()->byClassCount;
    }

    if ( byClassCount )
    {
        m_pClassCombo->InsertItem(0, g_TextStringManager.GetText(s_szTextSelect)->c_str());
        for ( int nClass = 1; nClass <= byClassCount; ++nClass )
        {
            wchar_t szText[128];
            swprintf_s(szText, 128, L"%d %s", nClass, g_TextStringManager.GetText(s_szTextClass)->c_str());
            m_pClassCombo->InsertItem(nClass, szText);
        }
    }
    else
    {
        m_pClassCombo->InsertItem(0, g_TextStringManager.GetText(s_szTextAll)->c_str());
    }
    m_pClassCombo->SetCurrentSelection(0);
}

// 0x6C2180
void CNIFStallNetwork::ClearRows()
{
    for ( int nRow = 0; nRow < SLOT_COUNT; ++nRow )
        m_vecSlots[nRow]->ClearEntry();
    m_pSelectedSlot = NULL;
}

// 0x6C21D0
int CNIFStallNetwork::GetCurrentPageEntryCount()
{
    return (int)m_vecPages[m_byCurrentPage].size();
}

// 0x6C40E0
void CNIFStallNetwork::RegisterSlot(CNIFStallNetworkSlot* pSlot)
{
    m_listSlots.push_front(pSlot);
    m_vecSlots.clear();
    for ( LList<CNIFStallNetworkSlot*>::Type::iterator it = m_listSlots.begin(); it != m_listSlots.end(); ++it )
        m_vecSlots.push_back(*it);
}

// 0x6C41F0
void CNIFStallNetwork::PopulateCategories()
{
    m_vecCategories.clear();
    LMap<LWString, CStallNetworkData*>::Type& mapTree = g_GlobalDataManager.m_mapFmnCategoryTree;
    for ( LMap<LWString, CStallNetworkData*>::Type::iterator it = mapTree.begin(); it != mapTree.end(); ++it )
    {
        CStallNetworkData* pData = it->second;
        if ( pData->GetCategoryData()->dwColumn5 == 0 )
            m_vecCategories.push_back(pData);
    }
    for ( unsigned int i = 0; i < m_vecCategories.size(); )
    {
        LWString strKey = m_vecCategories[i]->GetCategoryData()->strNameStrID;
        m_pCategoryCombo->InsertItem(++i, g_TextStringManager.GetText(strKey)->c_str());
    }
    m_pCategoryCombo->SetCurrentSelection(0);
    m_pSubcategoryCombo->SetCurrentSelection(0);
    m_pClassCombo->SetCurrentSelection(0);
}

// 0x6C43F0
void CNIFStallNetwork::PopulateSubcategories()
{
    int nCount = m_pSubcategoryCombo->GetItemCount();
    m_pSubcategoryCombo->SetCurrentSelection(0);
    for ( int nRow = nCount - 1; nRow >= 0; --nRow )
        m_pSubcategoryCombo->RemoveItem(nRow);

    if ( m_pCategoryCombo->GetSelection() <= 0 )
    {
        m_pSubcategoryCombo->InsertItem(0, g_TextStringManager.GetText(s_szTextAll)->c_str());
        m_pSubcategoryCombo->SetCurrentSelection(0);
        return;
    }
    m_pSubcategoryCombo->InsertItem(0, g_TextStringManager.GetText(s_szTextSelect)->c_str());
    m_pSubcategoryCombo->SetCurrentSelection(0);

    // The sub categories: the rows whose parent (column 4) is the selected category's column 2.
    m_vecSubcategories.clear();
    LMap<LWString, CStallNetworkData*>::Type& mapTree = g_GlobalDataManager.m_mapFmnCategoryTree;
    CStallNetworkData* pCategory = m_vecCategories[m_pCategoryCombo->GetSelection() - 1];
    LWString strParent = pCategory->GetCategoryData()->strColumn2;
    for ( LMap<LWString, CStallNetworkData*>::Type::iterator it = mapTree.begin(); it != mapTree.end(); ++it )
    {
        CStallNetworkData* pData = it->second;
        if ( pData->GetCategoryData()->strColumn4 == strParent )
            m_vecSubcategories.push_back(pData);
    }
    for ( unsigned int i = 0; i < m_vecSubcategories.size(); )
    {
        LWString strKey = m_vecSubcategories[i]->GetCategoryData()->strNameStrID;
        m_pSubcategoryCombo->InsertItem(++i, g_TextStringManager.GetText(strKey)->c_str());
    }
}

// 0x6C4870
void CNIFStallNetwork::SendSearch(BYTE byMode)
{
    int nClass = m_pClassCombo->GetSelection();
    int nIndex = m_pSubcategoryCombo->GetSelection() - 1;
    if ( byMode != SEARCH_PAGE )
        m_dwSearchGroupId = m_vecSubcategories[nIndex]->GetCategoryData()->dwColumn5;
    SetSearchPending(1);
    g_InterfaceNetSender.SendStallNetworkSearch(byMode, m_byCurrentPage, m_dwSearchGroupId, (BYTE)nClass);
    m_vecRequestedPages.push_back(m_byCurrentPage);
}

// 0x6C6310
void CNIFStallNetwork::SortEntries(BYTE byKey)
{
    typedef LMultiMap<unsigned __int64, SStallNetworkEntry*>::Type NumberOrder;
    typedef LMultiMap<LWString, SStallNetworkEntry*>::Type         NameOrder;

    m_vecSortedEntries.clear();
    if ( !m_pCurrentPage )
        return;

    NumberOrder mapByNumber;
    NameOrder   mapByName;
    bool        bReverse = (m_byLastSortKey == byKey);
    if ( byKey == 2 )
    {
        for ( StallNetworkPage::iterator it = m_pCurrentPage->begin(); it != m_pCurrentPage->end(); ++it )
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
        for ( StallNetworkPage::iterator it = m_pCurrentPage->begin(); it != m_pCurrentPage->end(); ++it )
        {
            unsigned __int64 qwKey;
            switch ( byKey )
            {
            case 1:  qwKey = it->dwRowNumber;                    break;
            case 3:  qwKey = it->wQuantity;                      break;
            case 4:  qwKey = it->byExtraValue;                   break;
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

// 0x6C6F70
void CNIFStallNetwork::RefreshPage(BYTE bySortKey)
{
    ClearRows();
    if ( m_vecPages.empty() )
        return;
    m_pCurrentPage = &m_vecPages[m_byCurrentPage];

    int nRow = 0;
    if ( !bySortKey )
    {
        for ( StallNetworkPage::iterator it = m_pCurrentPage->begin(); it != m_pCurrentPage->end(); ++it, ++nRow )
        {
            m_vecSlots[nRow]->SetEntry(&*it);
            if ( nRow >= SLOT_COUNT )   // (exact: checked after the row was filled)
                return;
        }
        return;
    }

    SortEntries(bySortKey);
    for ( LVector<SStallNetworkEntry*>::Type::iterator it = m_vecSortedEntries.begin();
          it != m_vecSortedEntries.end(); ++it, ++nRow )
    {
        m_vecSlots[nRow]->SetEntry(*it);
        if ( nRow >= SLOT_COUNT )
            return;
    }
}

// 0x6C7C20
void CNIFStallNetwork::SendBuyRequest()
{
    if ( m_pSelectedSlot )
    {
        SStallNetworkEntry entry;
        for ( StallNetworkPage::iterator it = m_pCurrentPage->begin(); it != m_pCurrentPage->end(); ++it )
        {
            if ( m_pSelectedSlot->m_pEntry == &*it )
            {
                entry = *it;
                g_InterfaceNetSender.SendStallNetworkBuy(entry.dwStallId, entry.byStallSlot, entry.n64Price,
                                                         entry.wQuantity, entry.byExtraValue,
                                                         entry.n64ItemSerial);
                break;
            }
        }
    }
    m_pBuyBox->SetVisible(0);
}

// 0x6C89F0
void CNIFStallNetwork::OnBuySucceeded()
{
    if ( !m_pCurrentPage )
    {
        // No page (the window was reopened): only the inventory view.
        CIFInventory* pInventory = g_pCGInterface->GetMainPopup()->GetInventory();
        s_buyEntry.item.m_bValid = 1;
        pInventory->RefreshSlot(-1, &s_buyEntry.item);
        return;
    }

    for ( unsigned int nRow = 0; nRow < m_vecSlots.size(); ++nRow )
    {
        CNIFStallNetworkSlot* pSlot = m_vecSlots[nRow];
        if ( pSlot->HasEntry() && pSlot->IsShowing(s_buyEntry) )
            m_pSelectedSlot = pSlot;
    }
    if ( !m_pSelectedSlot )
        return;

    for ( StallNetworkPage::iterator it = m_pCurrentPage->begin(); it != m_pCurrentPage->end(); ++it )
    {
        if ( m_pSelectedSlot->m_pEntry == &*it )
        {
            CIFInventory* pInventory = g_pCGInterface->GetMainPopup()->GetInventory();
            it->item.m_bValid = 1;
            pInventory->RefreshSlot(-1, &it->item);
            m_pCurrentPage->erase(it);
            break;
        }
    }
    m_pSelectedSlot->ClearEntry();
    RefreshPage(0);
    UpdateGold();
}

// 0x6C8F80
void CNIFStallNetwork::ClearCurrentPage()
{
    StallNetworkPage& page = m_vecPages[m_byCurrentPage];
    page.erase(page.begin(), page.end());
}

// 0x6C98E0
void CNIFStallNetwork::ReceiveEntry(CMsgStreamBuffer* pMsg, int nIndex)
{
    SStallNetworkEntry entry;
    entry.item.Read(pMsg, 1);
    *pMsg >> entry.dwStallId;
    *pMsg >> entry.strSellerName;
    *pMsg >> entry.byStallSlot;
    *pMsg >> entry.wQuantity;
    *pMsg >> entry.byExtraValue;
    *pMsg >> entry.n64Price;
    *pMsg >> entry.n64ItemSerial;
    entry.dwRowNumber = nIndex + SLOT_COUNT * m_byCurrentPage;
    entry.strItemName = *g_TextStringManager.GetText(entry.item.GetRefObjData()->strNameStrID);
    entry.byValid = 1;
    m_vecPages[m_byCurrentPage].push_back(entry);
}

// 0x6CA500
void CNIFStallNetwork::ResizePages(BYTE byPageCount)
{
    m_vecPages.resize(byPageCount);
}

// 0x6BC710
void CNIFStallNetwork::SetStallButtonEnabled(BYTE bEnable)
{
    ChildButton(this, CONTROL_STALL)->SetEnabled(bEnable != 0);
}
