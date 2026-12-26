#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LMap, LList, LWString
#include "CIFFrame.h"

struct SGWndRuntimeClass;
class CIFFriendSlot;
class CIFMessageBox;
class CIFScrollManager;
class CIFStatic;

// CIFFriend (RTTI .?AVCIFFriend@@, IFFriend.cpp): the friend list window (layout resinfo\iffriend.txt,
// sections Create / FriendList / CommandButton): a CIFScrollManager (control 30, 11 rows of 23 pixels)
// of CIFFriendSlot rows (controls 100 + slot index; padded to 11 rows with empty rows), the friend
// count (control 12, ": n / 20"), one sort button (22) and three command buttons (41 .. 43: add, delete,
// whisper). The add dialog is a CIFMessageBox input box (control 81) under the parent; the delete
// confirmation a simple message box (type 82). sizeof 0x7F4 (the factory CreateObject 0x710CA0
// allocates 2036 bytes). Runtime-class record 0xEEB408 (registered at 0xD6EF50, deleter 0x70D010),
// base CIFFrame.
//
// Primary vtable 0xDB0DEC (CIFFrame's 50 slots); overrides:
//   0 0x710A90 GetClassMetadataAddress   1 0x710AB0 GetClassMetadataValue   2 0x710C10 ~CIFFriend
//   3 0x70D040 GetSharedDispatchMetadata 4 0x70D050 ReturnMinusOneForArgument 10 0x711210 OnCreate
// Secondary (CTextBoard, 0xDB0DA4): only slot 0 0x710AA0 (dtor thunk).
// Message map 0xDB0D6C: the rows (OnFriendSelected 0x7103C0), the sort button (OnSortSelected
// 0x710F70), the command buttons (AddTargetAsFriend 0x70E510, DeleteSelectedFriend 0x70E660,
// OpenSelectedFriendChat 0x70D0D0), the add dialog's answer (OnAddFriendDialogResult 0x70E680), the delete
// confirmation's answer (OnDeleteConfirmResult 0x70D110).
class CIFFriend : public CIFFrame
{
public:
    typedef LMap<DWORD, CIFFriendSlot*>::Type SlotMap;

    enum
    {
        CONTROL_COUNT           = 12,
        CONTROL_SORT_BUTTON     = 22,
        CONTROL_LIST            = 30,
        CONTROL_FIRST_COMMAND   = 41,
        CONTROL_ADD_DIALOG      = 81,       // also the add dialog's "type"
        CONTROL_FIRST_SLOT      = 100,

        MAX_FRIENDS             = 20,
        VISIBLE_ROWS            = 11,
        ROW_HEIGHT              = 23,
        SORT_BUTTON_COUNT       = 1,
        COMMAND_BUTTON_COUNT    = 3,
        MSGBOX_KIND_DELETE      = 82,
    };

    // --- CIFFrame slot overrides ---
    // slot 0 (0x710A90): the CIFFriend runtime-class record (0xEEB408).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x710AB0): the record's +0x0C dword (0xEEB414, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x710980 (scalar deleting 0x710C10 frees through MemCacheFree).
    virtual ~CIFFriend();
    // slot 3 (0x70D040): the message map 0xDB0D6C.
    virtual void* GetSharedDispatchMetadata();
    // slot 4 (0x70D050): the row ids 100 .. 119 share the message-map id 100; others -1.
    virtual int ReturnMinusOneForArgument(void* pId);
    // slot 10 (0x711210): CIFFrame's, the layout, the controls, the list; the friends. AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x710B30
    CIFFriend();

    // 0x710CA0: factory create entry of the runtime-class record: MemCacheAlloc(0x7F4) + ctor; NULL
    // when the allocation fails.
    static CIFFriend* CreateObject();
    // 0x70D010: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFFriend* pObject);

    // --- message-map handlers ---
    // 0x70D0D0: whisper to the selected friend: its name in the chat input, the input focused.
    void OpenSelectedFriendChat();
    // 0x70E510: (no add dialog open) the add dialog, preset with the selected player's name (for a
    // pet with a rider: the rider's), else empty.
    void AddTargetAsFriend();
    // 0x70E660: the delete confirmation of the selected friend.
    void DeleteSelectedFriend();
    // 0x70E680: the add dialog answered: OK with a name other than ours asks it to be a friend; the
    // dialog goes. 1.
    int  OnAddFriendDialogResult(CIFMessageBox* pBox, int nResult);
    // 0x70D110: the delete confirmation answered: OK on a delete box sends the friend's deletion; the box
    // goes. 1.
    int  OnDeleteConfirmResult(int nBoxId, int nResult);
    // 0x7103C0: a row clicked: its friend selected.
    void OnFriendSelected();
    // 0x710F70: the sort button clicked: the list sorted in its mode.
    void OnSortSelected();

