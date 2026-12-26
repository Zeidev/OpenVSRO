#include "CNIFCollectionWnd.h"
#include "CNIFCollectionMsgBox.h"
#include "CNIFCollectionItemStoryWnd.h"
#include "CNIFCollectionThemeSlot.h"
#include "CNIFCollectionItemSlot.h"
#include "CNIFEdit.h"
#include "CNIFScrollBar.h"
#include "CNInterfaceResource.h"                // g_NInterfaceResource
#include "CGInterface.h"                        // g_pCGInterface, CenterNifWnd
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "CCharacterDependentData.h"            // g_charDependentData
#include "Data/CItemData.h"                     // SItemRecord
#include "SCollectionBookTheme.h"
#include "SCollectionBookItem.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EE81D0: "CNIFCollectionWnd", sizeof 0x828, base CNIFMainFrame (registered at 0xD66A00).
SGWndRuntimeClass g_CNIFCollectionWndRuntimeClass("CNIFCollectionWnd", CNIFCollectionWnd::CreateObject,
                                                  CNIFCollectionWnd::DestroyObject,
                                                  &g_CNIFMainFrameRuntimeClass,
                                                  sizeof(CNIFCollectionWnd), 0);

// 0xD8DE70: the CNIFCollectionWnd message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFCollectionWnd, CNIFMainFrame)
    MSGMAP_ENTRY(0x102, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CNIFCollectionWnd::OnKeyDown)        // 0x589370
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFCollectionWnd::OnBindControls)         // 0x58EAA0
    MSGMAP_ENTRY(0x2, 0x1, 145, 145, MSGSIG_V_MESSAGE_HWND, CNIFCollectionWnd::OnThemeScrollChanged)   // 0x58DC00
    MSGMAP_ENTRY(0x2, 0x1, 983, 983, MSGSIG_V_MESSAGE_HWND, CNIFCollectionWnd::OnItemScrollChanged)    // 0x58D410
    MSGMAP_ENTRY(0x1, 0x0, 992, 992, MSGSIG_V, CNIFCollectionWnd::OnCloseClicked)                      // 0x589340
END_MSGMAP()

namespace
{
    const char* const BAR_PICTURE          = "interface\\ifcommon\\com_bar01_Left.ddj";
    const char* const BAR_SELECTED_PICTURE = "interface\\ifcommon\\com_bar01select_Left.ddj";
    const char* const EMPTY_ITEM_PICTURE   = "interface\\ifcommon\\com_collection_deco_window.ddj";
}

// 0x58DFA0
CNIFCollectionWnd::CNIFCollectionWnd()   // : CNIFMainFrame() (0x4799C0)
    : m_pMsgBox(NULL),
      m_pItemStoryWnd(NULL),
      m_pSelectedTheme(NULL),
      m_pThemeScroll(NULL),
      m_pItemScroll(NULL)
{
}

// 0x58B4C0: the containers free themselves; then ~CNIFMainFrame (0x479A30).
CNIFCollectionWnd::~CNIFCollectionWnd()
{
}

// 0x58E2B0
CNIFCollectionWnd* CNIFCollectionWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFCollectionWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFCollectionWnd();
}

// 0x589240
void CNIFCollectionWnd::DestroyObject(CNIFCollectionWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFCollectionWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x58B600)
void* CNIFCollectionWnd::GetClassMetadataAddress()
{
    return &g_CNIFCollectionWndRuntimeClass;
}

// slot 1 (0x58B620): the dword at record+0x0C (0xEE81DC).
INT_PTR CNIFCollectionWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFCollectionWndRuntimeClass.pParent;
}

// slot 3 (0x5892E0)
void* CNIFCollectionWnd::GetSharedDispatchMetadata()
{
    return &g_CNIFCollectionWndMessageMap;
}

