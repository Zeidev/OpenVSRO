#include "CIFSlotView.h"
#include "CIFStatic.h"
#include "CGFontTexture.h"                      // SLOT_ALL / STYLE_BOLD
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE942C (registered at 0xD6A500): "CIFSlotView", sizeof 0x3A8, base CIFWnd.
SGWndRuntimeClass g_CIFSlotViewRuntimeClass("CIFSlotView", CIFSlotView::CreateObject, CIFSlotView::DestroyObject,
                                            &g_CIFWndRuntimeClass, sizeof(CIFSlotView), 0);

namespace
{
    const int kHeaderHeight     = 20;
    const int kHeaderTextIndent = 10;
    const int kHeaderBandId     = 0x7FFFFFFF;
    const int kHeaderTextId     = (int)0x8FFFFFFF;
}

// 0x62CFA0
CIFSlotView::CIFSlotView()   // : CIFWnd() (0x654520), m_listSlots (empty)
    : m_pHeader(NULL)
{
    m_bConsumeMouse = 0;
    // m_nColumns is left unset, as in the original (InsertStackedWindow sets it).
}

// 0x62CF10 (scalar deleting 0x62CF80, CTextBoard thunk 0x62CF60)
CIFSlotView::~CIFSlotView()
{
    // m_listSlots (cleared, its head freed), then ~CIFWnd (0x653720) - implicit. The slot windows are
    // children of the view and go with it.
}

// 0x62D020
CIFSlotView* CIFSlotView::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFSlotView));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFSlotView();
}

// 0x62CED0
void CIFSlotView::DestroyObject(CIFSlotView* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFSlotView();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x62CF50)
void* CIFSlotView::GetClassMetadataAddress()
{
    return &g_CIFSlotViewRuntimeClass;
}

// slot 1 (0x62CF70): the dword at record+0x0C (0xEE9438).
INT_PTR CIFSlotView::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFSlotViewRuntimeClass.pParent;
}

// slot 10 (0x62CEF0)
char CIFSlotView::OnCreate(int /*nParam*/)
{
    return 1;
}

// slot 12 (0x62D2E0)
void CIFSlotView::UpdateChildrenAndOrder()
{
    for ( SlotList::iterator it = m_listSlots.begin(); it != m_listSlots.end(); ++it )
        (*it)->CGWndBase::UpdateChildrenAndOrder();
}

// slot 14 (0x62D320)
int CIFSlotView::OnPhaseMiddle()
{
    if ( m_pHeader )
        m_pHeader->CGWndBase::DispatchEnabledPhases();
    for ( SlotList::iterator it = m_listSlots.begin(); it != m_listSlots.end(); ++it )
        (*it)->CGWndBase::DispatchEnabledPhases();
    return 0;   // the original leaves the walk's residue in EAX (unused by the phase dispatcher)
}

// 0x62D090
void CIFSlotView::CreateHeader(const LWString& strText, int nAlign, LString strTexture)
{
    RECT rcView;   // {x, y, cx, cy}
    GetRect(&rcView);
    SetExtentAlias(rcView.right, rcView.bottom + kHeaderHeight);

    const RECT rcBand = { 0, 0, rcView.right, kHeaderHeight };
    m_pHeader = static_cast<CIFStatic*>(CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &rcBand, kHeaderBandId, 0));
    m_pHeader->SetPrimaryTextureName(strTexture, 0, 0);

    const RECT rcText = { rcBand.left + kHeaderTextIndent, rcBand.top, rcBand.right, rcBand.bottom };
    RECT rcUnused;
    GetRect(&rcUnused);   // read again by the original, not used
    CIFStatic* pText = static_cast<CIFStatic*>(CGWnd::CreateWnd(m_pHeader, &g_CIFStaticRuntimeClass, &rcText,
                                                                kHeaderTextId, 0));
    pText->SetText(strText.c_str());
    pText->SetLayoutValue1(nAlign);
    pText->FontTexture().SetMaskSlot(CGFontTexture::SLOT_ALL,
                                     m_pHeader->FontTexture().m_nStyle & ~CGFontTexture::STYLE_BOLD);
}