    // 0x70D080: the add dialog scheduled for deletion.
    void CloseAddFriendDialog();
    // 0x70D0B0 / 0x70D0C0
    BYTE SetState(BYTE byState) { m_byState = byState; return byState; }
    BYTE GetState() const       { return m_byState; }
    // 0x70D6F0: ": friends / 20".
    void RefreshFriendCount();
    // 0x70DE40: a new add dialog (306 x 151, control 81, under the parent, centred, on top, notifying
    // this window) with strName in its input line.
    void OpenAddFriendDialog(LWString strName);
    // 0x70E3A0: "UIIT_MSG_FRIEND_IDDELET" with the friend's name in a confirmation box owned by this
    // window; the box carries type 82 and the friend id.
    void ConfirmDeleteFriend(DWORD dwFriendId);
    // 0x710140: with more rows than the 11 shown, empty rows go (the oldest first) down to 11.
    void RemoveExcessEmptySlots();
    // 0x710230: the friend dwFriendId's row lit, the old one plain.
    void SelectFriend(DWORD dwFriendId);
    // 0x7102E0: the row of the friend dwFriendId; NULL if none.
    CIFFriendSlot* FindFriendSlot(DWORD dwFriendId);
    // 0x710340: the first unused slot index (after the lowest gap), 0 without rows.
    DWORD FindFreeSlotId();
    // 0x710540: a row for the friend dwFriendId (when known): placed, filled, filed in both maps.
    void AddFriendSlot(DWORD dwFriendId);
    // 0x710690: empty rows until 11 are shown.
    void FillEmptySlots();
    // 0x710D10: the rows placed again: mode 0 by name, other modes none (-1: the current mode).
    void SortFriends(char nMode);
    // 0x710FB0: a row per friend of the character data, sorted, padded, counted.
    void PopulateFriends();
    // 0x7110F0: every row destroyed, nothing selected, the rows made again.
    void RefreshFriends();

public:
    SlotMap                 m_mapSlotById;          // +0x7B0 the rows by slot index (control id - 100)
    SlotMap                 m_mapSlotByFriendId;    // +0x7BC the friends' rows by friend id
    LList<CIFFriendSlot*>::Type m_listEmptySlots;   // +0x7C8 the padding rows, oldest first
    BYTE                    m_byState;              // +0x7D4 (not set by the ctor)
    BYTE                    m_abyPad7D5[3];         // +0x7D5
    CIFStatic*              m_pCountLabel;          // +0x7D8 control 12
    DWORD                   m_dwSelectedFriendId;   // +0x7DC 0: none
    BYTE                    m_bySortMode;           // +0x7E0
    BYTE                    m_abyPad7E1[3];         // +0x7E1
    CIFWnd**                m_apSortButtons;        // +0x7E4 operator new'd: control 22
    CIFScrollManager*       m_pList;                // +0x7E8 control 30
    CIFWnd**                m_apCommandButtons;     // +0x7EC operator new'd: controls 41 .. 43
    CIFMessageBox*          m_pAddFriendDialog;     // +0x7F0

private:
    CIFFriend(const CIFFriend&);            // not defined
    CIFFriend& operator=(const CIFFriend&); // not defined
};

C_ASSERT(sizeof(CIFFriend) == 0x7F4);
C_ASSERT(offsetof(CIFFriend, m_mapSlotById)        == 0x7B0);
C_ASSERT(offsetof(CIFFriend, m_mapSlotByFriendId)  == 0x7BC);
C_ASSERT(offsetof(CIFFriend, m_listEmptySlots)     == 0x7C8);
C_ASSERT(offsetof(CIFFriend, m_byState)            == 0x7D4);
C_ASSERT(offsetof(CIFFriend, m_pCountLabel)        == 0x7D8);
C_ASSERT(offsetof(CIFFriend, m_dwSelectedFriendId) == 0x7DC);
C_ASSERT(offsetof(CIFFriend, m_bySortMode)         == 0x7E0);
C_ASSERT(offsetof(CIFFriend, m_apSortButtons)      == 0x7E4);
C_ASSERT(offsetof(CIFFriend, m_pList)              == 0x7E8);
C_ASSERT(offsetof(CIFFriend, m_pAddFriendDialog)   == 0x7F0);

// 0x00EEB408: the CIFFriend runtime-class record (defined in CIFFriend.cpp).
extern SGWndRuntimeClass g_CIFFriendRuntimeClass;
