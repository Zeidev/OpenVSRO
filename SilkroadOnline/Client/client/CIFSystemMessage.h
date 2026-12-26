#pragma once

#include <stddef.h>           // offsetof
#include "CIFWnd.h"

struct SGWndRuntimeClass;
class CIFChatOptionBoard;
class CIFTextBox;
class CIFVerticalScroll;

// CIFSystemMessage (RTTI .?AVCIFSystemMessage@@): the system message window (CGInterface control 68,
// layout resinfo\ifsystemmessage.txt) at the bottom right of the screen: a text box (control 19, 100
// lines kept) with its scroll bar (24), the frame pieces (5, 6, 7), the filter button (13) opening the
// channel filter panel (CIFChatOptionBoard, control 50) and the size button (15) cycling the height
// through 1 .. 6 steps of 42 pixels (3 lines each). sizeof 0x38C (the factory CreateObject 0x7B8710
// allocates 908 bytes). Runtime-class record 0xEEC268 (registered at 0xD71E20, deleter 0x7B8420),
// base CIFWnd.
//
// Primary vtable 0xDBDACC (CIFWnd's 49 slots); overrides:
//   0 0x7B84B0 GetClassMetadataAddress   1 0x7B8700 GetClassMetadataValue   2 0x7B8780 ~CIFSystemMessage
//   3 0x7B8440 GetSharedDispatchMetadata 10 0x7BC150 OnCreate               36 0x7B86B0 OnMouseWheel
// Secondary (CTextBoard): only slot 0 0x7B86F0 (dtor thunk).
// Message map 0xDBDA78: OnSizeButton 0x7B89C0, OnFilterButton 0x7B8680.
// DispatchSystemMessage 0x7B8B40 turns CGInterface::ShowSystemMessage's (type, text id) pair into a text
// key and shows it (s_aTexts holds the original's ~700-case switch as a sorted table).
class CIFSystemMessage : public CIFWnd
{
public:
    enum
    {
        CONTROL_FRAME_5         = 5,
        CONTROL_FRAME_6         = 6,
        CONTROL_FRAME_7         = 7,
        CONTROL_FILTER_BUTTON   = 13,
        CONTROL_SIZE_BUTTON     = 15,
        CONTROL_TEXT_BOX        = 19,
        CONTROL_SCROLL          = 24,
        CONTROL_FILTER_BOARD    = 50,

        MAX_SIZE_STEP           = 6,
        LINES_PER_STEP          = 3,
        PIXELS_PER_STEP         = 42,
        MAX_LINES               = 100,
        FULL_ALPHA              = 255,
    };

    // The system message channels (CGInterface::ShowSystemMessageByType's nType).
    enum
    {
        CHANNEL_ALWAYS_0        = 0,
        CHANNEL_NOTICE          = 6,
        CHANNEL_ALSO_FILTER_5   = 7,
    };

    // What DispatchSystemMessage does with the text of a (type, text id) pair (STextEntry::byActions).
    enum
    {
        TEXT_NONE               = 0x00,     // nothing (the key is read but not shown)
        TEXT_NOTIFY             = 0x01,     // the screen notification (CGInterface::ShowNotificationIfNonEmpty)
        TEXT_WINDOW             = 0x02,     // a line in this window in the caller's colour and channel
        TEXT_CHANNEL_4          = 0x04,     // a line of channel 4 (CGInterface::ShowSystemMessageByType)
        TEXT_CHANNEL_5          = 0x08,     // a line of channel 5
    };

    // One (type, text id) case of DispatchSystemMessage: its text key and what is done with the text.
    struct STextEntry
    {
        BYTE            byType;
        WORD            wTextId;
        BYTE            byActions;          // TEXT_*
        const wchar_t*  pszKey;             // UIIT_* text key (L"" for the empty text)
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x7B84B0): the CIFSystemMessage runtime-class record (0xEEC268).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7B8700): the record's +0x0C dword (0xEEC274, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7B84C0 (scalar deleting 0x7B8780 frees through MemCacheFree).
    virtual ~CIFSystemMessage();
    // slot 3 (0x7B8440): the message map 0xDBDA78.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x7BC150): the layout, the controls, the text box (14-pixel rows, bottom aligned,
    // indented wrapped lines, 100 lines) linked to the bar, the button tooltips, the size; the controls
    // shown unless the game option 7 hides them. AL=1.
    virtual char OnCreate(int nParam);
    // slot 36 (0x7B86B0): the wheel scrolls the text a line up / down. 1.
    virtual int OnMouseWheel(int nKeys, int nDelta, int x, int y);

