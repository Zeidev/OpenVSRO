#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "CNIFBarWnd.h"

class CNIFStatic;
struct SGWndRuntimeClass;
#include "SSummonPartyEntry.h"   // IsSummonable reads byState

// CNIFSummonPartyUserSlot (RTTI .?AVCNIFSummonPartyUserSlot@@, sriflib layout): one party member row
// of the party summon window (CNIFSummonPartyUserWnd, the row's parent): the name, the summon state,
// the level and the minutes, four child statics bound by the message-map handler OnBindControls
// (controls 14..17). A summon starts a 20 second cooldown (timer 100) that disables the window's
// summon button. A left press on a filled row selects it. sizeof 0x4FC (the factory CreateObject
// 0x607B90 allocates 1276 bytes). Runtime-class record 0xEE9278 (registered at 0xD69B00), base
// CNIFBarWnd.
//
// Primary vtable 0xD97F44 (CNIFBarWnd's layout); overrides:
//   0 0x6075F0 GetClassMetadataAddress   1 0x607B80 GetClassMetadataValue
//   2 0x607C00 ~CNIFSummonPartyUserSlot  3 0x6075B0 GetSharedDispatchMetadata   5 0x607C50 OnTimer
//  17 0x609A80 DispatchInputTree
// Secondary (CNIFTextBoard, 0xD97EFC): 0 0x607B70 dtor thunk.
// Message map 0xD97EE4 (base CNIFWnd's 0xE15F38; entries 0xEB4D28): one handler, OnBindControls,
// stored by the dynamic initializer 0xD69B10.
class CNIFSummonPartyUserSlot : public CNIFBarWnd
{
public:
    // --- CNIFBarWnd slot overrides ---
    // slot 0 (0x6075F0): the CNIFSummonPartyUserSlot runtime-class record (0xEE9278).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x607B80): the record's +0x0C dword (0xEE9284, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x607600 (scalar deleting 0x607C00 frees through MemCacheFree).
    virtual ~CNIFSummonPartyUserSlot();
    // slot 3 (0x6075B0): the CNIFSummonPartyUserSlot message map (0xD97EE4).
    virtual void* GetSharedDispatchMetadata();
    // slot 5 (0x607C50): the cooldown timer (100) ran out: enable the window's summon button again and
    // stop the timer. Other timers are ignored.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 17 (0x609A80): a left press on a filled row selects it in the summon window. Always taken (1).
    virtual char DispatchInputTree(MSG* pMsg);

public:
    // 0x6075C0
    CNIFSummonPartyUserSlot();

    // 0x607B90: factory create entry of the runtime-class record: MemCacheAlloc(0x4FC) + ctor; NULL
    // when the allocation fails.
    static CNIFSummonPartyUserSlot* CreateObject();
    // 0x607560: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFSummonPartyUserSlot* pObject);

    // 0x60A100 (message-map handler): bind the four columns, then add the row to the summon window
    // (CNIFSummonPartyUserWnd::AddSlot). 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x608780: show pEntry (NULL: the four texts emptied). The state column gets its text and colour
    // (state 3 also a tooltip "UIIT_STT_PARTY_SUMMON_IMPOSSILBE"); an unknown state leaves the level
    // and the minutes as they were.
    void SetEntry(const SSummonPartyEntry* pEntry);
    // 0x607C20: start the 20 second summon cooldown (timer 100) and disable the window's summon button.
    void StartSummonCooldown();
    // 0x607630 (index IsUserStateTwo): the row shows a member in state 2 ("summon possible").
    bool IsSummonable() const { return m_pEntry != NULL && m_pEntry->byState == 2; }

    enum { TIMER_SUMMON_COOLDOWN = 100 };

public:
    CNIFStatic*              m_pName;       // +0x4E4 control 14
    CNIFStatic*              m_pState;      // +0x4E8 control 15
    CNIFStatic*              m_pLevel;      // +0x4EC control 16
    CNIFStatic*              m_pMinutes;    // +0x4F0 control 17
    const SSummonPartyEntry* m_pEntry;      // +0x4F4 NULL: an empty row
    DWORD                    m_bCooldown;   // +0x4F8 1 while the summon cooldown runs

private:
    CNIFSummonPartyUserSlot(const CNIFSummonPartyUserSlot&);            // not defined
    CNIFSummonPartyUserSlot& operator=(const CNIFSummonPartyUserSlot&); // not defined
};

C_ASSERT(sizeof(CNIFSummonPartyUserSlot) == 0x4FC);
C_ASSERT(offsetof(CNIFSummonPartyUserSlot, m_pName)     == 0x4E4);
C_ASSERT(offsetof(CNIFSummonPartyUserSlot, m_pMinutes)  == 0x4F0);
C_ASSERT(offsetof(CNIFSummonPartyUserSlot, m_pEntry)    == 0x4F4);
C_ASSERT(offsetof(CNIFSummonPartyUserSlot, m_bCooldown) == 0x4F8);

// 0x00EE9278: the CNIFSummonPartyUserSlot runtime-class record (defined in CNIFSummonPartyUserSlot.cpp).
extern SGWndRuntimeClass g_CNIFSummonPartyUserSlotRuntimeClass;
