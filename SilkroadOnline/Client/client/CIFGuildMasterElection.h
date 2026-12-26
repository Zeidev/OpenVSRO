#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "CIFFrame.h"
#include "BSLib/PoolStl.h"    // LList, LWString

class CIFStatic;
class CIFButton;
class CIFScrollManager;
class CIFGuildMasterElectionSlot;

struct SGWndRuntimeClass;

// CIFGuildMasterElection (RTTI .?AVCIFGuildMasterElection@@; layout resinfo\ifguildmasterelection.txt
// sections "Create" and "ListWnd"): interface window 57, the guild master election ballot: one
// CIFGuildMasterElectionSlot row per candidate of the vote (in a CIFScrollManager list, control 41),
// the time left (control 14), Vote (11, enabled while a row is checked; request 0x7107 through the
// guild NPC) and Cancel (12). sizeof 0x7D8 (the factory CreateObject 0x7088F0 allocates 2008 bytes).
// Runtime-class record 0xEEB2C8 (registered at 0xD6E960, deleter 0x708210), base CIFFrame.
//
// Primary vtable 0xDAFD5C (CIFFrame's slots); overrides:
//   0 0x708770 GetClassMetadataAddress   1 0x708790 GetClassMetadataValue   2 0x708800 ~CIFGuildMasterElection
//   3 0x708240 GetSharedDispatchMetadata 10 0x708D50 OnCreate              21 0x7082D0 SetExtentAlias
//  43 0x7082F0 CloseWindow
// Message map 0xDAFD08 (entries 0xEBB020, dynamic initializer 0xD6E970): control 11 -> OnVote
// (0x708310), 12 -> OnCancel (0x708370), 301 (a candidate row) -> UpdateSelectionIndex (0x709600).
class CIFGuildMasterElection : public CIFFrame
{
public:
    // --- CIFFrame slot overrides ---
    // slot 0 (0x708770): the CIFGuildMasterElection runtime-class record (0xEEB2C8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x708790): the record's +0x0C dword (its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x708730 (scalar deleting 0x708800 frees through MemCacheFree).
    virtual ~CIFGuildMasterElection();
    // slot 3 (0x708240): the message map 0xDAFD08.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x708D50): CIFFrame's create, the layouts, the title and the drag area, the buttons, the list setup; Vote disabled, no selection. AL=1.
    virtual char OnCreate(int nParam);
    // slot 21 (0x7082D0): CIFTileWnd's resize, then the title and the drag area follow the width.
    virtual int SetExtentAlias(int cx, int cy);
    // slot 43 (0x7082F0): the window closed through the interface; AL=1.
    virtual char CloseWindow();

public:
    // 0x708860
    CIFGuildMasterElection();

    // 0x7088F0: factory create entry of the runtime-class record: MemCacheAlloc(0x7D8) + ctor; NULL
    // when the allocation fails.
    static CIFGuildMasterElection* CreateObject();
    // 0x708210: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFGuildMasterElection* pObject);

    enum
    {
        CONTROL_VOTE        = 11,
        CONTROL_CANCEL      = 12,
        CONTROL_TIME        = 14,
        CONTROL_LIST        = 41,
        CONTROL_TITLE       = 201,      // created by OnCreate
        CONTROL_DRAG_AREA   = 202,
        CONTROL_CANDIDATE   = 301,      // the candidate rows
        NO_SELECTION        = -1,
    };

    // 0x709340 (CGInterface::ToggleGuildMasterElectionWnd): the rows rebuilt from the candidates of the
    // vote dwVoteId; the time left (dwRemainingMs) shown in minutes.
    void ResetListAndFill(DWORD dwVoteId, DWORD dwRemainingMs);
    // 0x709590 (the vote update 0x8897C0): every row's vote count refreshed from the vote.
    void RefreshListItems();
    // 0x708540 (the vote update 0x8897C0): the time left in minutes.
    void SetRemainingTime(DWORD dwRemainingMs);

    // --- message-map handlers ---
    // 0x708310 (control 11): the checked candidate is voted for through the guild NPC; the window closes.
    void OnVote();
    // 0x708370 (control 12): the window closes.
    void OnCancel();
    // 0x709600 (control 301): the clicked row becomes the selection (or none when unchecked), the
    // other rows are unchecked, Vote follows the selection.
    void UpdateSelectionIndex();

private:
    // 0x708250: the title and the drag area span the width (less 21 pixels).
    void LayoutControls();
    // 0x708960: a candidate row (221 x 24, id 301) in the list for dwCandidateId.
    CIFGuildMasterElectionSlot* CreateCandidateSlot(DWORD dwCandidateId, LWString strName, BYTE byVotes);

public:
    LList<CIFGuildMasterElectionSlot*>::Type m_listSlots;   // +0x7B0 the candidate rows
    DWORD               m_dwVoteId;         // +0x7BC ResetListAndFill (ctor 0)
    CIFStatic*          m_pTimeText;        // +0x7C0 control 14 (ctor NULL)
    int                 m_nSelectedIndex;   // +0x7C4 the checked row, NO_SELECTION (ctor -1)
    CIFStatic*          m_pTitle;           // +0x7C8 control 201 (ctor NULL)
    CIFWnd*             m_pDragArea;        // +0x7CC control 202 (a CIFDragableArea; ctor NULL)
    CIFScrollManager*   m_pList;            // +0x7D0 control 41
    CIFButton*          m_pVoteButton;      // +0x7D4 control 11

private:
    CIFGuildMasterElection(const CIFGuildMasterElection&);            // not defined
    CIFGuildMasterElection& operator=(const CIFGuildMasterElection&); // not defined
};

C_ASSERT(sizeof(CIFGuildMasterElection) == 0x7D8);
C_ASSERT(offsetof(CIFGuildMasterElection, m_listSlots)      == 0x7B0);
C_ASSERT(offsetof(CIFGuildMasterElection, m_dwVoteId)       == 0x7BC);
C_ASSERT(offsetof(CIFGuildMasterElection, m_nSelectedIndex) == 0x7C4);
C_ASSERT(offsetof(CIFGuildMasterElection, m_pList)          == 0x7D0);
C_ASSERT(offsetof(CIFGuildMasterElection, m_pVoteButton)    == 0x7D4);

// 0xEEB2C8: the CIFGuildMasterElection runtime-class record (defined in CIFGuildMasterElection.cpp).
extern SGWndRuntimeClass g_CIFGuildMasterElectionRuntimeClass;
