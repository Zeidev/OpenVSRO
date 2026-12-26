#pragma once

#include <windows.h>          // RECT
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString
#include "CNIFStretchWnd.h"

class CNIFTextBox;
class CNIFStatic;

// CNIFHelperBubbleWindow (RTTI .?AVCNIFHelperBubbleWindow@@): the sriflib twin of CIFHelperBubbleWindow,
// the tooltip bubble of the NIF windows (one instance, CNIFWnd::s_pTooltipWnd 0x111A030). A
// CNIFStretchWnd frame around a text box (control 10) with three marks that can stand in front of a
// line (controls 11 / 12 / 13: two item signs and a diamond). Own members +0x7A0..+0x7C7, sizeof 0x7C8
// (factory CreateObject 0x4967D0 allocates 1992 bytes). Runtime-class record 0x115E260 (registered at
// 0xD64E00 under CNIFStretchWnd's 0x115E2A0). The text and placement helpers work on the shared instance
// (free functions of the original, static members here).
//
// Primary vtable 0xE1933C (50 slots, CNIFStretchWnd's layout); overrides:
//   0 0x4967B0 GetClassMetadataAddress   1 0x4967C0 GetClassMetadataValue   2 0x4968C0 ~CNIFHelperBubbleWindow
//  10 0x496910 OnCreate                 13 0x496C00 DispatchEnabledPhases
// Secondary (CNIFTextBoard, 0xE1940C): only slot 0 0x4977B0 (dtor thunk).
class CNIFHelperBubbleWindow : public CNIFStretchWnd
{
public:
    // --- CNIFStretchWnd slot overrides ---
    // slot 0 (0x4967B0): the CNIFHelperBubbleWindow runtime-class record (0x115E260).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x4967C0): the record's +0x0C dword (0x115E26C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor (inlined; scalar deleting 0x4968C0 frees through MemCacheFree).
    virtual ~CNIFHelperBubbleWindow();
    // slot 10 (0x496910): the text box and the three marks, the tooltip frame (8 x 8 pieces,
    // com_tooltip_corner / com_tooltip_edge); AL=1.
    virtual char OnCreate(int nParam);
    // slot 13 (0x496C00): the pre overlay (when set), the text board, the frame, the flat background, the
    // text board's box at the last placed centre; hidden when its layout or its target window is.
    virtual int DispatchEnabledPhases();

public:
    // Inlined into CreateObject: CNIFStretchWnd() (0x498E20), zero text size.
    CNIFHelperBubbleWindow();

    // 0x4967D0: factory create entry of the runtime-class record: MemCacheAlloc(0x7C8) + ctor; NULL
    // when the allocation fails.
    static CNIFHelperBubbleWindow* CreateObject();
    // 0x496860: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFHelperBubbleWindow* pObject);

    // 0x496C90 (this in ESI): size the bubble to its text: the widest line, the row height 14 for one
    // line / 18 for more, the frame's stretch area, and move the marks to the top left (the diamond down
    // by its line offset, which is then reset).
    void ResizeToText();

    // 0x4972B0 (free in the original): on the shared bubble, hide the three marks and replace the text
    // by *pText in white (state value 1). 1.
    static char ShowText(const LWString* pText);
    // 0x497350 (free; the rectangle in EAX): place the shared bubble next to the window rectangle
    // *pTarget ({x, y, cx, cy}): anchor 1 above it (40 px up), otherwise to its right (or left when the
    // screen ends) 8 px down, kept 15 px above the bottom of the screen; alpha 196; the frame centred
    // on it.
    static void PositionNear(const RECT* pTarget, DWORD dwAnchor);

    enum
    {
        CONTROL_TEXT       = 10,
        CONTROL_ITEM_SIGN1 = 11,
        CONTROL_ITEM_SIGN2 = 12,
        CONTROL_DIAMOND    = 13,
        ANCHOR_ABOVE       = 1,
    };

public:
    CNIFTextBox* m_pTextBox;         // +0x7A0 the text lines (control 10)
    int          m_nTextWidth;       // +0x7A4 the widest line (ResizeToText)
    int          m_nTextHeight;      // +0x7A8 the lines' height (ResizeToText)
    DWORD        m_dw7AC;            // +0x7AC (0; no access found)
    DWORD        m_dw7B0;            // +0x7B0 (no access found)
    CNIFWnd*     m_pTargetWnd;       // +0x7B4 the window the tooltip describes (CNIFWnd::ShowTooltip)
    CNIFStatic*  m_pItemSign1;       // +0x7B8 control 11 (com_itemsign.ddj)
    CNIFStatic*  m_pItemSign2;       // +0x7BC control 12 (com_itemsign.ddj)
    CNIFStatic*  m_pDiamond;         // +0x7C0 control 13 (com_diamond.ddj)
    int          m_nDiamondOffsetY;  // +0x7C4 the diamond's line offset (only the dead line adders set it)

private:
    CNIFHelperBubbleWindow(const CNIFHelperBubbleWindow&);            // not defined
    CNIFHelperBubbleWindow& operator=(const CNIFHelperBubbleWindow&); // not defined
};

C_ASSERT(sizeof(CNIFHelperBubbleWindow) == 0x7C8);
C_ASSERT(offsetof(CNIFHelperBubbleWindow, m_pTextBox)        == 0x7A0);
C_ASSERT(offsetof(CNIFHelperBubbleWindow, m_nTextWidth)      == 0x7A4);
C_ASSERT(offsetof(CNIFHelperBubbleWindow, m_nTextHeight)     == 0x7A8);
C_ASSERT(offsetof(CNIFHelperBubbleWindow, m_pTargetWnd)      == 0x7B4);
C_ASSERT(offsetof(CNIFHelperBubbleWindow, m_pItemSign1)      == 0x7B8);
C_ASSERT(offsetof(CNIFHelperBubbleWindow, m_pDiamond)        == 0x7C0);
C_ASSERT(offsetof(CNIFHelperBubbleWindow, m_nDiamondOffsetY) == 0x7C4);

// 0x0115E260: the CNIFHelperBubbleWindow runtime-class record (defined in CNIFHelperBubbleWindow.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFHelperBubbleWindowRuntimeClass;
