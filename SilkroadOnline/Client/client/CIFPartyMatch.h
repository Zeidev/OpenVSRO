#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LVector, LList, LWString
#include "CIFMainFrame.h"

struct SGWndRuntimeClass;
class CIFPartyMatchSlot;
class CIFSpinButtonCtrl;
class CIFVerticalScroll;
class CIFMessageBox;

// CIFPartyMatch (RTTI .?AVCIFPartyMatch@@, IFPartyMatch.cpp): the party-match window (interface panel
// 130, resinfo\ifpartymatch.txt): one page of the registered parties of the server (twelve
// CIFPartyMatchSlot rows, controls 70..81, the own registration first), the page spinner (25), the
// search (master name 47, purpose combo 45, level range 49 / 50, search 55), the column headers that
// sort the list (60..67), and the join (15), whisper (16), auto match (17), register (18), edit (19),
// delete (20) and refresh (56) buttons with the register (105), auto-match (110) and join-progress
// (100) sub-windows. sizeof 0x800 (the factory CreateObject 0x73AE20 allocates 2048 bytes).
// Runtime-class record 0xEEB8CC (registered at 0xD6FA50, deleter 0x732510), base CIFMainFrame.
//
// Primary vtable 0xDB379C (CIFMainFrame's 50 slots); overrides:
//   0 0x737740 GetClassMetadataAddress   1 0x737760 GetClassMetadataValue   2 0x738090 ~CIFPartyMatch
//   3 0x7325A0 GetSharedDispatchMetadata 4 0x7325B0 ReturnMinusOneForArgument (row / header ids)
//   5 0x73AB60 OnTimer                  10 0x73AE90 OnCreate               36 0x732A20 OnMouseWheel
//  43 0x7333F0 CloseWindow
// Secondary (CTextBoard, 0xDB3754): only slot 0 0x737750 (dtor thunk).
// Message map 0xDB3740 (entries 0xEBC5D0, handlers filled by the dynamic initializer 0xD6FA80):
//   control 56 -> OnRefreshButton (0x732A80), 55 -> OnSearchButton (0x73BB80), 15 -> OnJoinButton
//   (0x739500), 16 -> OnWhisperButton (0x7386E0), 17 -> OnAutoMatchButton (0x7396E0), 18 ->
//   OnRegisterButton (0x7397B0), 19 -> OnEditButton (0x739900), 20 -> OnDeleteButton (0x738A30), 60
//   (any header) -> OnSortColumn (0x73E050), 70 (any row) -> OnSelectRow (0x73AAB0), 25 ->
//   OnPageChanged (0x732630), the scroll bar 26 (message 2, code 1) -> OnScroll (0x73AB40), message
//   0x8077 (a simple message box answered) -> OnMessageBoxResult (0x732680).
class CIFPartyMatch : public CIFMainFrame
{
public:
    typedef LVector<DWORD>::Type                IdVector;
    typedef LList<CIFPartyMatchSlot*>::Type     SlotList;

