#pragma once

#include <stddef.h>           // offsetof
#include "CIFFrame.h"
#include "BSLib/PoolStl.h"    // LList, LWString

class CIFGuildMasterLeaveSlot;
class CIFScrollManager;
class CIFButton;

// CIFGuildMasterLeave (RTTI .?AVCIFGuildMasterLeave@@): the window where a guild master picks the
// member who takes over the guild when he leaves (interface window 58, layout
// resinfo\ifguildmasterleave.txt, sections "Create" and "ListWnd"): a title (id 201), a drag bar
// (id 202), the member rows (CIFGuildMasterLeaveSlot) in a scroll list (control 41) and the confirm
// button (control 11, enabled while a member is ticked). The confirmation goes through the NPC talk
// window. sizeof 0x7D0 (registration call 0xD6EA90, factory 0x70A030, deleter 0x709A50). Runtime-class
// record 0xEEB308, base CIFFrame.
//
// Primary vtable 0xDB0064 (CIFFrame's 50 slots); overrides:
//   0 0x709EC0 GetClassMetadataAddress   1 0x709EE0 GetClassMetadataValue   2 0x709F50 ~CIFGuildMasterLeave
//   3 0x709A80 GetSharedDispatchMetadata 10 0x70AA00 OnCreate   21 0x709B10 SetExtentAlias
//   43 0x709B30 CloseWindow
// Secondary (CTextBoard) 0xDB001C: only the dtor thunk. Message map 0xDB000C (handlers stored by
// 0xD6EAA0): OnConfirm 0x70A170, OnCancel 0x709B40, OnMemberSelectionChanged 0x70A6D0.
class CIFGuildMasterLeave : public CIFFrame
{
public:
    typedef LList<CIFGuildMasterLeaveSlot*>::Type SlotList;

    enum
    {
        CONTROL_CONFIRM   = 11,     // CIFButton
        CONTROL_LABEL_12  = 12,
        CONTROL_LIST      = 41,     // CIFScrollManager
        CONTROL_TITLE     = 201,    // created by OnCreate
        CONTROL_DRAG_BAR  = 202,
        CONTROL_ROW       = 301,    // every member row
    };

    // --- CIFFrame slot overrides ---
    // slot 0 (0x709EC0): the CIFGuildMasterLeave runtime-class record (0xEEB308).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x709EE0): the record's +0x0C dword (0xEEB314, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x709E80 (scalar deleting 0x709F50 frees through MemCacheFree).
    virtual ~CIFGuildMasterLeave();
    // slot 3 (0x709A80): the CIFGuildMasterLeave message map (0xDB000C).
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x70AA00): CIFFrame's, the layout, the title and drag bar, the list settings; the
    // confirm button starts disabled and the members are listed. AL=1.
    virtual char OnCreate(int nParam);
    // slot 21 (0x709B10): CIFTileWnd's resize, then the title and drag bar follow.
    virtual int SetExtentAlias(int cx, int cy);
    // slot 43 (0x709B30): closing goes through the interface toggle. AL=1.
    virtual char CloseWindow();

public:
    // 0x709FB0
    CIFGuildMasterLeave();

    // 0x70A030: factory create entry of the runtime-class record: MemCacheAlloc(0x7D0) + ctor; NULL
    // when the allocation fails.
    static CIFGuildMasterLeave* CreateObject();
    // 0x709A50: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFGuildMasterLeave* pObject);

    // 0x709A90: the title (12 high, 12 below the top) and the drag bar (34 high) span the window
    // width less 21, 10 in from the left.
    void LayoutControls();
    // 0x70A0A0: a member row (196 x 24, id 301) in the list for dwMemberId / strName.
    CIFGuildMasterLeaveSlot* CreateMemberSlot(DWORD dwMemberId, LWString strName);
    // 0x70A7A0: the rows again: one per guild member except the master.
    void PopulateMembers();

    // --- message-map handlers ---
    // 0x70A170: the confirm button: refused while the guild's fortress war (or the war of the
    // fortress the guild holds) runs; otherwise the NPC talk asks to confirm the ticked member, and
    // the window closes.
    void OnConfirm();
    // 0x709B40: the cancel button: CloseWindow (slot 43).
    void OnCancel();
    // 0x70A6D0: a row clicked: it becomes the choice when ticked, every other row is unticked; the
    // confirm button follows.
    void OnMemberSelectionChanged();

public:
    SlotList                    m_slots;        // +0x7B0 the member rows
    CIFGuildMasterLeaveSlot*    m_pSelected;    // +0x7BC the ticked row (ctor NULL)
    CIFWnd*                     m_pTitle;       // +0x7C0 id 201 (ctor NULL)
    CIFWnd*                     m_pDragBar;     // +0x7C4 id 202 (ctor NULL)
    CIFScrollManager*           m_pList;        // +0x7C8 control 41
    CIFButton*                  m_pConfirm;     // +0x7CC control 11

private:
    CIFGuildMasterLeave(const CIFGuildMasterLeave&);            // not defined
    CIFGuildMasterLeave& operator=(const CIFGuildMasterLeave&); // not defined
};

C_ASSERT(sizeof(CIFGuildMasterLeave) == 0x7D0);
C_ASSERT(offsetof(CIFGuildMasterLeave, m_slots) == 0x7B0);
C_ASSERT(offsetof(CIFGuildMasterLeave, m_pSelected) == 0x7BC);
C_ASSERT(offsetof(CIFGuildMasterLeave, m_pList) == 0x7C8);
C_ASSERT(offsetof(CIFGuildMasterLeave, m_pConfirm) == 0x7CC);

// 0x00EEB308: the CIFGuildMasterLeave runtime-class record (defined in CIFGuildMasterLeave.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFGuildMasterLeaveRuntimeClass;
