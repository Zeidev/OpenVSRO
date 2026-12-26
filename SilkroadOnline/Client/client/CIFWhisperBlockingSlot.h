#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString
#include "CIFWnd.h"

struct SGWndRuntimeClass;

// CIFWhisperBlockingSlot (RTTI .?AVCIFWhisperBlockingSlot@@): one row of the whisper blocking list
// (layout resinfo\ifwhisperblockingslot.txt): the contact icon (control 10) and the blocked name
// (control 12); a click bubbles up to the list. sizeof 0x390 (the factory CreateObject 0x721FE0
// allocates 912 bytes). Runtime-class record 0xEEB5D0 (registered at 0xD6F650, deleter 0x721EA0), base
// CIFWnd.
//
// Primary vtable 0xDB233C (CIFWnd's 49 slots); overrides:
//   0 0x721F50 GetClassMetadataAddress   1 0x721F70 GetClassMetadataValue
//   2 0x722050 ~CIFWhisperBlockingSlot  10 0x722070 OnCreate               17 0x721EC0 DispatchInputTree
class CIFWhisperBlockingSlot : public CIFWnd
{
public:
    enum
    {
        CONTROL_ICON    = 10,
        CONTROL_MARK    = 11,
        CONTROL_NAME    = 12,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x721F50): the CIFWhisperBlockingSlot runtime-class record (0xEEB5D0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x721F70): the record's +0x0C dword (0xEEB5DC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x721F80 (scalar deleting 0x722050 frees through MemCacheFree).
    virtual ~CIFWhisperBlockingSlot();
    // slot 10 (0x722070): the layout; the icon and the mark hidden. AL=1. (No CIFWnd::OnCreate call.)
    virtual char OnCreate(int nParam);
    // slot 17 (0x721EC0): a left button release bubbles the row's click (message 0) up. 1.
    virtual char DispatchInputTree(MSG* pMsg);

public:
    // 0x721F10
    CIFWhisperBlockingSlot();

    // 0x721FE0: factory create entry of the runtime-class record: MemCacheAlloc(0x390) + ctor; NULL
    // when the allocation fails.
    static CIFWhisperBlockingSlot* CreateObject();
    // 0x721EA0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFWhisperBlockingSlot* pObject);

    // 0x720340: the blocked name.
    LWString GetBlockedName() const { return m_strName; }
    // 0x722110: the selected / normal row picture.
    void  SetSelected(bool bSelected);
    // 0x722160: the row shows strName (an empty name changes nothing).
    void  SetBlockedName(LWString strName);
    // 0x722250: the row is emptied.
    void  ClearBlockedName();

public:
    CIFWnd*     m_pIcon;        // +0x36C control 10
    CIFWnd*     m_pName;        // +0x370 control 12
    LWString    m_strName;      // +0x374 the blocked name

private:
    CIFWhisperBlockingSlot(const CIFWhisperBlockingSlot&);            // not defined
    CIFWhisperBlockingSlot& operator=(const CIFWhisperBlockingSlot&); // not defined
};

C_ASSERT(sizeof(CIFWhisperBlockingSlot) == 0x390);
C_ASSERT(offsetof(CIFWhisperBlockingSlot, m_pIcon)   == 0x36C);
C_ASSERT(offsetof(CIFWhisperBlockingSlot, m_pName)   == 0x370);
C_ASSERT(offsetof(CIFWhisperBlockingSlot, m_strName) == 0x374);

// 0x00EEB5D0: the CIFWhisperBlockingSlot runtime-class record (defined in CIFWhisperBlockingSlot.cpp).
extern SGWndRuntimeClass g_CIFWhisperBlockingSlotRuntimeClass;
