#pragma once

#include <windows.h>          // MSG, RECT, POINT, SIZE
#include "BSLib/PoolStl.h"    // LList / LHashMap
#include "CGWndBase.h"

struct SGWndRuntimeClass;

// CGWnd (RTTI .?AVCGWnd@@, vftable 0xE08F0C, 38 slots, sizeof 0x84 = the CGWndBase extent: the factory
// CreateObject 0xB9E620 allocates 132 bytes, the same as CGWndBase's, so CGWnd adds no storage; its
// ctor only sets the CGWndBase gate bytes +0x60..+0x64). Direct base CGWndBase at +0 (nonvirtual);
// chain CGWnd(+0) -> CGWndBase(+0) -> CObjChild(+0) -> CObj(+0). Every GUI window (CIF*, CNIF*, CPS*,
// CGIGInterface) derives from it.
//
// CGWnd owns the process-global window system (gwnd.cpp): the id -> window map with its 7000-window
// limit, the creation/destruction entry points (CreateWnd / DestroyWnd / ScheduleWindowDelete), the
// mouse-capture / focus / drag / hover windows, the message bubbling (BubbleMessage /
// SendCommandMessage) and the sender of the message being dispatched.
//
// Vtable (slot: address name), inherited slots in brackets:
//   0 0x571900 GetClassMetadataAddress      1 0x571910 GetClassMetadataValue    2 0xB9E2A0 ~CGWnd
//  [3 0xB924F0 GetSharedDispatchMetadata]  [4 0x46FDA0 ReturnMinusOneForArgument]
//  [5 0x46FD90 OnTimer]                    [6 0x46FD80 ReturnZeroForArgument]
//  [7 0xB90A80 AppendChildReference]       [8 0xB90AC0 PrependChildReference]
//  [9 0xB913D0 RemoveChildReference]       [10 0xB8F1F0 OnCreate]  [11 0xB8F200 OnDestroy]
//  12 0xB9D7E0 UpdateChildrenAndOrder      13 0xB9D850 DispatchEnabledPhases
//  14 0xBA0300 OnPhaseMiddle               15 0xB9D880 OnPhaseLast
//  16 0xB9D7F0 DispatchEnabledPhasesAlias  17 0xB9D890 DispatchInputTree
//  [18 0xB8F380 RejectMessageArgument]     [19 0xB8F3C0 OnWndMessage]  [20 0xB90C00 RequestTailReorder]
//  [21 0xB91B00 SetExtentAlias]            [22 0xB91A40 SetExtent]     [23 0xB8F500 SetVisible]
//  24 0xB9D810 RedrawAtReferenceOffset     25 0xB9DB70 OnDragBegin     26 0xB9DB80 OnDragEnd
//  27 0xB9DB90 DefaultAccept               28 0xB9DBA0 DefaultReject
//  29..35 0x46FD70..0x46FD10 StubReturnZero29..35 (three args)
//  36 0x46FD00 OnMouseWheel                37 0x4F6CA0 OnGeometryChanged
class CGWnd : public CGWndBase
{
public:
    // slot 0 (0x571900): return the CGWnd runtime-class record (0x0110F94C).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x571910): return the record's +0x0C dword (0x0110F958, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor body 0xB9D7A0 (clears the capture / drag / focus windows when they name
    // this object, chains ~CGWndBase). The scalar deleting thunk 0xB9E2A0 is compiler-emitted and
    // frees through MemCacheFree.
    virtual ~CGWnd();

