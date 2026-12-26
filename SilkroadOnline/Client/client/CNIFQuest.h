#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LMap, LVector, LList, LSet, LString, LWString
#include "CNIFMainFrame.h"

class CNIFQuestSlot;
class CNIFScrollBar;
struct SQuest;

// CNIFQuest (RTTI .?AVCNIFQuest@@, sriflib): the NIF quest window (NIF 76): a page of CNIFQuestSlot
// rows filled from the player's quest list (a quest row, then one row per objective while rows are
// left), scrolled by quest with the scroll bar (6), and a one-second timer (10) that counts the timed
// quests down. sizeof 0x808 (the factory CreateObject 0x6E48A0 allocates 2056 bytes). Runtime-class
// record 0xEEAE74 (registered at 0xD6D4F0), base CNIFMainFrame.
//
// Primary vtable 0xDA9D94 (CNIFMainFrame's 51-slot layout); overrides:
//   0 0x6E4730 GetClassMetadataAddress   1 0x6E4750 GetClassMetadataValue   2 0x6E4880 ~CNIFQuest
//   3 0x6DBDE0 GetSharedDispatchMetadata 4 0x6DBDF0 ReturnMinusOneForArgument 5 0x6E39D0 OnTimer
//  23 0x6E12B0 SetVisible               36 0x6DBE00 OnMouseWheel
// Secondary (CNIFTextBoard): only the destructor thunk (0x6E4740).
// Message map 0xDA9B1C (base CNIFMainFrame's 0xE15F20, entries 0xEB9698), stored by the dynamic
// initializer 0xD6D500: OnKeyDown (0x6DBE40), OnCreate (0x6E3FF0), OnScrollChanged (0x6E03C0).
class CNIFQuest : public CNIFMainFrame
{
public:
    // --- CNIFMainFrame slot overrides ---
    // slot 0 (0x6E4730): the CNIFQuest runtime-class record (0xEEAE74).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6E4750): the record's +0x0C dword (0xEEAE80, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6E4560 (scalar deleting 0x6E4880 frees through MemCacheFree).
    virtual ~CNIFQuest();
    // slot 3 (0x6DBDE0): the message map 0xDA9B1C.
    virtual void* GetSharedDispatchMetadata();
    // slot 4 (0x6DBDF0): no message-map id. -1.
    virtual int ReturnMinusOneForArgument(void* pId);
    // slot 5 (0x6E39D0): timer 10 (every second): count every timed quest down one second (the last
    // ten seconds and every tenth one are announced); quests whose time ran out leave the timed set,
    // the timer stops with the last one.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 23 (0x6E12B0): CNIFWnd's, then the rows are filled again.
    virtual int SetVisible(unsigned char bVisible);
    // slot 36 (0x6DBE00): the wheel scrolls the scroll bar one step. Handled (1).
    virtual int OnMouseWheel(int nKeys, int nDelta, int x, int y);

public:
    // 0x6E4760
    CNIFQuest();

    // 0x6E48A0: factory create entry of the runtime-class record: MemCacheAlloc(0x808) + ctor; NULL
    // when the allocation fails.
    static CNIFQuest* CreateObject();
    // 0x6DBD80: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFQuest* pObject);

    // 0x6E3700 (CNIFQuestSlot::OnBindControls): take pSlot as one of the window's rows (the row
    // vector is rebuilt from the row list).
    void RegisterQuestSlot(CNIFQuestSlot* pSlot);
    // 0x6E3810: the quest list again from the player's quest manager; timed quests join the timed set
    // (the timer starts); the scroll bar is reset to the quest count; the rows are filled.
    void RefreshQuestList();
    // Not in the original (CGInterface::RemoveQuest): drop every pointer to pQuest, which is deleted.
    void ForgetQuest(SQuest* pQuest);
    // 0x6DCD50 (CNIFQuestSlot::SetQuest): a row is left after the current one.
    bool HasNextSlot() const;
    // 0x6E0570 (CNIFQuestSlot::SetQuest): the next row shows an objective (bInProgress, strText).
    void AppendObjectiveSlot(BYTE bInProgress, const LWString& strText);

