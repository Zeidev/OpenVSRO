#pragma once

#include <stddef.h>           // offsetof
#include "CIFFrame.h"

struct SGWndRuntimeClass;
class CIFStatic;
class CIFEdit;

// CIFWholeChat (RTTI .?AVCIFWholeChat@@): the global chat window a global chat item opens (interface
// window 56, CGInterface::ShowWholeChat; layout resinfo\ifwholechat.txt): the message edit (control 36,
// 100 characters), the send button (control 31, enabled while items are left) and the item count
// (control 35). Enter or the send button uses the item with the message, Escape closes. sizeof 0x7C4
// (the factory CreateObject 0x7EF4C0 allocates 1988 bytes). Runtime-class record 0xEEC7A8 (registered
// at 0xD73650, deleter 0x7EF270), base CIFFrame.
//
// Primary vtable 0xDCDACC (CIFFrame's layout); overrides:
//   0 0x7EF2F0 GetClassMetadataAddress   1 0x7EF4B0 GetClassMetadataValue   2 0x7EF530 ~CIFWholeChat
//   3 0x7EF2A0 GetSharedDispatchMetadata 10 0x7EF6F0 OnCreate              21 0x7EF3A0 SetExtentAlias
//  43 0x7EF3C0 CloseWindow
// Message map 0xDCDA78 (entries built by the dynamic initializer): OnKeyDown 0x7EF900, SubmitMessage
// 0x7EF550, OnCancel 0x7EF490.
class CIFWholeChat : public CIFFrame
{
public:
    enum
    {
        CONTROL_SEND        = 31,       // CIFButton
        CONTROL_COUNT       = 35,       // CIFStatic
        CONTROL_INPUT       = 36,       // CIFEdit
        CONTROL_TITLE       = 201,      // created by OnCreate
        CONTROL_DRAG_AREA   = 202,      // created by OnCreate
    };

    // --- CIFFrame slot overrides ---
    // slot 0 (0x7EF2F0): the CIFWholeChat runtime-class record (0xEEC7A8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7EF4B0): the record's +0x0C dword (0xEEC7B4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7EF300 (scalar deleting 0x7EF530 frees through MemCacheFree).
    virtual ~CIFWholeChat();
    // slot 3 (0x7EF2A0): the message map 0xDCDA78.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x7EF6F0): CIFFrame::OnCreate, the layout, the title and drag area, the input edit
    // with the focus. AL=1.
    virtual char OnCreate(int nParam);
    // slot 21 (0x7EF3A0): CIFTileWnd's resize, then the title line follows.
    virtual int SetExtentAlias(int cx, int cy);
    // slot 43 (0x7EF3C0): the interface closes the window (ShowWholeChat(0, -1)). 1.
    virtual char CloseWindow();

public:
    // 0x7EF2B0
    CIFWholeChat();

    // 0x7EF4C0: factory create entry of the runtime-class record: MemCacheAlloc(0x7C4) + ctor; NULL
    // when the allocation fails.
    static CIFWholeChat* CreateObject();
    // 0x7EF270: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFWholeChat* pObject);

    // 0x7EF320: the title over the frame's head and the drag area under it.
    void LayoutTitleControls();
    // 0x7EF3E0 / 0x7EF3F0: the inventory slot of the item.
    void SetInventorySlot(int nSlot) { m_nInventorySlot = nSlot; }
    int  GetInventorySlot() const { return m_nInventorySlot; }
    // 0x7EF400: the items left (nCount < 0: the stack of the item's inventory slot); the send button
    // and the count follow.
    void UpdateRemainingCount(int nCount);

    // --- message-map handlers ---
    // 0x7EF550: send the typed message with the item (an empty or filtered one is reported); the
    // input is cleared.
    void SubmitMessage();
    // 0x7EF490: CloseWindow.
    char OnCancel();
    // 0x7EF900: Enter sends, Escape closes. 1 when handled.
    int  OnKeyDown(int nKey, int nParam2, int nParam3);

public:
    int         m_nInventorySlot;       // +0x7B0 (-1 after construction)
    int         m_nRemainingCount;      // +0x7B4 the items left
    CIFEdit*    m_pInput;               // +0x7B8 control 36
    CIFStatic*  m_pTitle;               // +0x7BC CONTROL_TITLE
    CIFWnd*     m_pDragArea;            // +0x7C0 CONTROL_DRAG_AREA

private:
    CIFWholeChat(const CIFWholeChat&);            // not defined
    CIFWholeChat& operator=(const CIFWholeChat&); // not defined
};

C_ASSERT(sizeof(CIFWholeChat) == 0x7C4);
C_ASSERT(offsetof(CIFWholeChat, m_nInventorySlot)  == 0x7B0);
C_ASSERT(offsetof(CIFWholeChat, m_nRemainingCount) == 0x7B4);
C_ASSERT(offsetof(CIFWholeChat, m_pInput)          == 0x7B8);
C_ASSERT(offsetof(CIFWholeChat, m_pTitle)          == 0x7BC);
C_ASSERT(offsetof(CIFWholeChat, m_pDragArea)       == 0x7C0);

// 0x00EEC7A8: the CIFWholeChat runtime-class record (defined in CIFWholeChat.cpp).
extern SGWndRuntimeClass g_CIFWholeChatRuntimeClass;