// 0x58EAA0
int CNIFCollectionWnd::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pMsgBox = static_cast<CNIFCollectionMsgBox*>(
        g_NInterfaceResource.LoadInterfaceFile("res_ui\\nifcollectionmsgbox.2dt", this, false));
    m_pMsgBox->SetVisible(0);
    m_pItemStoryWnd = static_cast<CNIFCollectionItemStoryWnd*>(
        g_NInterfaceResource.LoadInterfaceFile("res_ui\\nifcollectionitemstory.2dt", g_pCGInterface, false));
    CGInterface::CenterNifWnd(NIF_COLLECTION_ITEM_STORY);
    m_pItemStoryWnd->SetVisible(0);

    m_pDescription = static_cast<CNIFEdit*>(static_cast<CNIFWnd*>(
        FindChildById(CONTROL_DESCRIPTION_FRAME))->FindChildById(CONTROL_DESCRIPTION));
    m_pDescription->AddEditStyle(CNIFEdit::EDIT_STYLE_NO_INPUT | CNIFEdit::EDIT_STYLE_MULTILINE |
                                 CNIFEdit::EDIT_STYLE_READ_ONLY | CNIFEdit::EDIT_STYLE_NOTIFY_KEYS);
    m_pDescription->SetLayoutValue2(0);
    RECT rcDescription;
    m_pDescription->GetRect(&rcDescription);
    m_pDescription->SetWidth(rcDescription.right - 12);   // GetRect: right holds the width

    m_pThemeScroll = static_cast<CNIFScrollBar*>(static_cast<CNIFWnd*>(
        FindChildById(CONTROL_THEME_FRAME))->FindChildById(CONTROL_THEME_SCROLL));
    m_pItemScroll = static_cast<CNIFScrollBar*>(static_cast<CNIFWnd*>(
        FindChildById(CONTROL_ITEM_FRAME))->FindChildById(CONTROL_ITEM_SCROLL));
    FillThemeList();
    return 0;
}

// 0x589340
void CNIFCollectionWnd::OnCloseClicked()
{
    SetVisible(0);
    if ( m_pMsgBox->IsVisible() )
        m_pMsgBox->SetVisible(1);   // the original shows the already visible box again
}

// 0x589370
int CNIFCollectionWnd::OnKeyDown(int nKey, int /*nArg2*/, int /*nArg3*/)
{
    if ( nKey != VK_ESCAPE )
        return 0;
    SetVisible(0);
    return 1;
}

// 0x589300
void CNIFCollectionWnd::ShowItemStory(const SCollectionBookItem* pItem)
{
    m_pItemStoryWnd->SetVisible(1);
    m_pItemStoryWnd->ShowItem(pItem);
    m_pItemStoryWnd->RequestTailReorder();
}

// 0x58E470
void CNIFCollectionWnd::RegisterThemeSlot(CNIFCollectionThemeSlot* pSlot)
{
    m_listThemeSlots.push_front(pSlot);
    m_vecThemeSlots.clear();
    for ( LList<CNIFCollectionThemeSlot*>::Type::iterator it = m_listThemeSlots.begin();
          it != m_listThemeSlots.end(); ++it )
        m_vecThemeSlots.push_back(*it);
}

// 0x58E580
void CNIFCollectionWnd::RegisterItemSlot(CNIFCollectionItemSlot* pSlot)
{
    m_listItemSlots.push_front(pSlot);
    m_vecItemSlots.clear();
    for ( LList<CNIFCollectionItemSlot*>::Type::iterator it = m_listItemSlots.begin();
          it != m_listItemSlots.end(); ++it )
        m_vecItemSlots.push_back(*it);
}

// 0x58E690
void CNIFCollectionWnd::FillThemeList()
{
    const LMap<DWORD, SCollectionBookTheme*>::Type& mapThemes = g_GlobalDataManager.m_mapCollectionBookTheme;
    for ( LMap<DWORD, SCollectionBookTheme*>::Type::const_iterator it = mapThemes.begin();
          it != mapThemes.end(); ++it )
        m_vecThemes.push_back(it->second);

    for ( size_t nRow = 0; nRow < m_vecThemeSlots.size(); ++nRow )
    {
        if ( nRow < m_vecThemes.size() )
            m_vecThemeSlots.at(nRow)->SetTheme(m_vecThemes.at(nRow));
        else
            m_vecThemeSlots.at(nRow)->SetTheme(NULL);
    }

    const int nHidden = (int)m_vecThemes.size() - (int)m_vecThemeSlots.size();
    m_pThemeScroll->SetRange(0, nHidden > 0 ? nHidden : 0, 1);
}

// 0x58D0E0
void CNIFCollectionWnd::RefreshThemeRows()
{
    size_t nTheme = (size_t)m_pThemeScroll->GetPos();
    for ( size_t nRow = 0; nRow < m_vecThemeSlots.size(); ++nRow, ++nTheme )
    {
        if ( nTheme < m_vecThemes.size() )
            m_vecThemeSlots.at(nRow)->SetTheme(m_vecThemes.at(nTheme));
        else
            m_vecThemeSlots.at(nRow)->SetTheme(NULL);
    }
}

// 0x58D1C0
void CNIFCollectionWnd::RefreshItemRows()
{
    const LWString strNoTooltip;
    size_t nItem = ITEMS_PER_ROW * (size_t)m_pItemScroll->GetPos();
    for ( size_t nCell = 0; nCell < m_vecItemSlots.size(); ++nCell, ++nItem )
    {
        SCollectionBookItem* pItem = NULL;
        if ( nItem < m_vecItems.size() )
        {
            pItem = m_vecItems.at(nItem);
            if ( !g_charDependentData.TestReferenceFlag(pItem->dwValue20, pItem->dwValue24) )
                pItem = NULL;   // not collected yet
        }

        if ( pItem )
        {
            const SItemRecord* pItemData = g_GlobalDataManager.GetItemData(pItem->dwObjectID);
            m_vecItemSlots.at(nCell)->SetPicture(pItem->str44, pItemData->strNameStrID);
            m_vecItemSlots.at(nCell)->SetItem(pItem);
        }
        else
        {
            m_vecItemSlots.at(nCell)->SetPicture(LString(EMPTY_ITEM_PICTURE), strNoTooltip);
            m_vecItemSlots.at(nCell)->SetItem(NULL);
        }
    }
}

// 0x58D950
void CNIFCollectionWnd::SelectThemeSlot(CNIFCollectionThemeSlot* pSlot)
{
    for ( size_t i = 0; i < m_vecThemeSlots.size(); ++i )
        m_vecThemeSlots[i]->SetPrimaryTextureName(LString(BAR_PICTURE), 0, 0);
    if ( !pSlot )
        return;

    m_pSelectedTheme = pSlot->m_pTheme;
    g_GlobalDataManager.CollectCollectionBookItems(pSlot->m_pTheme->dwID, &m_vecItems);
    m_pDescription->SetText(g_TextStringManager.GetText(pSlot->m_pTheme->str3C)->c_str());
    m_pDescription->SetScrollPositionAndCaret(0);

    // dwValue58 is the theme's item count: the rows beyond the visible two.
    const DWORD dwItemCount = m_pSelectedTheme->dwValue58;
    int nHiddenRows = (int)(dwItemCount / ITEMS_PER_ROW) - VISIBLE_ITEM_ROWS;
    if ( dwItemCount % ITEMS_PER_ROW )
        ++nHiddenRows;
    m_pItemScroll->SetRange(0, nHiddenRows > 0 ? nHiddenRows : 0, 1);
    RefreshItemRows();

    pSlot->SetPrimaryTextureName(LString(BAR_SELECTED_PICTURE), 0, 0);
}

// 0x58DAC0
void CNIFCollectionWnd::ShowTheme(DWORD dwThemeId, DWORD dwItemIndex)
{
    const int nMaxSteps = m_pThemeScroll->GetMaximum();
    for ( int nStep = 0; nStep <= nMaxSteps; ++nStep )
    {
        bool bFound = false;
        for ( size_t i = 0; i < m_vecThemeSlots.size(); ++i )
        {
            CNIFCollectionThemeSlot* pSlot = m_vecThemeSlots[i];
            // An empty row (no theme) is passed over (the original reads through its NULL theme).
            if ( pSlot->m_pTheme && pSlot->m_pTheme->dwID == dwThemeId )
            {
                SelectThemeSlot(pSlot);
                int nRows = (int)(dwItemIndex / ITEMS_PER_ROW) - VISIBLE_ITEM_ROWS;
                if ( nRows >= 0 )
                {
                    if ( dwItemIndex % ITEMS_PER_ROW )
                        ++nRows;
                }
                else
                {
                    nRows = 0;
                }
                for ( ; nRows > 0; --nRows )
                    m_pItemScroll->ScrollForward(0);
                bFound = true;
                break;
            }
        }
        if ( bFound )
            break;
        m_pThemeScroll->ScrollForward(0);
    }

    for ( size_t nCell = 0; nCell < m_vecItemSlots.size(); ++nCell )
    {
        CNIFCollectionItemSlot* pCell = m_vecItemSlots[nCell];
        if ( pCell->GetItem() && pCell->GetItem()->dwValue24 == dwItemIndex )
            pCell->StartHighlightAnimation();
    }
}

// 0x58DC00
void CNIFCollectionWnd::OnThemeScrollChanged(int /*nArg1*/, int /*nArg2*/)
{
    if ( !m_pThemeScroll )
        return;
    RefreshThemeRows();
    size_t i = 0;
    for ( ; i < m_vecThemeSlots.size(); ++i )
    {
        if ( m_pSelectedTheme && m_pSelectedTheme == m_vecThemeSlots[i]->m_pTheme )
        {
            SelectThemeSlot(m_vecThemeSlots.at(i));
            break;
        }
    }
    if ( i == m_vecThemeSlots.size() )
        SelectThemeSlot(NULL);
}

// 0x58D410
void CNIFCollectionWnd::OnItemScrollChanged(int /*nArg1*/, int /*nArg2*/)
{
    if ( m_pItemScroll )
        RefreshItemRows();
}
