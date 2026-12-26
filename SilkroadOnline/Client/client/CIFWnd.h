#pragma once

#include <windows.h>          // MSG, RECT
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString / LVector
#include "CGWnd.h"
#include "CTextBoard.h"
#include "CInterfaceResource.h"
#include "SIFVertex.h"
#include "SIFUvQuad.h"
#include "SIFAnimSettings.h"

// CIFWnd (RTTI .?AVCIFWnd@@, source IFWnd.cpp): the base of every CIF* interface window. Bases CGWnd at
// +0 (primary vftable 0xD9E734, 49 slots: CGWnd's 38 + 11 new) and CTextBoard at +0x84 (secondary
// vftable 0xD9E6EC, CTextBoard's 17 slots; the thunks rebase this by -0x84). sizeof 0x36C: the
// factory CreateObject (0x654870) allocates 876 bytes, and CIFTileWnd's first own field sits at
// +0x36C. Registered under CGWnd's runtime class (record 0xEE9808).
//
// A CIFWnd draws a textured quad (the CTextBoard primary texture over ten pre-transformed vertices),
// optional flat back/front colour quads and the CTextBoard text; it routes the mouse messages to the
// CGWnd button hooks, shows the shared helper bubble as a tooltip, fades through the CTextBoard alpha
// (scaled by a CIFWnd parent's alpha), and can play a sprite-sheet animation on CObjChild timers.
//
// Primary vtable (slot: address name; [inherited]):
//   0 0x653840 GetClassMetadataAddress   1 0x653860 GetClassMetadataValue   2 0x653870 ~CIFWnd
//   3 0x652380 GetSharedDispatchMetadata [4 0x46FDA0 ReturnMinusOneForArgument]
//   5 0x6548E0 OnTimer                  [6 0x46FD80 ReturnZeroForArgument]
//  [7..9 CGWndBase child list]          10 0x537950 OnCreate             11 0x4F4D30 OnDestroy
//  12 0x6528A0 UpdateChildrenAndOrder   13 0x6550C0 DispatchEnabledPhases
//  [14 0xBA0300 OnPhaseMiddle] [15 0xB9D880 OnPhaseLast] [16 0xB9D7F0 DispatchEnabledPhasesAlias]
//  17 0x652540 DispatchInputTree        18 0x6523D0 RejectMessageArgument  19 0x652FB0 OnWndMessage
//  20 0x652BC0 RequestTailReorder       21 0x652970 SetExtentAlias         22 0x652950 SetExtent
//  23 0x652B70 SetVisible              [24..36 CGWnd]                      37 0x652660 OnGeometryChanged
//  new: 38 0x6529A0 MoveTo  39 0x653040 MoveToAlias  40 0x4F4D40 VirtualHook40  41 0x6529D0 RebuildGeometry
//       42 0x652AF0 OnContentChanged  43 0x652C00 CloseWindow  44 0x652740 ContainsPoint
//       45 0x653AC0 SetText  46 0x653350 GetText  47 0x4F4D50 VirtualHook47  48 0x6528C0 ShowTooltip
// Secondary (CTextBoard) overrides: 7 0x652850 OnFadeComplete, 8 0x652670 GetAlpha,
//   11 0x654C30 DrawPrimaryTexture (slot 0 0x653850 is the compiler's this-adjusting dtor thunk).
class CIFWnd : public CGWnd, public CTextBoard
{
public:
    // --- CGWnd slot overrides ---
    // slot 0 (0x653840): the CIFWnd runtime-class record (0xEE9808).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x653860): the record's +0x0C dword (0xEE9814, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x653720 (scalar deleting thunk 0x653870 frees through MemCacheFree).
    virtual ~CIFWnd();
    // slot 3 (0x652380): the CIFWnd message map (0xD9E6CC).
    virtual void* GetSharedDispatchMetadata();
    // slot 5 (0x6548E0): animation timers: 1 next frame, 2 restart, 3 finish a partial frame.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x537950): creation hook, accept (AL=1, one argument).
    virtual char OnCreate(int nParam);
    // slot 11 (0x4F4D30): destruction hook, AL=1.
    virtual char OnDestroy();
    // slot 12 (0x6528A0): per-window update: advance the text-board fade by the frame time.
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x6550C0): per-window draw: back colour quad, text board, front colour quad (unless
    // style 0x20 hides them).
    virtual int DispatchEnabledPhases();
    // slot 17 (0x652540): per-window input: route the mouse messages to the CGWnd button hooks
    // (slots 29..35); with m_bConsumeMouse set the message always counts as handled.
    virtual char DispatchInputTree(MSG* pMsg);
    // slot 18 (0x6523D0): input filter: 0 swallows the message (keys, mouse move, clicks on a button or
    // selectable area), 1 lets it through; a left button release offers the click to the hover chain.
    virtual char RejectMessageArgument(const MSG* pMsg);
    // slot 19 (0x652FB0): hover enter/leave (0x4009/0x400A): show/hide the tooltip with style 0x80,
    // else hand the notification to a CIFWnd parent.
    virtual void OnWndMessage(const MSG* pMsg);
    // slot 20 (0x652BC0): CGWndBase z-order request, then refresh the interface manager's windows.
    virtual char RequestTailReorder();
    // slot 21 (0x652970): CGWndBase resize, then RebuildGeometry.
    virtual int SetExtentAlias(int cx, int cy);
    // slot 22 (0x652950): forward to slot 21.
    virtual int SetExtent(int cx, int cy);
    // slot 23 (0x652B70): on a change: CGWndBase show/hide, RebuildGeometry, the interface's
    // window-count value (0x95), and refresh the interface manager's windows.
    virtual int SetVisible(unsigned char bVisible);
    // slot 37 (0x652660): geometry changed -> RebuildGeometry.
    virtual void OnGeometryChanged();

    // --- new CIFWnd virtual slots 38-48 ---
    // slot 38 (0x6529A0): move to (x,y) (CGWndBase::SetPosition), then RebuildGeometry.
    virtual void MoveTo(int x, int y);
    // slot 39 (0x653040): direct call of CIFWnd::MoveTo.
    virtual void MoveToAlias(int x, int y);
    // slot 40 (0x4F4D40): empty hook, no argument (CIFTileWnd overrides it).
    virtual void VirtualHook40();
    // slot 41 (0x6529D0): recompute the fill and outline vertices from the window rect (scaled by the
    // extent multipliers), then the content hook (slot 42).
    virtual void RebuildGeometry();
    // slot 42 (0x652AF0): empty hook called after RebuildGeometry and SetText.
    virtual void OnContentChanged();
    // slot 43 (0x652C00): close request (ESC). The store / enchant / quest-info / item-mall windows
    // close through their interface toggles; any other window hides, focuses its parent and reports
    // the toggle. AL=0 only for the store-through-inventory path.
    virtual char CloseWindow();
    // slot 44 (0x652740): (x,y) inside the window rect (inclusive, no hit adjust).
    virtual bool ContainsPoint(int x, int y);
    // slot 45 (0x653AC0): set the window text (NULL -> 0); pushes it into the text board, then slot 42.
    virtual char SetText(const wchar_t* pszText);
    // slot 46 (0x653350): the window text.
    virtual const wchar_t* GetText();
    // slot 47 (0x4F4D50, `ret 4`): empty hook, one argument.
    virtual void VirtualHook47(int nParam);
    // slot 48 (0x6528C0): show the helper bubble with m_wstrTooltip next to this window.
    virtual void ShowTooltip();

    // --- CTextBoard slot overrides (secondary vtable) ---
    // slot 7 (0x652850): fade finished: notify (0x8064) this window and its parent; in fade mode 1 a
    // fade to 0 hides the window.
    virtual void OnFadeComplete();
    // slot 8 (0x652670): the text-board alpha, scaled by a CIFWnd parent's alpha unless
    // m_bIgnoreParentAlpha.
    virtual unsigned char GetAlpha();
    // slot 11 (0x654C30): draw the primary texture on the fill quad (vertices 0..3, triangle fan).
    virtual void DrawPrimaryTexture();

public:
    // 0x654520
    CIFWnd();

    // 0x654870: factory create entry of the runtime-class record: MemCacheAlloc(0x36C) + ctor; NULL
    // when the allocation fails.
    static CIFWnd* CreateObject();
    // 0x652330 (folded body shared with CIFTreeCtrl): deleting destructor (slot 2, flags 1) on a
    // non-null object.
    static void DestroyObject(CIFWnd* pObject);

    // --- message-map handlers (entries of the 0xD9E6CC map) ---
    // 0x652390: command 0x4001 (window created) -> RebuildGeometry; handled.
    int OnWindowCreatedMessage(int wParam, int lParam);
    // 0x6523B0: command 0x4006 (subtree moved) -> RebuildGeometry; handled.
    int OnWindowMovedMessage(int wParam, int lParam);

    // --- resizer ---
    // 0x653890: create the CIFWndResizer child (only when bCreate == 1 and none exists): a cx x cy
    // window anchored (5,5) at the given offsets, with the texture strName; 1 on creation.
    int CreateResizer(char bCreate, int cx, int cy, short nOffsetX, short nOffsetY, const LString* pTexture);
    // 0x6524E0: forward the resize bounds to the resizer; 0 without one.
    int ConfigureResizer(int nMinX, int nMinY, int nMaxX, int nMaxY);

    // --- style / state ---
    // 0x652CD0 / 0x652CE0: the style bits (+0x188); a set rebuilds and posts 0x400B to slot 19.
    DWORD GetStyle() const { return m_dwStyle; }
    void  SetStyle(DWORD dwStyle);
    // 0x652D20 / 0x652D60: OR / clear style bits (rebuild + 0x400B); return the new style.
    DWORD AddStyle(DWORD dwMask);
    DWORD RemoveStyle(DWORD dwMask);
    // 0x652DA0: any of the bits set.
    bool  HasStyle(DWORD dwMask) const { return (m_dwStyle & dwMask) != 0; }
    // 0x652B50: show when hidden, hide when shown.
    int   ToggleVisible();
    // 0x6526E0: start a text-board fade and set the fade visibility mode (1: a fade to a visible
    // alpha shows the window, a fade to 0 hides it when done).
    int   SetFadeMode(unsigned char startAlpha, unsigned char endAlpha, float duration, float elapsed,
                      unsigned char byMode);
    // 0x652DB0
    unsigned char SetIgnoreParentAlpha(unsigned char b) { m_bIgnoreParentAlpha = b; return b; }
    // 0x652DD0 / 0x652DE0
    unsigned char SetByteProperty(unsigned char b) { m_byProperty = b; return b; }
    unsigned char GetByteProperty() const { return m_byProperty; }
    // 0x652E00: the front colour quad (0 = none).
    DWORD SetFrontColor(DWORD dwColor) { m_dwFrontColor = dwColor; return dwColor; }
    // 0x652BE0
    void  SetExtentMultipliers(float fMulX, float fMulY) { m_fExtentMulX = fMulX; m_fExtentMulY = fMulY; }

    // --- geometry / texture ---
    // 0x652790 (this unused): pPoint inside the rect {x, y, cx, cy} (edges included).
    bool  IsPointInRect(const POINT* pPoint, const RECT* pRect) const
    {
        return pPoint->x >= pRect->left && pPoint->y >= pRect->top
            && pPoint->x <= pRect->left + pRect->right && pPoint->y <= pRect->top + pRect->bottom;
    }
    // 0x6527D0: store the client margins {left, top, right, bottom}.
    int   SetClientMargins(const RECT* pMargins);
    // 0x652800: the window rect {x, y, cx, cy} shrunk by the client margins.
    int   GetClientAreaRect(RECT* pOut);
    // 0x6531A0: the device viewport to *pRect {x, y, cx, cy}, the part left of / above the screen cut
    // off (depth 0..1). The window itself is not used.
    void  SetClippedViewport(const RECT* pRect);
    // 0x653220: the device viewport back to the whole back buffer (depth 0..1).
    void  RestoreFullViewport();
    // 0x652B00: depth 1.0 / rhw 0.1 for the flat vertices 5..9.
    void  InitializeFlatVertices();
    // 0x653060: depth 1.0 / rhw 0.1 for the fill vertices 0..4 and their texture coordinates from
    // m_uvQuad (vertex 4 repeats corner 0).
    void  InitVertexUVs();
    // 0x653370: store the quad's texture coordinates, then InitVertexUVs.
    void  SetUVRect(float uTL, float vTL, float uTR, float vTR, float uBR, float vBR, float uBL, float vBL);
    // 0x653140: for nMode 0 scale the right-hand u coordinates of vertices 1 and 2 by fScale.
    void  ScaleHorizontalTextureCoordinates(int nMode, float fScale, int nUnused);
    // 0x654950: set the depth of all ten vertices, then recurse into the CIFWnd children.
    void  SetGeometryDepthRecursively(float fDepth);
    // 0x64DC90: draw tex as the primary texture (raw pointer, enables the primary draw).
    void* SetTexture(void* pTexture);

    // --- text / tooltip ---
    // 0x653DC0: set the tooltip text; refresh the bubble when the hover window is this or a
    // descendant and style 0x80 is set.
    void  SetTooltipText(const LWString* pText);

    // --- drawing ---
    // 0x654D10: draw the flat quad (vertices 5..8) in dwColor (alpha from its top byte); returns the
    // text-board alpha, which is restored.
    unsigned char DrawFlatBuffered(DWORD dwColor);

    // --- animation ---
    // 0x655110: take the settings, cut byFrameCount frames of nFrameWidth x nFrameHeight from the
    // sheet into the frame list, and hide the window until the animation is sought.
    int   SetAnimationFrames(const SIFAnimSettings* pSettings, unsigned int nFrameWidth,
                             unsigned int nFrameHeight);
    // 0x652E50
    SIFAnimSettings* GetAnimationSettings() { return &m_animSettings; }
    // 0x654730: jump the animation to dwTime milliseconds and schedule the next timer.
    void  SeekAnimationTime(DWORD dwTime);
    // 0x654390: show the next frame (or schedule the restart after the last one).
    void  AdvanceAnimationFrame();
    // 0x652E10: kill the animation timers and hide the window.
    void  StopAnimationTimers();

public:
    // +0x84 .. +0x183 CTextBoard sub-object
    CIFWnd*         m_pResizer;            // +0x184 the CIFWndResizer child (CreateResizer)
    DWORD           m_dwStyle;             // +0x188 style bits: 0x20 no colour quads / text board,
                                           //        0x80 tooltip on hover
    RECT            m_rcMargins;           // +0x18C client margins {left, top, right, bottom}
    LWString        m_wstrText;            // +0x19C window text (SetText / GetText)
    unsigned char   m_by1B8;               // +0x1B8 (ctor 0; read by derived windows)
    unsigned char   m_by1B9;               // +0x1B9 (ctor 0; read by derived windows)
    unsigned char   m_pad1BA[2];           // +0x1BA
    CInterfaceResource m_resource;         // +0x1BC layout record (child windows by control id)
    DWORD_PTR           m_dw1EC;               // +0x1EC (ctor 0; read by derived windows)
    BOOL            m_bConsumeMouse;       // +0x1F0 mouse messages count as handled (ctor 1)
    DWORD           m_dwBackColor;         // +0x1F4 back colour quad drawn before the text board (0 = none)
    DWORD           m_dwFrontColor;        // +0x1F8 front colour quad drawn after it (0 = none)
    float           m_fExtentMulX;         // +0x1FC quad width = window width * this (1.0)
    float           m_fExtentMulY;         // +0x200 quad height = window height * this (1.0)
    DWORD           m_dwTooltipAnchor;     // +0x204 bubble placement (PositionHelperBubble)
    unsigned char   m_bIgnoreParentAlpha;  // +0x208
    unsigned char   m_pad209[3];           // +0x209
    int             m_nFadeVisibilityMode; // +0x20C 1: fades show / hide the window (SetFadeMode)
    LWString        m_wstrTooltip;         // +0x210 tooltip text
    SIFUvQuad       m_uvQuad;              // +0x22C texture coordinates of the fill quad
    SIFVertex       m_aVertices[10];       // +0x24C 0..3 fill quad, 4 its copy, 5..9 flat quad / outline
    unsigned char   m_byProperty;          // +0x33C (SetByteProperty / GetByteProperty)
    unsigned char   m_bAnimating;          // +0x33D a frame animation is set up
    unsigned char   m_pad33E[2];           // +0x33E
    SIFAnimSettings m_animSettings;        // +0x340
    LVector<SIFUvQuad>::Type m_animFrames; // +0x35C frame texture coordinates

    enum
    {
        STYLE_NO_DRAW = 0x20,    // DispatchEnabledPhases skips the colour quads and the text board
        STYLE_TOOLTIP = 0x80,    // hover shows the tooltip (OnWndMessage / SetTooltipText)
    };

private:
    CIFWnd(const CIFWnd&);            // not defined
    CIFWnd& operator=(const CIFWnd&); // not defined
};

C_ASSERT(sizeof(CIFWnd) == 0x36C);
C_ASSERT(offsetof(CIFWnd, m_pResizer)           == 0x184);
C_ASSERT(offsetof(CIFWnd, m_dwStyle)            == 0x188);
C_ASSERT(offsetof(CIFWnd, m_rcMargins)          == 0x18C);
C_ASSERT(offsetof(CIFWnd, m_wstrText)           == 0x19C);
C_ASSERT(offsetof(CIFWnd, m_by1B8)              == 0x1B8);
C_ASSERT(offsetof(CIFWnd, m_resource)           == 0x1BC);
C_ASSERT(offsetof(CIFWnd, m_dw1EC)              == 0x1EC);
C_ASSERT(offsetof(CIFWnd, m_bConsumeMouse)      == 0x1F0);
C_ASSERT(offsetof(CIFWnd, m_dwBackColor)        == 0x1F4);
C_ASSERT(offsetof(CIFWnd, m_dwFrontColor)       == 0x1F8);
C_ASSERT(offsetof(CIFWnd, m_fExtentMulX)        == 0x1FC);
C_ASSERT(offsetof(CIFWnd, m_fExtentMulY)        == 0x200);
C_ASSERT(offsetof(CIFWnd, m_dwTooltipAnchor)    == 0x204);
C_ASSERT(offsetof(CIFWnd, m_bIgnoreParentAlpha) == 0x208);
C_ASSERT(offsetof(CIFWnd, m_nFadeVisibilityMode)== 0x20C);
C_ASSERT(offsetof(CIFWnd, m_wstrTooltip)        == 0x210);
C_ASSERT(offsetof(CIFWnd, m_uvQuad)             == 0x22C);
C_ASSERT(offsetof(CIFWnd, m_aVertices)          == 0x24C);
C_ASSERT(offsetof(CIFWnd, m_byProperty)         == 0x33C);
C_ASSERT(offsetof(CIFWnd, m_bAnimating)         == 0x33D);
C_ASSERT(offsetof(CIFWnd, m_animSettings)       == 0x340);
C_ASSERT(offsetof(CIFWnd, m_animFrames)         == 0x35C);

// 0x653950 (IFWnd.cpp): printf-style formatting (up to 4096 characters) into a function-static wide
// string; its text, valid until the next call.
const wchar_t* FormatToStaticWString(const wchar_t* pszFormat, ...);

// 0x00EE9808: the CIFWnd runtime-class record (defined in CIFWnd.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFWndRuntimeClass;

// 0x00D9E6CC: the CIFWnd message map (CIFWnd.cpp), the base map of its derived classes' maps.
extern SMsgMap g_CIFWndMessageMap;
