#include "CIFStallNetwork.h"
#include "CIFChatViewer.h"
#include "CIFStallNetworkSlot.h"
#include "CIFComboBox.h"
#include "CIFStatic.h"
#include "CIFButton.h"
#include "CIFMessageBox.h"                      // SetMessageText / SetParam / GetParam
#include "CGInterface.h"                        // g_pCGInterface
#include "CGlobalDataManager.h"                 // g_GlobalDataManager.m_mapFmnCategoryTree
#include "Data/StallNetworkData.h"              // CStallNetworkData, SFmnCategoryTreeRecord
#include "FmnCategoryTreeRecord.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "CIFInventory.h"
#include "CIFMainPopup.h"
#include "StringConvert.h"                      // MultiToLWString
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEAAB0 (registered at 0xD6CBF0): "CIFStallNetwork", sizeof 0x864, base CIFMainFrame.
SGWndRuntimeClass g_CIFStallNetworkRuntimeClass("CIFStallNetwork", CIFStallNetwork::CreateObject,
                                                CIFStallNetwork::DestroyObject, &g_CIFMainFrameRuntimeClass,
                                                sizeof(CIFStallNetwork), 0);

// 0xDA80A0: the CIFStallNetwork message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFStallNetwork, CIFMainFrame)
    MSGMAP_ENTRY(0x2, 0x806F, 41, 41, MSGSIG_V_MESSAGE_HWND, CIFStallNetwork::OnCategoryChanged)      // 0x6C4FD0
    MSGMAP_ENTRY(0x2, 0x806F, 42, 42, MSGSIG_V_MESSAGE_HWND, CIFStallNetwork::OnSubcategoryChanged)   // 0x6C23A0
    MSGMAP_ENTRY(0x2, 0x806F, 43, 43, MSGSIG_V_MESSAGE_HWND, CIFStallNetwork::OnClassChanged)         // 0x6BC850
    MSGMAP_ENTRY(0x2, 0x8070, 80, 80, MSGSIG_V_MESSAGE_HWND, CIFStallNetwork::OnPageChanged)          // 0x6C6DB0
    MSGMAP_ENTRY(0x1, 0x0, 100, 100, MSGSIG_V, CIFStallNetwork::OnRowClicked)                         // 0x6C2420
    MSGMAP_ENTRY(0x1, 0x0, 50, 50, MSGSIG_V, CIFStallNetwork::OnBuyClicked)                           // 0x6C7D70
    MSGMAP_ENTRY(0x1, 0x0, 51, 51, MSGSIG_V, CIFStallNetwork::OnSearchClicked)                        // 0x6C9F50
    MSGMAP_ENTRY(0x1, 0x0, 56, 56, MSGSIG_V, CIFStallNetwork::OnWhisperClicked)                       // 0x6BF800
    MSGMAP_ENTRY(0x1, 0x0, 60, 60, MSGSIG_V, CIFStallNetwork::OnSortClicked)                          // 0x6C6ED0
    MSGMAP_ENTRY(0x1, 0x0, 61, 61, MSGSIG_V, CIFStallNetwork::OnSortClicked)                          // 0x6C6ED0
    MSGMAP_ENTRY(0x1, 0x0, 62, 62, MSGSIG_V, CIFStallNetwork::OnSortClicked)                          // 0x6C6ED0
    MSGMAP_ENTRY(0x1, 0x0, 63, 63, MSGSIG_V, CIFStallNetwork::OnSortClicked)                          // 0x6C6ED0
    MSGMAP_ENTRY(0x1, 0x0, 64, 64, MSGSIG_V, CIFStallNetwork::OnSortClicked)                          // 0x6C6ED0
    MSGMAP_ENTRY(0x8077, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFStallNetwork::OnBuyConfirmResult)      // 0x6C8000
END_MSGMAP()

// 0x00EEA829
BYTE CIFStallNetwork::s_bSearchRequested = 0;
// 0x00EEAAD0 (dynamic initializer near 0xD6CDB5, atexit destructor 0xD7C330)
SStallNetworkEntry CIFStallNetwork::s_buyEntry;

#include "CIFPageManager.h"
#include "TextUtil.h"   // FormatInt / FormatInt64Grouped / WStringLessNoCase

