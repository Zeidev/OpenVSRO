#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LList, LVector
#include "CNIFFrame.h"

class CNIFButton;
class CNIFEdit;
class CNIFStatic;
class CNIFScrollBar;
class CNIFLetterSlot;
class CNIFMultiLetter;
class CIFMessageBox;
struct SStoredEntry;
struct SGWndRuntimeClass;

// CNIFLetter (RTTI .?AVCNIFLetter@@, sriflib): the mail box page of the community window (control 700
// under 177 of the guild window): the letter list (CNIFLetterSlot rows over the stored letters of
// CCharacterDependentData, a scroll bar 338, the count ": n / 20", sorting by sender (114) or date
// (113)), the read / write view (control 800: the name line 64, the text 67, buttons 100 / 200 send,
// 118..120 reply / delete) and the guild / union letter recipient list (900, CNIFMultiLetter). Own
// members +0x78C..+0x7F7, sizeof 0x7F8 (factory CreateObject 0x5C3E30 allocates 2040 bytes).
// Runtime-class record 0xEE8830 (registered at 0xD68300), base CNIFFrame.
//
// Primary vtable 0xD93C14 (CNIFFrame's layout); overrides:
//   0 0x5C0AF0 GetClassMetadataAddress   1 0x5C0B10 GetClassMetadataValue
//   2 0x5C0C00 ~CNIFLetter               3 0x5BEB90 GetSharedDispatchMetadata
//  23 0x5BF6D0 SetVisible               36 0x5C3670 OnMouseWheel
// Message map 0xD939D0 (stored by its dynamic initializer, 0xD68311..): OnKeyDown (0x5C49D0),
// OnBindControls (0x5C4A70), OnWriteClicked (0x5BFA30), OpenSelectedLetter (0x5C0D60),
// OnDeleteClicked (0x5C12D0), SelectGuildLetter (0x5BEC10), SelectUnionLetter (0x5BEC40),
// OnSendClicked (0x5C4B90), CloseDetail (0x5C49A0, two entries), OnReplyClicked (0x5BFC40),
// OnDetailDeleteClicked (0x5C49C0), OnSortButtonClicked (0x5C47B0, two entries), OnScrollChanged
// (0x5C3540), OnDeleteBoxResult (0x5C2AA0).
class CNIFLetter : public CNIFFrame
{
public:
    // --- CNIFFrame slot overrides ---
    // slot 0 (0x5C0AF0): the CNIFLetter runtime-class record (0xEE8830).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x5C0B10): the record's +0x0C dword (0xEE883C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5C0A10 (scalar deleting 0x5C0C00 frees through MemCacheFree).
    virtual ~CNIFLetter();
    // slot 3 (0x5BEB90): the message map 0xD939D0.
    virtual void* GetSharedDispatchMetadata();
    // slot 23 (0x5BF6D0): on show, ask for the letter list (unless loaded) and switch the letter alarm
    // icon off; the guild letter buttons by the guild level; then CNIFWnd::SetVisible.
    virtual int SetVisible(unsigned char bVisible);
    // slot 36 (0x5C3670): the wheel scrolls the list by one step, the rows and the selection are
    // refreshed (also for a zero delta); handled.
    virtual int OnMouseWheel(int nKeys, int nDelta, int x, int y);

public:
    // 0x5C3B40
    CNIFLetter();

    // 0x5C3E30: factory create entry of the runtime-class record: MemCacheAlloc(0x7F8) + ctor; NULL
    // when the allocation fails.
    static CNIFLetter* CreateObject();
    // 0x5BEB30: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFLetter* pObject);

