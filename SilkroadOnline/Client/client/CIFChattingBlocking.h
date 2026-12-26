#pragma once

#include <stddef.h>           // offsetof
#include "CIFFrame.h"
#include "BSLib/PoolStl.h"    // LMap, LWString

class CIFMessageBox;
class CIFStatic;
class CIFScrollManager;
class CIFChattingBlockingSlot;

// CIFChattingBlocking (RTTI .?AVCIFChattingBlocking@@): the chatting blocking list of the community
// window (layout resinfo\ifchattingblocking.txt sections "Create", "ChattingBlockingList",
// "CommandButton"). Unlike the whisper blocking list it is kept on this PC: "add" asks a name in an
// input box (type 60) and adds a row locally (a leading '*' blocks by the rest of the name), "delete"
// confirms the selected name in a simple box (type 61) and removes the row; both are reported in the
// system window. The rows are CIFChattingBlockingSlot (control 50 + slot id) in a scroll manager
// (control 30). sizeof 0x7F0 (the factory CreateObject 0x71F6F0 allocates 2032 bytes). Runtime-class
// record 0xEEB570 (registered at 0xD6F440, deleter 0x71CE30), base CIFFrame.
//
// Primary vtable 0xDB1F64 (CIFTileWnd's 50 slots); overrides:
//   0 0x71F5B0 GetClassMetadataAddress   1 0x71F5D0 GetClassMetadataValue   2 0x71F6D0 ~CIFChattingBlocking
//   3 0x71CE50 GetSharedDispatchMetadata 4 0x71CE60 ReturnMinusOneForArgument 10 0x71D980 OnCreate
// Message map 0xDB1ED4: OnAddClicked 0x71D340, OnDeleteClicked 0x71DBA0, OnSlotClicked 0x71EF00,
// OnNameInputResult 0x71F030, OnDeleteConfirmationResult 0x71F110.
class CIFChattingBlocking : public CIFFrame
{
public:
    enum
    {
        CONTROL_COUNT           = 12,   // ": n"
        CONTROL_HELP            = 24,
        CONTROL_LIST            = 30,   // CIFScrollManager
        CONTROL_ROW_FIRST       = 50,   // the 10 row backgrounds
        CONTROL_SLOT_BASE       = 50,   // CIFChattingBlockingSlot 50 + slot id
        CONTROL_NAME_INPUT      = 60,   // the input box
    };

    enum
    {
        VISIBLE_ROWS    = 10,
    };

    typedef LMap<int, CIFChattingBlockingSlot*>::Type SlotMap;

    // --- CIFFrame slot overrides ---
    // slot 0 (0x71F5B0): the CIFChattingBlocking runtime-class record (0xEEB570).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x71F5D0): the record's +0x0C dword (0xEEB57C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x71F4E0 (scalar deleting 0x71F6D0 frees through MemCacheFree).
    virtual ~CIFChattingBlocking();
    // slot 3 (0x71CE50): the message map 0xDB1ED4.
    virtual void* GetSharedDispatchMetadata();
    // slot 4 (0x71CE60): the slot ids 50 .. 50 + m_nMaxSlotIndex dispatch as 50; -1 otherwise.
    virtual int ReturnMinusOneForArgument(void* pId);
    // slot 10 (0x71D980): CIFFrame::OnCreate, the layout, the list, the row pictures, the count and
    // the help tooltip. AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x71F5E0
    CIFChattingBlocking();

    // 0x71F6F0: factory create entry of the runtime-class record: MemCacheAlloc(0x7F0) + ctor; NULL
    // when the allocation fails.
    static CIFChattingBlocking* CreateObject();
    // 0x71CE30: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFChattingBlocking* pObject);

    // 0x71CE90: the name input box is deleted.
    void  CloseNameInput();
    // 0x71D150: the count line ": n"; the highest slot index seen follows the count.
    void  UpdateBlockedCount();
    // 0x71D190: a new name input box (type 60) centred on the screen.
    void  OpenNameInput();
    // 0x71D5F0: the delete confirmation of strName (type 61); nothing for an empty name.
    void  ShowDeleteConfirmation(LWString strName);
    // 0x71DF90: the lowest free slot id (one after the last used id without a gap; 0 when empty).
    int   FindUnusedSlotId();
    // 0x71E8C0: a new row for *pName when the name passes the name filter (a leading '*' is a
    // wildcard: the rest is checked) and is not listed yet; reported in the system window.
    void  AddBlockedName(const LWString* pName);
    // 0x71EC80: the row of strName goes; reported in the system window.
    void  RemoveBlockedName(LWString strName);

    // --- message-map handlers ---
    // 0x71D340: the name input box opens unless it is open.
    void  OnAddClicked();
    // 0x71DBA0: the delete confirmation of the selected name.
    void  OnDeleteClicked();
    // 0x71EF00: the clicked row becomes the selected one.
    void  OnSlotClicked();
    // 0x71F030: "yes" in the name input box adds the typed name; the box closes. 1.
    int   OnNameInputResult(int nParam1, int nAnswer);
    // 0x71F110: "yes" in the delete confirmation removes the selected name; the box closes. 1.
    int   OnDeleteConfirmationResult(DWORD dwBoxId, int nAnswer);

public:
    int                 m_nSelectedId;          // +0x7B0 the selected row's control id
    LWString            m_strSelected;          // +0x7B4 the selected row's name
    CIFScrollManager*   m_pList;                // +0x7D0 control 30
    CIFMessageBox*      m_pNameInput;           // +0x7D4 the open name input box
    CIFStatic*          m_pCount;               // +0x7D8 control 12
    CIFWnd*             m_pHelp;                // +0x7DC control 24
    int                 m_nMaxSlotIndex;        // +0x7E0 the highest row count seen (slot 4's id range)
    SlotMap             m_mapSlots;             // +0x7E4 slot id -> row

private:
    CIFChattingBlocking(const CIFChattingBlocking&);            // not defined
    CIFChattingBlocking& operator=(const CIFChattingBlocking&); // not defined
};

C_ASSERT(sizeof(CIFChattingBlocking) == 0x7F0);
C_ASSERT(offsetof(CIFChattingBlocking, m_nSelectedId)   == 0x7B0);
C_ASSERT(offsetof(CIFChattingBlocking, m_strSelected)   == 0x7B4);
C_ASSERT(offsetof(CIFChattingBlocking, m_pList)         == 0x7D0);
C_ASSERT(offsetof(CIFChattingBlocking, m_pNameInput)    == 0x7D4);
C_ASSERT(offsetof(CIFChattingBlocking, m_pCount)        == 0x7D8);
C_ASSERT(offsetof(CIFChattingBlocking, m_pHelp)         == 0x7DC);
C_ASSERT(offsetof(CIFChattingBlocking, m_nMaxSlotIndex) == 0x7E0);
C_ASSERT(offsetof(CIFChattingBlocking, m_mapSlots)      == 0x7E4);

// 0x00EEB570: the CIFChattingBlocking runtime-class record (defined in CIFChattingBlocking.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFChattingBlockingRuntimeClass;
