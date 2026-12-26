#pragma once

#include <windows.h>          // RECT
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString
#include "CIFStretchWnd.h"
#include "CIFTextBox.h"      // m_pTextBox (the users size it through the bubble)


// CIFHelperBubbleWindow (RTTI .?AVCIFHelperBubbleWindow@@): the tooltip bubble of the game interface
// (one instance, CGInterface+0x730). A CIFStretchWnd frame around a text box; the layout
// resinfo\ifhelpbubblewindow.txt adds the text box (control 10) and three marks (controls 11 / 12 / 13:
// two item signs and a diamond) that can stand in front of a text line. An optional PML child (control
// 100) shows a formatted text below the lines. Own members +0x7C4..+0x7EF, sizeof 0x7F0 (factory
// CreateObject 0x776B20 allocates 2032 bytes). Runtime-class record 0xEEBFDC (registered at 0xD710C0
// under CIFStretchWnd's 0xEECB94).
//
// Primary vtable 0xDB8B24 (49 slots, CIFStretchWnd's layout); overrides:
//   0 0x776970 GetClassMetadataAddress   1 0x776B10 GetClassMetadataValue   2 0x776B90 ~CIFHelperBubbleWindow
//  10 0x776EA0 OnCreate                 13 0x776BB0 DispatchEnabledPhases
// Secondary (CTextBoard, 0xDB8ADC): only slot 0 0x776B00 (dtor thunk).
class CIFHelperBubbleWindow : public CIFStretchWnd
{
public:
    // --- CIFStretchWnd slot overrides ---
    // slot 0 (0x776970): the CIFHelperBubbleWindow runtime-class record (0xEEBFDC).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x776B10): the record's +0x0C dword (0xEEBFE8, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x776980 (scalar deleting 0x776B90 frees through MemCacheFree).
    virtual ~CIFHelperBubbleWindow();
    // slot 10 (0x776EA0): build the layout, set up the text box and the marks, the tooltip frame
    // (8 x 8 pieces, com_tooltip_corner / com_tooltip_edge); AL=1.
    virtual char OnCreate(int nParam);
    // slot 13 (0x776BB0): the CIFStretchWnd draw; hide when the cursor is over the bubble; the flat
    // background and the frame at the last placed centre.
    virtual int DispatchEnabledPhases();

public:
    // 0x776930: CIFStretchWnd(), no PML child, zero text size.
    CIFHelperBubbleWindow();

    // 0x776B20: factory create entry of the runtime-class record: MemCacheAlloc(0x7F0) + ctor; NULL
    // when the allocation fails.
    static CIFHelperBubbleWindow* CreateObject();
    // 0x776910: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFHelperBubbleWindow* pObject);

    // 0x776A00: drop the PML child, hide the three marks and clear the text box. Clear's result (1).
    char ResetBubble();
    // 0x7769A0: hide the three marks and replace the text box text by strText in one colour.
    char SetTipText(const LWString& strText, DWORD dwData, DWORD dwColor, DWORD dwMaskValue);
    // 0x776A60: show / hide the two item signs (only when both exist).
    void SetItemSignsVisible(unsigned char bFirst, unsigned char bSecond);
    // 0x776AA0: show / hide the two item signs and the diamond (only when all three exist).
    void SetMarksVisible(unsigned char bFirst, unsigned char bSecond, unsigned char bDiamond);
    // 0x776D20: add a text line. With bItemSign the first item sign is shown (the diamond hidden) and
    // the line is indented by spaces to the sign's width.
    char AddTextLine(const LWString& strText, DWORD dwData, DWORD dwColor, char bItemSign,
                     DWORD dwMaskValue);
    // 0x7771E0: add a text line. With bDiamond the diamond is shown in dwColor in front of the line
    // (the line indented to its width) at the line's height.
    char AddDiamondTextLine(const LWString& strText, DWORD dwData, DWORD dwColor, char bDiamond,
                            DWORD dwMaskValue);
    // 0x777390: replace the PML child by one showing strText (200 wide, 400 for language 4) below the
    // text lines, and add blank lines to make room for it. 1.
    char SetPmlText(const LWString& strText);
    // 0x777020: size the bubble to its text: the widest line (and the PML child), the row height 14
    // for one line / 18 for more, the frame's stretch area, and move the marks to the top left (the
    // diamond down by its line offset, which is then reset).
    void ResizeToText();
    // 0x776C00: place the bubble next to the window rectangle *pTarget ({x, y, cx, cy}): anchor 1
    // above it (40 px up), otherwise to its right (or left when the screen ends) 8 px down, kept 15 px
    // above the bottom of the screen; alpha 196; the frame centred on it.
    void PositionNear(const RECT* pTarget, DWORD dwAnchor);

    enum
    {
        CONTROL_TEXT       = 10,
        CONTROL_ITEM_SIGN1 = 11,
        CONTROL_ITEM_SIGN2 = 12,
        CONTROL_DIAMOND    = 13,
        CONTROL_PML        = 100,
        ANCHOR_ABOVE       = 1,
    };

public:
    CIFTextBox* m_pTextBox;         // +0x7C4 the text lines (control 10)
    CIFWnd*     m_pPml;             // +0x7C8 the PML child of SetPmlText (CIFPML, unported), or NULL
    int         m_nTextWidth;       // +0x7CC the widest line (ResizeToText)
    int         m_nTextHeight;      // +0x7D0 the lines' height (ResizeToText)
    DWORD       m_dw7D4;            // +0x7D4 (0; no access found)
    DWORD       m_dw7D8;            // +0x7D8 (no access found)
    CIFWnd*     m_pTargetWnd;       // +0x7DC the window the tooltip describes (CIFWnd::ShowTooltip)
    CIFWnd*     m_pItemSign1;       // +0x7E0 control 11
    CIFWnd*     m_pItemSign2;       // +0x7E4 control 12
    CIFWnd*     m_pDiamond;         // +0x7E8 control 13
    int         m_nDiamondOffsetY;  // +0x7EC the diamond's line offset (AddDiamondTextLine)

private:
    CIFHelperBubbleWindow(const CIFHelperBubbleWindow&);            // not defined
    CIFHelperBubbleWindow& operator=(const CIFHelperBubbleWindow&); // not defined
};

C_ASSERT(sizeof(CIFHelperBubbleWindow) == 0x7F0);
C_ASSERT(offsetof(CIFHelperBubbleWindow, m_pTextBox)        == 0x7C4);
C_ASSERT(offsetof(CIFHelperBubbleWindow, m_pPml)            == 0x7C8);
C_ASSERT(offsetof(CIFHelperBubbleWindow, m_nTextWidth)      == 0x7CC);
C_ASSERT(offsetof(CIFHelperBubbleWindow, m_nTextHeight)     == 0x7D0);
C_ASSERT(offsetof(CIFHelperBubbleWindow, m_pTargetWnd)      == 0x7DC);
C_ASSERT(offsetof(CIFHelperBubbleWindow, m_pItemSign1)      == 0x7E0);
C_ASSERT(offsetof(CIFHelperBubbleWindow, m_pDiamond)        == 0x7E8);
C_ASSERT(offsetof(CIFHelperBubbleWindow, m_nDiamondOffsetY) == 0x7EC);

// 0x00EEBFDC: the CIFHelperBubbleWindow runtime-class record (defined in CIFHelperBubbleWindow.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFHelperBubbleWindowRuntimeClass;
