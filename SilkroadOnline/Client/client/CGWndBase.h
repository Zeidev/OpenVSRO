#pragma once

#include <windows.h>          // MSG
#include <stddef.h>   // offsetof
#include "BSLib/PoolStl.h"   // LList / LVector : the client's pooled std containers
#include "CObjChild.h"

class CGWnd;

// CGWndBase (RTTI .?AVCGWndBase@@, primary vftable 0xE08DB4, 24 slots, sizeof 0x84 -- the factory
// CreateObject 0xB8FDB0 allocates 132 bytes, the same size as CGWnd's factory 0xB9E620: CGWnd adds
// no storage). Direct base CObjChild at +0 (nonvirtual); base chain CGWndBase(+0) -> CObjChild(+0) ->
// CObj(+0). The window base: the window id and parent link, the control id, geometry (position/
// extent/hit-test adjust), anchoring, visible/enabled gates, an owned pooled child list at +0x78
// (draw order = list order, the tail is drawn last = topmost), the z-order reorder request, and the
// optional top-level list link used by process windows.
//
// Several slots are TREE WALKERS whose base body re-dispatches the same slot virtually on `this`
// (the per-window hook a derived class overrides) and then recurses NON-virtually into the children:
// UpdateChildrenAndOrder (12), DispatchEnabledPhases (13), DispatchInputTree (17). On a bare
// CGWndBase the virtual self-call of slots 12 and 17 recurses forever (original hazard); every live
// window is a CGWnd-derived class that overrides the hook slot. Slot 13 has a guard (s_pDrawnWnd).
//
// Vtable slots 0..23 in declaration order. Slots 3..6 stay inherited CObjChild bodies and are NOT
// redeclared here. The geometry/anchoring helpers are non-virtual. The base calls CGWnd's slot 37
// (OnGeometryChanged) and several CGWnd helpers on `this`; every live CGWndBase is a CGWnd.
class CGWndBase : public CObjChild
{
public:
    // slot 0 (0xB8FD90): return the CGWndBase runtime-class record (0x0110F630).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0xB8FDA0): return the record's +0x0C dword (0x0110F63C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: nondeleting dtor 0xB912C0; scalar deleting thunk 0xB91D30 is compiler-emitted. The
    // original thunk frees this via MemCacheFree (0xB96130) when its flags bit 0 is set.
    virtual ~CGWndBase();

