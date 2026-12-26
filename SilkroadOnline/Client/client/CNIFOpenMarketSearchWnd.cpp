#include "CNIFOpenMarketSearchWnd.h"
#include "CIFChatViewer.h"
#include "CNIFOpenMarketSearchSlot.h"
#include "CNIFOpenMarketSearchPriceMsgBox.h"
#include "CNIFComboBox.h"
#include "CNIFStatic.h"
#include "CNIFEdit.h"
#include "CNIFButton.h"
#include "CNIFPageManager.h"
#include "CIFMainPopup.h"
#include "CIFInventory.h"
#include "CNInterfaceResource.h"                // g_NInterfaceResource
#include "CGInterface.h"                        // g_pCGInterface
#include "CGlobalDataManager.h"                 // g_GlobalDataManager.m_mapFmnCategoryTree
#include "Data/StallNetworkData.h"              // CStallNetworkData, SFmnCategoryTreeRecord
#include "FmnCategoryTreeRecord.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "StringConvert.h"                      // MultiToLWString / WideToLString
#include "client/MsgStreamBuffer.h"             // CMsgStreamBuffer
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE8E94 (registered at 0xD68F10): "CNIFOpenMarketSearchWnd", sizeof 0x40C, base CNIFWnd.
SGWndRuntimeClass g_CNIFOpenMarketSearchWndRuntimeClass("CNIFOpenMarketSearchWnd",
                                                        CNIFOpenMarketSearchWnd::CreateObject,
                                                        CNIFOpenMarketSearchWnd::DestroyObject,
                                                        &g_CNIFWndRuntimeClass,
                                                        sizeof(CNIFOpenMarketSearchWnd), 0);

// 0xD9542C: the CNIFOpenMarketSearchWnd message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFOpenMarketSearchWnd, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFOpenMarketSearchWnd::OnBindControls)          // 0x5EFCC0
    MSGMAP_ENTRY(0x102, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CNIFOpenMarketSearchWnd::OnKeyDown)         // 0x5F34F0
    MSGMAP_ENTRY(0x1, 0x0, 40, 40, MSGSIG_V, CNIFOpenMarketSearchWnd::OnSortClicked)                          // 0x5F0B60
    MSGMAP_ENTRY(0x1, 0x0, 41, 41, MSGSIG_V, CNIFOpenMarketSearchWnd::OnSortClicked)                          // 0x5F0B60
    MSGMAP_ENTRY(0x1, 0x0, 43, 43, MSGSIG_V, CNIFOpenMarketSearchWnd::OnSortClicked)                          // 0x5F0B60
    MSGMAP_ENTRY(0x1, 0x0, 44, 44, MSGSIG_V, CNIFOpenMarketSearchWnd::OnSortClicked)                          // 0x5F0B60
    MSGMAP_ENTRY(0x1, 0x0, 45, 45, MSGSIG_V, CNIFOpenMarketSearchWnd::OnSortClicked)                          // 0x5F0B60
    MSGMAP_ENTRY(0x1, 0x0, 46, 46, MSGSIG_V, CNIFOpenMarketSearchWnd::OnSortClicked)                          // 0x5F0B60
    MSGMAP_ENTRY(0x2, 0x8071, 60, 60, MSGSIG_V_MESSAGE_HWND, CNIFOpenMarketSearchWnd::OnPageChanged)          // 0x5F0BA0
    MSGMAP_ENTRY(0x2, 0x8070, 80, 80, MSGSIG_V_MESSAGE_HWND, CNIFOpenMarketSearchWnd::OnCategoryChanged)      // 0x5EF960
    MSGMAP_ENTRY(0x2, 0x8070, 81, 81, MSGSIG_V_MESSAGE_HWND, CNIFOpenMarketSearchWnd::OnSubcategoryChanged)   // 0x5ED200
    MSGMAP_ENTRY(0x2, 0x8070, 82, 82, MSGSIG_V_MESSAGE_HWND, CNIFOpenMarketSearchWnd::OnClassChanged)         // 0x5E78B0
    MSGMAP_ENTRY(0x1, 0x0, 50, 50, MSGSIG_V, CNIFOpenMarketSearchWnd::OnSearchClicked)                        // 0x5F2CE0
    MSGMAP_ENTRY(0x1, 0x0, 100, 100, MSGSIG_V, CNIFOpenMarketSearchWnd::OnRowClicked)                         // 0x5ED280
    MSGMAP_ENTRY(0x1, 0x0, 17, 17, MSGSIG_V, CNIFOpenMarketSearchWnd::OnWhisperClicked)                       // 0x5EA7C0
    MSGMAP_ENTRY(0x1, 0x0, 18, 18, MSGSIG_V, CNIFOpenMarketSearchWnd::OnBuyClicked)                           // 0x5F1150
