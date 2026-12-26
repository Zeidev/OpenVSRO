#pragma once

#include <stddef.h>           // offsetof
#include "CIFFrame.h"
#include "BSLib/PoolStl.h"    // LWString

class CIFTextBox;
class CIFVerticalScroll;

// CIFGuildNotifyContents (RTTI .?AVCIFGuildNotifyContents@@): the notice text panel of the guild /
// training camp (layout resinfo\ifguildnotifycontents.txt): the text (control 6, a CIFTextBox of
// 18-pixel rows, 6 visible) with its scroll bar (5) and a title (4). Inside the training camp window
// (CIFApprenticeShip) it lays its pieces out itself and closing only hides it. sizeof 0x7BC
// (registration call 0xD6EBC0, factory 0x70B180, deleter 0x70AF90). Runtime-class record 0xEEB348, base
// CIFFrame.
//
// Primary vtable 0xDB038C (CIFFrame's 50 slots); overrides:
//   0 0x70AFE0 GetClassMetadataAddress   1 0x70B170 GetClassMetadataValue   2 0x70B1F0 ~CIFGuildNotifyContents
//   3 0x70AFB0 GetSharedDispatchMetadata 10 0x70B210 OnCreate   36 0x70B010 OnMouseWheel
// Secondary (CTextBoard) 0xDB0344: only the dtor thunk. Message map 0xDB0338: OnClose 0x70B100.
class CIFGuildNotifyContents : public CIFFrame
{
public:
    enum
    {
        CONTROL_FRAME_1     = 1,
        CONTROL_FRAME_2     = 2,
        CONTROL_FRAME_3     = 3,
        CONTROL_TITLE       = 4,
        CONTROL_SCROLL      = 5,    // CIFVerticalScroll
        CONTROL_TEXT        = 6,    // CIFTextBox
        VISIBLE_ROWS        = 6,
    };

    // --- CIFFrame slot overrides ---
    // slot 0 (0x70AFE0): the CIFGuildNotifyContents runtime-class record (0xEEB348).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x70B170): the record's +0x0C dword (0xEEB354, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x70AFF0 (scalar deleting 0x70B1F0 frees through MemCacheFree).
    virtual ~CIFGuildNotifyContents();
    // slot 3 (0x70AFB0): the CIFGuildNotifyContents message map (0xDB0338).
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x70B210): CIFFrame's, the layout (placed for the training camp window there), the
    // text box settings. AL=1.
    virtual char OnCreate(int nParam);
    // slot 36 (0x70B010): the wheel scrolls the text. 1.
    virtual int OnMouseWheel(int nKeys, int nDelta, int x, int y);

public:
    // 0x70AFC0
    CIFGuildNotifyContents();

    // 0x70B180: factory create entry of the runtime-class record: MemCacheAlloc(0x7BC) + ctor; NULL
    // when the allocation fails.
    static CIFGuildNotifyContents* CreateObject();
    // 0x70AF90: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFGuildNotifyContents* pObject);

    // 0x70B050: the notice *pText; the scroll bar covers the rows past the visible six, the text
    // scrolled to the top.
    void SetNoticeText(const LWString* pText);

    // --- message-map handler ---
    // 0x70B100: inside the training camp window the panel hides.
    void OnClose();
    // 0x70B130: the scroll bar moved: the text scrolled to its position (pMsg->lParam).
    int  OnScrollMessage(const MSG* pMsg, int nParam);

public:
    CIFTextBox*         m_pText;    // +0x7B0 control 6
    CIFVerticalScroll*  m_pScroll;  // +0x7B4 control 5
    CIFWnd*             m_pTitle;   // +0x7B8 control 4

private:
    CIFGuildNotifyContents(const CIFGuildNotifyContents&);            // not defined
    CIFGuildNotifyContents& operator=(const CIFGuildNotifyContents&); // not defined
};

C_ASSERT(sizeof(CIFGuildNotifyContents) == 0x7BC);
C_ASSERT(offsetof(CIFGuildNotifyContents, m_pText) == 0x7B0);
C_ASSERT(offsetof(CIFGuildNotifyContents, m_pTitle) == 0x7B8);

// 0x00EEB348: the CIFGuildNotifyContents runtime-class record (defined in CIFGuildNotifyContents.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFGuildNotifyContentsRuntimeClass;
