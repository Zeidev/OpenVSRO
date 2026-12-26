#include "CIFGhachaSelectWnd.h"
#include "CIFComboBox.h"
#include "CIFGhaCha.h"
#include "CGInterface.h"                        // g_pCGInterface: the gacha window (140)
#include "CGlobalDataManager.h"                 // g_GlobalDataManager.m_pGhachaTree
#include "SGhachaTreeCategory.h"
#include "SGhachaTreeItem.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new
#include <stdio.h>                              // swprintf_s

// --- runtime-class record ---
// 0x00EEB9D4 (registered at 0xD70120): "CIFGhachaSelectWnd", sizeof 0x7E8, base CIFMainFrame.
SGWndRuntimeClass g_CIFGhachaSelectWndRuntimeClass("CIFGhachaSelectWnd", CIFGhachaSelectWnd::CreateObject,
                                                   CIFGhachaSelectWnd::DestroyObject,
                                                   &g_CIFMainFrameRuntimeClass,
                                                   sizeof(CIFGhachaSelectWnd), 0);

// 0xDB4B20: the CIFGhachaSelectWnd message map (entries 0xEBCF40).
BEGIN_MSGMAP(CIFGhachaSelectWnd, CIFMainFrame)
    MSGMAP_ENTRY(0x2, 0x806f, 41, 41, MSGSIG_V_MESSAGE_HWND, CIFGhachaSelectWnd::OnCategoryChanged) // 0x74A780
    MSGMAP_ENTRY(0x2, 0x806f, 42, 42, MSGSIG_V_MESSAGE_HWND, CIFGhachaSelectWnd::OnSubcategoryChanged) // 0x74A180
    MSGMAP_ENTRY(0x2, 0x806f, 43, 43, MSGSIG_V_MESSAGE_HWND, CIFGhachaSelectWnd::OnGradeChanged) // 0x749D30
    MSGMAP_ENTRY(0x1, 0x0, 10, 10, MSGSIG_V, CIFGhachaSelectWnd::OnConfirmSelection)             // 0x74A2B0
END_MSGMAP()

namespace
{
    const char* const    s_szLayout        = "resinfo\\ifghachaselectwnd.txt";
    const char* const    s_szSectionCreate = "Create";
    const wchar_t* const s_szSelect        = L"UIIT_CTL_WARENETWORK_SCAN_SELECT";   // off_D955D0
    const wchar_t* const s_szEnd           = L"UIIT_CTL_WARENETWORK_SCAN_END";      // off_D95568
    const wchar_t* const s_szClass         = L"UIIT_STT_CLASS";
    const wchar_t* const s_szGradeFormat   = L"%d %s";                              // off_D955A4
    const int            LIST_ALIGN_CENTRE = 2;    // the lists' text-board layout value 1
    const int            LIST_VISIBLE_ROWS = 12;
    const int            WND_GHACHA        = 140;  // the gacha window (CIFGhaCha)

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    // Inline 0x799660: the gacha window of the interface.
    CIFGhaCha* GetGhachaWnd()
    {
        return static_cast<CIFGhaCha*>(g_pCGInterface->m_windows.FindValueByKey(WND_GHACHA, true));
    }

    // The category behind entry nEntry (>= 1) of the category list.
    SGhachaTreeCategory* CategoryOfEntry(const LVector<DWORD>::Type& vecCategoryIds, int nEntry)
    {
        return g_GlobalDataManager.m_pGhachaTree->find(vecCategoryIds[nEntry - 1])->second;
    }

    // The item behind entry nEntry (>= 1) of the item list of pCategory.
    SGhachaTreeItem* ItemOfEntry(SGhachaTreeCategory* pCategory, const LVector<DWORD>::Type& vecItemIds,
                                 int nEntry)
    {
        return pCategory->mapItems.find(vecItemIds[nEntry - 1])->second;
    }
}

// 0x749E80
CIFGhachaSelectWnd::CIFGhachaSelectWnd()   // : CIFMainFrame() (0x816F20)
{
}

// 0x749DA0 (scalar deleting 0x749E60): the two id vectors, then ~CIFMainFrame (0x816F60).
CIFGhachaSelectWnd::~CIFGhachaSelectWnd()
{
}

