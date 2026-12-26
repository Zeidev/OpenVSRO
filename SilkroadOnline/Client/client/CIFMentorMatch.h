#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LVector, LList, LString
#include "CIFMainFrame.h"

struct SGWndRuntimeClass;
class CIFMentorMatchSlot;
class CIFSpinButtonCtrl;
class CIFVerticalScroll;
class CIFMessageBox;

// CIFMentorMatch (RTTI .?AVCIFMentorMatch@@): the training-camp (mentor) match window (interface panel
// 153, resinfo\ifmentormatch.txt): one page of the registered camps of the server (twelve
// CIFMentorMatchSlot rows, controls 70..81, the own registration first), the page spinner (25), the
// search (master name 47, honor level combo 45, recruit kind combo 46, search 55), the column headers
// that sort the list (60..67), and the join (15), whisper (16), register (18), edit (19), delete (20) and
// refresh (56) buttons with the registration message box (100, CIFMessageBox layout 8) and the
// join-progress window (200). sizeof 0x800 (the factory CreateObject 0x770FF0 allocates 2048 bytes).
// Runtime-class record 0xEEBF24 (registered at 0xD70E50, deleter 0x7692E0), base CIFMainFrame. The
// window is the mentor twin of CIFPartyMatch.
//
// Primary vtable 0xDB84C4 (CIFMainFrame's 50 slots); overrides:
//   0 0x76E690 GetClassMetadataAddress   1 0x76E6B0 GetClassMetadataValue   2 0x76F180 ~CIFMentorMatch
//   3 0x769360 GetSharedDispatchMetadata 4 0x769370 ReturnMinusOneForArgument (row / header ids)
//   5 0x770F40 OnTimer                  10 0x770910 OnCreate               36 0x769950 OnMouseWheel
//  43 0x769F40 CloseWindow
// Secondary (CTextBoard): only the dtor thunk 0x76E6A0.
// Message map 0xDB8450 (entries 0xEBDF00, handlers filled by the dynamic initializer 0xD70E80):
//   control 56 -> OnRefreshButton (0x769F70), 55 -> OnSearchButton (0x771990), 15 -> OnJoinButton
//   (0x770690), 16 -> OnWhisperButton (0x76F6D0), 18 -> OnRegisterButton (0x7693D0), 19 -> OnEditButton
//   (0x769470), 20 -> OnDeleteButton (0x769510), 60 (any header) -> OnSortColumn (0x7727C0), 70 (any
//   row) -> OnSelectRow (0x770E40), message 0x8077 (the registration box answered) -> OnMessageBoxResult
//   (0x76FCC0), the scroll bar 26 (message 2, code 1) -> OnScroll (0x770F90).
class CIFMentorMatch : public CIFMainFrame
{
public:
    typedef LVector<DWORD>::Type                IdVector;
    typedef LList<CIFMentorMatchSlot*>::Type    SlotList;

    enum
    {
        CONTROL_JOIN          = 15,
        CONTROL_WHISPER       = 16,
        CONTROL_REGISTER      = 18,
        CONTROL_EDIT          = 19,
        CONTROL_DELETE        = 20,
        CONTROL_PAGE          = 25,
        CONTROL_SCROLL        = 26,
        CONTROL_HONOR_LEVEL   = 45,
        CONTROL_RECRUIT_KIND  = 46,
        CONTROL_NAME          = 47,
        CONTROL_SEARCH        = 55,
        CONTROL_REFRESH       = 56,
        CONTROL_HEADER        = 60,     // 60..67, all map to 60 (slot 4)
        CONTROL_HEADER_LAST   = 67,
        CONTROL_ROW           = 70,     // 70..81, all map to 70 (slot 4)
        CONTROL_ROW_LAST      = 81,
        CONTROL_REGISTER_BOX  = 100,
        CONTROL_JOIN_PROGRESS = 200,
        ROW_COUNT             = 12,
        TIMER_REFRESH         = 10,     // the refresh button is enabled again
        TIMER_ROWS            = 11,     // the rows are redrawn once
    };

    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x76E690): the CIFMentorMatch runtime-class record (0xEEBF24).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x76E6B0): the record's +0x0C dword (0xEEBF30, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x76E5E0 (scalar deleting 0x76F180 frees through MemCacheFree).
    virtual ~CIFMentorMatch();
    // slot 3 (0x769360): the message map 0xDB8450.
    virtual void* GetSharedDispatchMetadata();
    // slot 4 (0x769370): the rows 70..81 share the message-map id 70, the headers 60..67 the id 60;
    // others -1.
    virtual int ReturnMinusOneForArgument(void* pId);
    // slot 5 (0x770F40): timer 10 enables the refresh button again, timer 11 redraws the rows; each runs
    // once.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x770910): CIFMainFrame::OnCreate, the four layout sections, the rows, the two search
    // combos, the first page requested, the buttons. AL=1.
    virtual char OnCreate(int nParam);
    // slot 36 (0x769950): the wheel scrolls the rows. 1.
    virtual int OnMouseWheel(int nKeys, int nDelta, int x, int y);
    // slot 43 (0x769F40): unless a join is in progress the window closes and the interface forgets it.
    // AL=0.
    virtual char CloseWindow();

