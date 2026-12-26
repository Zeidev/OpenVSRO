#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LVector, LList
#include "CNIFMainFrame.h"
#include "SSummonPartyEntry.h"

class CNIFSummonPartyUserSlot;
class CIFMessageBox;

// CNIFSummonPartyUserWnd (RTTI .?AVCNIFSummonPartyUserWnd@@, sriflib): the party summon window: one
// CNIFSummonPartyUserSlot row per party member (state, level, minutes), a selected row and a summon
// button (control 7); it also shows the "a party member calls you" confirmation box and answers it.
// Own members +0x798..+0x7CF, sizeof 0x7D0 (factory CreateObject 0x609F10 allocates 2000 bytes).
// Runtime-class record 0xEE9298 (registered at 0xD69B80), base CNIFMainFrame.
//
// Primary vtable 0xD9805C (CNIFMainFrame's layout); overrides:
//   0 0x6086B0 GetClassMetadataAddress   1 0x6086D0 GetClassMetadataValue   2 0x608720 ~CNIFSummonPartyUserWnd
//   3 0x607650 GetSharedDispatchMetadata 5 0x607680 OnTimer                23 0x6077A0 SetVisible
// Secondary (CNIFTextBoard, 0xD98014): only slot 0 0x6086C0 (dtor thunk).
// Message map 0xD97EEC (base CNIFWnd's 0xE15F38, entries 0xEB4D78), stored by the dynamic
// initializer 0xD69B90: OnKeyDown (0x607780), OnSummonClicked (0x607660), SummonSelectedUser
// (0x607C80), OnSummonConfirmation (0x6076D0).
class CNIFSummonPartyUserWnd : public CNIFMainFrame
{
public:
    // --- CNIFMainFrame slot overrides ---
    // slot 0 (0x6086B0): the CNIFSummonPartyUserWnd runtime-class record (0xEE9298).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6086D0): the record's +0x0C dword (0xEE92A4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x608610 (scalar deleting 0x608720 frees through MemCacheFree).
    virtual ~CNIFSummonPartyUserWnd();
    // slot 3 (0x607650): the message map 0xD97EEC.
    virtual void* GetSharedDispatchMetadata();
    // slot 5 (0x607680): timer 10 (the confirmation box expired): drop the box and the request.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 23 (0x6077A0): on show the summon button starts disabled.
    virtual int SetVisible(unsigned char bVisible);

public:
    // 0x609C90
    CNIFSummonPartyUserWnd();

    // 0x609F10: factory create entry of the runtime-class record: MemCacheAlloc(0x7D0) + ctor; NULL
    // when the allocation fails.
    static CNIFSummonPartyUserWnd* CreateObject();
    // 0x607590: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFSummonPartyUserWnd* pObject);

    // 0x607730: enable the summon button; never while the selected row cannot be summoned.
    void SetSummonButtonEnabled(unsigned char bEnabled);
    // 0x6096E0: every row gets the normal bar picture; a non-NULL pSlot becomes the selected row with
    // the highlighted picture, and the button follows its state.
    void SetSelectedSlot(CNIFSummonPartyUserSlot* pSlot);
    // 0x609FF0: take pSlot as one of the rows (the row vector is rebuilt from the row list).
    void AddSlot(CNIFSummonPartyUserSlot* pSlot);
    // 0x609D40: empty the party member list and refresh the rows.
    void ClearUsers();
    // 0x609D60: append a party member, refresh the rows.
    void AddUser(DWORD dwPlayerId, BYTE byState, BYTE byLevel, WORD wMinutes);
    // 0x608A60: dwRequestId / dwValue (answered in OnSummonConfirmation) of a summon call from the
    // party member pszName (narrow): show "UIIT_STT_GNGWC_PARTY_MEMBER_CALL" in a confirmation box
    // (unless one is open) that expires after 20 seconds (timer 10).
    void ShowSummonRequest(DWORD dwRequestId, DWORD dwValue, const char* pszName);

    // --- message-map handlers ---
    // 0x607780: Esc closes the window (handled); other keys are not handled.
    int  OnKeyDown(int nKey, int nArg2, int nArg3);
    // 0x607660: disable the summon button; 0.
    int  OnSummonClicked(const int* pInfo, const void* pArgument);
    // 0x607C80: start the selected row's cooldown and request the summon of its party member.
    void SummonSelectedUser();
    // 0x6076D0: the confirmation box closed: answer the request (accepted on result 1), drop the box;
    // handled.
    int  OnSummonConfirmation(DWORD wParam, int nResult);

private:
    enum { CONTROL_SUMMON = 7 };
    enum { TIMER_REQUEST_EXPIRED = 10, REQUEST_LIFETIME_MS = 20000 };

    // 0x609AC0: show the party members on the rows (rows past the end are emptied); no row stays
    // highlighted.
    void RefreshSlots();

public:
    LList<CNIFSummonPartyUserSlot*>::Type    m_listSlots;       // +0x798 the registered rows
    LVector<CNIFSummonPartyUserSlot*>::Type  m_vecSlots;        // +0x7A4 the rows, last registered first
    LList<SSummonPartyEntry>::Type           m_listEntries;     // +0x7B4 the party members shown
    CNIFSummonPartyUserSlot*                 m_pSelectedSlot;   // +0x7C0
    CIFMessageBox*                           m_pRequestBox;     // +0x7C4 the summon confirmation box
    DWORD                                    m_dwRequestId;     // +0x7C8 ShowSummonRequest's first value
    DWORD                                    m_dwRequestValue;  // +0x7CC its second value

private:
    CNIFSummonPartyUserWnd(const CNIFSummonPartyUserWnd&);            // not defined
    CNIFSummonPartyUserWnd& operator=(const CNIFSummonPartyUserWnd&); // not defined
};

C_ASSERT(sizeof(CNIFSummonPartyUserWnd) == 0x7D0);
C_ASSERT(offsetof(CNIFSummonPartyUserWnd, m_listSlots)      == 0x798);
C_ASSERT(offsetof(CNIFSummonPartyUserWnd, m_vecSlots)       == 0x7A4);
C_ASSERT(offsetof(CNIFSummonPartyUserWnd, m_listEntries)    == 0x7B4);
C_ASSERT(offsetof(CNIFSummonPartyUserWnd, m_pSelectedSlot)  == 0x7C0);
C_ASSERT(offsetof(CNIFSummonPartyUserWnd, m_pRequestBox)    == 0x7C4);
C_ASSERT(offsetof(CNIFSummonPartyUserWnd, m_dwRequestId)    == 0x7C8);
C_ASSERT(offsetof(CNIFSummonPartyUserWnd, m_dwRequestValue) == 0x7CC);

// 0x00EE9298: the CNIFSummonPartyUserWnd runtime-class record (defined in CNIFSummonPartyUserWnd.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFSummonPartyUserWndRuntimeClass;
