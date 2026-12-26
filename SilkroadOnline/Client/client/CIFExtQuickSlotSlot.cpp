#include "CIFExtQuickSlotSlot.h"
#include "CIFSlotWithHelp.h"
#include "CGInterface.h"                        // g_pCGInterface (the helper bubble)
#include "CIFHelperBubbleWindow.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE9A68 (registered at 0xD6BB20): "CIFExtQuickSlotSlot", sizeof 0x370, base CIFWnd.
SGWndRuntimeClass g_CIFExtQuickSlotSlotRuntimeClass("CIFExtQuickSlotSlot", CIFExtQuickSlotSlot::CreateObject,
                                                    CIFExtQuickSlotSlot::DestroyObject, &g_CIFWndRuntimeClass,
                                                    sizeof(CIFExtQuickSlotSlot), 0);

namespace
{
    const UINT  WM_IF_HOVER_ENTER = 0x4009;   // the hover-enter notification of OnWndMessage
    const DWORD SLOT_KIND_39      = 39;       // a slot kind the right click skips
}

// 0x65FA50
CIFExtQuickSlotSlot::CIFExtQuickSlotSlot()   // : CIFWnd() (0x654520)
{
    m_dwLinkedSlotId = 0;
    SetFlag64(1);
}

// 0x65FAD0 (scalar deleting 0x65FD50)
CIFExtQuickSlotSlot::~CIFExtQuickSlotSlot()
{
    // ~CIFWnd (0x653720) - implicit.
}

// 0x65FCE0
CIFExtQuickSlotSlot* CIFExtQuickSlotSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFExtQuickSlotSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFExtQuickSlotSlot();
}

// 0x65FA30
void CIFExtQuickSlotSlot::DestroyObject(CIFExtQuickSlotSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFExtQuickSlotSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x65FAC0)
void* CIFExtQuickSlotSlot::GetClassMetadataAddress()
{
    return &g_CIFExtQuickSlotSlotRuntimeClass;
}

// slot 1 (0x65FCD0): the dword at record+0x0C (0xEE9A74).
INT_PTR CIFExtQuickSlotSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFExtQuickSlotSlotRuntimeClass.pParent;
}

// slot 10 (0x65FAF0)
char CIFExtQuickSlotSlot::OnCreate(int /*nParam*/)
{
    return 1;
}

// slot 13 (0x65FB00)
int CIFExtQuickSlotSlot::DispatchEnabledPhases()
{
    CGWnd* pLinked = CGWnd::GetWindowById(m_dwLinkedSlotId);
    if ( !pLinked )
        return 0;
    POINT pt;
    GetPosition(&pt);
    return pLinked->RedrawAtReferenceOffset(pt.x, pt.y);
}

// slot 28 (0x65FB50)
char CIFExtQuickSlotSlot::DefaultReject(CGWnd* pSource, INT_PTR arg2, int nDepth)
{
    CGWnd* pLinked = CGWnd::GetWindowById(m_dwLinkedSlotId);
    if ( pLinked )
        return pLinked->DefaultReject(pSource, arg2, nDepth);
    return CGWnd::DefaultReject(pSource, arg2, nDepth);
}

// slot 19 (0x65FB90)
void CIFExtQuickSlotSlot::OnWndMessage(const MSG* pMsg)
{
    if ( CGWnd* pLinked = CGWnd::GetWindowById(m_dwLinkedSlotId) )
        pLinked->OnWndMessage(pMsg);
    if ( pMsg->message == WM_IF_HOVER_ENTER )
    {
        RECT rc;
        GetRect(&rc);
        g_pCGInterface->GetHelperBubble()->PositionNear(&rc, 0);
    }
}

// slot 25 (0x65FBF0)
char CIFExtQuickSlotSlot::OnDragBegin(INT_PTR /*nParam*/)
{
    CGWnd::SetDragWindow(CGWnd::GetWindowById(m_dwLinkedSlotId));
    return 1;
}

// slot 32 (0x65FC10)
int CIFExtQuickSlotSlot::StubReturnZero32(int /*arg1*/, int /*arg2*/, int /*arg3*/)
{
    SetCapture();
    return 1;
}

// slot 33 (0x65FC20)
int CIFExtQuickSlotSlot::StubReturnZero33(int /*arg1*/, int /*arg2*/, int /*arg3*/)
{
    if ( IsCapture() )
    {
        ReleaseCapture();
        CIFSlotWithHelp* pLinked = GetLinkedSlot();
        if ( pLinked && pLinked->GetSlotKind() != SLOT_KIND_39 )
            pLinked->OnRightClick();
    }
    return 1;
}

// 0x65FC70
void CIFExtQuickSlotSlot::SetLinkedSlot(CGWnd* pSlot)
{
    if ( pSlot )
    {
        m_dwLinkedSlotId = pSlot->GetWindowId();
        pSlot->SetVisible(0);
    }
    else
    {
        m_dwLinkedSlotId = 0;
    }
}

// 0x65FCB0
CIFSlotWithHelp* CIFExtQuickSlotSlot::GetLinkedSlot()
{
    return static_cast<CIFSlotWithHelp*>(CGWnd::GetWindowById(m_dwLinkedSlotId));
}
