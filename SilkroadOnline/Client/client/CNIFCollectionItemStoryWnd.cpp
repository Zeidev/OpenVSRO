#include "CNIFCollectionItemStoryWnd.h"
#include "CNIFEdit.h"
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "Data/CItemData.h"                     // SItemRecord
#include "SCollectionBookItem.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EE8190: "CNIFCollectionItemStoryWnd", sizeof 0x7A4, base CNIFMainFrame (registered at 0xD66880).
SGWndRuntimeClass g_CNIFCollectionItemStoryWndRuntimeClass("CNIFCollectionItemStoryWnd",
                                                           CNIFCollectionItemStoryWnd::CreateObject,
                                                           CNIFCollectionItemStoryWnd::DestroyObject,
                                                           &g_CNIFMainFrameRuntimeClass,
                                                           sizeof(CNIFCollectionItemStoryWnd), 0);

// 0xD8DBF8: the CNIFCollectionItemStoryWnd message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFCollectionItemStoryWnd, CNIFMainFrame)
    MSGMAP_ENTRY(0x102, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CNIFCollectionItemStoryWnd::OnKeyDown)   // 0x588DB0
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFCollectionItemStoryWnd::OnBindControls)    // 0x588D20
    MSGMAP_ENTRY(0x1, 0x0, 6, 6, MSGSIG_V, CNIFCollectionItemStoryWnd::OnCloseClicked)                     // 0x588DA0
END_MSGMAP()

// 0x588CC0
CNIFCollectionItemStoryWnd::CNIFCollectionItemStoryWnd()   // : CNIFMainFrame() (0x4799C0)
    : m_pName(NULL),
      m_pIcon(NULL)
{
}

// 0x588D00: ~CNIFMainFrame (0x479A30).
CNIFCollectionItemStoryWnd::~CNIFCollectionItemStoryWnd()
{
}

// 0x588DF0
CNIFCollectionItemStoryWnd* CNIFCollectionItemStoryWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFCollectionItemStoryWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFCollectionItemStoryWnd();
}

// 0x588C90
void CNIFCollectionItemStoryWnd::DestroyObject(CNIFCollectionItemStoryWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFCollectionItemStoryWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x588CF0)
void* CNIFCollectionItemStoryWnd::GetClassMetadataAddress()
{
    return &g_CNIFCollectionItemStoryWndRuntimeClass;
}

// slot 1 (0x588DE0): the dword at record+0x0C (0xEE819C).
INT_PTR CNIFCollectionItemStoryWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFCollectionItemStoryWndRuntimeClass.pParent;
}

// slot 3 (0x588CB0)
void* CNIFCollectionItemStoryWnd::GetSharedDispatchMetadata()
{
    return &g_CNIFCollectionItemStoryWndMessageMap;
}

// 0x588D20
int CNIFCollectionItemStoryWnd::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pName  = static_cast<CNIFWnd*>(FindChildById(CONTROL_NAME));
    m_pIcon  = static_cast<CNIFWnd*>(FindChildById(CONTROL_ICON));
    m_pStory = static_cast<CNIFEdit*>(FindChildById(CONTROL_STORY));
    m_pStory->AddEditStyle(CNIFEdit::EDIT_STYLE_READ_ONLY | CNIFEdit::EDIT_STYLE_MULTILINE |
                           CNIFEdit::EDIT_STYLE_NOTIFY_KEYS);
    m_pStory->SetLayoutValue2(0);
    RECT rcStory;
    m_pStory->GetRect(&rcStory);
    m_pStory->SetWidth(rcStory.right - 12);   // GetRect: right holds the width
    return 0;
}

// 0x588DA0
void CNIFCollectionItemStoryWnd::OnCloseClicked()
{
    SetVisible(0);
}

// 0x588DB0
int CNIFCollectionItemStoryWnd::OnKeyDown(int nKey, int /*nArg2*/, int /*nArg3*/)
{
    if ( nKey != VK_ESCAPE )
        return 0;
    SetVisible(0);
    return 1;
}

// 0x588E80
void CNIFCollectionItemStoryWnd::ShowItem(const SCollectionBookItem* pItem)
{
    if ( !pItem )
        return;
    const SItemRecord* pItemData = g_GlobalDataManager.GetItemData(pItem->dwObjectID);
    m_pName->SetText(g_TextStringManager.GetText(pItemData->strNameStrID)->c_str());
    m_pIcon->SetPrimaryTextureName(pItem->str44, 0, 0);
    m_pStory->SetText(g_TextStringManager.GetText(pItem->str28)->c_str());
}
