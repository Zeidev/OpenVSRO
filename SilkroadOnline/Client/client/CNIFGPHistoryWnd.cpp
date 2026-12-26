#include "CNIFGPHistoryWnd.h"
#include "CNIFTextBox.h"
#include "CNIFVerticalScroll.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new
#include "WStringFormat.h"               // FormatWString (0x653A20)

// --- runtime-class record ---
// 0x00EE87D0 (registered at 0xD680F0): "CNIFGPHistoryWnd", sizeof 0x7AC, base CNIFMainFrame.
SGWndRuntimeClass g_CNIFGPHistoryWndRuntimeClass("CNIFGPHistoryWnd", CNIFGPHistoryWnd::CreateObject,
                                                 CNIFGPHistoryWnd::DestroyObject, &g_CNIFMainFrameRuntimeClass,
                                                 sizeof(CNIFGPHistoryWnd), 0);

// 0xD92370: the CNIFGPHistoryWnd message map, walked by CObjChild::DispatchMessageToHandlers (0xB92790).
BEGIN_MSGMAP(CNIFGPHistoryWnd, CNIFMainFrame)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFGPHistoryWnd::OnCreate)   // 0x5BA0D0
    MSGMAP_ENTRY(0x1, 0x0, 954, 954, MSGSIG_V, CNIFGPHistoryWnd::HideAndClearHistory)     // 0x5B3EF0
END_MSGMAP()

// --- unported callees ---

namespace
{
    // The category captions, by category (InitializeHistoryLabels).
    const wchar_t* const kCategoryKeys[] =
    {
        L"UIIT_STT_FORTRESS_BUFF",
        L"UIIT_STT_FORTRESS_GP_HISTORY_STRUCTURE",
        L"UIIT_STT_FORTRESS_GP_HISTORY_NPC_EMPLOYMENT",
        L"UIIT_STT_FORTRESS_GP_HISTORY_GUARD_EMPLOYMENT",
        L"UIIT_STT_FORTRESS_GP_HISTORY_FORTRESS_ITEM_CREATE",
        L"UIIT_STT_FORTRESS_GP_HISTORY_GROWTH",
        L"UIIT_STT_FORTRESS_GP_HISTORY_GUILD_ITEM_BUY",
        L"UIIT_STT_FORTRESS_GP_HISTORY_DUNGEON",
        L"UIIT_STT_FORTRESS_GP_HISTORY_ETC",
    };
}

// 0x5BA1F0
CNIFGPHistoryWnd::CNIFGPHistoryWnd()   // : CNIFMainFrame() (0x4799C0)
    : m_pTextBox(NULL),
      m_pScrollBar(NULL)
{
}

// 0x5BA000: m_mapCategoryText, then ~CNIFMainFrame (0x479A30) - implicit.
CNIFGPHistoryWnd::~CNIFGPHistoryWnd()
{
}

// 0x5BA2A0
CNIFGPHistoryWnd* CNIFGPHistoryWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFGPHistoryWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFGPHistoryWnd();
}

// 0x5B3B20
void CNIFGPHistoryWnd::DestroyObject(CNIFGPHistoryWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFGPHistoryWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5BA0A0)
void* CNIFGPHistoryWnd::GetClassMetadataAddress()
{
    return &g_CNIFGPHistoryWndRuntimeClass;
}

// slot 1 (0x5BA0C0): the dword at record+0x0C (0xEE87DC).
INT_PTR CNIFGPHistoryWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFGPHistoryWndRuntimeClass.pParent;
}

// slot 3 (0x5B3EA0)
void* CNIFGPHistoryWnd::GetSharedDispatchMetadata()
{
    return &g_CNIFGPHistoryWndMessageMap;
}

// slot 36 (0x5B3EB0)
int CNIFGPHistoryWnd::OnMouseWheel(int /*nKeys*/, int nDelta, int /*x*/, int /*y*/)
{
    const short nWheel = (short)nDelta;
    if ( nWheel > 0 )
        m_pScrollBar->ScrollBackward(0);
    else if ( nWheel < 0 )
        m_pScrollBar->ScrollForward(0);
    return 1;
}

// slot 43 (0x5B3F10)
char CNIFGPHistoryWnd::CloseWindow()
{
    SetVisible(0);
    m_pTextBox->DeleteAllItems();
    return 1;
}

// 0x5B3EF0
void CNIFGPHistoryWnd::HideAndClearHistory()
{
    SetVisible(0);
    m_pTextBox->DeleteAllItems();
}

// 0x5BA0D0
int CNIFGPHistoryWnd::OnCreate(const int* /*pInfo*/, const void* /*pArgument*/)
{
    SetText(g_TextStringManager.GetText(L"UIIT_STT_GUILD_GP_HISTORY")->c_str());
    m_pTextBox = static_cast<CNIFTextBox*>(FindChildById(CONTROL_TEXT_BOX));
    m_pTextBox->SetLayoutValue1(0);
    m_pTextBox->DeleteAllItems();
    m_pScrollBar = static_cast<CNIFVerticalScroll*>(FindChildById(CONTROL_SCROLL_BAR));
    RECT rcContent;
    m_pScrollBar->GetContentRectangle(&rcContent);
    m_pScrollBar->SetupVertical((short)rcContent.bottom, 0, 0, 1);
    static_cast<CNLinkedScroll*>(m_pTextBox)->SetLinkedScroll(m_pScrollBar);
    m_pTextBox->SetRowHeight(ROW_HEIGHT);
    m_pTextBox->m_nMaxItems = MAX_LINES;
    m_pTextBox->m_nMaxVisibleRows = VISIBLE_LINES;
    static_cast<CNIFWnd*>(FindChildById(CONTROL_CONFIRM))->SetText(g_TextStringManager.GetText(L"UIIS_CTL_CONFIRM")->c_str());
    InitializeHistoryLabels();
    return 0;
}

// 0x5B9D70
void CNIFGPHistoryWnd::InitializeHistoryLabels()
{
    for ( int nCategory = 0; nCategory < (int)(sizeof(kCategoryKeys) / sizeof(kCategoryKeys[0])); ++nCategory )
        m_mapCategoryText[nCategory] = g_TextStringManager.GetText(kCategoryKeys[nCategory])->c_str();
}

// 0x5B9B30
void CNIFGPHistoryWnd::AddHistoryEntry(__time32_t tTime, LWString strName, DWORD dwPoints, BYTE byCategory)
{
    struct tm tmLocal;
    _localtime32_s(&tmLocal, &tTime);
    const int nCategory = byCategory;
    LWString strLine;
    LWString strFormatted;
    // An unknown category reads as a new NULL caption (map operator[]).
    strLine.assign(*FormatWString(&strFormatted, g_TextStringManager.GetText(L"UIIT_MSG_GUILD_GP_HISTORY")->c_str(),
                                  strName.c_str(), dwPoints, m_mapCategoryText[nCategory],
                                  tmLocal.tm_year + 1900, tmLocal.tm_mon + 1, tmLocal.tm_mday,
                                  tmLocal.tm_hour, tmLocal.tm_min),
                   0, LWString::npos);
    m_pTextBox->AddTextW(strLine, 0, (DWORD)-1, (DWORD)-1, (DWORD)-1, 0, 1);
    m_pTextBox->AddTextW(LWString(L""), 0, (DWORD)-1, (DWORD)-1, (DWORD)-1, 0, 1);
    m_pScrollBar->SetPos(0);
}