public:
    // 0x770850
    CIFMentorMatch();

    // 0x770FF0: factory create entry of the runtime-class record: MemCacheAlloc(0x800) + ctor; NULL
    // when the allocation fails.
    static CIFMentorMatch* CreateObject();
    // 0x7692E0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFMentorMatch* pObject);

    // --- message-map handlers ---
    // 0x7699A0: the page control (25): an empty handler.
    void OnPageControlClicked();
    // 0x769F70 (control 56): the current page is requested again; the button rests for 2 seconds.
    void OnRefreshButton();
    // 0x771990 (control 55): the list is filtered by the search controls.
    void OnSearchButton();
    // 0x770690 (control 15): ask to join the camp of the selected row; the join progress shows.
    void OnJoinButton();
    // 0x76F6D0 (control 16): whisper to the master of the selected camp.
    void OnWhisperButton();
    // 0x7693D0 (control 18): the registration box (state "register").
    void OnRegisterButton();
    // 0x769470 (control 19): the registration box (state "modify").
    void OnEditButton();
    // 0x769510 (control 20): the own registration is deleted.
    void OnDeleteButton();
    // 0x7727C0 (control 60): the list is sorted by the clicked column (a second click reverses it).
    void OnSortColumn();
    // 0x770E40 (control 70): the clicked row becomes the selection.
    void OnSelectRow();
    // 0x76FCC0 (message 0x8077): the registration box answered: OK sends the register / modify request
    // (unless the text is empty or the camp is full of the wanted kind); the box closes (not after an
    // empty text). 0 after an empty text, else 1.
    int  OnMessageBoxResult(CIFMessageBox* pBox, int nResult);
    // 0x770F90 (scroll bar 26): the rows follow the scroll position.
    void OnScroll(int wParam, int lParam);

    // 0x769530: the join-progress window (200) is open.
    bool IsJoinProgressOpen();
    // 0x769930: the page byPage is requested (the own entry is forgotten until the answer). 1.
    static char RequestListPage(BYTE byPage);
    // 0x76F430: the buttons are enabled for the own state (registration, camp, level).
    void RefreshButtonStates();
    // 0x76F7B0: the camp master's registration is deleted when the camp has no room left for the kind it
    // recruits (the delete answer then reports MACHING_PULL_DELETE; s_byPullDeleteKind).
    static void DeleteRegistrationIfCampFull();
    // 0x770050: the join-progress window opens (bShow) or closes; the buttons follow. The two names are
    // not used (the window gets empty ones).
    void ShowJoinProgress(char bShow, LString strRequester, LString strMaster);
    // 0x770BC0: the rows show the shown list from the scroll position, the own registration first.
    void RefreshMemberRows();
    // 0x770DD0: both id lists are emptied.
    void ClearMatchLists();
    // 0x770ED0: the id leaves the shown list.
    void RemoveMatchId(DWORD dwRegId);
    // 0x771060: the id joins both lists.
    void AppendMatchId(DWORD dwRegId);
    // 0x771090: both lists are rebuilt from the received page (the own registration left out).
    void OnMatchListReceived();
    // 0x771270: the shown list keeps the camps matching the search controls.
    void FilterMatchList();

private:
    // 0x7693D0 / 0x769470: the registration box in state pszState.
    void ShowRegisterBox(const char* pszState);
    // The scroll bar covers the shown list beyond the twelve rows.
    void UpdateScrollRange();

public:
    // 0x00EEBF20: 1 / 2 while a delete made by DeleteRegistrationIfCampFull is pending (the kind the
    // camp could not take); read and cleared by the delete answer (0xB47C; accessors 0x88C790 /
    // 0x88C7A0).
    static BYTE s_byPullDeleteKind;

    BYTE                m_bSortAscending;   // +0x7BC the next sort direction (not set by the ctor)
    BYTE                m_bySortColumn;     // +0x7BD 1..7: the column sorted last (not set by the ctor)
    BYTE                m_abyReserved7BE[2];
    CIFMessageBox*      m_pRegisterBox;     // +0x7C0 control 100 (OnRegisterButton / OnEditButton)
    IdVector            m_vecShownIds;      // +0x7C4 the registrations shown (filtered / sorted)
    IdVector            m_vecAllIds;        // +0x7D4 every registration of the page
    SlotList            m_listSlots;        // +0x7E4 the twelve rows (70..81)
    CIFVerticalScroll*  m_pScrollBar;       // +0x7F0 control 26
    CIFSpinButtonCtrl*  m_pPageSpin;        // +0x7F4 control 25
    CIFMentorMatchSlot* m_pSelectedSlot;    // +0x7F8
    DWORD               m_dwReserved7FC;    // +0x7FC ctor 0

private:
    CIFMentorMatch(const CIFMentorMatch&);            // not defined
    CIFMentorMatch& operator=(const CIFMentorMatch&); // not defined
};

C_ASSERT(sizeof(CIFMentorMatch) == 0x800);
C_ASSERT(offsetof(CIFMentorMatch, m_bSortAscending) == 0x7BC);
C_ASSERT(offsetof(CIFMentorMatch, m_bySortColumn)   == 0x7BD);
C_ASSERT(offsetof(CIFMentorMatch, m_pRegisterBox)   == 0x7C0);
C_ASSERT(offsetof(CIFMentorMatch, m_vecShownIds)    == 0x7C4);
C_ASSERT(offsetof(CIFMentorMatch, m_vecAllIds)      == 0x7D4);
C_ASSERT(offsetof(CIFMentorMatch, m_listSlots)      == 0x7E4);
C_ASSERT(offsetof(CIFMentorMatch, m_pScrollBar)     == 0x7F0);
C_ASSERT(offsetof(CIFMentorMatch, m_pPageSpin)      == 0x7F4);
C_ASSERT(offsetof(CIFMentorMatch, m_pSelectedSlot)  == 0x7F8);

// 0x00EEBF24: the CIFMentorMatch runtime-class record (defined in CIFMentorMatch.cpp).
extern SGWndRuntimeClass g_CIFMentorMatchRuntimeClass;
