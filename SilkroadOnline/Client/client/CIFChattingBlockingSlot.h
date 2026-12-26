#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString
#include "CIFWnd.h"

struct SGWndRuntimeClass;

// CIFChattingBlockingSlot (RTTI .?AVCIFChattingBlockingSlot@@): one row of the chatting blocking list
// (layout resinfo\ifchattingblockingslot.txt): the contact icon (control 10) and the blocked name
// (control 12); a click bubbles up to the list. sizeof 0x390 (the factory CreateObject 0x71F8B0
// allocates 912 bytes). Runtime-class record 0xEEB590 (registered at 0xD6F530, deleter 0x71F760), base
// CIFWnd.
//
// Primary vtable 0xDB208C (CIFWnd's 49 slots); overrides:
//   0 0x71F820 GetClassMetadataAddress   1 0x71F840 GetClassMetadataValue
//   2 0x71F920 ~CIFChattingBlockingSlot  10 0x71F940 OnCreate               17 0x71F780 DispatchInputTree
class CIFChattingBlockingSlot : public CIFWnd
{
public:
    enum
    {
        CONTROL_ICON    = 10,
        CONTROL_MARK    = 11,
        CONTROL_NAME    = 12,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x71F820): the CIFChattingBlockingSlot runtime-class record (0xEEB590).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x71F840): the record's +0x0C dword (0xEEB59C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x71F850 (scalar deleting 0x71F920 frees through MemCacheFree).
    virtual ~CIFChattingBlockingSlot();
    // slot 10 (0x71F940): the layout; the icon and the mark hidden. AL=1. (No CIFWnd::OnCreate call.)
    virtual char OnCreate(int nParam);
    // slot 17 (0x71F780): a left button release bubbles the row's click (message 0) up. 1.
    virtual char DispatchInputTree(MSG* pMsg);

public:
    // 0x71F7D0
    CIFChattingBlockingSlot();

    // 0x71F8B0: factory create entry of the runtime-class record: MemCacheAlloc(0x390) + ctor; NULL
    // when the allocation fails.
    static CIFChattingBlockingSlot* CreateObject();
    // 0x71F760: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFChattingBlockingSlot* pObject);

    // 0x71D5B0: the blocked name.
    LWString GetBlockedName() const { return m_strName; }
    // 0x71FB60: the selected / normal row picture.
    void  SetSelected(bool bSelected);
    // 0x71F9E0: the row shows strName (an empty name changes nothing).
    void  SetBlockedName(LWString strName);
    // 0x71FAD0: the row is emptied.
    void  ClearBlockedName();

public:
    CIFWnd*     m_pName;        // +0x36C control 12
    CIFWnd*     m_pIcon;        // +0x370 control 10
    LWString    m_strName;      // +0x374 the blocked name

private:
    CIFChattingBlockingSlot(const CIFChattingBlockingSlot&);            // not defined
    CIFChattingBlockingSlot& operator=(const CIFChattingBlockingSlot&); // not defined
};

C_ASSERT(sizeof(CIFChattingBlockingSlot) == 0x390);
C_ASSERT(offsetof(CIFChattingBlockingSlot, m_pName)   == 0x36C);
C_ASSERT(offsetof(CIFChattingBlockingSlot, m_pIcon)   == 0x370);
C_ASSERT(offsetof(CIFChattingBlockingSlot, m_strName) == 0x374);

// 0x00EEB590: the CIFChattingBlockingSlot runtime-class record (defined in CIFChattingBlockingSlot.cpp).
extern SGWndRuntimeClass g_CIFChattingBlockingSlotRuntimeClass;