END_MSGMAP()

// 0x00EE8E90
BYTE CNIFOpenMarketSearchWnd::s_bSearchRequested = 0;
// 0x00EE8EB8 (dynamic initializer 0xD69130, atexit destructor 0xD7C1C0)
SMarketEntry CNIFOpenMarketSearchWnd::s_buyEntry;

// --- unported callees ---
#include "TextUtil.h"   // FormatInt / FormatInt64Grouped / WStringLessNoCase

namespace
{
    const wchar_t* const s_szTextSelect = L"UIIT_CTL_WARENETWORK_SCAN_SELECT";   // 0xD955D0
    const wchar_t* const s_szTextAll    = L"UIIT_CTL_WARENETWORK_SCAN_END";      // 0xD95568
    const wchar_t* const s_szTextClass  = L"UIIT_STT_CLASS";
    const wchar_t* const s_szTextGold   = L"UIIT_STT_GOLD";                       // 0xD9209C

    // The sort button ids in key order (1 .. 5), in group 120.
    const int   s_anSortButtonIds[CNIFOpenMarketSearchWnd::SORT_KEY_COUNT] = { 40, 41, 43, 44, 45 };

    const int   VK_RETURN_KEY = 13;

    CNIFWnd* ChildWnd(CNIFWnd* pParent, int nControlId)
    {
        return static_cast<CNIFWnd*>(pParent->FindChildById(nControlId));
    }

    CIFInventory* GetInventory()
    {
        return g_pCGInterface->GetMainPopup()->GetInventory();
    }
}

// 0x5F2B50
CNIFOpenMarketSearchWnd::CNIFOpenMarketSearchWnd()   // : CNIFWnd() (0x46C3D0)
    : m_pSelectedSlot(NULL)
    , m_pPurchaseBox(NULL)
    , m_byCurrentPage(0)
    , m_byPageCount(0)
{
    // (The pages vector is cleared once more here - it is empty already.)
    m_vecPages.clear();
    m_pCurrentPage = NULL;
}

// 0x5F0D00: the vectors, the pages, the row list, then ~CNIFWnd (0x46C690) - implicit.
CNIFOpenMarketSearchWnd::~CNIFOpenMarketSearchWnd()
{
}

// 0x5F3480
CNIFOpenMarketSearchWnd* CNIFOpenMarketSearchWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFOpenMarketSearchWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFOpenMarketSearchWnd();
}

// 0x5E7820
void CNIFOpenMarketSearchWnd::DestroyObject(CNIFOpenMarketSearchWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFOpenMarketSearchWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5F0EA0)
void* CNIFOpenMarketSearchWnd::GetClassMetadataAddress()
{
    return &g_CNIFOpenMarketSearchWndRuntimeClass;
}

// slot 1 (0x5F0EC0): the dword at record+0x0C (0xEE8EA0).
INT_PTR CNIFOpenMarketSearchWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFOpenMarketSearchWndRuntimeClass.pParent;
}

