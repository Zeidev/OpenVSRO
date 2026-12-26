#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "CIFMainFrame.h"

class CIFTextBox;
class CIFVerticalScroll;
class CIFEdit;
class CIFSliderCtrl;
struct SGWndRuntimeClass;

// CIFSupporterChatWnd (RTTI .?AVCIFSupporterChatWnd@@, IFSupporterChatWnd.cpp): the training-camp
// (supporter) chat window ("resinfo\ifsupporterchatwnd.txt", the interface's window 161): the chat
// lines (text box 13 with its scroll bar 16), the camp members (list 11 with scroll bar 15, hidden while
// collapsed), the input line (edit 14, chat type 16) and a transparency slider (19). It is resizable
// (552 x 411 at most); ResizeLayout moves every control from the offsets taken in OnCreate.
// sizeof 0x888 (the factory CreateObject 0x563670 allocates 2184 bytes). Runtime-class record 0xEE7AE0
// (registered at 0xD65D90, deleter 0x562DE0), base CIFMainFrame.
//
// Primary vtable 0xD8A05C (CIFMainFrame's 50 slots); overrides:
//   0 0x562E70 GetClassMetadataAddress   1 0x563660 GetClassMetadataValue   2 0x5636E0 ~CIFSupporterChatWnd
//   3 0x562E10 GetSharedDispatchMetadata 10 0x563990 OnCreate              36 0x563560 OnMouseWheel
// Message map 0xD89FF8: the resize message OnResized 0x563700, the expand button ToggleExpanded
// 0x563520, the slider OnTransparencyChanged 0x562EA0, the keys OnKeyDown 0x564410.
class CIFSupporterChatWnd : public CIFMainFrame
{
public:
    enum
    {
        CONTROL_FRAME_10     = 10,
        CONTROL_MEMBER_LIST  = 11,
        CONTROL_FRAME_12     = 12,
        CONTROL_CHAT         = 13,
        CONTROL_INPUT        = 14,
        CONTROL_MEMBER_SCROLL = 15,
        CONTROL_CHAT_SCROLL  = 16,
        CONTROL_FRAME_17     = 17,
        CONTROL_SLIDER       = 19,
        CONTROL_FRAME_20     = 20,
        CONTROL_BAR_21       = 21,
        CONTROL_BAR_22       = 22,
        MAX_WIDTH            = 552,
        MAX_HEIGHT           = 411,
        CHAT_TYPE_SUPPORTER  = 16,
    };

    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x562E70): the CIFSupporterChatWnd runtime-class record (0xEE7AE0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x563660): the record's +0x0C dword (0xEE7AEC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x562E80 (scalar deleting 0x5636E0 frees through MemCacheFree).
    virtual ~CIFSupporterChatWnd();
    // slot 3 (0x562E10): the message map 0xD89FF8.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x563990): the resizer, the layout, the control offsets, the two text boxes with their
    // scroll bars, the transparency slider (50..255, at 255), the layout at the current size. AL=1.
    virtual char OnCreate(int nParam);
    // slot 36 (0x563560): the wheel scrolls the chat one line up (forward) or down. 1.
    virtual int OnMouseWheel(int nKeys, int nDelta, int x, int y);

public:
    // 0x562E20
    CIFSupporterChatWnd();

    // 0x563670: factory create entry of the runtime-class record: MemCacheAlloc(0x888) + ctor; NULL
    // when the allocation fails.
    static CIFSupporterChatWnd* CreateObject();
    // 0x562DE0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFSupporterChatWnd* pObject);

    // 0x563730 (also from the chat answer 0x876700): a chat line pszText in dwColor.
    void SendChatLine(const wchar_t* pszText, DWORD dwColor, BYTE byArg);
    // 0x564160: an ANSI chat line pszText in dwColor.
    void AppendChatMessage(const char* pszText, DWORD dwColor, BYTE byArg);
    // 0x564370 (CGInterface 0x777A20): the camp members listed (the ones without the +0x74 flag).
    void RefreshSupporterList();

    // --- message-map handlers ---
    // 0x562EA0: the slider moved: the window and the input line take the alpha (50..255).
    void OnTransparencyChanged(const int* pInfo, int nArg);
    // 0x563520: the member list shown / hidden; the layout redone.
    void ToggleExpanded();
    // 0x563700: the window resized to cx x cy.
    void OnResized(int nArg, int cx, int cy);
    // 0x564410: while the input line has the focus: Enter sends the line (request 0x7025, chat type 16;
    // the debug slash commands, the text filter), Escape gives the focus back to the game, Tab is
    // swallowed. 1 when handled.
    int  OnKeyDown(UINT nChar, UINT nRepeat, UINT nFlags);

private:
    // 0x562F00: every control placed for the window size cx x cy (clamped to the created size and
    // 552 x 411).
    void ResizeLayout(int cx, int cy);
    // 0x5635A0: the keyboard focus back to the game window.
    void RestoreGameFocus();

public:
    // The rects below are {x, y, cx, cy} (CGWnd::GetRect); the controls' x / y relative to the window.
    BYTE                m_bExpanded;        // +0x7BC the member list shown (ctor 1)
    BYTE                m_abyPad7BD[3];
    RECT                m_rcWindow;         // +0x7C0 the window as created (the minimum size)
    RECT                m_rcFrame10;        // +0x7D0 control 10
    RECT                m_rcMemberList;     // +0x7E0 control 11
    RECT                m_rcMemberScroll;   // +0x7F0 control 15
    RECT                m_rcFrame12;        // +0x800 control 12
    RECT                m_rcChat;           // +0x810 control 13
    RECT                m_rcChatScroll;     // +0x820 control 16
    RECT                m_rcInput;          // +0x830 control 14
    RECT                m_rcFrame20;        // +0x840 control 20
    RECT                m_rcFrame17;        // +0x850 control 17 (not used by ResizeLayout)
    RECT                m_rcSlider;         // +0x860 control 19
    CIFTextBox*         m_pChat;            // +0x870 control 13
    CIFVerticalScroll*  m_pChatScroll;      // +0x874 control 16
    CIFTextBox*         m_pMemberList;      // +0x878 control 11
    CIFVerticalScroll*  m_pMemberScroll;    // +0x87C control 15
    CIFEdit*            m_pInput;           // +0x880 control 14
    CIFSliderCtrl*      m_pSlider;          // +0x884 control 19

private:
    CIFSupporterChatWnd(const CIFSupporterChatWnd&);            // not defined
    CIFSupporterChatWnd& operator=(const CIFSupporterChatWnd&); // not defined
};

C_ASSERT(sizeof(CIFSupporterChatWnd) == 0x888);
C_ASSERT(offsetof(CIFSupporterChatWnd, m_bExpanded)      == 0x7BC);
C_ASSERT(offsetof(CIFSupporterChatWnd, m_rcWindow)       == 0x7C0);
C_ASSERT(offsetof(CIFSupporterChatWnd, m_rcFrame12)      == 0x800);
C_ASSERT(offsetof(CIFSupporterChatWnd, m_rcSlider)       == 0x860);
C_ASSERT(offsetof(CIFSupporterChatWnd, m_pChat)          == 0x870);
C_ASSERT(offsetof(CIFSupporterChatWnd, m_pInput)         == 0x880);
C_ASSERT(offsetof(CIFSupporterChatWnd, m_pSlider)        == 0x884);

// 0x00EE7AE0: the CIFSupporterChatWnd runtime-class record (defined in CIFSupporterChatWnd.cpp).
extern SGWndRuntimeClass g_CIFSupporterChatWndRuntimeClass;