// 0x62D370
void CIFSlotView::LayoutSlots()
{
    RECT rcView;   // {x, y, cx, cy}
    GetRect(&rcView);
    int y = rcView.top;
    if ( m_pHeader )
    {
        SIZE sizeHeader;
        m_pHeader->GetSize(&sizeHeader);
        y += sizeHeader.cy;
    }

    if ( m_nColumns == 1 )
    {
        for ( SlotList::iterator it = m_listSlots.begin(); it != m_listSlots.end(); ++it )
        {
            (*it)->MoveTo(rcView.left, y);
            SIZE sizeSlot;
            (*it)->GetSize(&sizeSlot);
            y += sizeSlot.cy;
        }
        SetExtentAlias(rcView.right, y - rcView.top);
        return;
    }

    UINT nIndex = 0;
    for ( SlotList::iterator it = m_listSlots.begin(); it != m_listSlots.end(); ++it, ++nIndex )
    {
        SIZE sizeSlot;
        (*it)->GetSize(&sizeSlot);
        (*it)->MoveTo(rcView.left + sizeSlot.cx * (nIndex % m_nColumns),
                      rcView.top + sizeSlot.cy * (nIndex / m_nColumns));
    }
}

// 0x62D5D0
BOOL CIFSlotView::InsertStackedWindow(CIFWnd* pWnd, CIFWnd* pAfter, BOOL bRightAlign)
{
    RECT rcView;   // {x, y, cx, cy}
    GetRect(&rcView);
    m_nColumns = 1;
    pWnd->SetVisible(1);
    SIZE sizeWnd;
    pWnd->GetSize(&sizeWnd);
    const int x = bRightAlign ? rcView.left + rcView.right - sizeWnd.cx : rcView.left;

    if ( !pAfter )
    {
        pWnd->MoveTo(x, rcView.top + rcView.bottom);
        SetExtentAlias(rcView.right, rcView.bottom + sizeWnd.cy);
        m_listSlots.push_back(pWnd);
        return TRUE;
    }

    SlotList::iterator it = m_listSlots.begin();
    while ( it != m_listSlots.end() && *it != pAfter )
        ++it;
    if ( it == m_listSlots.end() )
        return FALSE;

    RECT rcAfter;   // {x, y, cx, cy}
    (*it)->GetRect(&rcAfter);
    pWnd->MoveTo(x, rcAfter.top + rcAfter.bottom);
    ++it;
    m_listSlots.insert(it, pWnd);
    // 0x62D570 (std::for_each with the TranslateSubtree forwarder 0xB90DB0): the windows after the
    // inserted one move down by its height.
    for ( ; it != m_listSlots.end(); ++it )
        (*it)->TranslateSubtree(0, sizeWnd.cy);
    SetExtentAlias(rcView.right, rcView.bottom + sizeWnd.cy);
    return TRUE;
}

// 0x62D800
BOOL CIFSlotView::AddSlot(CIFWnd* pWnd, INT_PTR /*nUnused*/)
{
    if ( !pWnd )
        return FALSE;
    RECT rcView;   // {x, y, cx, cy}
    GetRect(&rcView);
    const UINT nCount = (UINT)m_listSlots.size();
    SIZE sizeWnd;
    pWnd->GetSize(&sizeWnd);
    int y = sizeWnd.cy * (int)(nCount / m_nColumns);
    if ( m_pHeader )
    {
        SIZE sizeHeader;
        m_pHeader->GetSize(&sizeHeader);
        y += sizeHeader.cy;
    }
    pWnd->MoveTo(rcView.left + sizeWnd.cx * (int)(nCount % m_nColumns), y + rcView.top);
    SetExtentAlias(rcView.right, y + sizeWnd.cy);
    m_listSlots.push_back(pWnd);
    return TRUE;
}

// 0x62DA60
void CIFSlotView::RemoveSlot(CIFWnd* pWnd)
{
    for ( SlotList::iterator it = m_listSlots.begin(); it != m_listSlots.end(); ++it )
    {
        if ( *it == pWnd )
        {
            pWnd->SetVisible(0);
            m_listSlots.erase(it);
            break;
        }
    }
    LayoutSlots();
}
