#pragma once

#include <windows.h>          // MSG, RECT
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString / LWString / LVector / LList
#include "CGWnd.h"
#include "CNIFTextBoard.h"
#include "SIFVertex.h"
#include "SIFUvQuad.h"

class CNIFHelperBubbleWindow;

// CNIFWnd (RTTI .?AVCNIFWnd@@, source sriflib NIFWnd.cpp): the base of every CNIF* interface window,
// the sriflib twin of CIFWnd. Bases CGWnd at +0 (primary vftable 0xE1734C, 50 slots: CGWnd's 38 + 12
// new; the image has a zero dword after slot 49, where the derived classes put their own slot 50) and
// CNIFTextBoard at +0x84 (secondary vftable 0xE1741C, CNIFTextBoard's 17 slots; the thunks rebase this
// by -0x84). sizeof 0x348: the factory CreateObject (0x46C230) allocates 840 bytes, and the
// registration (0xD64540) records 0x348. Runtime-class record 0x115DEA0, registered under CGWnd's.
//
// A CNIFWnd draws a textured quad (the text board's primary texture over vertices 0..3), optional flat
// pre/post overlay colour quads around the text board, and the text through the embedded
// CNGFontTexture; it routes the mouse messages to the CGWnd button hooks, shows a shared helper-bubble
// window as its tooltip, fades through the text-board alpha (scaled by a CNIFWnd parent's alpha), and
// in the interface editor carries eight small CNIFWnd resize handles ("border windows") around itself.
//
// Primary vtable (slot: address name; [inherited]):
//   0 0x46C210 GetClassMetadataAddress   1 0x46C220 GetClassMetadataValue   2 0x46C620 ~CNIFWnd
//   3 0x46C3C0 GetSharedDispatchMetadata [4..6 CObjChild] [7..9 CGWndBase child list]
//  10 0x46C2C0 OnCreate                 11 0x46C2D0 OnDestroy
//  12 0x46CD80 UpdateChildrenAndOrder   13 0x46CDA0 DispatchEnabledPhases
//  [14 0xBA0300 OnPhaseMiddle] [15 0xB9D880 OnPhaseLast] [16 0xB9D7F0 DispatchEnabledPhasesAlias]
//  17 0x46C8E0 DispatchInputTree        18 0x46C850 RejectMessageArgument  19 0x46CEE0 OnWndMessage
//  20 0x46CD60 RequestTailReorder       21 0x46CF70 SetExtentAlias         22 0x46CF50 SetExtent
//  23 0x46D760 SetVisible              [24..36 CGWnd]                      37 0x46CA00 OnGeometryChanged
//  new: 38 0x46CFC0 MoveTo  39 0x46CFA0 MoveToAlias  40 0x46DB40 VirtualHook40  41 0x46CFF0 RebuildGeometry
//       42 0x46C2E0 OnContentChanged  43 0x46D7C0 CloseWindow  44 0x46CDF0 ShowTooltip
//       45 0x46C2F0 VirtualHook45  46 0x46CAF0 ContainsPoint  47 0x46CC80 SetText  48 0x46CCF0 GetText
//       49 0x46C330 VirtualHook49
// (The order of the new slots differs from CIFWnd's from slot 44 on.)
// Secondary (CNIFTextBoard) overrides: 4 0x46D250 DrawText, 7 0x46CD10 OnFadeComplete, 8 0x46CA10
//   GetAlpha, 11 0x46D170 DrawPrimaryTexture (slot 0 0x46FCF0 is the compiler's this-adjusting dtor thunk).
class CNIFWnd : public CGWnd, public CNIFTextBoard
{
public:
    // --- CGWnd slot overrides ---
    // slot 0 (0x46C210): the CNIFWnd runtime-class record (0x115DEA0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x46C220): the record's +0x0C dword (0x115DEAC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x46C690 (scalar deleting thunk 0x46C620 frees through MemCacheFree).
    virtual ~CNIFWnd();
    // slot 3 (0x46C3C0): the CNIFWnd message map (0xE15F38).
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x46C2C0): creation hook, accept (AL=1, one argument). NIF windows build their UI here.
    virtual char OnCreate(int nParam);
    // slot 11 (0x46C2D0): destruction hook, AL=1.
    virtual char OnDestroy();
    // slot 12 (0x46CD80): per-window update: advance the text-board fade by the frame time.
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x46CDA0): per-window draw: pre overlay quad, text board, post overlay quad (unless
    // style 0x20 hides them).
    virtual int DispatchEnabledPhases();
    // slot 17 (0x46C8E0): per-window input: route the mouse messages to the CGWnd button hooks
    // (slots 29..35); with m_bConsumeMouse set the message always counts as handled.
    virtual char DispatchInputTree(MSG* pMsg);
    // slot 18 (0x46C850): input filter: a left button release offers the click to the hover chain and
    // ends the drag; a right button press ends the drag; anything else is not taken (0).
    virtual char RejectMessageArgument(const MSG* pMsg);
    // slot 19 (0x46CEE0): hover enter/leave (0x4009/0x400A): show/hide the tooltip with style 0x80,
    // else hand the notification to the parent.
    virtual void OnWndMessage(const MSG* pMsg);
    // slot 20 (0x46CD60): CGWndBase z-order request, then refresh the interface manager's windows.
    virtual char RequestTailReorder();
    // slot 21 (0x46CF70): CGWndBase resize, RebuildGeometry, then re-place the border windows.
    virtual int SetExtentAlias(int cx, int cy);
    // slot 22 (0x46CF50): forward to slot 21.
    virtual int SetExtent(int cx, int cy);
    // slot 23 (0x46D760): on a change: CGWndBase show/hide, RebuildGeometry, refresh the interface
    // manager's windows.
    virtual int SetVisible(unsigned char bVisible);
    // slot 37 (0x46CA00): geometry changed -> RebuildGeometry.
    virtual void OnGeometryChanged();

    // --- new CNIFWnd virtual slots 38-49 ---
    // slot 38 (0x46CFC0): move to (x,y) (CGWndBase::SetPosition), then RebuildGeometry.
    virtual void MoveTo(int x, int y);
    // slot 39 (0x46CFA0): forward to slot 38.
    virtual void MoveToAlias(int x, int y);
    // slot 40 (0x46DB40): empty hook, no argument.
    virtual void VirtualHook40();
    // slot 41 (0x46CFF0): recompute the texture and overlay vertices from the window rect (scaled by
    // m_fScaleX / m_fScaleY), then the content hook (slot 42).
    virtual void RebuildGeometry();
    // slot 42 (0x46C2E0): empty hook called after RebuildGeometry.
    virtual void OnContentChanged();
    // slot 43 (0x46D7C0): close request: hide the window; AL=1.
    virtual char CloseWindow();
    // slot 44 (0x46CDF0): show the shared helper bubble with m_wstrTooltip next to this window.
    virtual void ShowTooltip();
    // slot 45 (0x46C2F0): empty hook, no argument.
    virtual void VirtualHook45();
    // slot 46 (0x46CAF0): (x,y) inside the window rect (inclusive, no hit adjust).
    virtual bool ContainsPoint(int x, int y);
    // slot 47 (0x46CC80): set the window text (NULL -> 0) and push it into the text board.
    virtual char SetText(const wchar_t* pszText);
    // slot 48 (0x46CCF0): the window text.
    virtual const wchar_t* GetText();
    // slot 49 (0x46C330, `ret 4`): empty hook, one argument.
    virtual void VirtualHook49(int nParam);

    // --- CNIFTextBoard slot overrides (secondary vtable) ---
    // slot 4 (0x46D250): draw the laid-out text at the window position with GetAlpha().
    virtual void DrawText();
    // slot 7 (0x46CD10): fade finished: notify (0x8064) this window and its parent; in fade mode 1 a
    // fade to 0 hides the window.
    virtual void OnFadeComplete();
    // slot 8 (0x46CA10): the text-board alpha, scaled by a CNIFWnd parent's alpha unless
    // m_bNoInheritedAlpha.
    virtual unsigned char GetAlpha();
    // slot 11 (0x46D170): draw the primary texture on the textured quad (vertices 0..3, triangle fan).
    virtual void DrawPrimaryTexture();

public:
    // 0x46C3D0
    CNIFWnd();

    // 0x46C230: factory create entry of the runtime-class record: MemCacheAlloc(0x348) + ctor; NULL
    // when the allocation fails.
    static CNIFWnd* CreateObject();
    // 0x46C2A0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFWnd* pObject);

    // --- message-map handlers (entries of the 0xE15F38 map, filled at 0xD64570) ---
    // 0x46C810: command 0x4001 (window created) -> RebuildGeometry; handled.
    int OnWindowCreatedMessage(int wParam, int lParam);
    // 0x46C830: command 0x4006 (subtree moved) -> RebuildGeometry; handled.
    int OnWindowMovedMessage(int wParam, int lParam);

    // --- style / state ---
    // 0x46D840: set the style bits (+0x190), rebuild and post 0x400B to slot 19.
    void  SetStyle(DWORD dwStyle);
    // 0x46D880 / 0x46D8C0: OR / clear style bits (rebuild + 0x400B); return the new style.
    DWORD AddStyle(DWORD dwMask);
    DWORD RemoveStyle(DWORD dwMask);
    DWORD GetStyle() const { return m_dwStyle; }
    // 0x46D740: show when hidden, hide when shown.
    int   ToggleVisible();
    // 0x46CA80: start a text-board fade (alpha startAlpha -> endAlpha over duration, already elapsed
    // seconds) and set the fade mode (1: a fade to a visible alpha shows the window, a fade to 0 hides
    // it when done).
    int   ConfigureFade(unsigned char startAlpha, unsigned char endAlpha, float duration, float elapsed,
                        unsigned char byMode);
    // 0x46E030 / 0x46E040: the +0x1F4 flag byte (written and read by 0x623220).
    unsigned char SetFlag1F4(unsigned char b) { m_byFlag1F4 = b; return b; }
    unsigned char GetFlag1F4() const { return m_byFlag1F4; }

    // --- geometry / texture ---
    // 0x46CB40 (this unused): pPoint inside the rect {x, y, cx, cy} (edges included).
    bool  IsPointInRect(const POINT* pPoint, const RECT* pRect) const
    {
        return pPoint->x >= pRect->left && pPoint->y >= pRect->top
            && pPoint->x <= pRect->left + pRect->right && pPoint->y <= pRect->top + pRect->bottom;
    }
    // 0x46CC00: store the content margins {left, top, right, bottom}.
    int   SetContentMargins(const RECT* pMargins);
    // 0x46CC30: the window rect {x, y, cx, cy} shrunk by the content margins.
    int   GetContentRectangle(RECT* pOut);
    // 0x46D5C0: depth 1.0 / rhw 0.1 for the texture vertices 0..4 and their texture coordinates from
    // m_uvQuad (vertex 4 repeats corner 0).
    void  InitVertexUVs();
    // 0x46D110: store the quad's texture coordinates, then InitVertexUVs.
    void  SetUVRect(float uTL, float vTL, float uTR, float vTR, float uBR, float vBR, float uBL, float vBL);
    // 0x46D6F0: scale the right-hand u coordinates of vertices 1 and 2 by fScale.
    void  SetHorizontalTextureScale(float fScale);
    // 0x46DA10: set the depth of all ten vertices, then recurse into the CNIFWnd children.
    void  SetDepth(float fDepth);

    // --- text / tooltip ---
    // 0x46D7D0: set the tooltip text; refresh the bubble when the hover window is this or a descendant
    // and style 0x80 is set.
    void  SetTooltipText(const LWString* pText);

    // --- drawing ---
    // 0x46D2A0: draw the flat overlay quad (vertices 5..8) in dwColor (alpha from its top byte);
    // returns the text-board alpha, which is restored.
    unsigned char RenderOverlay(DWORD dwColor);

    // --- children / layout path ---
    // 0x46E060: the child (any kind) with control id nControlId; NULL when none.
    CGWndBase* FindChildById(int nControlId);
    // 0x46E0D0: append to *pOut every CNIFTabButton child of tab group nGroupId.
    void  CollectTabGroup(int nGroupId, LList<CNIFWnd*>::Type* pOut);
    // 0x46E1B0: derive the layout path from the parent: m_nPathKey = parent's + own control id,
    // m_strPath = parent's path + "\" + the control id in decimal.
    void  BuildChildPath(const CNIFWnd* pParent);

    // --- interface-editor border windows (eight 6x6 resize handles) ---
    // 0x46DBA0: create the eight handles (CNIFWnd children), colour them, place them and show them.
    void  CreateBorderWindows();
    // 0x46DB50: give every handle the pre-overlay colour 0xFFFF80C0.
    void  InitBorderWindowColors();
    // 0x46DD00: place the handles around the window rect (corners, then edge midpoints).
    void  LayoutBorderWindows();
    // 0x46DE20: schedule the deletion of every handle.
    void  DestroyBorderWindows();
    // 0x46DE80: show / hide every handle and remember the state.
    void  SetBorderWindowsVisible(unsigned char bVisible);
    // 0x46DED0: (x,y) on one of the handles.
    bool  HitTestBorderWindows(int x, int y);
    // 0x46DF40: the handle under (x,y) with its resize cursor (3 bottom-right, 6 right, 7 bottom); else
    // 9, with the move cursor when (x,y) is on the window itself.
    unsigned char HitTestBorderAndSetResizeCursor(int x, int y);

    // 0x0111A030: the helper-bubble window shared by every CNIFWnd tooltip (created on the first
    // ShowTooltip; any CNIFWnd destructor schedules its deletion and clears it).
    static CNIFHelperBubbleWindow* s_pTooltipWnd;

public:
    // +0x84 .. +0x187 CNIFTextBoard sub-object
    unsigned char   m_bNoInheritedAlpha;   // +0x188 GetAlpha ignores the parent's alpha
    unsigned char   m_pad189[3];           // +0x189
    int             m_nFadeMode;           // +0x18C 1: fades show / hide the window (ConfigureFade)
    DWORD           m_dwStyle;             // +0x190 style bits: 0x20 no overlays / text board,
                                           //        0x80 tooltip on hover
    RECT            m_rcMargins;           // +0x194 content margins {left, top, right, bottom}
    LWString        m_wstrText;            // +0x1A4 window text (SetText / GetText)
    BOOL            m_bConsumeMouse;       // +0x1C0 mouse messages count as handled (ctor 1)
    DWORD           m_dwPreOverlayColor;   // +0x1C4 overlay quad drawn before the text board (0 = none)
    DWORD           m_dwPostOverlayColor;  // +0x1C8 overlay quad drawn after it (0 = none)
    float           m_fScaleX;             // +0x1CC quad width = window width * this (1.0)
    float           m_fScaleY;             // +0x1D0 quad height = window height * this (1.0)
    DWORD           m_dwTooltipAnchor;     // +0x1D4 bubble placement (PositionHelperBubble)
    LWString        m_wstrTooltip;         // +0x1D8 tooltip text
    unsigned char   m_byFlag1F4;           // +0x1F4 (Set/GetFlag1F4)
    unsigned char   m_pad1F5[3];           // +0x1F5
    CGWnd*          m_pLayoutRoot;         // +0x1F8 root window of the layout this window was loaded
                                           //        from (CNInterfaceResource::ParseInterfaceFile; ctor
                                           //        NULL); its parent becomes the tooltip bubble's parent
    LString         m_strPath;             // +0x1FC layout path "parent\id\id" (BuildChildPath)
    int             m_nPathKey;            // +0x218 sum of the control ids along the path
    SIFUvQuad       m_uvQuad;              // +0x21C texture coordinates of the textured quad
    SIFVertex       m_aVertices[10];       // +0x23C 0..3 textured quad, 4 its copy, 5..8 overlay
                                           //        quad, 9 its closing vertex
    LVector<CNIFWnd*>::Type m_vecBorderWnds; // +0x32C the eight editor resize handles
    unsigned char   m_bBorderWndsVisible;  // +0x33C (SetBorderWindowsVisible)
    unsigned char   m_pad33D[3];           // +0x33D
    int             m_n340;                // +0x340 (ctor -1; only a dead setter writes it)
    DWORD           m_dw344;               // +0x344 (ctor 0; no CNIFWnd access)

    enum
    {
        STYLE_NO_DRAW = 0x20,             // DispatchEnabledPhases skips the overlays and the text board
        STYLE_TOOLTIP = 0x80,             // hover shows the tooltip (OnWndMessage / SetTooltipText)
    };
    enum
    {
        BORDER_WND_COUNT = 8,             // TL, TR, BL, BR, top, left, right, bottom
        BORDER_WND_SIZE  = 6,
        BORDER_RIGHT_BOTTOM = 3,          // HitTestBorderAndSetResizeCursor results
        BORDER_RIGHT        = 6,
        BORDER_BOTTOM       = 7,
        BORDER_NONE         = 9,
    };

private:
    CNIFWnd(const CNIFWnd&);            // not defined
    CNIFWnd& operator=(const CNIFWnd&); // not defined
};

C_ASSERT(sizeof(CNIFWnd) == 0x348);
C_ASSERT(offsetof(CNIFWnd, m_bNoInheritedAlpha)  == 0x188);
C_ASSERT(offsetof(CNIFWnd, m_nFadeMode)          == 0x18C);
C_ASSERT(offsetof(CNIFWnd, m_dwStyle)            == 0x190);
C_ASSERT(offsetof(CNIFWnd, m_rcMargins)          == 0x194);
C_ASSERT(offsetof(CNIFWnd, m_wstrText)           == 0x1A4);
C_ASSERT(offsetof(CNIFWnd, m_bConsumeMouse)      == 0x1C0);
C_ASSERT(offsetof(CNIFWnd, m_dwPreOverlayColor)  == 0x1C4);
C_ASSERT(offsetof(CNIFWnd, m_dwPostOverlayColor) == 0x1C8);
C_ASSERT(offsetof(CNIFWnd, m_fScaleX)            == 0x1CC);
C_ASSERT(offsetof(CNIFWnd, m_fScaleY)            == 0x1D0);
C_ASSERT(offsetof(CNIFWnd, m_dwTooltipAnchor)    == 0x1D4);
C_ASSERT(offsetof(CNIFWnd, m_wstrTooltip)        == 0x1D8);
C_ASSERT(offsetof(CNIFWnd, m_byFlag1F4)          == 0x1F4);
C_ASSERT(offsetof(CNIFWnd, m_pLayoutRoot)        == 0x1F8);
C_ASSERT(offsetof(CNIFWnd, m_strPath)            == 0x1FC);
C_ASSERT(offsetof(CNIFWnd, m_nPathKey)           == 0x218);
C_ASSERT(offsetof(CNIFWnd, m_uvQuad)             == 0x21C);
C_ASSERT(offsetof(CNIFWnd, m_aVertices)          == 0x23C);
C_ASSERT(offsetof(CNIFWnd, m_vecBorderWnds)      == 0x32C);
C_ASSERT(offsetof(CNIFWnd, m_bBorderWndsVisible) == 0x33C);
C_ASSERT(offsetof(CNIFWnd, m_n340)               == 0x340);
C_ASSERT(offsetof(CNIFWnd, m_dw344)              == 0x344);

// 0x0115DEA0: the CNIFWnd runtime-class record (defined in CNIFWnd.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFWndRuntimeClass;

// 0x00E15F38: the CNIFWnd message map (CNIFWnd.cpp), the base map of its derived classes' maps.
extern SMsgMap g_CNIFWndMessageMap;
