#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "CNIFBarWnd.h"

class CNIFStatic;
struct SGWndRuntimeClass;

// CNIFHostileSlot (RTTI .?AVCNIFHostileSlot@@, sriflib layout): one row of the hostile guild list (guild
// wars; CNIFHostileGuild, the row's parent). A CNIFBarWnd with two child statics bound by the
// message-map handler OnBindControls: the guild name (control 127) and a second column (control 128,
// always "-"); a third child (control 131) is shown with them. SetGuild fills them from the hostile
// guild record; the selected
// row has the highlighted bar. A left press selects the guild. sizeof 0x4F4 (the factory CreateObject
// 0x5BC3C0 allocates 1268 bytes). Runtime-class record 0xEE8810 (registered at 0xD68280), base
// CNIFBarWnd.
//
// Primary vtable 0xD936BC (CNIFBarWnd's layout); overrides:
//   0 0x5BC040 GetClassMetadataAddress   1 0x5BC3B0 GetClassMetadataValue   2 0x5BC430 ~CNIFHostileSlot
//   3 0x5BC000 GetSharedDispatchMetadata 17 0x5BDEE0 DispatchInputTree
// Secondary (CNIFTextBoard, 0xD93674): 0 0x5BC3A0 dtor thunk.
// Message map 0xD93624 (base CNIFWnd's 0xE15F38; entries 0xEB2CE8): one handler, OnBindControls,
// stored by the dynamic initializer 0xD68290.
class CNIFHostileSlot : public CNIFBarWnd
{
public:
    // --- CNIFBarWnd slot overrides ---
    // slot 0 (0x5BC040): the CNIFHostileSlot runtime-class record (0xEE8810).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x5BC3B0): the record's +0x0C dword (0xEE881C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5BC050 (scalar deleting 0x5BC430 frees through MemCacheFree).
    virtual ~CNIFHostileSlot();
    // slot 3 (0x5BC000): the CNIFHostileSlot message map (0xD93624).
    virtual void* GetSharedDispatchMetadata();
    // slot 17 (0x5BDEE0): a left press on a filled row selects its guild in the parent list. Always
    // taken (1).
    virtual char DispatchInputTree(MSG* pMsg);

public:
    // 0x5BC010
    CNIFHostileSlot();

    // 0x5BC3C0: factory create entry of the runtime-class record: MemCacheAlloc(0x4F4) + ctor; NULL
    // when the allocation fails.
    static CNIFHostileSlot* CreateObject();
    // 0x5BBDA0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFHostileSlot* pObject);

    // 0x5BE5F0 (message-map handler): bind the two columns, hide them and control 131, then
    // register the row with the parent list (CNIFHostileGuild::RegisterSlot). 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x5BD740: show the hostile guild dwGuildId (0: an empty row - the texts hidden, the plain bar).
    void SetGuild(DWORD dwGuildId);
    // 0x5BD850: the highlighted bar when this row shows dwSelectedGuildId (non-zero), else the plain one.
    void UpdateSelection(DWORD dwSelectedGuildId);

public:
    DWORD       m_dwGuildId;       // +0x4E4 0: an empty row
    DWORD       m_bSelected;       // +0x4E8 1 while the highlighted bar is shown
    CNIFStatic* m_pName;           // +0x4EC control 127
    CNIFStatic* m_pSecondColumn;    // +0x4F0 control 128

private:
    CNIFHostileSlot(const CNIFHostileSlot&);            // not defined
    CNIFHostileSlot& operator=(const CNIFHostileSlot&); // not defined
};

C_ASSERT(sizeof(CNIFHostileSlot) == 0x4F4);
C_ASSERT(offsetof(CNIFHostileSlot, m_dwGuildId)    == 0x4E4);
C_ASSERT(offsetof(CNIFHostileSlot, m_bSelected)    == 0x4E8);
C_ASSERT(offsetof(CNIFHostileSlot, m_pName)        == 0x4EC);
C_ASSERT(offsetof(CNIFHostileSlot, m_pSecondColumn) == 0x4F0);

// 0x00EE8090: the CNIFHostileSlot runtime-class record (defined in CNIFHostileSlot.cpp).
extern SGWndRuntimeClass g_CNIFHostileSlotRuntimeClass;
