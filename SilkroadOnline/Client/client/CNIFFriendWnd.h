#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LVector, LList, LWString
#include "CNIFFrame.h"

class CNIFStatic;
class CNIFScrollBar;
class CNIFFriendSlot;
class CIFMessageBox;

// CNIFFriendWnd (RTTI .?AVCNIFFriendWnd@@, sriflib, NIFFriendWnd.cpp): the friend tab of the
// community window: a page of CNIFFriendSlot rows over the character's friend list (at most 20),
// sortable by name, with a scroll bar (338), the friend count (18), an "add friend" input box and a
// "delete friend" confirmation. Own members +0x78C..+0x7DF, sizeof 0x7E0 (factory CreateObject
// 0x5A9190 allocates 2016 bytes). Runtime-class record 0xEE8650 (registered at 0xD676D0), base
// CNIFFrame.
//
// Primary vtable 0xD918C4 (CNIFFrame's 51-slot layout); overrides:
//   0 0x5A7480 GetClassMetadataAddress   1 0x5A74A0 GetClassMetadataValue   2 0x5A7500 ~CNIFFriendWnd
//   3 0x5A62F0 GetSharedDispatchMetadata (map 0xD9174C)
//  23 0x5A9A40 SetVisible               36 0x5A8830 OnMouseWheel
// Secondary (CNIFTextBoard): only slot 0 0x5A7490 (dtor thunk).
// Message map (entries filled by the dynamic initializer 0xD676E0): OnBindControls (0x5A9A00),
// OnAddFriendClicked (0x5A7570), OnDeleteFriendClicked (0x5A76C0), OnAddFriendBoxResult (0x5A7840),
// OnSimpleMsgBoxResult (0x5A87C0), OnWhisperClicked (0x5A6350), OnScrollChanged (0x5A8DC0).
class CNIFFriendWnd : public CNIFFrame
{
public:
    // --- CNIFFrame slot overrides ---
    // slot 0 (0x5A7480): the CNIFFriendWnd runtime-class record (0xEE8650).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x5A74A0): the record's +0x0C dword (0xEE865C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5A73A0 (scalar deleting 0x5A7500 frees through MemCacheFree).
    virtual ~CNIFFriendWnd();
    // slot 3 (0x5A62F0): the message map 0xD9174C.
    virtual void* GetSharedDispatchMetadata();
    // slot 23 (0x5A9A40): on show, rebuild the friend list.
    virtual int SetVisible(unsigned char bVisible);
    // slot 36 (0x5A8830): the wheel scrolls the list by one step; the rows and the selection are
    // refreshed; handled.
    virtual int OnMouseWheel(int nKeys, int nDelta, int x, int y);

public:
    // 0x5A8FC0
    CNIFFriendWnd();

    // 0x5A9190: factory create entry of the runtime-class record: MemCacheAlloc(0x7E0) + ctor; NULL
    // when the allocation fails.
    static CNIFFriendWnd* CreateObject();
    // 0x5A62B0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFFriendWnd* pObject);

    // 0x5A8700: select friend dwFriendId (0: none): its row takes the highlighted bar, the others the
    // plain one.
    void SelectFriend(DWORD dwFriendId);
    // 0x5A92B0: take pSlot as one of the list's rows (the row vector is rebuilt from the row list).
    void RegisterFriendSlot(CNIFFriendSlot* pSlot);
    // 0x5A86A0: refill the row that shows dwFriendId (a friend's state changed).
    void RefreshFriendRow(DWORD dwFriendId);
    // 0x5A97B0: copy the friend ids, sort, set the scroll range and the count text (": n / 20").
    void RebuildFriendList();

    // --- message-map handlers ---
    // 0x5A6350: the whisper button (39): the chat input whispers to the selected friend and takes the focus.
    void OnWhisperClicked();
    // 0x5A99F0: the name sort button (62): SortFriends(1).
    void OnSortByNameClicked();
    // 0x5A8DC0: the scroll bar (338) moved: refill the rows, keep the selection.
    void OnScrollChanged(const int* pInfo, const void* pArgument);
    // 0x5A9A00: bind the count label (18) and the scroll bar (338), rebuild the list; 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x5A7570: open the "add friend" box, preset with the selected player's name (or the rider's).
    void OnAddFriendClicked();
    // 0x5A76C0: ask to delete the selected friend.
    void OnDeleteFriendClicked();
    // 0x5A7840: the "add friend" box closed; "ok" with a name other than ours sends the request. 1.
    int  OnAddFriendBoxResult(CIFMessageBox* pBox, int nResult);
    // 0x5A87C0: the delete confirmation closed; "yes" sends the delete request. 1.
    int  OnSimpleMsgBoxResult(DWORD wParam, int nResult);

private:
    enum { CONTROL_COUNT = 18, CONTROL_SCROLL_BAR = 338 };
    enum { SORT_BY_NAME = 1 };
    enum { MSGBOX_KIND_ADD_FRIEND = 81, MSGBOX_KIND_DELETE_FRIEND = 82 };
    enum { MAX_FRIENDS = 20 };

    // 0x5A6320: drop the "add friend" box.
    void DestroyAddFriendBox();
    // 0x5A7160: open the "add friend" input box (layout 4, kind 81) with strName in its input line.
    void ShowAddFriendBox(LWString strName);
    // 0x5A85C0: fill the rows from the sorted friend ids, starting at the scroll position.
    void RefreshVisibleFriends();
    // 0x5A94F0: SORT_BY_NAME orders the friend ids by name, any other mode keeps the copied order;
    // then the rows and the selection are refreshed.
    void SortFriends(BYTE bySortMode);

public:
    CNIFStatic*                         m_pCount;             // +0x78C control 18: ": n / 20"
    BYTE                                m_byRequestState;     // +0x790 the friend request state (0x5A6300 / 0x5A6310)
    BYTE                                abyReserved791[3];
    CIFMessageBox*                      m_pAddFriendBox;      // +0x794 the open "add friend" box
    CNIFScrollBar*                      m_pScrollBar;         // +0x798 control 338
    DWORD                               m_dwSelectedFriendId; // +0x79C
    BYTE                                m_bySortMode;         // +0x7A0 (ctor 0)
    BYTE                                abyReserved7A1[3];
    LList<CNIFFriendSlot*>::Type        m_listSlots;          // +0x7A4 the registered rows
    LVector<CNIFFriendSlot*>::Type      m_vecSlots;           // +0x7B0 the rows, last registered first
    LVector<DWORD>::Type                m_vecFriendIds;       // +0x7C0 the friend ids (map order)
    LVector<DWORD>::Type                m_vecSortedFriendIds; // +0x7D0 m_vecFriendIds in the shown order

private:
    CNIFFriendWnd(const CNIFFriendWnd&);            // not defined
    CNIFFriendWnd& operator=(const CNIFFriendWnd&); // not defined
};

C_ASSERT(sizeof(CNIFFriendWnd) == 0x7E0);
C_ASSERT(offsetof(CNIFFriendWnd, m_pCount)             == 0x78C);
C_ASSERT(offsetof(CNIFFriendWnd, m_pAddFriendBox)      == 0x794);
C_ASSERT(offsetof(CNIFFriendWnd, m_pScrollBar)         == 0x798);
C_ASSERT(offsetof(CNIFFriendWnd, m_dwSelectedFriendId) == 0x79C);
C_ASSERT(offsetof(CNIFFriendWnd, m_bySortMode)         == 0x7A0);
C_ASSERT(offsetof(CNIFFriendWnd, m_listSlots)          == 0x7A4);
C_ASSERT(offsetof(CNIFFriendWnd, m_vecSlots)           == 0x7B0);
C_ASSERT(offsetof(CNIFFriendWnd, m_vecFriendIds)       == 0x7C0);
C_ASSERT(offsetof(CNIFFriendWnd, m_vecSortedFriendIds) == 0x7D0);

// 0x00EE8650: the CNIFFriendWnd runtime-class record (defined in CNIFFriendWnd.cpp).
extern SGWndRuntimeClass g_CNIFFriendWndRuntimeClass;