    enum
    {
        CONTROL_JOIN         = 15,
        CONTROL_WHISPER      = 16,
        CONTROL_AUTO_MATCH   = 17,
        CONTROL_REGISTER     = 18,
        CONTROL_EDIT         = 19,
        CONTROL_DELETE       = 20,
        CONTROL_PAGE         = 25,
        CONTROL_SCROLL       = 26,
        CONTROL_TOTAL        = 43,
        CONTROL_PURPOSE      = 45,
        CONTROL_NAME         = 47,
        CONTROL_MIN_LEVEL    = 49,
        CONTROL_MAX_LEVEL    = 50,
        CONTROL_SEARCH       = 55,
        CONTROL_REFRESH      = 56,
        CONTROL_HEADER       = 60,      // 60..67, all map to 60 (slot 4)
        CONTROL_HEADER_LAST  = 67,
        CONTROL_ROW          = 70,      // 70..81, all map to 70 (slot 4)
        CONTROL_ROW_LAST     = 81,
        CONTROL_JOIN_PROGRESS = 100,
        CONTROL_REGISTER_WND = 105,
        CONTROL_AUTO_MATCH_WND = 110,
        ROW_COUNT            = 12,
        TIMER_REFRESH        = 10,      // the refresh button is enabled again
        TIMER_ROWS           = 20,      // the rows are redrawn once after creation
    };

    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x737740): the CIFPartyMatch runtime-class record (0xEEB8CC).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x737760): the record's +0x0C dword (0xEEB8D8, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x737690 (scalar deleting 0x738090 frees through MemCacheFree).
    virtual ~CIFPartyMatch();
    // slot 3 (0x7325A0): the message map 0xDB3740.
    virtual void* GetSharedDispatchMetadata();
    // slot 4 (0x7325B0): the rows 70..81 share the message-map id 70, the headers 60..67 the id 60;
    // others -1.
    virtual int ReturnMinusOneForArgument(void* pId);
    // slot 5 (0x73AB60): timer 10 enables the refresh button again, timer 20 redraws the rows; each
    // runs once.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x73AE90): CIFMainFrame::OnCreate, the four layout sections, the search controls, the
    // rows, the first page requested (unless a party proposal is shown), the timer 20. AL=1.
    virtual char OnCreate(int nParam);
    // slot 36 (0x732A20): the wheel scrolls the rows. 1.
    virtual int OnMouseWheel(int nKeys, int nDelta, int x, int y);
    // slot 43 (0x7333F0): unless a join is in progress the window closes and the interface forgets
    // it. AL=0.
    virtual char CloseWindow();

public:
    // 0x73A630
    CIFPartyMatch();

    // 0x73AE20: factory create entry of the runtime-class record: MemCacheAlloc(0x800) + ctor; NULL
    // when the allocation fails.
    static CIFPartyMatch* CreateObject();
    // 0x732510: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFPartyMatch* pObject);

    // --- message-map handlers ---
    // 0x732630 (control 25): another page: the selection is dropped and the page is requested.
    void OnPageChanged();
    // 0x732680 (message 0x8077): the delete confirmation box (param "type" 1) answered with OK sends
    // the delete of its "reg_id"; the box is closed. 1.
    int  OnMessageBoxResult(int nBoxId, int nResult);
    // 0x732A80 (control 56): the current page is requested again; the button rests for 2 seconds.
    void OnRefreshButton();
    // 0x7386E0 (control 16): whisper to the master of the selected party.
    void OnWhisperButton();
    // 0x738A30 (control 20): the delete confirmation of the own registration.
    void OnDeleteButton();
    // 0x739500 (control 15): ask to join the selected party; the join progress shows.
    void OnJoinButton();
    // 0x7396E0 (control 17): the auto-match window (without a party and registration).
    void OnAutoMatchButton();
    // 0x7397B0 (control 18): the register window, or the reason why the party cannot register.
    void OnRegisterButton();
    // 0x739900 (control 19): the register window to edit the own registration.
    void OnEditButton();
    // 0x73AAB0 (control 70): the clicked row becomes the selection.
    void OnSelectRow();
    // 0x73AB40 (scroll bar 26): the rows follow the scroll position.
    void OnScroll(int wParam, int lParam);
    // 0x73BB80 (control 55): the list is filtered by the search controls.
    void OnSearchButton();
    // 0x73E050 (control 60): the list is sorted by the clicked column (a second click reverses it).
    void OnSortColumn();

    // 0x732610: the page byPage is requested (the own entry is forgotten until the answer). 1.
    char RequestListPage(BYTE byPage);
    // 0x732A70: the page of the page spinner.
    int  GetSelectedPage();
    // 0x732AE0: the join-progress window is open.
    bool IsJoinProgressOpen();
    // 0x7384A0: the buttons are enabled for the own state (party, registration, level).
    void RefreshButtonStates();
    // 0x738890: bDisabled: every button is disabled (a join request is pending); else
    // RefreshButtonStates.
    void SetButtonsDisabled(char bDisabled);
    // 0x738940: bShow (1): the delete confirmation box (param "type" 1); NULL otherwise.
    CIFMessageBox* ShowDeleteConfirmation(char bShow);
    // 0x7390B0: the join-progress window opens (bShow, showing strRequester / strMaster) or closes.
    void ShowJoinProgress(char bShow, LWString strRequester, LWString strMaster);
    // 0x7392C0: the register window opens (bEdit: to edit the own registration) or closes.
    void ShowRegistrationDialog(char bShow, char bEdit);
    // 0x739400: the auto-match window opens or closes.
    void ShowAutoMatchDialog(char bShow);
    // 0x73A700: the id leaves the shown list.
    void RemovePartyId(DWORD dwRegId);
    // 0x73A770: the rows show the shown list from the scroll position, the own registration first.
    void RefreshMemberRows();
    // 0x73A980: the row of registration dwRegId shows its data again.
    void UpdatePartySlot(DWORD dwRegId);
    // 0x73AA40: both id lists are emptied.
    void ClearPartyLists();
    // 0x73B4D0: the id joins both lists.
    void AppendPartyId(DWORD dwRegId);
    // 0x73B5B0: both lists are rebuilt from the received page (the own registration left out).
    void RefreshPartyList();
    // 0x73B780: the shown list keeps the parties matching the search controls.
    void FilterPartyList();

    // 0x7387C0: a registered party master in a full party deletes the registration (to register
    // again; the delete answer then reports DELETE_COMPLETE2).
    static void ReRegisterOwnParty();

