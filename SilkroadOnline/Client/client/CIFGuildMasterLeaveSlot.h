#pragma once

#include <stddef.h>           // offsetof
#include "CIFWnd.h"
#include "BSLib/PoolStl.h"    // LWString

class CIFCheckBox;

// CIFGuildMasterLeaveSlot (RTTI .?AVCIFGuildMasterLeaveSlot@@): one guild member row of the guild
// master leave window (layout resinfo\ifguildmasterleaveslot.txt): a check box (control 10) and the
// member's name (control 11). sizeof 0x378 (registration call 0xD6EB40, factory 0x70AD90, deleter
// 0x70ACA0). Runtime-class record 0xEEB328, base CIFWnd.
//
// Primary vtable 0xDB0234 (CIFWnd's 49 slots); overrides:
//   0 0x70AD00 GetClassMetadataAddress   1 0x70AD80 GetClassMetadataValue   2 0x70AE00 ~CIFGuildMasterLeaveSlot
//   3 0x70ACC0 GetSharedDispatchMetadata 10 0x70AEE0 OnCreate
// Secondary (CTextBoard) 0xDB01EC: only the dtor thunk 0x70AD70. Message map 0xDB01E0: OnSelectionClick
// 0x70AE20.
class CIFGuildMasterLeaveSlot : public CIFWnd
{
public:
    enum
    {
        CONTROL_CHECK = 10,
        CONTROL_NAME  = 11,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x70AD00): the CIFGuildMasterLeaveSlot runtime-class record (0xEEB328).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x70AD80): the record's +0x0C dword (0xEEB334, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x70AD10 (scalar deleting 0x70AE00 frees through MemCacheFree).
    virtual ~CIFGuildMasterLeaveSlot();
    // slot 3 (0x70ACC0): the CIFGuildMasterLeaveSlot message map (0xDB01E0).
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x70AEE0): the layout, the check box with its check picture. AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x70ACD0
    CIFGuildMasterLeaveSlot();

    // 0x70AD90: factory create entry of the runtime-class record: MemCacheAlloc(0x378) + ctor; NULL
    // when the allocation fails.
    static CIFGuildMasterLeaveSlot* CreateObject();
    // 0x70ACA0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFGuildMasterLeaveSlot* pObject);

    // 0x70AD30: the member is ticked.
    BYTE  IsSelected() const;
    // 0x70AD40
    void  SetSelected(BYTE bSelected);
    // 0x70AD60: the member's name (the name control's text).
    const wchar_t* GetMemberName();
    // 0x70AE50: show the member dwMemberId named strName, unticked.
    void  SetMemberData(DWORD dwMemberId, LWString strName);

    // --- message-map handler ---
    // 0x70AE20: the row clicked: the click goes up to the window as a message of this control.
    void  OnSelectionClick();

public:
    DWORD           m_dwMemberId;   // +0x36C (ctor 0)
    CIFCheckBox*    m_pCheck;       // +0x370 control 10
    CIFWnd*         m_pName;        // +0x374 control 11

private:
    CIFGuildMasterLeaveSlot(const CIFGuildMasterLeaveSlot&);            // not defined
    CIFGuildMasterLeaveSlot& operator=(const CIFGuildMasterLeaveSlot&); // not defined
};

C_ASSERT(sizeof(CIFGuildMasterLeaveSlot) == 0x378);
C_ASSERT(offsetof(CIFGuildMasterLeaveSlot, m_dwMemberId) == 0x36C);
C_ASSERT(offsetof(CIFGuildMasterLeaveSlot, m_pCheck) == 0x370);
C_ASSERT(offsetof(CIFGuildMasterLeaveSlot, m_pName) == 0x374);

// 0x00EEB328: the CIFGuildMasterLeaveSlot runtime-class record (defined in CIFGuildMasterLeaveSlot.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFGuildMasterLeaveSlotRuntimeClass;
