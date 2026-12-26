#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "CNIFBarWnd.h"

class CNIFStatic;
struct SGWndRuntimeClass;

// CNIFFriendSlot (RTTI .?AVCNIFFriendSlot@@, sriflib layout): one row of the messenger's friend list
// (CNIFFriendWnd). A CNIFBarWnd with three child statics bound by the message-map handler
// OnBindControls: the online-state icon (control 52), the name (control 341) and the kindred icon
// (control 51). SetFriend fills them from the friend record; a left press selects the friend in the
// list. sizeof 0x4F4 (the factory CreateObject 0x5A68F0 allocates 1268 bytes). Runtime-class record
// 0xEE8670 (registered at 0xD67810), base CNIFBarWnd.
//
// Primary vtable 0xD917AC (CNIFBarWnd's layout); overrides:
//   0 0x5A63D0 GetClassMetadataAddress   1 0x5A68E0 GetClassMetadataValue   2 0x5A6960 ~CNIFFriendSlot
//   3 0x5A6390 GetSharedDispatchMetadata 17 0x5A8880 DispatchInputTree
// Secondary (CNIFTextBoard, 0xD91764): 0 0x5A68D0 dtor thunk.
// Message map 0xD91754 (base CNIFWnd's 0xE15F38; entries 0xEB1FA0): one handler, OnBindControls,
// stored by the dynamic initializer 0xD67820.
class CNIFFriendSlot : public CNIFBarWnd
{
public:
    // --- CNIFBarWnd slot overrides ---
    // slot 0 (0x5A63D0): the CNIFFriendSlot runtime-class record (0xEE8670).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x5A68E0): the record's +0x0C dword (0xEE867C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5A63E0 (scalar deleting 0x5A6960 frees through MemCacheFree).
    virtual ~CNIFFriendSlot();
    // slot 3 (0x5A6390): the CNIFFriendSlot message map (0xD91754).
    virtual void* GetSharedDispatchMetadata();
    // slot 17 (0x5A8880): a left press on a filled row selects its friend in the parent list. Always
    // taken (1).
    virtual char DispatchInputTree(MSG* pMsg);

public:
    // 0x5A63A0
    CNIFFriendSlot();

    // 0x5A68F0: factory create entry of the runtime-class record: MemCacheAlloc(0x4F4) + ctor; NULL
    // when the allocation fails.
    static CNIFFriendSlot* CreateObject();
    // 0x5A62D0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFFriendSlot* pObject);

    // 0x5A9400 (message-map handler): bind the three child statics, then register the row with the
    // parent list (CNIFFriendWnd::RegisterFriendSlot). 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x5A7990: show the friend dwFriendId (0: an empty row - the children hidden, the plain bar).
    void SetFriend(DWORD dwFriendId);
    DWORD GetFriendId() const { return m_dwFriendId; }

public:
    CNIFStatic* m_pStatusIcon;    // +0x4E4 control 52: the online / offline icon
    CNIFStatic* m_pName;          // +0x4E8 control 341: the friend's name
    CNIFStatic* m_pKindredIcon;   // +0x4EC control 51: the kindred (country) icon
    DWORD       m_dwFriendId;     // +0x4F0 0: an empty row

private:
    CNIFFriendSlot(const CNIFFriendSlot&);            // not defined
    CNIFFriendSlot& operator=(const CNIFFriendSlot&); // not defined
};

C_ASSERT(sizeof(CNIFFriendSlot) == 0x4F4);
C_ASSERT(offsetof(CNIFFriendSlot, m_pStatusIcon)  == 0x4E4);
C_ASSERT(offsetof(CNIFFriendSlot, m_pName)        == 0x4E8);
C_ASSERT(offsetof(CNIFFriendSlot, m_pKindredIcon) == 0x4EC);
C_ASSERT(offsetof(CNIFFriendSlot, m_dwFriendId)   == 0x4F0);

// 0x00EE8670: the CNIFFriendSlot runtime-class record (defined in CNIFFriendSlot.cpp).
extern SGWndRuntimeClass g_CNIFFriendSlotRuntimeClass;
