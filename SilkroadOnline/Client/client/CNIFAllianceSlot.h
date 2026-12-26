#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "CNIFBarWnd.h"

class CNIFStatic;
struct SGWndRuntimeClass;

// CNIFAllianceSlot (RTTI .?AVCNIFAllianceSlot@@, sriflib layout): one row of the guild alliance list
// (CNIFAllianceGuild, the row's parent). A CNIFBarWnd with two child statics bound by the message-map
// handler OnBindControls: the guild name (control 127) and its member count (control 128); a third
// child (control 131) is shown with them. SetGuild fills them from the alliance record; the selected
// row has the highlighted bar. A left press selects the guild. sizeof 0x4F4 (the factory CreateObject
// 0x57B5B0 allocates 1268 bytes). Runtime-class record 0xEE8090 (registered at 0xD66250), base
// CNIFBarWnd.
//
// Primary vtable 0xD8C50C (CNIFBarWnd's layout); overrides:
//   0 0x57AD00 GetClassMetadataAddress   1 0x57B5A0 GetClassMetadataValue   2 0x57B620 ~CNIFAllianceSlot
//   3 0x57ACC0 GetSharedDispatchMetadata 17 0x57E820 DispatchInputTree
// Secondary (CNIFTextBoard, 0xD8C4C4): 0 0x57B590 dtor thunk.
// Message map 0xD8C430 (base CNIFWnd's 0xE15F38; entries 0xEB0480): one handler, OnBindControls,
// stored by the dynamic initializer 0xD66260.
class CNIFAllianceSlot : public CNIFBarWnd
{
public:
    // --- CNIFBarWnd slot overrides ---
    // slot 0 (0x57AD00): the CNIFAllianceSlot runtime-class record (0xEE8090).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x57B5A0): the record's +0x0C dword (0xEE809C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x57AD10 (scalar deleting 0x57B620 frees through MemCacheFree).
    virtual ~CNIFAllianceSlot();
    // slot 3 (0x57ACC0): the CNIFAllianceSlot message map (0xD8C430).
    virtual void* GetSharedDispatchMetadata();
    // slot 17 (0x57E820): a left press on a filled row selects its guild in the parent list. Always
    // taken (1).
    virtual char DispatchInputTree(MSG* pMsg);

public:
    // 0x57ACD0
    CNIFAllianceSlot();

    // 0x57B5B0: factory create entry of the runtime-class record: MemCacheAlloc(0x4F4) + ctor; NULL
    // when the allocation fails.
    static CNIFAllianceSlot* CreateObject();
    // 0x57AB80: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFAllianceSlot* pObject);

    // 0x57FDC0 (message-map handler): bind the name and the count, hide them and control 131, then
    // register the row with the parent list (CNIFAllianceGuild::RegisterSlot). 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x57D0A0: show the alliance guild dwGuildId (0: an empty row - the texts hidden, the plain bar).
    // The guild CCharacterDependentData +0x240 names is drawn in orange, the others in white.
    void SetGuild(DWORD dwGuildId);
    // 0x57D240: the highlighted bar when this row shows dwSelectedGuildId (non-zero), else the plain one.
    void UpdateSelection(DWORD dwSelectedGuildId);

public:
    DWORD       m_dwGuildId;       // +0x4E4 0: an empty row
    DWORD       m_bSelected;       // +0x4E8 1 while the highlighted bar is shown
    CNIFStatic* m_pName;           // +0x4EC control 127
    CNIFStatic* m_pMemberCount;    // +0x4F0 control 128

private:
    CNIFAllianceSlot(const CNIFAllianceSlot&);            // not defined
    CNIFAllianceSlot& operator=(const CNIFAllianceSlot&); // not defined
};

C_ASSERT(sizeof(CNIFAllianceSlot) == 0x4F4);
C_ASSERT(offsetof(CNIFAllianceSlot, m_dwGuildId)    == 0x4E4);
C_ASSERT(offsetof(CNIFAllianceSlot, m_bSelected)    == 0x4E8);
C_ASSERT(offsetof(CNIFAllianceSlot, m_pName)        == 0x4EC);
C_ASSERT(offsetof(CNIFAllianceSlot, m_pMemberCount) == 0x4F0);

// 0x00EE8090: the CNIFAllianceSlot runtime-class record (defined in CNIFAllianceSlot.cpp).
extern SGWndRuntimeClass g_CNIFAllianceSlotRuntimeClass;