namespace
{
    const wchar_t* const s_szTextSelect     = L"UIIT_CTL_WARENETWORK_SCAN_SELECT";   // 0xD955D0
    const wchar_t* const s_szTextAll        = L"UIIT_CTL_WARENETWORK_SCAN_END";      // 0xD95568
    const wchar_t* const s_szTextClass      = L"UIIT_STT_CLASS";
    const wchar_t* const s_szTextGold       = L"UIIT_STT_GOLD";                       // 0xD9209C
    const wchar_t* const s_szTextSearchTip  = L"UIIT_MSG_WARENETWORK_SCAN_TOOLTIP";
    const wchar_t* const s_szTextBuyConfirm = L"UIIT_MSG_WARENETWORK_BUY_CONFIRM";
    const wchar_t* const s_szTextConfirmBox = L"UIIT_STT_CONFIRM_BOX";                // 0xD89140
    const char*    const s_szLayout         = "resinfo\\ifstallnetwork.txt";
    const char*    const s_szSimpleBoxType  = "simplemsg_type";

    const int   COMBO_VISIBLE_ROWS = 12;
    const int   CGINTERFACE_WND_STALL = 33;   // CGInterface control of the own stall window
}

// 0x6C7490
CIFStallNetwork::CIFStallNetwork()   // : CIFMainFrame() (0x816F20)
    : m_pSelectedSlot(NULL)
    , m_byCurrentPage(0)
    , m_byLastSortKey(0)
    , m_byPageCount(0)
    , m_dwSearchGroupId(0)
    , m_bSearchPending(0)
{
}

// 0x6C75A0: the containers, then ~CIFMainFrame (0x816F60).
CIFStallNetwork::~CIFStallNetwork()
{
}

// 0x6C7720
CIFStallNetwork* CIFStallNetwork::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFStallNetwork));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFStallNetwork();
}

// 0x6BC550
void CIFStallNetwork::DestroyObject(CIFStallNetwork* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFStallNetwork();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6C7570)
void* CIFStallNetwork::GetClassMetadataAddress()
{
    return &g_CIFStallNetworkRuntimeClass;
}

// slot 1 (0x6C7590): the dword at record+0x0C (0xEEAABC).
INT_PTR CIFStallNetwork::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFStallNetworkRuntimeClass.pParent;
}

// slot 3 (0x6BC810)
void* CIFStallNetwork::GetSharedDispatchMetadata()
{
    return &g_CIFStallNetworkMessageMap;
}

// slot 4 (0x6BC820)
int CIFStallNetwork::ReturnMinusOneForArgument(void* pId)
{
    int nId = (int)(INT_PTR)pId;
    if ( nId >= CONTROL_ROW_FIRST && nId < CONTROL_ROW_FIRST + SLOT_COUNT )
        return CONTROL_ROW_FIRST;
    return -1;
}

// slot 5 (0x6BC8D0)
void CIFStallNetwork::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId == TIMER_SEARCH_DELAY )
    {
        static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_SEARCH, true))->SetEnabled(true);
        KillTimer(TIMER_SEARCH_DELAY);
    }
}

