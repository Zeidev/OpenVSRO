#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString
#include "CNIFBarWnd.h"

class CNIFStatic;
struct SGWndRuntimeClass;

// CNIFBlockSlot (RTTI .?AVCNIFBlockSlot@@, sriflib layout): one row of the block (ignore) list
// (CNIFBlockWnd, the row's parent): a blocked character's name. A CNIFBarWnd with two child statics
// bound by the message-map handler OnBindControls: the icon (control 46, "gil_contact_off") and the
// name (control 400). A left press on a filled row selects it in the list. sizeof 0x508 (the factory
// CreateObject 0x585E60 allocates 1288 bytes). Runtime-class record 0xEE8170 (registered at 0xD66800),
// base CNIFBarWnd.
//
// Primary vtable 0xD8D734 (CNIFBarWnd's layout); overrides:
//   0 0x585D20 GetClassMetadataAddress   1 0x585D40 GetClassMetadataValue   2 0x585EF0 ~CNIFBlockSlot
//   3 0x585330 GetSharedDispatchMetadata 17 0x587300 DispatchInputTree
// Secondary (CNIFTextBoard, 0xD8D6EC): 0 0x585D30 dtor thunk.
// Message map 0xD8D6DC (base CNIFWnd's 0xE15F38; entries 0xEB0BD8): one handler, OnBindControls,
// stored by the dynamic initializer 0xD66810.
class CNIFBlockSlot : public CNIFBarWnd
{
public:
    // --- CNIFBarWnd slot overrides ---
    // slot 0 (0x585D20): the CNIFBlockSlot runtime-class record (0xEE8170).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x585D40): the record's +0x0C dword (0xEE817C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x585D50 (scalar deleting 0x585EF0 frees through MemCacheFree): the name.
    virtual ~CNIFBlockSlot();
    // slot 3 (0x585330): the CNIFBlockSlot message map (0xD8D6DC).
    virtual void* GetSharedDispatchMetadata();
    // slot 17 (0x587300): a left press on a row with a name selects it in the block list
    // (CNIFBlockWnd::SetSelectedSlot). Always taken (1).
    virtual char DispatchInputTree(MSG* pMsg);

public:
    // 0x585CE0
    CNIFBlockSlot();

    // 0x585E60: factory create entry of the runtime-class record: MemCacheAlloc(0x508) + ctor; NULL
    // when the allocation fails.
    static CNIFBlockSlot* CreateObject();
    // 0x5852D0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFBlockSlot* pObject);

    // 0x588320 (message-map handler): bind the icon and the name, give the icon its picture, then
    // register the row with the block list (CNIFBlockWnd::RegisterSlot). 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x585F50: a copy of the blocked name.
    LWString GetBlockedName() const;
    // 0x586130: the blocked name strName (empty: the icon and the name hidden).
    void SetBlockedName(const LWString& strName);

public:
    CNIFStatic* m_pIcon;           // +0x4E4 control 46
    CNIFStatic* m_pName;           // +0x4E8 control 400
    LWString    m_strName;         // +0x4EC the blocked character (empty: an empty row)

private:
    CNIFBlockSlot(const CNIFBlockSlot&);            // not defined
    CNIFBlockSlot& operator=(const CNIFBlockSlot&); // not defined
};

C_ASSERT(sizeof(CNIFBlockSlot) == 0x508);
C_ASSERT(offsetof(CNIFBlockSlot, m_pIcon)   == 0x4E4);
C_ASSERT(offsetof(CNIFBlockSlot, m_pName)   == 0x4E8);
C_ASSERT(offsetof(CNIFBlockSlot, m_strName) == 0x4EC);

// 0x00EE8170: the CNIFBlockSlot runtime-class record (defined in CNIFBlockSlot.cpp).
extern SGWndRuntimeClass g_CNIFBlockSlotRuntimeClass;
