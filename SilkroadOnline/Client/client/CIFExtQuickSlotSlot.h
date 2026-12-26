#pragma once

#include <stddef.h>           // offsetof
#include "CIFWnd.h"

class CIFSlotWithHelp;

// CIFExtQuickSlotSlot (RTTI .?AVCIFExtQuickSlotSlot@@): one cell (control ids 100..109) of the
// extended quick-slot bar CIFExtQuickSlot. It owns nothing: it stands in for one of the under menu
// bar's quick slots 41..50 (hidden there) and forwards its drawing, hover, drag, drop and right click to
// that slot, found again by its window id. sizeof 0x370 (the factory CreateObject 0x65FCE0 allocates
// 880 bytes). Runtime-class record 0xEE9A68 (registered at 0xD6BB20, deleter 0x65FA30), base CIFWnd.
//
// Primary vtable 0xDA07EC (CIFWnd's 49 slots); overrides:
//   0 0x65FAC0 GetClassMetadataAddress   1 0x65FCD0 GetClassMetadataValue   2 0x65FD50 ~CIFExtQuickSlotSlot
//   10 0x65FAF0 OnCreate   13 0x65FB00 DispatchEnabledPhases   19 0x65FB90 OnWndMessage
//   25 0x65FBF0 OnDragBegin   28 0x65FB50 DefaultReject   32 0x65FC10 StubReturnZero32 (button press)
//   33 0x65FC20 StubReturnZero33 (right button press)
// Secondary (CTextBoard): only the dtor thunk 0x65FCC0.
class CIFExtQuickSlotSlot : public CIFWnd
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x65FAC0): the CIFExtQuickSlotSlot runtime-class record (0xEE9A68).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x65FCD0): the record's +0x0C dword (0xEE9A74, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x65FAD0 (scalar deleting 0x65FD50 frees through MemCacheFree).
    virtual ~CIFExtQuickSlotSlot();
    // slot 10 (0x65FAF0): nothing to build. AL=1.
    virtual char OnCreate(int nParam);
    // slot 13 (0x65FB00): draw the linked slot at this cell's position.
    virtual int DispatchEnabledPhases();
    // slot 19 (0x65FB90): hand the notification to the linked slot; on hover enter (0x4009) the helper
    // bubble is placed next to this cell.
    virtual void OnWndMessage(const MSG* pMsg);
    // slot 25 (0x65FBF0): the linked slot becomes the drag window. AL=1.
    virtual char OnDragBegin(INT_PTR nParam);
    // slot 28 (0x65FB50): a drop on this cell is the linked slot's (CGWnd's reject without one).
    virtual char DefaultReject(CGWnd* pSource, INT_PTR arg2, int nDepth);
    // slot 32 (0x65FC10): the button press: take the mouse capture. 1.
    virtual int StubReturnZero32(int arg1, int arg2, int arg3);
    // slot 33 (0x65FC20): the right button press with the capture: release it and right-click the
    // linked slot (not a slot of kind 39). 1.
    virtual int StubReturnZero33(int arg1, int arg2, int arg3);

public:
    // 0x65FA50
    CIFExtQuickSlotSlot();

    // 0x65FCE0: factory create entry of the runtime-class record: MemCacheAlloc(0x370) + ctor; NULL
    // when the allocation fails.
    static CIFExtQuickSlotSlot* CreateObject();
    // 0x65FA30: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFExtQuickSlotSlot* pObject);

    // 0x65FC70: stand in for pSlot (hidden on the under menu bar); NULL unlinks.
    void SetLinkedSlot(CGWnd* pSlot);
    // 0x65FCB0: the linked slot (NULL when unlinked or gone).
    CIFSlotWithHelp* GetLinkedSlot();

public:
    DWORD   m_dwLinkedSlotId;   // +0x36C window id of the linked under-menu-bar slot (0: none)

private:
    CIFExtQuickSlotSlot(const CIFExtQuickSlotSlot&);            // not defined
    CIFExtQuickSlotSlot& operator=(const CIFExtQuickSlotSlot&); // not defined
};

C_ASSERT(sizeof(CIFExtQuickSlotSlot) == 0x370);
C_ASSERT(offsetof(CIFExtQuickSlotSlot, m_dwLinkedSlotId) == 0x36C);

// 0x00EE9A68: the CIFExtQuickSlotSlot runtime-class record (defined in CIFExtQuickSlotSlot.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFExtQuickSlotSlotRuntimeClass;
