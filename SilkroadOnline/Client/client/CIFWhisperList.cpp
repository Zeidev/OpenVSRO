#include "CIFWhisperList.h"
#include "CIFChatViewer.h"
#include "CIFTextBox.h"
#include "CIFVerticalScroll.h"
#include "SIFListItem.h"
#include "CGFontTexture.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC2A8 (registered at 0xD71EE0): "CIFWhisperList", sizeof 0x374, base CIFWnd.
SGWndRuntimeClass g_CIFWhisperListRuntimeClass("CIFWhisperList", CIFWhisperList::CreateObject,
                                               CIFWhisperList::DestroyObject, &g_CIFWndRuntimeClass,
                                               sizeof(CIFWhisperList), 0);

// 0xDC85C8: the CIFWhisperList message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFWhisperList, CIFWnd)
    MSGMAP_ENTRY(0x2, 0x806D, 11, 11, MSGSIG_V_MESSAGE_HWND, CIFWhisperList::OnContactClicked)   // 0x7BCB70
    MSGMAP_ENTRY(0x2, 0x1, 12, 12, MSGSIG_V_MESSAGE_HWND, CIFWhisperList::OnListScrollChanged)   // 0x7BC7F0
END_MSGMAP()

namespace
{
    const char* const s_szLayout       = "resinfo\\ifwhisperlist.txt";
    const int         ROW_MARGIN_X     = 6;
    const int         ROW_MARGIN_Y     = 3;
    const int         ROW_HEIGHT       = 18;
    const DWORD       HOVER_RECT_COLOR = 0x66FF8400;
}

// 0x7BC790
CIFWhisperList::CIFWhisperList()   // : CIFWnd() (0x654520)
    : m_pScrollBar(NULL)
    , m_pList(NULL)
{
}

// 0x7BC7D0 (scalar deleting 0x7BC8F0): ~CIFWnd (0x653720).
CIFWhisperList::~CIFWhisperList()
{
}

// 0x7BC880
CIFWhisperList* CIFWhisperList::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFWhisperList));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFWhisperList();
}

// 0x7BC760
void CIFWhisperList::DestroyObject(CIFWhisperList* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFWhisperList();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7BC7C0)
void* CIFWhisperList::GetClassMetadataAddress()
{
    return &g_CIFWhisperListRuntimeClass;
}

// slot 1 (0x7BC870): the dword at record+0x0C (0xEEC2B4).
INT_PTR CIFWhisperList::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFWhisperListRuntimeClass.pParent;
}

// slot 3 (0x7BC780)
void* CIFWhisperList::GetSharedDispatchMetadata()
{
    return &g_CIFWhisperListMessageMap;
}

// slot 10 (0x7BCC30)
char CIFWhisperList::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);

    m_pScrollBar = static_cast<CIFVerticalScroll*>(m_resource.FindValueByKey(CONTROL_SCROLL_BAR, true));
    RECT rcBar;
    m_pScrollBar->GetClientAreaRect(&rcBar);
    m_pScrollBar->Initialize((short)rcBar.bottom, 0, 0, 0);

    m_pList = static_cast<CIFTextBox*>(m_resource.FindValueByKey(CONTROL_LIST, true));
    m_pList->SetRowMargins(ROW_MARGIN_X, ROW_MARGIN_Y);
    m_pList->SetRowHeight(ROW_HEIGHT);
    m_pList->m_nMaxItems = MAX_CONTACTS;
    m_pList->m_nMaxVisibleRows = VISIBLE_ROWS;
    m_pList->SetShowHoverRect(1);
    m_pList->SetHoverRectColor(HOVER_RECT_COLOR);
    m_pList->SetTrackHover(1);
    m_pList->SetFullRowHitTest(1);
    m_pList->SetFullRowHeightRect(1);
    return 1;
}

// slot 36 (0x7BC820)
int CIFWhisperList::OnMouseWheel(int /*nKeys*/, int nDelta, int /*x*/, int /*y*/)
{
    const short nWheel = (short)nDelta;
    if ( nWheel > 0 )
        m_pScrollBar->ScrollBackward(0);
    else if ( nWheel < 0 )
        m_pScrollBar->ScrollBy(0);
    return 1;
}

// 0x7BC910
void CIFWhisperList::AddWhisperContact(const LWString* pName)
{
    const int nCount = m_pList->GetContentExtent();
    for ( int i = 0; i < nCount; ++i )
    {
        LWString strContact;
        m_pList->GetItemText(i, &strContact);
        if ( strContact == *pName )
            return;
    }

    if ( m_pList->GetContentExtent() >= MAX_CONTACTS )
        m_pList->DeleteItem(0);
    m_pList->AddTextW(*pName, 0, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0, 1);

    RECT rcBar;
    m_pScrollBar->GetClientAreaRect(&rcBar);
    const int nRows = m_pList->GetContentExtent();
    if ( nRows <= VISIBLE_ROWS )
    {
        m_pScrollBar->Initialize((short)rcBar.bottom, 0, 0, 0);
    }
    else
    {
        m_pScrollBar->Initialize((short)rcBar.bottom, 0, nRows - VISIBLE_ROWS, 1);
        m_pScrollBar->SetPos(m_pScrollBar->m_nMax);     // 0x659130 (inline)
    }
    m_pList->OnScrollPos(nRows - VISIBLE_ROWS);
}

// 0x7BC7F0
void CIFWhisperList::OnListScrollChanged(const int* pInfo, const void* /*pArgument*/)
{
    enum { POS_INFO_POSITION = 3 };
    if ( m_pList )
        m_pList->OnScrollPos(pInfo[POS_INFO_POSITION]);
}

// 0x7BCB70
void CIFWhisperList::OnContactClicked(const int* /*pInfo*/, const void* /*pArgument*/)
{
    LWString strName;
    m_pList->GetSelectedItem()->pFont->GetText(&strName);
    static_cast<CIFChatViewer*>(GetParent())->SetWhisperPrefix(&strName);
    static_cast<CIFChatViewer*>(GetParent())->FocusInput();
}
