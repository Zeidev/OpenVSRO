#include "CIFPopupWnd.h"
#include "CIFSlotWithHelp.h"
#include "CGame.h"                              // GetCurrentDisplayConfig
#include "SDisplayConfig.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE79C8 (registered at 0xD65BB0): "CIFPopupWnd", sizeof 0x388, base CIFWnd.
SGWndRuntimeClass g_CIFPopupWndRuntimeClass("CIFPopupWnd", CIFPopupWnd::CreateObject,
                                            CIFPopupWnd::DestroyObject, &g_CIFWndRuntimeClass,
                                            sizeof(CIFPopupWnd), 0);

// 0x55DE30
CIFPopupWnd::CIFPopupWnd()   // : CIFWnd() (0x654520)
    : m_nNextControlId(FIRST_ENTRY_ID)
    , m_pAnchor(NULL)
{
    // The entry class pointer is left to the owner.
}

// 0x55DC50 (scalar deleting 0x55DCE0): the entry vector's buffer, then ~CIFWnd (0x653720).
CIFPopupWnd::~CIFPopupWnd()
{
}

// 0x55DF70
CIFPopupWnd* CIFPopupWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFPopupWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFPopupWnd();
}

// 0x55DBB0
void CIFPopupWnd::DestroyObject(CIFPopupWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFPopupWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x55DCB0)
void* CIFPopupWnd::GetClassMetadataAddress()
{
    return &g_CIFPopupWndRuntimeClass;
}

// slot 1 (0x55DCD0): the dword at record+0x0C (0xEE79D4).
INT_PTR CIFPopupWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFPopupWndRuntimeClass.pParent;
}

// 0x55DFE0
CGWnd* CIFPopupWnd::CreatePopupEntry(const RECT* pRect)
{
    const int nControlId = m_nNextControlId++;
    CGWnd* pEntry = CGWnd::CreateWnd(this, *m_ppEntryClass, pRect, nControlId, 0);
    if ( pEntry )
        m_vecEntries.push_back(pEntry);
    return pEntry;
}

// 0x6764E0
void CIFPopupWnd::ClearPopupEntries()
{
    for ( EntryVector::iterator it = m_vecEntries.begin(); it != m_vecEntries.end(); ++it )
        CGWnd::ScheduleWindowDelete(*it);
    m_vecEntries.clear();
    m_nNextControlId = FIRST_ENTRY_ID;
}

// 0x55DEA0
void CIFPopupWnd::StackPopupChildren()
{
    POINT pt;
    GetPosition(&pt);
    int nWidth = 0;
    int nHeight = 0;
    for ( EntryVector::iterator it = m_vecEntries.begin(); it != m_vecEntries.end(); ++it )
    {
        SIZE sizeEntry;
        (*it)->GetSize(&sizeEntry);
        static_cast<CIFWnd*>(*it)->MoveToAlias(pt.x, pt.y);
        pt.y += sizeEntry.cy;
        if ( nWidth <= sizeEntry.cx )
            nWidth = sizeEntry.cx;
        nHeight += sizeEntry.cy;
    }
    SetExtent(nWidth, nHeight);
}

// 0x55DBD0
void CIFPopupWnd::PlacePopupWithinFrame()
{
    RECT rcAnchor;   // {x, y, cx, cy}
    m_pAnchor->GetRect(&rcAnchor);
    const int nScreenWidth = GetCurrentDisplayConfig()->nScreenWidth;
    // (The original takes the screen width as the vertical limit as well.)
    const int nScreenBottom = GetCurrentDisplayConfig()->nScreenHeight;
    SIZE size;
    GetSize(&size);
    int x;
    if ( size.cx + rcAnchor.right + rcAnchor.left <= nScreenWidth )
        x = rcAnchor.left + rcAnchor.right;
    else
        x = rcAnchor.left - size.cx;
    int y;
    if ( size.cy + rcAnchor.top <= nScreenBottom )
        y = rcAnchor.top;
    else
        y = nScreenBottom - size.cy;
    MoveToAlias(x, y);
}

// 0x55DF50
void CIFPopupWnd::SetPopupAnchor(CIFSlotWithHelp* pAnchor)
{
    m_pAnchor = pAnchor;
    StackPopupChildren();
    PlacePopupWithinFrame();
}
