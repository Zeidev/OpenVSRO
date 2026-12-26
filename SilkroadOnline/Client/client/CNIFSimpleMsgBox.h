#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LMap
#include "CNIFMainFrame.h"

class CIFSlotWithHelp;
struct SGWndRuntimeClass;

// CNIFSimpleMsgBox (RTTI .?AVCNIFSimpleMsgBox@@, sriflib): a small yes / no box with an item slot
// (control 20, a CIFSlotWithHelpEx host); the answer goes to the parent as command 0x8074 (this box,
// 1 yes / 0 no). The constructor and the destructor are CNIFMainFrame's although the runtime-class
// record names CNIFFrame as the base. sizeof 0x7A8 (factory CreateObject 0x59E790 allocates 1960
// bytes). Runtime-class record 0xEE8568 (registered at 0xD672C0).
//
// Primary vtable 0xD90A9C (CNIFMainFrame's layout); overrides:
//   0 0x59E230 GetClassMetadataAddress   1 0x59E250 GetClassMetadataValue
//   2 0x59E610 ~CNIFSimpleMsgBox         3 0x5917B0 GetSharedDispatchMetadata
// Message map 0xD8ED0C (stored by its dynamic initializer 0xD672D0): OnBindControls (0x5917C0),
// OnYesClicked (0x5917E0), OnNoClicked (0x591800).
class CNIFSimpleMsgBox : public CNIFMainFrame
{
public:
    // --- CNIFMainFrame slot overrides ---
    // slot 0 (0x59E230): the CNIFSimpleMsgBox runtime-class record (0xEE8568).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x59E250): the record's +0x0C dword (0xEE8574, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x59E190 (scalar deleting 0x59E610 frees through MemCacheFree).
    virtual ~CNIFSimpleMsgBox();
    // slot 3 (0x5917B0): the message map 0xD8ED0C.
    virtual void* GetSharedDispatchMetadata();

public:
    // 0x59E580
    CNIFSimpleMsgBox();

    // 0x59E790: factory create entry of the runtime-class record: MemCacheAlloc(0x7A8) + ctor; NULL
    // when the allocation fails.
    static CNIFSimpleMsgBox* CreateObject();
    // 0x591370: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFSimpleMsgBox* pObject);

    // --- message-map handlers ---
    // 0x5917C0: keep the item slot of control 20. 1.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x5917E0 / 0x591800: the parent gets command 0x8074 (this box, 1 / 0).
    void OnYesClicked();
    void OnNoClicked();

    enum { CMD_MSGBOX_RESULT = 0x8074 };

private:
    enum { CONTROL_ITEM_SLOT = 20 };

public:
    LMap<DWORD, DWORD>::Type  m_map798;   // +0x798 (24-byte nodes: an 8-byte value; not used by the
                                          //        box's own code)
    CIFSlotWithHelp*          m_pSlot;    // +0x7A4 control 20's item slot

private:
    CNIFSimpleMsgBox(const CNIFSimpleMsgBox&);            // not defined
    CNIFSimpleMsgBox& operator=(const CNIFSimpleMsgBox&); // not defined
};

C_ASSERT(sizeof(CNIFSimpleMsgBox) == 0x7A8);
C_ASSERT(offsetof(CNIFSimpleMsgBox, m_map798) == 0x798);
C_ASSERT(offsetof(CNIFSimpleMsgBox, m_pSlot)  == 0x7A4);

// 0x00EE8568: the CNIFSimpleMsgBox runtime-class record (defined in CNIFSimpleMsgBox.cpp).
extern SGWndRuntimeClass g_CNIFSimpleMsgBoxRuntimeClass;