    // --- overrides of CGWndBase slots 12-17 with CGWnd's own bodies (the per-window hooks) ---
    // slot 12 (0xB9D7E0): empty per-window update hook.
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0xB9D850): when the +0x61 visible gate is set, run phases by calling slots 13, 14, 15
    // virtually; with the constructor default +0x61==1 this recurses through itself at once.
    virtual int DispatchEnabledPhases();
    // slot 14 (0xBA0300): middle phase - base-dispatch each eligible owned child under the list lock,
    // then CGWnd-dispatch each window of the top-level list (process windows only).
    virtual int OnPhaseMiddle();
    // slot 15 (0xB9D880): empty hook.
    virtual int OnPhaseLast();
    // slot 16 (0xB9D7F0): unconditionally run phases - call slots 13, 14, 15 virtually.
    virtual int DispatchEnabledPhasesAlias();
    // slot 17 (0xB9D890): per-window input hook: reject (AL=0, one argument).
    virtual char DispatchInputTree(MSG* pMsg);

    // --- new CGWnd virtual slots 24-37 ---
    // slot 24 (0xB9D810): translate the subtree to (x,y), run the alias phase dispatch (slot 16), then
    // translate back (draw the window at another position).
    virtual int RedrawAtReferenceOffset(int x, int y);
    // slot 25 (0xB9DB70): called by SetDragWindow on the new drag window; the window keeps the role
    // only when this returns non-zero. Default: accept (AL=1, one argument).
    virtual char OnDragBegin(INT_PTR nParam);
    // slot 26 (0xB9DB80, `ret 4`): called by SetDragWindow on the previous drag window. Default: no-op.
    virtual void OnDragEnd(INT_PTR nParam);
    // slot 27 (0xB9DB90): default accept (return 1, no argument).
    virtual char DefaultAccept();
    // slot 28 (0xB9DBA0): default reject (AL=0, three arguments). CIFWnd's input filter calls it on the
    // hover window and its ancestors with (the receiving window, 0, ancestor depth) until one accepts.
    virtual char DefaultReject(CGWnd* pSource, INT_PTR arg2, int nDepth);

    // slots 29-35 (0x46FD70..0x46FD10): shared `xor eax, eax; retn 0Ch` stubs - three arguments,
    // return 0 in the full EAX.
    virtual int StubReturnZero29(int arg1, int arg2, int arg3);
    virtual int StubReturnZero30(int arg1, int arg2, int arg3);
    virtual int StubReturnZero31(int arg1, int arg2, int arg3);
    virtual int StubReturnZero32(int arg1, int arg2, int arg3);
    virtual int StubReturnZero33(int arg1, int arg2, int arg3);
    virtual int StubReturnZero34(int arg1, int arg2, int arg3);
    virtual int StubReturnZero35(int arg1, int arg2, int arg3);
    // slot 36 (0x46FD00, `xor eax, eax; retn 10h`): mouse-wheel hook, called by CGWndBase::
    // DispatchInputTree for WM_MOUSEWHEEL with (0, HIWORD(wParam) zero-extended, x, y). Default 0.
    virtual int OnMouseWheel(int nKeys, int nDelta, int x, int y);
    // slot 37 (0x4F6CA0): geometry-changed hook, called after TranslateSubtree / SetPosition /
    // SetExtent. Default: empty.
    virtual void OnGeometryChanged();