// slot 10 (0x6C5550)
char CIFStallNetwork::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_resource.CreateControlsFromLayout(LString("StallSearch"), this);
    m_resource.CreateControlsFromLayout(LString("StallSearchResult"), this);

    m_pCategoryCombo    = static_cast<CIFComboBox*>(m_resource.FindValueByKey(CONTROL_CATEGORY, true));
    m_pSubcategoryCombo = static_cast<CIFComboBox*>(m_resource.FindValueByKey(CONTROL_SUBCATEGORY, true));
    m_pClassCombo       = static_cast<CIFComboBox*>(m_resource.FindValueByKey(CONTROL_CLASS, true));
    for ( int nKey = 0; nKey < SORT_KEY_COUNT; ++nKey )
        m_apSortButtons[nKey] = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_SORT_FIRST + nKey, true));
    m_pGoldLabel   = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_GOLD, true));
    m_pPageManager = static_cast<CIFPageManager*>(m_resource.FindValueByKey(CONTROL_PAGES, true));
    m_pPageManager->ConfigurePageButtons(1, 4, 20);
    m_pPageManager->SetVisible(0);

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
    m_resource.FindValueByKey(CONTROL_SEARCH, true)->SetTooltipText(&strTooltip);
    m_resource.FindValueByKey(CONTROL_SEARCH, true)->AddStyle(STYLE_TOOLTIP);

    m_vecSlots.clear();
    for ( int nRow = 0; nRow < SLOT_COUNT; ++nRow )
        m_vecSlots.push_back(static_cast<CIFStallNetworkSlot*>(m_resource.FindValueByKey(CONTROL_ROW_FIRST + nRow, true)));

    PopulateCategories();
    UpdateGold();
    if ( g_pCGInterface->m_windows.FindValueByKey(CGINTERFACE_WND_STALL, true) )
        static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_STALL, true))->SetEnabled(false);
    static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_WHISPER, true))->SetEnabled(false);

    m_pSellerCaption = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_SELLER_CAPTION, true));
    m_pSellerCaption->FontTexture().AddMaskSlot(CGFontTexture::SLOT_ALL, CGFontTexture::STYLE_BOLD);
    m_pSellerCaption->SetVisible(0);
    m_pSellerName = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_SELLER_NAME, true));
    return 1;
}

// slot 43 (0x6BC8A0)
char CIFStallNetwork::CloseWindow()
{
    CIFWnd::CloseWindow();
    g_pCGInterface->ToggleStallNetworkWnd(0);
    return 0;
}

// 0x6C4FD0
void CIFStallNetwork::OnCategoryChanged(const int* /*pInfo*/, const void* /*pArgument*/)
{
    if ( m_pCategoryCombo->GetSelection() == -1 )
        m_pCategoryCombo->SetCurrentSelection(0);
    PopulateSubcategories();
    RefreshClassList(false);
}

// 0x6C23A0
void CIFStallNetwork::OnSubcategoryChanged(const int* /*pInfo*/, const void* /*pArgument*/)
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

// 0x6BC850
void CIFStallNetwork::OnClassChanged(const int* /*pInfo*/, const void* /*pArgument*/)
{
    if ( m_pClassCombo->GetSelection() <= 0 )
        m_pClassCombo->SetCurrentSelection(0);
}

// 0x6C6DB0
void CIFStallNetwork::OnPageChanged(const int* pInfo, const void* /*pArgument*/)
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

// 0x6C2420
void CIFStallNetwork::OnRowClicked()
{
    int nSenderId = CGWnd::GetMessageSenderControlId();
    for ( int nRow = 0; nRow < SLOT_COUNT; ++nRow )
    {
        CIFStallNetworkSlot* pSlot = m_vecSlots[nRow];
        if ( pSlot->GetControlId() != nSenderId )
            continue;
        if ( m_pSelectedSlot )
            m_pSelectedSlot->SetSelected(0);
        m_pSelectedSlot = pSlot;
        CIFButton* pWhisper = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_WHISPER, true));
        if ( pSlot->SetSelected(1) )
        {
            pWhisper->SetEnabled(true);
            ShowSellerInfo(true);
        }
        else
        {
            m_pSelectedSlot = NULL;
            pWhisper->SetEnabled(false);
            ShowSellerInfo(false);
        }
    }
}

// 0x6C7D70
void CIFStallNetwork::OnBuyClicked()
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
    LWString strPrice;
    FormatInt64Grouped(&strPrice, s_buyEntry.n64Price, 3, NULL);
    wchar_t szText[128];
    swprintf_s(szText, 128, g_TextStringManager.GetText(s_szTextBuyConfirm)->c_str(),
               s_buyEntry.strItemName.c_str(), strPrice.c_str());

    CIFMessageBox* pBox = g_pCGInterface->CreateSimpleMsgBox(this, LWString(szText), LWString(s_szTextConfirmBox),
                                                             1, NULL);
    pBox->SetMessageText(*g_TextStringManager.GetText(L""), 0xFFFFFFFF, 1);
    pBox->SetParam(s_szSimpleBoxType, SIMPLE_BOX_BUY);
    pBox->AddToTopLevelList();
}

