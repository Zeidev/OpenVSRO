#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "CNIFBarWnd.h"

class CNIFStatic;
struct SGWndRuntimeClass;

// CNIFContributionSlot (RTTI .?AVCNIFContributionSlot@@, sriflib layout): one row of the guild war
// window's contribution list (CNIFGuildWar, the row's parent): a guild member's name and two of its
// record values. A CNIFBarWnd with three child statics bound (and hidden) by the message-map handler
// OnBindControls (controls 503, 504, 505); SetMember fills them. No input of its own. sizeof 0x4F0 (the
// factory CreateObject 0x5AE1B0 allocates 1264 bytes). Runtime-class record 0xEE8730 (registered at
// 0xD67C70), base CNIFBarWnd.
//
// Primary vtable 0xD91FD4 (CNIFBarWnd's layout); overrides:
//   0 0x5AD8F0 GetClassMetadataAddress   1 0x5AE1A0 GetClassMetadataValue
//   2 0x5AE250 ~CNIFContributionSlot     3 0x5AD8C0 GetSharedDispatchMetadata
// Secondary (CNIFTextBoard, 0xD91F8C): 0 0x5AE100 dtor thunk.
// Message map 0xD91E1C (base CNIFWnd's 0xE15F38; entries 0xEB2508): one handler, OnBindControls,
// stored by the dynamic initializer 0xD67C80.
class CNIFContributionSlot : public CNIFBarWnd
{
public:
    // --- CNIFBarWnd slot overrides ---
    // slot 0 (0x5AD8F0): the CNIFContributionSlot runtime-class record (0xEE8730).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x5AE1A0): the record's +0x0C dword (0xEE873C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5AD900 (scalar deleting 0x5AE250 frees through MemCacheFree).
    virtual ~CNIFContributionSlot();
    // slot 3 (0x5AD8C0): the CNIFContributionSlot message map (0xD91E1C).
    virtual void* GetSharedDispatchMetadata();

public:
    // 0x5AD8D0
    CNIFContributionSlot();

    // 0x5AE1B0: factory create entry of the runtime-class record: MemCacheAlloc(0x4F0) + ctor; NULL
    // when the allocation fails.
    static CNIFContributionSlot* CreateObject();
    // 0x5AD750: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFContributionSlot* pObject);

    // 0x5B2FE0 (message-map handler): bind and hide the three columns, then register the row with the
    // war window (CNIFGuildWar::RegisterContributionSlot). 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x5AE590: show the guild member dwMemberId - its name and its +0x3C / +0x30 values ("%d") - or
    // hide the columns for 0.
    void SetMember(DWORD dwMemberId);

public:
    CNIFStatic* m_pName;           // +0x4E4 control 503
    CNIFStatic* m_pLevel;        // +0x4E8 control 504: the member level (SGuildMember::dwLevel)
    CNIFStatic* m_pDonatedPoints;        // +0x4EC control 505: the donated points (SGuildMember::dwDonatedPoints)

private:
    CNIFContributionSlot(const CNIFContributionSlot&);            // not defined
    CNIFContributionSlot& operator=(const CNIFContributionSlot&); // not defined
};

C_ASSERT(sizeof(CNIFContributionSlot) == 0x4F0);
C_ASSERT(offsetof(CNIFContributionSlot, m_pName)    == 0x4E4);
C_ASSERT(offsetof(CNIFContributionSlot, m_pLevel) == 0x4E8);
C_ASSERT(offsetof(CNIFContributionSlot, m_pDonatedPoints) == 0x4EC);

// 0x00EE8730: the CNIFContributionSlot runtime-class record (defined in CNIFContributionSlot.cpp).
extern SGWndRuntimeClass g_CNIFContributionSlotRuntimeClass;