    // slot 7 (0xB90A80): append a child window at the back of the owned list (no lock). The int
    // result is the original's incidental count-adjust residue.
    virtual int AppendChildReference(CGWndBase* pChild);
    // slot 8 (0xB90AC0): push a child window at the front of the owned list (no lock). The pointer
    // result is the original's incidental node back-link; the stored value's address stands in.
    virtual void* PrependChildReference(CGWndBase* pChild);
    // slot 9 (0xB913D0): under the write guard, remove the first child entry equal to pChild.
    // Duplicates past the first remain. CGWnd::DestroyWnd unlinks a window from its parent with it.
    virtual void RemoveChildReference(CGWndBase* pChild);
    // slot 10 (0xB8F1F0): creation hook, called by CGWnd::CreateWnd with 0 for every non-process
    // window. Default: accept (AL=1).
    virtual char OnCreate(int nParam);
    // slot 11 (0xB8F200): destruction hook, called by CGWnd::DestroyWnd after the children are gone
    // and before the window is unlinked. Default: AL=1.
    virtual char OnDestroy();
    // slot 12 (0xB92070): per-frame update + z-order apply walker (see the class note). Re-dispatches
    // slot 12 on this, applies the pending child reorder requests, then recurses into children.
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0xB8F210): if the visible (+0x61) and phase (+0x63) gates are both set, dispatch phase
    // slots 13/14/15 virtually. On a bare CGWndBase this recurses through itself (original hazard).
    virtual int DispatchEnabledPhases();
    // slot 14 (0xB8F240, raw byte C3): no-op phase hook; EAX untouched.
    virtual int OnPhaseMiddle();
    // slot 15 (0xB8F250, raw byte C3): no-op phase hook; EAX untouched.
    virtual int OnPhaseLast();
    // slot 16 (0xB8F260): tail-forward to DispatchEnabledPhases.
    virtual int DispatchEnabledPhasesAlias();
    // slot 17 (0xB91440): input routing walker. The message is a Win32 MSG (28 bytes; +0x04 message,
    // +0x08 wParam, +0x14/+0x18 the cursor point). Top-level windows first (reverse), then children
    // (reverse = topmost first), then this window: key messages bubble as commands, mouse messages
    // hit-test and go to slot 36 (wheel) or back to slot 17 (the per-window input hook).
    virtual char DispatchInputTree(MSG* pMsg);
    // slot 18 (0xB8F380): constant false hook (one argument). ECX unused; AL=0. The argument is a
    // Win32 message (CIFWnd's override 0x6523D0 filters mouse/key messages through it).
    virtual char RejectMessageArgument(const MSG* pMsg);
    // slot 19 (0xB8F3C0, raw bytes C2 04 00 = `ret 4`): window-message notification hook. CGWnd::
    // SetHoverWindow sends 0x4009 (hover enter) / 0x400A (hover leave) through it. Default: no-op,
    // EAX untouched.
    virtual void OnWndMessage(const MSG* pMsg);
    // slot 20 (0xB90C00): request a move to the TAIL of the parent's child list (= topmost); applied by
    // the parent's next UpdateChildrenAndOrder. See RequestTailReorderAlternate for the shared body.
    virtual char RequestTailReorder();
    // slot 21 (0xB91B00): tail-forward to SetExtent, a direct jump to the CGWndBase body (not a
    // virtual call: CIFWnd overrides slot 22 to forward to slot 21) - shared by the CGWnd vtable.
    virtual int SetExtentAlias(int cx, int cy);
    // slot 22 (0xB91A40): resize, re-anchor the anchored children, post WM_SIZE (packed extent) to
    // this window, then CGWnd slot 37. Shared by the CGWnd vtable.
    virtual int SetExtent(int cx, int cy);
    // slot 23 (0xB8F500): store the visible byte at +0x61; on hide release the mouse capture; always
    // send command 0x4004 (show changed, zero-extended byte, 0).
    virtual int SetVisible(unsigned char bVisible);

public:
    // 0xB8FCD0: install the vptr and initialize the documented fields. The gate bytes +0x60..+0x64,
    // reorder rank +0x29 and anchor offsets +0x72/+0x74 are left uninitialized exactly as the original
    // (CGWnd's constructor sets the gates).
    CGWndBase();

    // 0xB8FDB0: factory create entry of the runtime-class record: MemCacheAlloc(0x84) + ctor; NULL
    // when the allocation fails.
    static CGWndBase* CreateObject();
    // 0xB8F850: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CGWndBase* pObject);

    // 0xB8F270: logical read/write list guard. Bit 1 asserts no writer and increments the read count
    // (+0x20); bit 2 asserts no writer then (if any reader) asserts no reader, and increments the write
    // count (+0x24). Counters are unsynchronized; a combined bit-3 request self-asserts.
    void LockChildList(char byMask);
    // 0xB8F300: release guard. Bit 1 asserts a positive read count then decrements it; bit 2 the write
    // count. If the assert dialog continues at zero the decrement wraps to -1 (no guard).
    void UnlockChildList(char byMask);
    // 0xB8F440: copy the four-int hit-test adjust {left, top, right, bottom} into +0x50..+0x5C;
    // returns the source bottom value.
    int SetHitAdjust(const int* pAdjust);

    // 0xB90B00: the first alive child whose control id (+0x34) is nControlId, under the read guard;
    // NULL when none.
    CGWnd* GetChildById(int nControlId);
    // 0xB90B70: the highest reorder rank (+0x29) among alive children with a pending reorder request
    // (+0x28 != 0), under the read guard; 0 when none.
    unsigned char GetMaxPendingReorderRank();
    // 0xB90BD0: shared body with slot 20. Query the parent's max pending rank; if no pending request
    // or the rank changed, store rank+1 at +0x29; set kind 1 (tail). Byte increment wraps at 255.
    char RequestTailReorderAlternate();
    // 0xB90C30: as RequestTailReorder, but kind 2: move to the HEAD of the parent's child list
    // (= bottom-most).
    char RequestHeadReorder();

    // 0xB90C60: shift this window's position by (dx,dy) under the read guard, recurse into alive
    // non-top-level children, send command 0x4006, then CGWnd slot 37. EAX = that slot's result.
    int TranslateSubtree(int dx, int dy);
    // 0xB90CF0: move this window to (newX,newY); translate each alive non-top-level child by the
    // delta, then CGWnd slot 37. EAX = that slot's result.
    int SetPosition(int newX, int newY);
    // 0xB90E30: if anchored (+0x70) and parented, compute the anchored position from the PARENT's
    // rect, this window's position/size and the anchor mode's two nibbles; SetPosition if it changed.
    void ApplyAnchoring();
    // 0xB91B20: store the packed anchor mode (byHi<<8 | byLo) at +0x70, offsets at +0x72/+0x74, then
    // ApplyAnchoring. `ret 10h`.
    void SetAnchoring(unsigned char byModeHi, short nOffsetX, unsigned char byModeLo, short nOffsetY);

    // 0xB91750: send command (nCode, wParam, lParam) to every alive descendant (children in reverse
    // order, depth first) and then to this window. Always 1.
    char BroadcastMessage(int nCode, int wParam, int lParam);
    // 0xB917F0: if visible, recurse into the alive children (reverse order), then append this window
    // to *pOut (when given) if (x,y) hits it. Returns whether this window was hit.
    char CollectWindowsAtPoint(int x, int y, LList<CGWndBase*>::Type* pOut);
    // 0xB918E0: clear *pOut, then CollectWindowsAtPoint.
    char FindWindowsAtPoint(int x, int y, LList<CGWndBase*>::Type* pOut);
    // 0xB91910: the topmost visible window under (x,y): the top-level windows first (reverse), then the
    // alive visible children (reverse), then this window; NULL when nothing is hit.
    CGWndBase* FindTopWindowAtPoint(int x, int y);
    // 0xB91E50: replace *pOut with the control ids (+0x34) of the alive children; returns the count.
    int CollectChildControlIds(LVector<int>::Type* pOut);
    // 0xB91F10: replace *pOut with the window ids (+0x2C) of the alive children; returns the count.
    int CollectChildWindowIds(LVector<DWORD>::Type* pOut);