// slot 3 (0x5E7880)
void* CNIFOpenMarketSearchWnd::GetSharedDispatchMetadata()
{
    return &g_CNIFOpenMarketSearchWndMessageMap;
}

// slot 4 (0x5E7890)
int CNIFOpenMarketSearchWnd::ReturnMinusOneForArgument(void* pId)
{
    unsigned int nId = (unsigned int)(UINT_PTR)pId;
    if ( nId < CONTROL_FIRST_ROW || nId > CONTROL_FIRST_ROW + SLOT_COUNT - 1 )
        return -1;
    return CONTROL_FIRST_ROW;
}

// slot 5 (0x5E7910)
void CNIFOpenMarketSearchWnd::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId == TIMER_SEARCH_DELAY )
    {
        static_cast<CNIFButton*>(ChildWnd(this, CONTROL_SEARCH_GROUP)->FindChildById(CONTROL_SEARCH))->SetEnabled(true);
        KillTimer(TIMER_SEARCH_DELAY);
    }
}

// 0x5EFCC0
int CNIFOpenMarketSearchWnd::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    CNIFWnd* pSortGroup = ChildWnd(this, CONTROL_SORT_GROUP);
    m_dwReserved3D4 = 0;
    for ( int nKey = 0; nKey < SORT_KEY_COUNT; ++nKey )
        m_apSortButtons[nKey] = static_cast<CNIFButton*>(pSortGroup->FindChildById(s_anSortButtonIds[nKey]));
    m_pGoldLabel = static_cast<CNIFStatic*>(FindChildById(CONTROL_GOLD));

    // The item name: its group hidden, the edit limited to 26 characters.
    ChildWnd(ChildWnd(this, CONTROL_SEARCH_GROUP), CONTROL_NAME_GROUP)->SetVisible(0);
    m_pNameEdit = static_cast<CNIFEdit*>(ChildWnd(ChildWnd(this, CONTROL_SEARCH_GROUP), CONTROL_NAME_GROUP)->FindChildById(CONTROL_NAME_EDIT));
    m_pNameEdit->AddEditStyle(2);
    m_pNameEdit->SetMaxLength(NAME_EDIT_MAX_LENGTH);

    // The combos: layout value 2 on their text boards, a first row, 12 visible rows.
    CNIFWnd* pSearchGroup = ChildWnd(this, CONTROL_SEARCH_GROUP);
    m_pCategoryCombo    = static_cast<CNIFComboBox*>(pSearchGroup->FindChildById(CONTROL_CATEGORY));
    m_pSubcategoryCombo = static_cast<CNIFComboBox*>(pSearchGroup->FindChildById(CONTROL_SUBCATEGORY));
    m_pClassCombo       = static_cast<CNIFComboBox*>(pSearchGroup->FindChildById(CONTROL_CLASS));
    m_pCategoryCombo->SetLayoutValue1(2);
    m_pSubcategoryCombo->SetLayoutValue1(2);
    m_pClassCombo->SetLayoutValue1(2);
    m_pCategoryCombo->InsertItem(0, g_TextStringManager.GetText(s_szTextSelect)->c_str());
    m_pSubcategoryCombo->InsertItem(0, g_TextStringManager.GetText(s_szTextAll)->c_str());
    m_pClassCombo->InsertItem(0, g_TextStringManager.GetText(s_szTextAll)->c_str());
    m_pCategoryCombo->SetMaxVisibleItems(COMBO_VISIBLE_ROWS);
    m_pSubcategoryCombo->SetMaxVisibleItems(COMBO_VISIBLE_ROWS);
    m_pClassCombo->SetMaxVisibleItems(COMBO_VISIBLE_ROWS);

    PopulateCategories();
    UpdateGold();

    m_pPageManager = static_cast<CNIFPageManager*>(FindChildById(CONTROL_PAGES));
    m_pPageManager->SetPages(4, 1);
    m_pPageManager->SetVisible(0);

    m_pSellerCaption = static_cast<CNIFStatic*>(ChildWnd(this, CONTROL_SEARCH_GROUP)->FindChildById(CONTROL_SELLER_CAPTION));
    m_pSellerCaption->m_font.AddMaskSlot(CNGFontTexture::SLOT_ALL, CNGFontTexture::STYLE_BOLD);
    m_pSellerCaption->SetVisible(0);
    m_pSellerName = static_cast<CNIFStatic*>(ChildWnd(this, CONTROL_SEARCH_GROUP)->FindChildById(CONTROL_SELLER_NAME));
    static_cast<CNIFButton*>(FindChildById(CONTROL_WHISPER))->SetEnabled(false);
    return 0;
}