// 0x749F00
CIFGhachaSelectWnd* CIFGhachaSelectWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFGhachaSelectWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFGhachaSelectWnd();
}

// 0x749CE0
void CIFGhachaSelectWnd::DestroyObject(CIFGhachaSelectWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFGhachaSelectWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x749E30)
void* CIFGhachaSelectWnd::GetClassMetadataAddress()
{
    return &g_CIFGhachaSelectWndRuntimeClass;
}

// slot 1 (0x749E50): the dword at record+0x0C (0xEEB9E0).
INT_PTR CIFGhachaSelectWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFGhachaSelectWndRuntimeClass.pParent;
}

// slot 3 (0x749D20)
void* CIFGhachaSelectWnd::GetSharedDispatchMetadata()
{
    return &g_CIFGhachaSelectWndMessageMap;
}

// 0x749D30 (message map)
void CIFGhachaSelectWnd::OnGradeChanged(int /*nParam1*/, int /*nParam2*/)
{
    if ( m_pGrade->GetSelection() <= 0 )
        m_pGrade->SetCurrentSelection(0);
}

// slot 43 (0x749D60)
char CIFGhachaSelectWnd::CloseWindow()
{
    CIFWnd::CloseWindow();
    GetGhachaWnd()->ShowCategoryPicker(0);
    GetGhachaWnd()->CloseWindow();
    return 1;
}

// 0x749F70
void CIFGhachaSelectWnd::PopulateGrades(bool bHasGrades)
{
    for ( int i = m_pGrade->GetItemCount(); i >= 0; --i )
        m_pGrade->RemoveItem(i);

    if ( bHasGrades )
    {
        const int nCategoryEntry = m_pCategory->GetSelection() - 1;
        const int nItemEntry = m_pSubcategory->GetSelection() - 1;
        if ( nCategoryEntry < 0 || nItemEntry < 0 )
            return;
        SGhachaTreeCategory* pCategory = CategoryOfEntry(m_vecCategoryIds, nCategoryEntry + 1);
        SGhachaTreeItem* pItem = ItemOfEntry(pCategory, m_vecItemIds, nItemEntry + 1);
        const BYTE byGradeCount = pItem->byValue24;
        if ( byGradeCount )
        {
            m_pGrade->InsertItem(0, Text(s_szSelect));
            for ( int nGrade = 1; nGrade <= byGradeCount; ++nGrade )
            {
                wchar_t szGrade[128];
                swprintf_s(szGrade, 128, s_szGradeFormat, nGrade, Text(s_szClass));
                m_pGrade->InsertItem(nGrade, szGrade);
            }
            m_pGrade->SetCurrentSelection(0);
            return;
        }
    }
    m_pGrade->InsertItem(0, Text(s_szEnd));
    m_pGrade->SetCurrentSelection(0);
}

// 0x74A180 (message map)
void CIFGhachaSelectWnd::OnSubcategoryChanged(int /*nParam1*/, int /*nParam2*/)
{
    const int nItemSelection = m_pSubcategory->GetSelection();
    if ( nItemSelection == -1 )
    {
        m_pSubcategory->SetCurrentSelection(0);
        return;
    }
    if ( nItemSelection == 0 )
    {
        PopulateGrades(false);
        return;
    }
    SGhachaTreeCategory* pCategory = CategoryOfEntry(m_vecCategoryIds, m_pCategory->GetSelection());
    SGhachaTreeItem* pItem = ItemOfEntry(pCategory, m_vecItemIds, m_pSubcategory->GetSelection());
    PopulateGrades(pItem->byValue24 != 0);
}

// 0x74A2B0 (message map)
void CIFGhachaSelectWnd::OnConfirmSelection()
{
    const int nCategoryEntry = m_pCategory->GetSelection() - 1;
    const int nItemEntry = m_pSubcategory->GetSelection() - 1;
    if ( nCategoryEntry < 0 || nItemEntry < 0 )
        return;

    SGhachaTreeCategory* pCategory = CategoryOfEntry(m_vecCategoryIds, nCategoryEntry + 1);
    BYTE byGrade = 0;
    WORD wTypeID;
    if ( !pCategory->mapItems.empty() )
    {
        SGhachaTreeItem* pItem = ItemOfEntry(pCategory, m_vecItemIds, nItemEntry + 1);
        wTypeID = pItem->wTypeID;
        if ( pItem->byValue24 )
            byGrade = (BYTE)m_pGrade->GetSelection();
    }
    else
    {
        wTypeID = pCategory->wTypeID;
    }

    CIFGhaCha* pGhacha = GetGhachaWnd();
    pGhacha->SetCategoryFilter(wTypeID, byGrade);
    pGhacha->InitializeControls();
    pGhacha->SetVisible(1);
    pGhacha->ShowCategoryPicker(0);
}