public:
    // 0xB9E270: CGWndBase ctor, then visible / enabled / phase gates = 1, +0x64 = 0, can-focus = 0.
    CGWnd();

    // 0xB9E620: factory create entry: MemCacheAlloc(0x84) + ctor; NULL when the allocation fails.
    static CGWnd* CreateObject();
    // 0xB9E250: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CGWnd* pObject);

    // --- inline accessors (folded into their callers in the original) ---
    void GetRect(RECT* pOut) const        // 0xB8F420: {x, y, cx, cy} in left/top/right/bottom
    {
        pOut->left = m_nPosX; pOut->top = m_nPosY; pOut->right = m_nExtentX; pOut->bottom = m_nExtentY;
    }
    void GetPosition(POINT* pOut) const   // 0xB8F460
    {
        pOut->x = m_nPosX; pOut->y = m_nPosY;
    }
    void GetSize(SIZE* pOut) const        // 0xB8F480
    {
        pOut->cx = m_nExtentX; pOut->cy = m_nExtentY;
    }
    unsigned char IsVisible() const       { return m_bVisible; }      // 0xB8F530
    DWORD  GetWindowId() const            { return m_hgWnd; }         // 0xB8F4D0
    int    GetControlId() const           { return m_nControlId; }    // 0xB8F4E0
    CGWnd* GetParent() const              { return m_pParent; }       // 0xB8F4F0
    void   SetCanFocus(unsigned char b)   { m_bCanFocus = b; }        // 0xB9DA70
    void   SetFlag64(unsigned char b)     { m_by64 = b; }             // 0xB9DAF0
    unsigned char GetFlag64() const       { return m_by64; }          // 0xB9DB00
    bool   IsCapture() const              { return s_pCaptureWindow == this; }   // 0xB9D9B0
    bool   IsFocus() const                { return s_pFocusWindow == this; }     // 0xB9DA50
    static CGWnd* GetCaptureWindow()      { return s_pCaptureWindow; }  // 0xB9D9A0
    static CGWnd* GetFocusWindow()        { return s_pFocusWindow; }    // 0xB9DA40
    static CGWnd* GetHoverWindow()        { return s_pHoverWindow; }    // 0xB9DC00

    // 0xB8F150: offer a message to this window's message map, then to each ancestor in turn, until a
    // handler takes it. The first window of the chain is recorded as the message sender for the
    // handlers (GetMessageSenderId). *pDepth is a hop budget decremented by every window visited (1 =
    // this window only, 2 = this and the parent). nMessage packs (code << 16).
    char BubbleMessage(int nId, DWORD dwMessage, const MSG* pMsg, int* pDepth);
    // 0xB8F1D0: as BubbleMessage but starting at the parent (this only becomes the sender; without a
    // parent the sender is cleared).
    char BubbleMessageToParent(int nId, DWORD dwMessage, const MSG* pMsg, int* pDepth);
    // 0xB8F3D0: (x,y) inside the window's hit rectangle (position + extent widened by the hit adjust).
    bool HitTestPoint(int x, int y) const;
    // 0xB8F540: store the enabled byte at +0x62 and send command 0x4005 (enabled changed).
    int SetEnabled(unsigned char bEnabled);
    // 0xB9D8A0: send command nCode (wParam, lParam) to this window's own message map (depth 1).
    // Returns the handled flag.
    int SendCommandMessage(int nCode, INT_PTR wParam, int lParam);
    // 0xB9D8F0: send command nCode to this window and its parent (depth 2); 0 without a parent.
    int SendCommandMessageAndParent(int nCode, int wParam, int lParam);
    // 0xB9D940: true when this window is pWnd or one of pWnd's ancestors.
    bool IsAncestorOf(const CGWnd* pWnd) const;
    // 0xB9D980: make this window the mouse-capture window (command 0x4007, 1); returns the previous.
    CGWnd* SetCapture();
    // 0xB9D9C0: if this window has the capture, drop it (command 0x4007, 0) and return 1; else 0.
    char ReleaseCapture();
    // 0xB9D9F0: give the focus to this window when it can take it (else clear the focus). On a change
    // the new window gets command 0x4008 (1) and the previous one 0x4008 (0). Returns the previous.
    CGWnd* SetFocusWindow();
    // 0xB9DA80: walk this window and its ancestors (excluding the root) for the focus window. With
    // bNoFocusCounts set, "no focus window at all" also answers true.
    bool IsInFocusChain(int bNoFocusCounts) const;
    // 0xB9DB10: set the drag window (inferred role: set/cleared by the mouse-release, slot-hover and
    // exchange-cancel paths). The previous one gets OnDragEnd(0); the new one keeps the role only if
    // OnDragBegin(0) accepts.
    static void SetDragWindow(CGWnd* pWnd);
    // 0xB9DBB0: set the hover window. The previous one gets OnWndMessage(0x400A, leave), the new one
    // OnWndMessage(0x4009, enter).
    static void SetHoverWindow(CGWnd* pWnd);
    // 0xB9DC30: the window id of the sender of the message being dispatched, -1 outside a dispatch.
    static int GetMessageSenderId();
    // 0xB9DC60: the control id of that sender, -1 outside a dispatch.
    static int GetMessageSenderControlId();

    // 0xBA03A0: flag this window top-level and append it to CGWndBase::s_topLevelWindows (once).
    void AddToTopLevelList();
    // 0xBA03F0: true when an alive descendant holds the mouse capture.
    bool HasCaptureInChildren();

    // 0xBA0E10: true when pWnd is a live window of the window map.
    static bool IsWindowRegistered(const CGWnd* pWnd);
    // 0xBA0E40: deferred destroy: a registered CGWnd-derived window is marked dead (+0x38 = 0) and its
    // id queued on s_pendingDeleteIds. Returns 1 when queued.
    static int ScheduleWindowDelete(CGWnd* pWnd);
    // 0xBA1140: the window with this id, NULL when none.
    static CGWnd* GetWindowById(DWORD dwId);
    // 0xBA1190: destroy a window now: its children first, OnDestroy, hover/parent/map unlink, then the
    // runtime class's destroy entry. Returns 0 when the window is not in the map.
    static int DestroyWnd(CGWnd* pWnd);
    // 0xBA12B0 (free function of the original): destroy every window queued by ScheduleWindowDelete
    // that still exists, then empty the queue. The main frame runs it at the start of every frame. 1.
    static int DestroyScheduledWindows();
    // 0xBA1330 (free function of the original): ScheduleWindowDelete of the window dwId (when it exists).
    static int ScheduleWindowDeleteById(DWORD dwId);
    // 0xBA1950: debug dump of the window population to the log (called when the 7000 limit is hit).
    static void LogWindowStatistics();
    // 0xBA20B0: create a window of pClass under pParent ((CGWnd*)-1 = none, NULL asserts), at pRect
    // {x, y, cx, cy} relative to the parent, with control id nControlId. Assigns the next free window
    // id, registers it in the map, links it into the parent, and sends command 0x4001. NULL when
    // pClass is not a CGWnd class or 7000 windows exist.
    static CGWnd* CreateWnd(CGWnd* pParent, SGWndRuntimeClass* pClass, const RECT* pRect, int nControlId,
                            DWORD dwCreateParam);

