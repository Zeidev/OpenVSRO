#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString / LVector
#include "CIFFrame.h"

class CIFTextBox;
class CIFVerticalScroll;

// CIFChatModule (RTTI .?AVCIFChatModule@@): a small chat panel (layout resinfo\ifchatmodule.txt): the
// chat lines (text box 2 with its scroll bar 3), a list of participants (text box 4 with its scroll bar
// 5) and the input line (1). Enter sends the input as a chat message of the module's chat type
// (request 0x7025), Escape gives the focus back to the game. Used by the stall window. sizeof 0x7D4
// (the factory CreateObject 0x65AE20 allocates 2004 bytes). Runtime-class record 0xEE9988 (registered
// at 0xD6B7A0, deleter 0x65AC10), base CIFFrame.
//
// Primary vtable 0xD9F954 (CIFFrame's 50 slots); overrides:
//   0 0x65ACA0 GetClassMetadataAddress   1 0x65AE10 GetClassMetadataValue   2 0x65AE90 ~CIFChatModule
//   3 0x65AC40 GetSharedDispatchMetadata 10 0x65B510 OnCreate             36 0x65AD00 OnMouseWheel
// Secondary (CTextBoard, 0xD9F90C).
// Message map 0xD9F8EC (entries 0xEB71C8, filled by the dynamic initializer 0xD6B7B0): OnChatKey
// (0x65B720, WM_CHAR), OnChatScrollChanged (0x65ACD0, scroll bar 3).
class CIFChatModule : public CIFFrame
{
public:
    // --- CIFFrame slot overrides ---
    // slot 0 (0x65ACA0): the CIFChatModule runtime-class record (0xEE9988).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x65AE10): the record's +0x0C dword (0xEE9994, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x65ACB0 (scalar deleting 0x65AE90 frees through MemCacheFree).
    virtual ~CIFChatModule();
    // slot 3 (0x65AC40): the message map 0xD9F8EC.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x65B510): CIFFrame's, the layout, the two text boxes set up and linked to their scroll
    // bars; AL=1.
    virtual char OnCreate(int nParam);
    // slot 36 (0x65AD00): the wheel scrolls the chat lines one line up (forward) or down; handled.
    virtual int OnMouseWheel(int nKeys, int nDelta, int x, int y);

public:
    // 0x65AC50
    CIFChatModule();

    // 0x65AE20: factory create entry of the runtime-class record: MemCacheAlloc(0x7D4) + ctor; NULL
    // when the allocation fails.
    static CIFChatModule* CreateObject();
    // 0x65AC10: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFChatModule* pObject);

    // 0x65AD40 / 0x65AD50: lay out the chat lines' / the participants' scroll bar (track length, range
    // nMin .. nMax, line step).
    void InitChatScrollBar(short nTrackLength, int nMin, int nMax, int nLineStep);
    void InitUserScrollBar(short nTrackLength, int nMin, int nMax, int nLineStep);
    // 0x65AD60: the keyboard focus back to the game window (the parent window gets the window focus).
    void ReturnFocusToGame();
    // 0x65AD90: the chat type of the messages sent (CGInterface's chat types; 9 for the stall).
    BYTE SetChatType(BYTE byChatType) { m_byChatType = byChatType; return byChatType; }
    // 0x65ADA0: add a participant.
    void AddUser(const LWString* pName);
    // 0x65B040: remove the first participant named *pName.
    void RemoveUser(const LWString* pName);
    // 0x65B2B0: no chat lines, no participants, an empty input line.
    void ClearChat();
    // 0x65B370: add a chat line in dwColor and scroll to the newest lines.
    void AppendChatText(const wchar_t* pszText, DWORD dwColor);
    // 0x65BA30: every participant's name into *pOut (cleared first).
    void CollectUsers(LVector<LWString>::Type* pOut);

    // --- message-map handlers ---
    // 0x65B720 (WM_CHAR): Enter sends the input line (an empty one gives the focus back, a filtered one
    // shows the filter message); Escape (while this window has the focus) gives the focus back. 1 when
    // handled.
    int  OnChatKey(UINT nChar, UINT nRepeat, UINT nFlags);
    // 0x65ACD0 (scroll bar 3, position changed): the chat lines follow the scroll bar.
    void OnChatScrollChanged(const int* pInfo, const void* pArgument);

    enum
    {
        CONTROL_INPUT       = 1,
        CONTROL_CHAT        = 2,
        CONTROL_CHAT_SCROLL = 3,
        CONTROL_USERS       = 4,
        CONTROL_USER_SCROLL = 5
    };

public:
    BYTE                m_byChatType;            // +0x7B0 SetChatType
    BYTE                abyReserved7B1[3];
    CIFVerticalScroll*  m_pChatScroll;           // +0x7B4 control 3
    CIFVerticalScroll*  m_pUserScroll;           // +0x7B8 control 5
    CIFWnd*             m_pInput;                // +0x7BC control 1 (the input line)
    CIFTextBox*         m_pUserList;             // +0x7C0 control 4
    int                 m_nChatVisibleRows;      // +0x7C4 (5)
    int                 m_nUserVisibleRows;      // +0x7C8 (6)
    int                 m_nChatMaxLines;         // +0x7CC (50; AppendChatText scrolls to this - 5)
    int                 m_nReserved7D0;          // +0x7D0 (8; not read)

private:
    CIFChatModule(const CIFChatModule&);            // not defined
    CIFChatModule& operator=(const CIFChatModule&); // not defined
};

C_ASSERT(sizeof(CIFChatModule) == 0x7D4);
C_ASSERT(offsetof(CIFChatModule, m_byChatType)       == 0x7B0);
C_ASSERT(offsetof(CIFChatModule, m_pChatScroll)      == 0x7B4);
C_ASSERT(offsetof(CIFChatModule, m_pUserScroll)      == 0x7B8);
C_ASSERT(offsetof(CIFChatModule, m_pInput)           == 0x7BC);
C_ASSERT(offsetof(CIFChatModule, m_pUserList)        == 0x7C0);
C_ASSERT(offsetof(CIFChatModule, m_nChatMaxLines)    == 0x7CC);
C_ASSERT(offsetof(CIFChatModule, m_nReserved7D0)     == 0x7D0);

// 0x00EE9988: the CIFChatModule runtime-class record (defined in CIFChatModule.cpp).
extern SGWndRuntimeClass g_CIFChatModuleRuntimeClass;