    // --- message-map handlers ---
    // 0x6DBE40: Escape hides the window (handled 1); other keys 0.
    int  OnKeyDown(int nKey, int nArg2, int nArg3);
    // 0x6E3FF0: the scroll bar (6), centred on the screen then moved to x 80, hidden; the quest list.
    // 0.
    int  OnCreate(const int* pInfo, const void* pArgument);
    // 0x6E03C0 (also SetVisible): the rows from the scroll position on: each quest row takes the next
    // free row (its objectives follow); rows left over are emptied once the quests run out.
    void OnScrollChanged(int nUnused1, int nUnused2);

    // --- the packed time limit of a timed quest (SQuestInfo::m_param0C; -1: none) ---
    // bits 10..14 days, 15..19 hours, 20..25 minutes, 26..31 seconds.
    enum { NO_TIME_LIMIT = 0xFFFFFFFF };
    static int TimeDays(DWORD dwTime)        { return (dwTime >> 10) & 0x1F; }
    static int TimeHours(DWORD dwTime)       { return (dwTime >> 15) & 0x1F; }
    static int TimeMinutes(DWORD dwTime)     { return (dwTime >> 20) & 0x3F; }
    static int TimeSeconds(DWORD dwTime)     { return dwTime >> 26; }
    static int TimeTotalHours(DWORD dwTime)  { return TimeHours(dwTime) + 24 * TimeDays(dwTime); }

    // 0x00EEAE70: the quest selected last (CNIFQuestSlot::OnSelect).
    static DWORD s_dwSelectedQuestId;

private:
    enum
    {
        CONTROL_SCROLL_BAR = 6,
        TIMER_COUNTDOWN    = 10,
        COUNTDOWN_MS       = 1000,
        NIF_QUEST          = 76,
        WINDOW_X           = 80,
        KEY_ESCAPE         = 27,
    };

    // One second off the time limit of pQuest (OnTimer); true when it ran out.
    bool CountDown(SQuest* pQuest);

    CNIFQuest(const CNIFQuest&);            // not defined
    CNIFQuest& operator=(const CNIFQuest&); // not defined

public:
    LMap<DWORD, DWORD>::Type      m_map798;           // +0x798 (only built and torn down here)
    LVector<CNIFQuestSlot*>::Type m_vecSlots;         // +0x7A4 the rows, last registered first
    LList<CNIFQuestSlot*>::Type   m_listSlots;        // +0x7B4 the registered rows
    void*                         m_pRawBlock;        // +0x7C0 CRT block freed by the destructor (ctor NULL)
    LVector<SQuest*>::Type        m_vecQuests;        // +0x7C4 the player's quests (RefreshQuestList)
    CNIFScrollBar*                m_pScrollBar;       // +0x7D4 control 6 (OnCreate)
    LSet<SQuest*>::Type           m_setTimedQuests;   // +0x7D8 the quests with a time limit
    BYTE                          m_bySlotCursor;     // +0x7E4 the row filled last (OnScrollChanged)
    BYTE                          m_pad7E5[3];
    DWORD                         m_dw7E8;            // +0x7E8 (not touched by the class)
    LString                       m_str7EC;           // +0x7EC (only built and torn down here)
};

C_ASSERT(sizeof(CNIFQuest) == 0x808);
C_ASSERT(offsetof(CNIFQuest, m_map798)         == 0x798);
C_ASSERT(offsetof(CNIFQuest, m_vecSlots)       == 0x7A4);
C_ASSERT(offsetof(CNIFQuest, m_listSlots)      == 0x7B4);
C_ASSERT(offsetof(CNIFQuest, m_pRawBlock)      == 0x7C0);
C_ASSERT(offsetof(CNIFQuest, m_vecQuests)      == 0x7C4);
C_ASSERT(offsetof(CNIFQuest, m_pScrollBar)     == 0x7D4);
C_ASSERT(offsetof(CNIFQuest, m_setTimedQuests) == 0x7D8);
C_ASSERT(offsetof(CNIFQuest, m_bySlotCursor)   == 0x7E4);
C_ASSERT(offsetof(CNIFQuest, m_str7EC)         == 0x7EC);

// 0x00EEAE74: the CNIFQuest runtime-class record (defined in CNIFQuest.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFQuestRuntimeClass;
