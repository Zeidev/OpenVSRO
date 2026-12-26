#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LMap, LWString
#include "CIFFrame.h"

struct SGWndRuntimeClass;
class CIFMessageBox;
class CIFButton;
class CIFStatic;
class CIFScrollManager;
class CIFWhisperBlockingSlot;

// CIFWhisperBlocking (RTTI .?AVCIFWhisperBlocking@@): the whisper blocking list of the community window
// (layout resinfo\ifwhisperblocking.txt sections "Create", "WhisperBlockingList", "CommandButton"). The
// blocked names are rows (CIFWhisperBlockingSlot, control 100 + slot id) in a scroll manager (control
// 30); "add" asks a name in an input box (type 81) and sends block request 1, "delete" confirms the
// selected name in a simple box (type 82) and sends request 2; the server's answers add / remove rows
// (AddBlockedName / RemoveBlockedName). sizeof 0x7F0 (the factory CreateObject 0x721E30 allocates 2032
// bytes). Runtime-class record 0xEEB5B0 (registered at 0xD6F560, deleter 0x71FBB0), base CIFFrame.
//
// Primary vtable 0xDB2214 (CIFTileWnd's 50 slots); overrides:
//   0 0x721D20 GetClassMetadataAddress   1 0x721D40 GetClassMetadataValue   2 0x721E10 ~CIFWhisperBlocking
//   3 0x71FBD0 GetSharedDispatchMetadata 4 0x71FBE0 ReturnMinusOneForArgument 10 0x7208E0 OnCreate
// Message map 0xDB218C: OnAddClicked 0x7200C0, OnDeleteClicked 0x720B60, OnSlotClicked 0x7217F0,
// OnNameInputResult 0x720590, OnDeleteConfirmationResult 0x720380.
class CIFWhisperBlocking : public CIFFrame
{
public:
    enum
    {
        CONTROL_COUNT           = 12,   // ": n / 20"
        CONTROL_HELP            = 24,
        CONTROL_LIST            = 30,   // CIFScrollManager
        CONTROL_COMMAND_FIRST   = 41,   // the add / delete buttons
        CONTROL_ROW_FIRST       = 50,   // the 10 row backgrounds
        CONTROL_NAME_INPUT      = 81,   // the input box
        CONTROL_SLOT_BASE       = 100,  // CIFWhisperBlockingSlot 100 + slot id
    };
    enum
    {
        MAX_BLOCKED     = 20,
        VISIBLE_ROWS    = 10,
        COMMAND_COUNT   = 2,
    };

    // --- CIFFrame slot overrides ---
    // slot 0 (0x721D20): the CIFWhisperBlocking runtime-class record (0xEEB5B0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x721D40): the record's +0x0C dword (0xEEB5BC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x721C20 (scalar deleting 0x721E10 frees through MemCacheFree).
    virtual ~CIFWhisperBlocking();
    // slot 3 (0x71FBD0): the message map 0xDB218C.
    virtual void* GetSharedDispatchMetadata();
    // slot 4 (0x71FBE0): the slot ids 100..119 dispatch as 100; -1 otherwise.
    virtual int ReturnMinusOneForArgument(void* pId);
    // slot 10 (0x7208E0): CIFFrame::OnCreate, the layout, the list, the row pictures, the buttons and
    // the help tooltip. AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x721D50
    CIFWhisperBlocking();

    // 0x721E30: factory create entry of the runtime-class record: MemCacheAlloc(0x7F0) + ctor; NULL
    // when the allocation fails.
    static CIFWhisperBlocking* CreateObject();
    // 0x71FBB0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFWhisperBlocking* pObject);

    // 0x71FC10: the name input box is deleted.
    void  CloseNameInput();
    // 0x71FED0: a new name input box (type 81) centred on the screen.
    void  OpenNameInput();
    // 0x71FF90: the count line ": n / 20".
    void  UpdateBlockedCount();
    // 0x720400: the delete confirmation of strName (type 82); nothing for an empty name.
    void  ShowDeleteConfirmation(LWString strName);
    // 0x721010: the lowest free slot id (one after the last used id without a gap; 0 when empty).
    int   FindUnusedSlotId();
    // 0x721560: a new row for *pName.
    void  AddBlockedName(const LWString* pName);
    // 0x721620: the row of strName goes.
    void  RemoveBlockedName(LWString strName);

    // --- message-map handlers ---
    // 0x7200C0: the name input box opens unless it is open.
    void  OnAddClicked();
    // 0x720B60: the delete confirmation of the selected name.
    void  OnDeleteClicked();
    // 0x7217F0: the clicked row becomes the selected one.
    void  OnSlotClicked();
    // 0x720590: "yes" in the name input box sends the typed name when it passes the name filter; the
    // box closes. 1.
    int   OnNameInputResult(int nParam1, int nAnswer);
    // 0x720380: "yes" in the delete confirmation sends the deletion of the selected name; the box
    // closes. 1.
    int   OnDeleteConfirmationResult(DWORD dwBoxId, int nAnswer);

public:
    typedef LMap<int, CIFWhisperBlockingSlot*>::Type SlotMap;

    CIFMessageBox*      m_pNameInput;           // +0x7B0 the open name input box
    CIFButton**         m_ppCommandButtons;     // +0x7B4 operator new(8): controls 41, 42
    CIFStatic*          m_pCount;               // +0x7B8 control 12
    CIFScrollManager*   m_pList;                // +0x7BC control 30
    LWString            m_strSelected;          // +0x7C0 the selected row's name
    int                 m_nSelectedId;          // +0x7DC the selected row's control id (-1: none)
    CIFWnd*             m_pHelp;                // +0x7E0 control 24
    SlotMap             m_mapSlots;             // +0x7E4 slot id -> row

private:
    CIFWhisperBlocking(const CIFWhisperBlocking&);            // not defined
    CIFWhisperBlocking& operator=(const CIFWhisperBlocking&); // not defined
};

C_ASSERT(sizeof(CIFWhisperBlocking) == 0x7F0);
C_ASSERT(offsetof(CIFWhisperBlocking, m_pNameInput)  == 0x7B0);
C_ASSERT(offsetof(CIFWhisperBlocking, m_pList)       == 0x7BC);
C_ASSERT(offsetof(CIFWhisperBlocking, m_strSelected) == 0x7C0);
C_ASSERT(offsetof(CIFWhisperBlocking, m_nSelectedId) == 0x7DC);
C_ASSERT(offsetof(CIFWhisperBlocking, m_pHelp)       == 0x7E0);
C_ASSERT(offsetof(CIFWhisperBlocking, m_mapSlots)    == 0x7E4);

// 0x00EEB5B0: the CIFWhisperBlocking runtime-class record (defined in CIFWhisperBlocking.cpp).
extern SGWndRuntimeClass g_CIFWhisperBlockingRuntimeClass;