public:
    // --- process-global window state (gwnd.cpp) ---
    static CGWnd* s_pCaptureWindow;       // 0x0110F5FC  mouse capture: gets mouse input even when missed
    static CGWnd* s_pFocusWindow;         // 0x0110F600  keyboard focus (SetFocusWindow)
    static CGWnd* s_pDragWindow;          // 0x0110F604  drag window (SetDragWindow)
    static CGWnd* s_pHoverWindow;         // 0x0110F608  window under the cursor (SetHoverWindow)
    static CGWnd* s_pMessageSender;       // 0x0110F60C  first window of the message being bubbled
    static LList<CGWnd*>::Type s_rootWindows;          // 0x0110F624  windows created without a parent
    static DWORD  s_dwLastWindowId;       // 0x0110F91C  last assigned window id (0 is skipped)
    static LHashMap<DWORD, CGWnd*>::Type s_windowMap;  // 0x0110F924  id -> window; size = window count
    static LList<DWORD>::Type s_pendingDeleteIds;      // 0x0110F96C  ids queued by ScheduleWindowDelete

    enum { MAX_WINDOWS = 7000 };          // CreateWnd limit ("Create Err(Overed 7000)")
};

C_ASSERT(sizeof(CGWnd) == 0x84);

// 0x0110F94C: the CGWnd runtime-class record (defined in CGWnd.cpp).
extern SGWndRuntimeClass g_CGWndRuntimeClass;
