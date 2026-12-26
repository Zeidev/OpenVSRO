#include "CNLinkedScroll.h"
#include "CNIFScrollBar.h"

// 0x479510
CNLinkedScroll::CNLinkedScroll()
{
    // mov [this], &vftable ; mov [this+4], 0 ; return this
    m_pLinked = 0;
}

// 0x479520
CNLinkedScroll::~CNLinkedScroll()
{
    // Re-install the vftable only (mov [this], &vftable). No field cleanup, no free.
}

// 0x479530
int CNLinkedScroll::SetLinkedScroll(CNIFScrollBar* pLinked)
{
    CNIFScrollBar* pOld = m_pLinked;
    // Only clear the old target's back-reference when this is an unlink (new target is null).
    if ( pOld && !pLinked )
        pOld->m_pLinkedScroll = 0;
    m_pLinked = pLinked;
    if ( pLinked )
    {
        pLinked->m_pLinkedScroll = this;
        UpdateScrollRange();
        return 0;
    }
    return (int)(INT_PTR)pOld;
}

// 0x479560
void CNLinkedScroll::UpdateScrollRange()
{
    if (!m_pLinked)
        return;
    const int nVisible = GetVisibleExtent();
    const int nContent = GetContentExtent();
    const int nRange = nContent - nVisible;
    m_pLinked->SetRange(0, nRange, m_pLinked->m_nLineStep);   // inlined in the original
    m_pLinked->SetPos(nRange);
}
