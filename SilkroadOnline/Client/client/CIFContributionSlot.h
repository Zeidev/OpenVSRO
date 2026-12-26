#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "CIFBarWnd.h"

class CIFStatic;
struct SGWndRuntimeClass;

// CIFContributionSlot (RTTI .?AVCIFContributionSlot@@): one row of the guild window's contribution list:
// a CIFBarWnd row whose label (103 x 15, moved 32 / 6 in, centred) shows a guild member's name, with two
// number labels of its own (controls 11 and 12) for two of the member record's values. A left release
// reports command 0. sizeof 0x514 (the factory CreateObject 0x712730 allocates 1300 bytes). Runtime-
// class record 0xEEB4D0 (registered at 0xD6F160, deleter 0x712590), base CIFBarWnd.
//
// Primary vtable 0xDB14AC (CIFBarWnd's 49 slots); overrides:
//   0 0x7125E0 GetClassMetadataAddress   1 0x712720 GetClassMetadataValue   2 0x7127A0 ~CIFContributionSlot
//  10 0x712610 OnCreate                 29 0x7126F0 StubReturnZero29 (left release)
// Secondary (CTextBoard, 0xDB1464): only slot 0 0x712710 (dtor thunk).
//
// 0x712840 (a row-picture select / deselect, "interface\ifcommon\com_bar01select_" or none) has no
// caller in the original: dead, not ported.
class CIFContributionSlot : public CIFBarWnd
{
public:
    // --- CIFBarWnd slot overrides ---
    // slot 0 (0x7125E0): the CIFContributionSlot runtime-class record (0xEEB4D0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x712720): the record's +0x0C dword (0xEEB4DC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7125F0 (scalar deleting 0x7127A0 frees through MemCacheFree).
    virtual ~CIFContributionSlot();
    // slot 10 (0x712610): CIFBarWnd's; the label resized to 103 x 15 and moved by (32, 6), centred;
    // the two number labels created. AL=1.
    virtual char OnCreate(int nParam);
    // slot 29 (0x7126F0): left button released over the row: report command 0 with the row's control
    // id. Handled (1).
    virtual int StubReturnZero29(int nFlags, int x, int y);

public:
    // 0x7125B0
    CIFContributionSlot();

    // 0x712730: factory create entry of the runtime-class record: MemCacheAlloc(0x514) + ctor; NULL
    // when the allocation fails.
    static CIFContributionSlot* CreateObject();
    // 0x712590: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFContributionSlot* pObject);

    // 0x7127C0: show the guild member dwMemberId (CCharacterDependentData::FindGuildMember): the name,
    // its level and its donated points; nothing happens when there is no such member.
    void SetMember(DWORD dwMemberId);

    enum { CONTROL_LEVEL = 11, CONTROL_POINTS = 12 };

public:
    DWORD      m_dwMemberId;     // +0x508 the member shown (set by SetMember)
    CIFStatic* m_pLevelLabel;    // +0x50C control 11 at (185, 6), 34 x 15
    CIFStatic* m_pPointsLabel;   // +0x510 control 12 at (263, 6), 112 x 15

private:
    CIFContributionSlot(const CIFContributionSlot&);            // not defined
    CIFContributionSlot& operator=(const CIFContributionSlot&); // not defined
};

C_ASSERT(sizeof(CIFContributionSlot) == 0x514);
C_ASSERT(offsetof(CIFContributionSlot, m_dwMemberId)   == 0x508);
C_ASSERT(offsetof(CIFContributionSlot, m_pLevelLabel)  == 0x50C);
C_ASSERT(offsetof(CIFContributionSlot, m_pPointsLabel) == 0x510);

// 0x00EEB4D0: the CIFContributionSlot runtime-class record (defined in CIFContributionSlot.cpp).
extern SGWndRuntimeClass g_CIFContributionSlotRuntimeClass;