// 0x5F34F0
int CNIFOpenMarketSearchWnd::OnKeyDown(int nKey, int /*nArg2*/, int /*nArg3*/)
{
    if ( nKey != VK_RETURN_KEY )
        return 0;
    CNIFButton* pSearch = static_cast<CNIFButton*>(ChildWnd(this, CONTROL_SEARCH_GROUP)->FindChildById(CONTROL_SEARCH));
    if ( pSearch->m_bButtonEnabled )   // inlined 0x471E10
        OnSearchClicked();
    return 1;
}

// 0x5F0B60
void CNIFOpenMarketSearchWnd::OnSortClicked()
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

// 0x5F0BA0
void CNIFOpenMarketSearchWnd::OnPageChanged(const int* pInfo, const void* /*pArgument*/)
{
    // pInfo[3]: the page the control moved to.
    if ( m_bSearchPending )
        return;
    int nPage = pInfo[3];
    if ( m_byCurrentPage == nPage )
        return;
    if ( nPage >= m_byPageCount )
    {
        m_byCurrentPage = (BYTE)nPage;
        ClearRows();
        return;
    }
    if ( !m_pPageManager )
        return;

    m_byCurrentPage = (BYTE)nPage;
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
        RequestSearch(SEARCH_PAGE);
}

// 0x5EF960
void CNIFOpenMarketSearchWnd::OnCategoryChanged(const int* /*pInfo*/, const void* /*pArgument*/)
{
    if ( m_pCategoryCombo->GetSelection() == -1 )
        m_pCategoryCombo->SetCurrentSelection(0);
    PopulateSubcategories();
    RefreshClassList(false);
}

// 0x5ED200
void CNIFOpenMarketSearchWnd::OnSubcategoryChanged(const int* /*pInfo*/, const void* /*pArgument*/)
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

// 0x5E78B0
void CNIFOpenMarketSearchWnd::OnClassChanged(const int* /*pInfo*/, const void* /*pArgument*/)
{
    if ( m_pClassCombo->GetSelection() <= 0 )
        m_pClassCombo->SetCurrentSelection(0);
}

// 0x5F2CE0
void CNIFOpenMarketSearchWnd::OnSearchClicked()
{
    m_pCategoryCombo->GetSelection();   // (read and dropped)
    int nSubcategory = m_pSubcategoryCombo->GetSelection();
    int nClass       = m_pClassCombo->GetSelection();
    int nCategory    = m_pCategoryCombo->GetSelection() - 1;
    int nIndex       = m_pSubcategoryCombo->GetSelection() - 1;
    if ( nCategory == -1 || m_vecSubcategories.empty() || nIndex == -1 )
    {
        g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(L"UIIT_STT_OPEN_MARKET_FIND_ERROR")->c_str());
        return;
    }
    CStallNetworkData* pData = m_vecSubcategories[nIndex];

    // An item name needs at least four characters (none searches every item).
    LWString strNameWide(m_pNameEdit->GetText());
    LString strName = WideToLString(strNameWide);
    if ( strName.length() >= 1 && strName.length() < MIN_NAME_LENGTH )
    {
        g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(L"UIIT_STT_OPEN_MARKET_MIN_TEXT_ERROR")->c_str());
        return;
    }
    // A sub category with classes needs a class too.
    if ( pData->GetCategoryData()->byClassCount )
    {
        if ( nSubcategory <= 0 || nClass <= 0 )
        {
            g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(L"UIIT_STT_OPEN_MARKET_FIND_ERROR")->c_str());
            return;
        }
    }
    else if ( nSubcategory <= 0 )
    {
        return;
    }

    static_cast<CNIFButton*>(ChildWnd(this, CONTROL_SEARCH_GROUP)->FindChildById(CONTROL_SEARCH))->SetEnabled(false);
    AddTimer(TIMER_SEARCH_DELAY, SEARCH_DELAY_MS);
    ClearRows();
    for ( LVector<MarketPage>::Type::iterator it = m_vecPages.begin(); it != m_vecPages.end(); ++it )
        it->clear();
    m_vecPages.clear();
    m_pCurrentPage = NULL;
    m_vecRequestedPages.clear();
    m_byCurrentPage = 0;
    if ( s_bSearchRequested )
    {
        RequestSearch(SEARCH_NEW);
    }
    else
    {
        RequestSearch(SEARCH_FIRST);
        s_bSearchRequested = 1;
    }
}