public:
    // 0x0110F618: process-global list of the top-level windows (popups registered by
    // CGWnd::AddToTopLevelList). Process windows (CProcess-derived) point m_pTopLevelWindows at it, so
    // their input routing and draw pass visit these windows first. ~CGWndBase unlinks a top-level
    // window from it.
    static LList<CGWndBase*>::Type s_topLevelWindows;
    // 0x0110F610: when set, every child's input result counts as handled and the own slot-17 hook is
    // skipped (input swallowed by a modal state).
    static int s_nInputConsumed;
    // 0x0110F614: one-shot "skip" flag: a child dispatch that sees it set clears it and continues
    // routing instead of stopping on a handled result.
    static int s_nInputSkipOnce;
    // Not in the original (fix): the window whose own picture (slot 13) a tree walker is asking for.
    // The base slot 13 returns at once when it is entered for that window: it has no picture.
    static CGWndBase* s_pDrawnWnd;

public:
    int           m_nListLockRead;       // +0x20  (original name m_lnListLockRead, from the asserts)
    int           m_nListLockWrite;      // +0x24  (m_lnListLockWrite)
    unsigned char m_byReorderKind;       // +0x28  0 none, 1 move to tail (top), 2 move to head (bottom)
    unsigned char m_byReorderRank;       // +0x29  request order key (not initialized by the ctor)
    unsigned short m_wPad2A;             // +0x2A  (no proven access)
    DWORD         m_hgWnd;               // +0x2C  window id (key in CGWnd::s_windowMap; 0 = destroyed)
    CGWnd*        m_pParent;             // +0x30
    int           m_nControlId;          // +0x34  id among the siblings (GetChildById)
    int           m_nActive;             // +0x38  alive flag: 1, 0 once scheduled for deletion
    unsigned char m_byTopLevel;          // +0x3C  top-level window (skipped by the child walks)
    unsigned char m_by3D[3];             // +0x3D  (no proven access)
    int           m_nPosX;               // +0x40  screen position
    int           m_nPosY;               // +0x44
    int           m_nExtentX;            // +0x48  size
    int           m_nExtentY;            // +0x4C
    // +0x50  hit-test adjust {left, top, right, bottom}: a point hits when
    // pos+left <= p <= pos+extent+right (per axis).
    int           m_hitAdjust[4];
    unsigned char m_bCanFocus;           // +0x60  CGWnd::SetFocusWindow accepts the window
    unsigned char m_bVisible;            // +0x61  shown: draw / update / hit-test / input gate
    unsigned char m_bEnabled;            // +0x62  input gate (CGWnd::SetEnabled, command 0x4005)
    unsigned char m_byPhaseGate;         // +0x63  draw-phase gate
    unsigned char m_by64;                // +0x64  flag byte (CGWnd ctor 0; inline get/set only)
    unsigned char m_by65[3];             // +0x65  (no proven access)
    DWORD         m_dwCreateParam;       // +0x68  last CGWnd::CreateWnd argument
    // +0x6C  the process-global top-level list (s_topLevelWindows) for process windows, else NULL.
    // When present, input / hit-test / update / draw visit those windows first.
    LList<CGWndBase*>::Type* m_pTopLevelWindows;
    unsigned short m_wAnchorMode;        // +0x70  (hi byte X mode, low nibble Y mode; 0 = none)
    short         m_nAnchorOffsetX;      // +0x72  (not initialized by the ctor)
    short         m_nAnchorOffsetY;      // +0x74  (not initialized by the ctor)
    unsigned short m_wPad76;             // +0x76  (no proven access)
    // +0x78  owned pooled child list. std::list over std::allocator_nonthread: under _SECURE_SCL=1 its
    // control block is 12 bytes (proxy + head + size), so it fills +0x78..+0x83 exactly as the original
    // object does. Each node's payload is the child window pointer, at node+8.
    LList<CGWndBase*>::Type m_children;

private:
    CGWndBase(const CGWndBase&);            // not defined
    CGWndBase& operator=(const CGWndBase&); // not defined
};

C_ASSERT(sizeof(CGWndBase) == 0x84);

// 0x0110F630: the CGWndBase runtime-class record (defined in CGWndBase.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CGWndBaseRuntimeClass;
C_ASSERT(offsetof(CGWndBase, m_nListLockRead)     == 0x20);
C_ASSERT(offsetof(CGWndBase, m_nListLockWrite)    == 0x24);
C_ASSERT(offsetof(CGWndBase, m_byReorderKind)     == 0x28);
C_ASSERT(offsetof(CGWndBase, m_byReorderRank)     == 0x29);
C_ASSERT(offsetof(CGWndBase, m_hgWnd)             == 0x2C);
C_ASSERT(offsetof(CGWndBase, m_pParent)           == 0x30);
C_ASSERT(offsetof(CGWndBase, m_nControlId)        == 0x34);
C_ASSERT(offsetof(CGWndBase, m_nActive)           == 0x38);
C_ASSERT(offsetof(CGWndBase, m_byTopLevel)        == 0x3C);
C_ASSERT(offsetof(CGWndBase, m_nPosX)             == 0x40);
C_ASSERT(offsetof(CGWndBase, m_nPosY)             == 0x44);
C_ASSERT(offsetof(CGWndBase, m_nExtentX)          == 0x48);
C_ASSERT(offsetof(CGWndBase, m_nExtentY)          == 0x4C);
C_ASSERT(offsetof(CGWndBase, m_hitAdjust)         == 0x50);
C_ASSERT(offsetof(CGWndBase, m_bCanFocus)         == 0x60);
C_ASSERT(offsetof(CGWndBase, m_bVisible)          == 0x61);
C_ASSERT(offsetof(CGWndBase, m_bEnabled)          == 0x62);
C_ASSERT(offsetof(CGWndBase, m_byPhaseGate)       == 0x63);
C_ASSERT(offsetof(CGWndBase, m_by64)              == 0x64);
C_ASSERT(offsetof(CGWndBase, m_dwCreateParam)     == 0x68);
C_ASSERT(offsetof(CGWndBase, m_pTopLevelWindows)  == 0x6C);
C_ASSERT(offsetof(CGWndBase, m_wAnchorMode)       == 0x70);
C_ASSERT(offsetof(CGWndBase, m_nAnchorOffsetX)    == 0x72);
C_ASSERT(offsetof(CGWndBase, m_nAnchorOffsetY)    == 0x74);
C_ASSERT(offsetof(CGWndBase, m_children)          == 0x78);