public:
    // 0x7B8450
    CIFSystemMessage();

    // 0x7B8710: factory create entry of the runtime-class record: MemCacheAlloc(0x38C) + ctor; NULL
    // when the allocation fails.
    static CIFSystemMessage* CreateObject();
    // 0x7B8420: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFSystemMessage* pObject);

    // --- message-map handlers ---
    // 0x7B89C0: the next height step (1 .. 6, then back to 1).
    void OnSizeButton();
    // 0x7B8680: the filter panel shown / hidden.
    void OnFilterButton();

    // 0x7B84E0: the frame pieces, the buttons, the scroll bar (not at the 1-step height) and the shown
    // filter panel shown (bShow) or hidden.
    void SetControlsVisible(BYTE bShow);
    // 0x7B8590
    BYTE AreControlsVisible() const { return m_bControlsVisible; }
    // 0x7B85A0: (x, y) is over the window or over the shown filter panel.
    bool HitTest(int x, int y);
    // 0x7B85F0: channel nType is shown: 0 and 6 always, 1 .. 5 and 7 by the filter panel's boxes (7
    // with 5), others never.
    bool IsMessageTypeEnabled(int nType);
    // 0x7B87A0: the window at the bottom right of the screen with the height of m_nSizeStep steps;
    // the text box, the bar and the frame pieces follow.
    void Layout();
    // 0x7B89E0: a non-empty text line (nAlpha 255 only) of channel nType (1 .. 5 only when enabled)
    // into the text box in dwColor.
    void AppendFilteredMessage(int nAlpha, DWORD dwColor, const wchar_t* pszText, int nType, int nMaskValue);
    // 0x7B8B40 (CGInterface::ShowSystemMessage): the text of the (cType, wTextId) pair shown as the
    // pair's entry in s_aTexts says; a few pairs pick their key at run time (race, server, fortress war)
    // or format their text. A pair without an entry shows nothing for the types 1 .. 24 (but 3, 6, 9,
    // 15 and 23) and the empty text (no line) for the others. dwColor / nType / nMaskValue go to
    // AppendFilteredMessage.
    void DispatchSystemMessage(char cType, WORD wTextId, DWORD dwColor, int nType, int nMaskValue);

private:
    // (part of 0x7B8B40) the text of pszKey shown as byActions (TEXT_*) says.
    void ShowText(BYTE byActions, const wchar_t* pszKey, DWORD dwColor, int nType, int nMaskValue);
    // (part of 0x7B8B40) the s_aTexts entry of (byType, wTextId); NULL when there is none.
    static const STextEntry* FindText(BYTE byType, WORD wTextId);
    // (part of 0x7B8B40) the types whose pairs without an entry show nothing.
    static bool IsSilentType(char cType);

    // The (type, text id) table of DispatchSystemMessage, sorted by type then text id.
    static const STextEntry s_aTexts[];
    static const size_t     s_nTexts;

public:
    BYTE                    m_bControlsVisible;     // +0x36C SetControlsVisible
    BYTE                    m_abyPad36D[3];         // +0x36D
    int                     m_nSizeStep;            // +0x370 1 .. 6 (ctor 2)
    int                     m_nVisibleLines;        // +0x374 3 per step (ctor 6)
    CIFWnd*                 m_pFilterButton;        // +0x378 control 13
    CIFWnd*                 m_pSizeButton;          // +0x37C control 15
    CIFChatOptionBoard*     m_pFilterBoard;         // +0x380 control 50
    CIFTextBox*             m_pTextBox;             // +0x384 control 19
    CIFVerticalScroll*      m_pScroll;              // +0x388 control 24

private:
    CIFSystemMessage(const CIFSystemMessage&);            // not defined
    CIFSystemMessage& operator=(const CIFSystemMessage&); // not defined
};

C_ASSERT(sizeof(CIFSystemMessage) == 0x38C);
C_ASSERT(offsetof(CIFSystemMessage, m_bControlsVisible) == 0x36C);
C_ASSERT(offsetof(CIFSystemMessage, m_nSizeStep)        == 0x370);
C_ASSERT(offsetof(CIFSystemMessage, m_pFilterButton)    == 0x378);
C_ASSERT(offsetof(CIFSystemMessage, m_pFilterBoard)     == 0x380);
C_ASSERT(offsetof(CIFSystemMessage, m_pScroll)          == 0x388);

// 0x00EEC268: the CIFSystemMessage runtime-class record (defined in CIFSystemMessage.cpp).
extern SGWndRuntimeClass g_CIFSystemMessageRuntimeClass;