// 0x5ED280
void CNIFOpenMarketSearchWnd::OnRowClicked()
{
    int nSenderId = CGWnd::GetMessageSenderControlId();
    for ( int nRow = 0; nRow < SLOT_COUNT; ++nRow )
    {
        CNIFOpenMarketSearchSlot* pSlot = m_vecSlots[nRow];
        if ( pSlot->GetControlId() != nSenderId )
            continue;
        if ( m_pSelectedSlot )
            m_pSelectedSlot->SetSelected(0);
        m_pSelectedSlot = pSlot;
        CNIFButton* pWhisper = static_cast<CNIFButton*>(ChildWnd(static_cast<CNIFWnd*>(GetParent()), CONTROL_SEARCH_WND)->FindChildById(CONTROL_WHISPER));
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

// 0x5EA7C0
void CNIFOpenMarketSearchWnd::OnWhisperClicked()
{
    if ( !m_pSelectedSlot )
        return;
    LWString strSeller = MultiToLWString(m_pSelectedSlot->m_pEntry->strSellerName);
    CIFChatViewer* pChatViewer = static_cast<CIFChatViewer*>(g_pCGInterface->GetChatViewer());
    pChatViewer->SetWhisperPrefix(&strSeller);   // inlined 0x777D10
    pChatViewer->FocusInput();                   // 0x7A9A70
}

// 0x5F1150
void CNIFOpenMarketSearchWnd::OnBuyClicked()
{
    if ( !m_pSelectedSlot )
        return;
    for ( MarketPage::iterator it = m_pCurrentPage->begin(); it != m_pCurrentPage->end(); ++it )
    {
        if ( m_pSelectedSlot->m_pEntry != &*it )
            continue;
        s_buyEntry = *it;
        if ( !g_NInterfaceResource.GetInterface(NIF_PURCHASE_BOX) )
            g_NInterfaceResource.LoadInterfaceFile("res_ui\\open_market_1_4.2dt", g_pCGInterface, false);
        m_pPurchaseBox = static_cast<CNIFOpenMarketSearchPriceMsgBox*>(g_NInterfaceResource.GetInterface(NIF_PURCHASE_BOX));
        m_pPurchaseBox->AddToTopLevelList();
        m_pPurchaseBox->SetItem(m_pSelectedSlot->m_pEntry);
        m_pPurchaseBox->SetVisible(1);
        g_pCGInterface->CenterWndOnScreen(m_pPurchaseBox, 0);
        return;
    }
}

// 0x5E9EA0
void CNIFOpenMarketSearchWnd::UpdateGold()
{
    LWString strGold;
    FormatInt64Grouped(&strGold, GetInventory()->m_n64Gold, 3, NULL);
    m_pGoldLabel->SetTextFormatted(L"%s %s", strGold.c_str(), g_TextStringManager.GetText(s_szTextGold)->c_str());
}

// 0x5EA8F0
void CNIFOpenMarketSearchWnd::ShowSellerInfo(bool bShow)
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

// 0x5ED080
void CNIFOpenMarketSearchWnd::RefreshClassList(bool bHasClasses)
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

// 0x5ED360
void CNIFOpenMarketSearchWnd::ClearRows()
{
    for ( unsigned int nRow = 0; nRow < SLOT_COUNT && nRow < m_vecSlots.size(); ++nRow )
        m_vecSlots[nRow]->ClearEntry();
    static_cast<CNIFButton*>(ChildWnd(static_cast<CNIFWnd*>(GetParent()), CONTROL_SEARCH_WND)->FindChildById(CONTROL_WHISPER))->SetEnabled(false);
    ShowSellerInfo(false);
    if ( m_pSelectedSlot )
        m_pSelectedSlot->ClearEntry();
    m_pSelectedSlot = NULL;
}

// 0x5ED400
int CNIFOpenMarketSearchWnd::GetCurrentPageEntryCount()
{
    return (int)m_vecPages[m_byCurrentPage].size();
}

// 0x5ED450
void CNIFOpenMarketSearchWnd::UpdateEntryItem(CMsgStreamBuffer* pMsg)
{
    CSOItem unusedItem;
    LString strSeller;
    DWORD dwId;
    *pMsg >> strSeller;
    pMsg->ReadBytes(&dwId, 4);
    if ( m_vecPages.empty() )
        return;
    for ( int nRow = 0; nRow < SLOT_COUNT; ++nRow )
    {
        SMarketEntry* pEntry = m_vecSlots[nRow]->m_pEntry;
        if ( pEntry->dwId == dwId && pEntry->strSellerName == strSeller )
        {
            pEntry->item.Read(pMsg, 1);
            m_vecSlots[nRow]->SetEntry(pEntry);
            return;
        }
    }
}

// 0x5EF210
void CNIFOpenMarketSearchWnd::RegisterSlot(CNIFOpenMarketSearchSlot* pSlot)
{
    m_listSlots.push_front(pSlot);
    m_vecSlots.clear();
    for ( LList<CNIFOpenMarketSearchSlot*>::Type::iterator it = m_listSlots.begin(); it != m_listSlots.end(); ++it )
        m_vecSlots.push_back(*it);
}

// 0x5EF320
void CNIFOpenMarketSearchWnd::PopulateCategories()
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

// 0x5EF520
void CNIFOpenMarketSearchWnd::PopulateSubcategories()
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

// 0x5EFA20
void CNIFOpenMarketSearchWnd::RequestSearch(BYTE byMode)
{
    int nClass = m_pClassCombo->GetSelection();
    int nIndex = m_pSubcategoryCombo->GetSelection() - 1;
    if ( byMode != SEARCH_PAGE )
        m_dwSearchGroupId = m_vecSubcategories[nIndex]->GetCategoryData()->dwColumn5;
    LWString strNameWide(m_pNameEdit->GetText());
    LString strName = WideToLString(strNameWide);
    SetSearchPending(1);
    g_InterfaceNetSender.SendOpenMarketSearch(byMode, m_byCurrentPage, m_dwSearchGroupId, (BYTE)nClass, strName);
    m_vecRequestedPages.push_back(m_byCurrentPage);
}

// 0x5F0060
void CNIFOpenMarketSearchWnd::SortEntries(BYTE byKey)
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
            case 2:  qwKey = it->byReserved4C;                   break;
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

// 0x5F0A00
void CNIFOpenMarketSearchWnd::RefreshPage(BYTE bySortKey)
{
    ClearRows();
    if ( m_vecPages.empty() )
        return;
    m_pCurrentPage = &m_vecPages[m_byCurrentPage];

    unsigned int nRow = 0;
    if ( !bySortKey )
    {
        for ( MarketPage::iterator it = m_pCurrentPage->begin(); it != m_pCurrentPage->end(); ++it, ++nRow )
        {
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

// 0x5F1480
void CNIFOpenMarketSearchWnd::SendBuyRequest()
{
    if ( !m_pSelectedSlot )
        return;
    for ( MarketPage::iterator it = m_pCurrentPage->begin(); it != m_pCurrentPage->end(); ++it )
    {
        if ( m_pSelectedSlot->m_pEntry == &*it )
        {
            SMarketEntry entry;
            entry = *it;
            g_InterfaceNetSender.SendOpenMarketBuy(entry.strSellerName, entry.dwId, entry.dwRefItemId);
            return;
        }
    }
}

// 0x5F1BA0
void CNIFOpenMarketSearchWnd::OnBuySucceeded()
{
    if ( !m_pCurrentPage )
    {
        // No page (the window was reopened): only the inventory view.
        ShowBoughtItem();
        return;
    }

    for ( unsigned int nRow = 0; nRow < m_vecSlots.size(); ++nRow )
    {
        CNIFOpenMarketSearchSlot* pSlot = m_vecSlots[nRow];
        if ( pSlot->HasEntry() && pSlot->IsShowing(s_buyEntry) )
            m_pSelectedSlot = pSlot;
    }
    if ( !m_pSelectedSlot )
        return;

    for ( MarketPage::iterator it = m_pCurrentPage->begin(); it != m_pCurrentPage->end(); ++it )
    {
        if ( it->IsSameSearchResult(s_buyEntry) )
        {
            // The bought item shows in its inventory slot.
            s_buyEntry.item.m_bValid = 1;
            GetInventory()->RefreshSlot(s_buyEntry.byItemSlot - INVENTORY_SLOT_OFFSET, &s_buyEntry.item);
            m_pCurrentPage->erase(it);
            break;
        }
    }
    m_pSelectedSlot->ClearEntry();
    RefreshPage(0);
    UpdateGold();
}

// 0x5F2880
void CNIFOpenMarketSearchWnd::AddSearchResultRow(CMsgStreamBuffer* pMsg, int nIndex)
{
    SMarketEntry entry;
    pMsg->ReadBytes(&entry.dwId, 4);
    *pMsg >> entry.strSellerName;
    pMsg->ReadBytes(&entry.byState, 1);
    pMsg->ReadBytes(&entry.dwRefItemId, 4);
    pMsg->ReadBytes(&entry.dwQuantity, 4);
    pMsg->ReadBytes(&entry.n64Price, 8);
    pMsg->ReadBytes(&entry.tExpire, 4);
    entry.dwRowNumber = nIndex + SLOT_COUNT * m_byCurrentPage;
    entry.bValid = 1;
    m_vecPages[m_byCurrentPage].push_back(entry);
}

// 0x5F30A0
void CNIFOpenMarketSearchWnd::ResetSearch()
{
    m_pCategoryCombo->SetCurrentSelection(0);
    m_pSubcategoryCombo->SetCurrentSelection(0);
    m_pClassCombo->SetCurrentSelection(0);
    for ( LVector<MarketPage>::Type::iterator it = m_vecPages.begin(); it != m_vecPages.end(); ++it )
        it->clear();
    m_vecPages.clear();
    m_pCurrentPage = NULL;
    m_vecRequestedPages.clear();
    m_byCurrentPage = 0;
    m_pPageManager->SetPages(0, m_byPageCount);
    m_pPageManager->SetVisible(0);
}

// 0x5F3650
void CNIFOpenMarketSearchWnd::ResizePages(BYTE byPageCount)
{
    m_vecPages.resize(byPageCount);
}

// 0x5E7970
void CNIFOpenMarketSearchWnd::ShowBoughtItem()
{
    CIFInventory* pInventory = GetInventory();
    s_buyEntry.item.m_bValid = 1;
    pInventory->RefreshSlot(-1, &s_buyEntry.item);
}
