#include "CIFWndResizer.h"
#include "CControler.h"                         // g_pControler (the mouse position)
#include "CGame.h"                              // DrawScreenLine
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0xEE7BC8 (registered at 0xD660A0): "CIFWndResizer", sizeof 0x38C, base CIFWnd.
SGWndRuntimeClass g_CIFWndResizerRuntimeClass("CIFWndResizer", CIFWndResizer::CreateObject, CIFWndResizer::DestroyObject,
                                   &g_CIFWndRuntimeClass, sizeof(CIFWndResizer), 0);

namespace
{
    const DWORD OUTLINE_COLOR = 0xFFFFFFFF;
    const float OUTLINE_Z     = 1.0f;
}

// 0x56A600
CIFWndResizer::CIFWndResizer()   // : CIFWnd() (0x654520)
{
    SetResizeBounds(-1, -1, -1, -1);
}

// 0x56A410: ~CIFWnd (0x653720).
CIFWndResizer::~CIFWndResizer()
{
}

// 0x56A8D0
CIFWndResizer* CIFWndResizer::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFWndResizer));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFWndResizer();
}

// 0x56A3F0
void CIFWndResizer::DestroyObject(CIFWndResizer* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFWndResizer();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x56A430)
void* CIFWndResizer::GetClassMetadataAddress()
{
    return &g_CIFWndResizerRuntimeClass;
}

// slot 1 (0x56A5F0): the dword at record+0x0C.
INT_PTR CIFWndResizer::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFWndResizerRuntimeClass.pParent;
}

// slot 13 (0x56A770)
int CIFWndResizer::DispatchEnabledPhases()
{
    CIFWnd::DispatchEnabledPhases();
    if ( !IsCapture() )
        return 0;   // the original returns IsCapture's residue
    RECT rcParent;   // {x, y, cx, cy}
    GetParent()->GetRect(&rcParent);
    int nWidth  = g_pControler->m_nMouseX - rcParent.left;
    int nHeight = g_pControler->m_nMouseY - rcParent.top;
    SIZE size;
    GetSize(&size);
    if ( nWidth <= size.cx )
        nWidth = size.cx;
    if ( nHeight <= size.cy )
        nHeight = size.cy;
    nWidth  += m_nRightOffset;
    nHeight += m_nBottomOffset;
    ClampSize(&nWidth, &nHeight);
    const int x = rcParent.left;
    const int y = rcParent.top;
    DrawScreenLine(x, y, x + nWidth, y, OUTLINE_COLOR, OUTLINE_Z);
    DrawScreenLine(x + nWidth, y, x + nWidth, y + nHeight, OUTLINE_COLOR, OUTLINE_Z);
    DrawScreenLine(x + nWidth, y + nHeight, x, y + nHeight, OUTLINE_COLOR, OUTLINE_Z);
    DrawScreenLine(x, y + nHeight, x, y, OUTLINE_COLOR, OUTLINE_Z);
    return 0;
}

// slot 29 (0x56A690)
int CIFWndResizer::StubReturnZero29(int /*nFlags*/, int x, int y)
{
    SIZE sizeParent;
    GetParent()->GetSize(&sizeParent);
    int nWidth  = sizeParent.cx + (x - m_nGrabX);
    int nHeight = sizeParent.cy + (y - m_nGrabY);
    SIZE size;
    GetSize(&size);
    if ( nWidth <= size.cx )
        nWidth = size.cx;
    if ( nHeight <= size.cy )
        nHeight = size.cy;
    nWidth  += m_nRightOffset;
    nHeight += m_nBottomOffset;
    ClampSize(&nWidth, &nHeight);
    GetParent()->SetExtent(nWidth, nHeight);
    ReleaseCapture();
    return 1;
}

// slot 30 (0x56A440)
int CIFWndResizer::StubReturnZero30(int /*nFlags*/, int x, int y)
{
    RECT rcParent;   // {x, y, cx, cy}
    GetParent()->GetRect(&rcParent);
    m_nGrabX = x;
    m_nGrabY = y;
    m_nRightOffset  = rcParent.left + rcParent.right - m_nGrabX;
    m_nBottomOffset = rcParent.top + rcParent.bottom - y;
    SetCapture();
    return 1;
}

// 0x56A4B0
void CIFWndResizer::SetResizeBounds(int nMinWidth, int nMinHeight, int nMaxWidth, int nMaxHeight)
{
    m_nMinHeight = nMinHeight;
    m_nMinWidth  = nMinWidth;
    m_nMaxWidth  = nMaxWidth;
    m_nMaxHeight = nMaxHeight;
    SIZE size;
    GetSize(&size);
    if ( m_nMinWidth <= size.cx )
        m_nMinWidth = size.cx;
    if ( m_nMinHeight <= size.cy )
        m_nMinHeight = size.cy;
    if ( m_nMaxWidth >= 0 && m_nMinWidth > m_nMaxWidth )
        m_nMaxWidth = m_nMinWidth;
    if ( m_nMaxHeight >= 0 && m_nMinHeight > m_nMaxHeight )
        m_nMaxHeight = m_nMinHeight;
}

// 0x56A580
void CIFWndResizer::ClampSize(int* pWidth, int* pHeight)
{
    if ( *pWidth < m_nMinWidth )
        *pWidth = m_nMinWidth;
    if ( *pHeight < m_nMinHeight )
        *pHeight = m_nMinHeight;
    if ( m_nMaxWidth >= 0 && *pWidth > m_nMaxWidth )
        *pWidth = m_nMaxWidth;
    if ( m_nMaxHeight >= 0 && *pHeight > m_nMaxHeight )
        *pHeight = m_nMaxHeight;
}