// 0x74A420
void CIFGhachaSelectWnd::PopulateCategories()
{
    m_vecCategoryIds.clear();
    CGlobalDataManager::GhachaTree* pTree = g_GlobalDataManager.m_pGhachaTree;
    int nEntry = 1;
    for ( CGlobalDataManager::GhachaTree::iterator it = pTree->begin(); it != pTree->end(); ++it, ++nEntry )
    {
        SGhachaTreeCategory* pCategory = it->second;
        m_pCategory->InsertItem(nEntry, g_TextStringManager.GetText(pCategory->strName)->c_str());
        m_vecCategoryIds.push_back(pCategory->dwCategoryID);
    }
    m_pCategory->SetCurrentSelection(0);
    m_pSubcategory->SetCurrentSelection(0);
    m_pGrade->SetCurrentSelection(0);
}

// 0x74A530
void CIFGhachaSelectWnd::PopulateSubcategories()
{
    const int nCount = m_pSubcategory->GetItemCount();
    m_pSubcategory->SetCurrentSelection(0);
    for ( int i = nCount - 1; i >= 0; --i )
        m_pSubcategory->RemoveItem(i);

    if ( m_pCategory->GetSelection() <= 0 )
    {
        m_pSubcategory->InsertItem(0, Text(s_szEnd));
        m_pSubcategory->SetCurrentSelection(0);
        return;
    }

    m_pSubcategory->InsertItem(0, Text(s_szSelect));
    m_pSubcategory->SetCurrentSelection(0);
    m_vecItemIds.clear();
    SGhachaTreeCategory* pCategory = CategoryOfEntry(m_vecCategoryIds, m_pCategory->GetSelection());
    int nEntry = 1;
    for ( LMap<DWORD, SGhachaTreeItem*>::Type::iterator it = pCategory->mapItems.begin();
          it != pCategory->mapItems.end(); ++it, ++nEntry )
    {
        SGhachaTreeItem* pItem = it->second;
        m_pSubcategory->InsertItem(nEntry, g_TextStringManager.GetText(pItem->strName)->c_str());
        m_vecItemIds.push_back(pItem->dwItemID);
    }
}

// 0x74A780 (message map)
void CIFGhachaSelectWnd::OnCategoryChanged(int /*nParam1*/, int /*nParam2*/)
{
    if ( m_pCategory->GetSelection() == -1 )
        m_pCategory->SetCurrentSelection(0);
    PopulateSubcategories();
    PopulateGrades(false);
}

// slot 10 (0x74A7C0)
char CIFGhachaSelectWnd::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString(s_szSectionCreate), this);
    m_pCategory    = static_cast<CIFComboBox*>(m_resource.FindValueByKey(CONTROL_CATEGORY, true));
    m_pSubcategory = static_cast<CIFComboBox*>(m_resource.FindValueByKey(CONTROL_SUBCATEGORY, true));
    m_pGrade       = static_cast<CIFComboBox*>(m_resource.FindValueByKey(CONTROL_GRADE, true));
    m_pCategory->SetLayoutValue1(LIST_ALIGN_CENTRE);
    m_pSubcategory->SetLayoutValue1(LIST_ALIGN_CENTRE);
    m_pGrade->SetLayoutValue1(LIST_ALIGN_CENTRE);
    m_pCategory->InsertItem(0, Text(s_szSelect));
    m_pSubcategory->InsertItem(0, Text(s_szEnd));
    m_pGrade->InsertItem(0, Text(s_szEnd));
    m_pCategory->SetMaxVisibleItems(LIST_VISIBLE_ROWS);
    m_pSubcategory->SetMaxVisibleItems(LIST_VISIBLE_ROWS);
    m_pGrade->SetMaxVisibleItems(LIST_VISIBLE_ROWS);
    PopulateCategories();
    return 1;
}