// 0x6C8000
int CIFStallNetwork::OnBuyConfirmResult(DWORD dwBoxId, int nResult)
{
    CIFMessageBox* pBox = static_cast<CIFMessageBox*>(g_pCGInterface->GetSimpleMsgBox(dwBoxId));
    if ( nResult == 1 && (int)pBox->GetParam(s_szSimpleBoxType) == SIMPLE_BOX_BUY && m_pSelectedSlot )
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
    g_pCGInterface->CloseSimpleMsgBox(dwBoxId);
    return 1;
}

// 0x6C9F50
void CIFStallNetwork::OnSearchClicked()
{
    int nSubcategory = m_pSubcategoryCombo->GetSelection();
    int nClass       = m_pClassCombo->GetSelection();
    int nIndex       = m_pSubcategoryCombo->GetSelection() - 1;
    if ( m_vecSubcategories.empty() || nIndex == -1 )
        return;
    CStallNetworkData* pData = m_vecSubcategories[nIndex];
    if ( pData->GetCategoryData()->byClassCount )
    {
        if ( nSubcategory <= 0 || nClass <= 0 )
            return;
    }
    else if ( nSubcategory <= 0 )
    {
        return;
    }

    static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_SEARCH, true))->SetEnabled(false);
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

// 0x6BF800
void CIFStallNetwork::OnWhisperClicked()
{
    if ( !m_pSelectedSlot )
        return;
    LWString strSeller = MultiToLWString(m_pSelectedSlot->m_pEntry->strSellerName);
    CIFChatViewer* pChatViewer = static_cast<CIFChatViewer*>(g_pCGInterface->GetChatViewer());
    pChatViewer->SetWhisperPrefix(&strSeller);   // inlined 0x777D10
    pChatViewer->FocusInput();                   // 0x7A9A70
}

// 0x6C6ED0
void CIFStallNetwork::OnSortClicked()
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

// 0x6BEDD0
void CIFStallNetwork::UpdateGold()
{
    CIFInventory* pInventory = g_pCGInterface->GetMainPopup()->GetInventory();
    LWString strGold;
    FormatInt64Grouped(&strGold, pInventory->m_n64Gold, 3, NULL);
    m_pGoldLabel->SetTextFormatted(L"%s %s", strGold.c_str(), g_TextStringManager.GetText(s_szTextGold)->c_str());
}

// 0x6BF930
void CIFStallNetwork::ShowSellerInfo(bool bShow)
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

// 0x6C2220
void CIFStallNetwork::RefreshClassList(bool bHasClasses)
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

// 0x6C24E0
void CIFStallNetwork::ClearRows()
{
    for ( int nRow = 0; nRow < SLOT_COUNT; ++nRow )
        m_vecSlots[nRow]->ClearEntry();
    m_pSelectedSlot = NULL;
}

// 0x6C4990
void CIFStallNetwork::PopulateCategories()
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

// 0x6C4B90
void CIFStallNetwork::PopulateSubcategories()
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

// 0x6C5010
void CIFStallNetwork::SendSearch(BYTE byMode)
{
    int nClass = m_pClassCombo->GetSelection();
    int nIndex = m_pSubcategoryCombo->GetSelection() - 1;
    if ( byMode != SEARCH_PAGE )
        m_dwSearchGroupId = m_vecSubcategories[nIndex]->GetCategoryData()->dwColumn5;
    SetSearchPending(1);
    g_InterfaceNetSender.SendStallNetworkSearch(byMode, m_byCurrentPage, m_dwSearchGroupId, (BYTE)nClass);
    m_vecRequestedPages.push_back(m_byCurrentPage);
}

// 0x6C59A0
void CIFStallNetwork::SortEntries(BYTE byKey)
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
    else if ( byKey >= 1 && byKey <= 5 )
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
    m_byLastSortKey = bReverse ? 0 : byKey;
}

// 0x6C6C50
void CIFStallNetwork::RefreshPage(BYTE bySortKey)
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

// 0x6BC930
BYTE CIFStallNetwork::SetSearchPending(BYTE bPending)
{
    m_bSearchPending = bPending;
    return bPending;
}

// 0x6BC950
void CIFStallNetwork::ShowBoughtItemInInventory()
{
    CIFInventory* pInventory = g_pCGInterface->GetMainPopup()->GetInventory();
    s_buyEntry.item.m_bValid = 1;
    pInventory->RefreshSlot(-1, &s_buyEntry.item);
}