    // --- message-map handlers ---
    // 0x5C49D0: with the read / write view open: Tab and Enter move the focus from the name line to the
    // text (Tab also back), Escape closes the view; 1 for those keys, else 0.
    int  OnKeyDown(int nKey, int nArg2, int nArg3);
    // 0x5C4A70: bind the controls (name line: 12 characters, keys to the parent; text: 1000 characters,
    // multi-line, as wide as its frame), focus the name line, reset the scroll bar, read the letters. 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x5BFA30: open the view to write a letter (the name line fixed to the guild / union text in those
    // compose modes).
    void OnWriteClicked();
    // 0x5C0D60 (also CNIFLetterSlot): open the selected letter read-only and ask for its text.
    void OpenSelectedLetter();
    // 0x5C12D0: ask whether to delete the selected letter (simple message box, type 1 with its index).
    void OnDeleteClicked();
    // 0x5BEC10 / 0x5BEC40: show the recipient list of the guild members / the union guild masters,
    // compose mode 1 / 2.
    void SelectGuildLetter();
    void SelectUnionLetter();
    // 0x5C4B90: send the written letter (a name and a text are needed): to the name line's character
    // in compose mode 0, to the checked recipients in the guild / union modes; the send buttons stay
    // disabled until timer 25 (5 s) fires. The view closes and the list is read again.
    void OnSendClicked();
    // 0x5C49A0: close the read / write view, read the letters again.
    void CloseDetail();
    // 0x5BFC40: answer the selected letter: the view in write mode addressed to its sender.
    void OnReplyClicked();
    // 0x5C49C0: close the view, then ask to delete the selected letter.
    void OnDetailDeleteClicked();
    // 0x5C47B0: 114 sorts by sender, 113 by date (each click flips the date order).
    void OnSortButtonClicked();
    // 0x5C3540: the scroll bar moved: refill the rows, keep the selected letter selected.
    void OnScrollChanged(int nArg1, int nArg2);
    // 0x5C2AA0: the delete confirmation closed; "yes" sends the delete request for the letter. 1.
    int  OnDeleteBoxResult(DWORD wParam, int nResult);

    // --- called by other windows / the packet handlers ---
    // 0x5BED20 (CNIFCommunityWnd): the compose mode, the recipient list hidden.
    void SetComposeMode(BYTE byComposeMode);
    // 0x5BEC70 (also the guild packet handlers): the guild letter button from guild level 3, the
    // union letter button from level 4; the recipient list hidden.
    void UpdateGuildLetterButtons();
    // 0x5BEBD0 (also CGInterface): enable or disable the two send buttons of the view (100 / 200).
    void EnableSendButtons(BYTE bEnable);
    // 0x5C1030 (the letter text packet): show the letter byIndex in the view.
    void OpenLetterByIndex(BYTE byIndex);
    // 0x5C29C0 (also CNIFLetterSlot): select the row pSlot (NULL: none); the selected index follows.
    void SelectLetterSlot(CNIFLetterSlot* pSlot);
    // 0x5C32B0: fill the rows from the sorted letters at the scroll position, the count text.
    void RefreshLetterRows();
    // 0x5C3FC0 (CNIFLetterSlot): take pSlot as one of the list's rows (the row vector is rebuilt
    // from the row list).
    void RegisterSlot(CNIFLetterSlot* pSlot);
    // 0x5C41F0: order the letters by bySortMode (SORT_*), refill the rows.
    void SortLetters(BYTE bySortMode);
    // 0x5C47F0 (also the letter packet handlers): read the stored letters, sort, set the scroll range.
    void RebuildLetterList();

    // 0x5BEBA0 / 0x5BEBB0 (inline, CNIFGuildWnd::OnKeyDown): the read / write view is shown / show it.
    bool IsDetailVisible() const;
    void ShowDetail(BYTE bShow);