private:
    // The scroll bar covers the shown list beyond the twelve rows.
    void UpdateScrollRange();

public:
    // 0x00EEB8C8: set by ReRegisterOwnParty, read and cleared by the delete answer (0xB06B).
    static BYTE s_bDeleteForReRegister;

    BYTE                m_bSortAscending;   // +0x7BC the next sort direction (ctor 1)
    IdVector            m_vecShownIds;      // +0x7C0 the registrations shown (filtered / sorted)
    IdVector            m_vecAllIds;        // +0x7D0 every registration of the page
    SlotList            m_listSlots;        // +0x7E0 the twelve rows (70..81)
    CIFPartyMatchSlot*  m_pSelectedSlot;    // +0x7EC
    BYTE                m_bySortColumn;     // +0x7F0 1..7: the column sorted last
    BYTE                m_byReserved7F1;    // +0x7F1 ctor 0
    CIFSpinButtonCtrl*  m_pPageSpin;        // +0x7F4 control 25
    DWORD               m_dwReserved7F8;    // +0x7F8 ctor 0
    CIFVerticalScroll*  m_pScrollBar;       // +0x7FC control 26

private:
    CIFPartyMatch(const CIFPartyMatch&);            // not defined
    CIFPartyMatch& operator=(const CIFPartyMatch&); // not defined
};

C_ASSERT(sizeof(CIFPartyMatch) == 0x800);
C_ASSERT(offsetof(CIFPartyMatch, m_bSortAscending) == 0x7BC);
C_ASSERT(offsetof(CIFPartyMatch, m_vecShownIds)    == 0x7C0);
C_ASSERT(offsetof(CIFPartyMatch, m_vecAllIds)      == 0x7D0);
C_ASSERT(offsetof(CIFPartyMatch, m_listSlots)      == 0x7E0);
C_ASSERT(offsetof(CIFPartyMatch, m_pSelectedSlot)  == 0x7EC);
C_ASSERT(offsetof(CIFPartyMatch, m_bySortColumn)   == 0x7F0);
C_ASSERT(offsetof(CIFPartyMatch, m_pPageSpin)      == 0x7F4);
C_ASSERT(offsetof(CIFPartyMatch, m_pScrollBar)     == 0x7FC);

// 0x00EEB8CC: the CIFPartyMatch runtime-class record (defined in CIFPartyMatch.cpp).
extern SGWndRuntimeClass g_CIFPartyMatchRuntimeClass;
