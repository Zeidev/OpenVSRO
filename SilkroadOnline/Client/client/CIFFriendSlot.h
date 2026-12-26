#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString
#include "CIFWnd.h"

struct SGWndRuntimeClass;
class CIFStatic;

// CIFFriendSlot (RTTI .?AVCIFFriendSlot@@, IFFriend.cpp): one row of the friend list (CIFFriend; layout
// resinfo\iffriendslot.txt): the friend's kindred icon (control 11), name (12) and online state
// picture (10) on a bar picture (selected or not). A left button release over a filled row tells the
// parents (BubbleMessage with the row's control id). sizeof 0x378 (the factory CreateObject 0x711490
// allocates 888 bytes). Runtime-class record 0xEEB428 (registered at 0xD6F070, deleter 0x7113B0), base
// CIFWnd. No message map of its own.
//
// Primary vtable 0xDB0F44 (CIFWnd's 49 slots); overrides:
//   0 0x711400 GetClassMetadataAddress   1 0x711480 GetClassMetadataValue   2 0x711500 ~CIFFriendSlot
//  10 0x711520 OnCreate                 17 0x711430 DispatchInputTree
// Secondary (CTextBoard, 0xDB0EFC).
class CIFFriendSlot : public CIFWnd
{
public:
    enum
    {
        CONTROL_STATE = 10,
        CONTROL_ICON  = 11,
        CONTROL_NAME  = 12,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x711400): the CIFFriendSlot runtime-class record (0xEEB428).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x711480): the record's +0x0C dword (0xEEB434, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x711410 (scalar deleting 0x711500 frees through MemCacheFree).
    virtual ~CIFFriendSlot();
    // slot 10 (0x711520): the layout; the icon and the state picture hidden. AL=1.
    virtual char OnCreate(int nParam);
    // slot 17 (0x711430): a left button release over a row with a friend tells the parents. 1.
    virtual char DispatchInputTree(MSG* pMsg);

public:
    // 0x7113D0
    CIFFriendSlot();

    // 0x711490: factory create entry of the runtime-class record: MemCacheAlloc(0x378) + ctor; NULL
    // when the allocation fails.
    static CIFFriendSlot* CreateObject();
    // 0x7113B0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFFriendSlot* pObject);

    // 0x7115C0: the online (0: "contact on") / offline (1) state picture; other values change nothing.
    void SetOnlineState(BYTE byState);
    // 0x711630: the selected / plain bar picture.
    void SetSelected(BYTE bSelected);
    // 0x711680: the row shows the friend dwFriendId: strName, the kindred icon of the character
    // dwRefObjId, the state byState.
    void SetFriend(DWORD dwFriendId, LWString strName, DWORD dwRefObjId, BYTE byState);

public:
    DWORD           m_dwFriendId;   // +0x36C 0: an empty row
    CIFWnd*         m_pState;       // +0x370 control 10
    CIFStatic*      m_pName;        // +0x374 control 12

private:
    CIFFriendSlot(const CIFFriendSlot&);            // not defined
    CIFFriendSlot& operator=(const CIFFriendSlot&); // not defined
};

C_ASSERT(sizeof(CIFFriendSlot) == 0x378);
C_ASSERT(offsetof(CIFFriendSlot, m_dwFriendId) == 0x36C);
C_ASSERT(offsetof(CIFFriendSlot, m_pState)     == 0x370);
C_ASSERT(offsetof(CIFFriendSlot, m_pName)      == 0x374);

// 0x00EEB428: the CIFFriendSlot runtime-class record (defined in CIFFriendSlot.cpp).
extern SGWndRuntimeClass g_CIFFriendSlotRuntimeClass;