    // Compose modes (m_byComposeMode).
    enum { COMPOSE_LETTER = 0, COMPOSE_GUILD = 1, COMPOSE_UNION = 2 };
    // Sort modes (m_bySortMode).
    enum { SORT_BY_SENDER = 0, SORT_BY_DATE = 1 };

private:
    enum
    {
        CONTROL_COUNT         = 18,
        CONTROL_GUILD_LETTER  = 56,
        CONTROL_UNION_LETTER  = 57,
        CONTROL_NAME          = 64,
        CONTROL_TEXT          = 67,
        CONTROL_SCROLL_BAR    = 338,
        CONTROL_DETAIL        = 800,
        CONTROL_MULTI_LETTER  = 900,
        // in the read / write view
        CONTROL_DETAIL_TITLE  = 53,
        CONTROL_NAME_LABEL    = 59,
        CONTROL_SEND          = 100,
        CONTROL_SEND2         = 200,
        CONTROL_REPLY         = 118,
        CONTROL_DELETE        = 119,
        CONTROL_DETAIL_CLOSE  = 120,
        // the sort headers
        CONTROL_SORT_DATE     = 113,
        CONTROL_SORT_SENDER   = 114,
    };
    enum { NAME_MAX_LENGTH = 12, TEXT_MAX_LENGTH = 1000, MAX_LETTERS = 20 };
    enum { NO_SELECTION = 255 };
    enum { MSGBOX_KIND_DELETE_LETTER = 1 };
    enum { SEND_TIMER_ID = 25, SEND_TIMER_MS = 5000 };

public:
    CNIFStatic*                         m_pCount;                // +0x78C control 18 ": n / 20"
    BYTE                                m_byComposeMode;         // +0x790 COMPOSE_* (ctor 0)
    BYTE                                abyReserved791[3];
    CNIFWnd*                            m_pDetail;               // +0x794 control 800, the read / write view
    CNIFEdit*                           m_pName;                 // +0x798 control 64 (sender / addressee)
    CNIFEdit*                           m_pText;                 // +0x79C control 67
    CNIFMultiLetter*                    m_pMultiLetter;          // +0x7A0 control 900
    CNIFButton*                         m_pGuildLetterButton;    // +0x7A4 control 56
    CNIFButton*                         m_pUnionLetterButton;    // +0x7A8 control 57
    CNIFScrollBar*                      m_pScrollBar;            // +0x7AC control 338 (ctor NULL)
    BYTE                                m_by7B0;                 // +0x7B0 ctor 0, never read
    BYTE                                m_bySortMode;            // +0x7B1 SORT_* (ctor SORT_BY_DATE)
    BYTE                                m_bDateDescending;       // +0x7B2 (ctor 1)
    BYTE                                byReserved7B3;
    CNIFLetterSlot*                     m_pSelectedSlot;         // +0x7B4 (ctor NULL)
    DWORD                               m_dwSelectedIndex;       // +0x7B8 the selected letter's index (NO_SELECTION)
    LList<CNIFLetterSlot*>::Type        m_listSlots;             // +0x7BC the registered rows
    LVector<CNIFLetterSlot*>::Type      m_vecSlots;              // +0x7C8 the rows, last registered first
    LVector<SStoredEntry*>::Type        m_vecLetters;            // +0x7D8 the stored letters (list order)
    LVector<SStoredEntry*>::Type        m_vecSortedLetters;      // +0x7E8 m_vecLetters in the shown order

private:
    CNIFLetter(const CNIFLetter&);            // not defined
    CNIFLetter& operator=(const CNIFLetter&); // not defined
};

C_ASSERT(sizeof(CNIFLetter) == 0x7F8);
C_ASSERT(offsetof(CNIFLetter, m_pCount)            == 0x78C);
C_ASSERT(offsetof(CNIFLetter, m_byComposeMode)     == 0x790);
C_ASSERT(offsetof(CNIFLetter, m_pDetail)           == 0x794);
C_ASSERT(offsetof(CNIFLetter, m_pMultiLetter)      == 0x7A0);
C_ASSERT(offsetof(CNIFLetter, m_pScrollBar)        == 0x7AC);
C_ASSERT(offsetof(CNIFLetter, m_by7B0)             == 0x7B0);
C_ASSERT(offsetof(CNIFLetter, m_bDateDescending)   == 0x7B2);
C_ASSERT(offsetof(CNIFLetter, m_pSelectedSlot)     == 0x7B4);
C_ASSERT(offsetof(CNIFLetter, m_dwSelectedIndex)   == 0x7B8);
C_ASSERT(offsetof(CNIFLetter, m_listSlots)         == 0x7BC);
C_ASSERT(offsetof(CNIFLetter, m_vecSlots)          == 0x7C8);
C_ASSERT(offsetof(CNIFLetter, m_vecLetters)        == 0x7D8);
C_ASSERT(offsetof(CNIFLetter, m_vecSortedLetters)  == 0x7E8);

// 0x00EE8830: the CNIFLetter runtime-class record (defined in CNIFLetter.cpp).
extern SGWndRuntimeClass g_CNIFLetterRuntimeClass;
