#pragma once

#include <stddef.h>           // offsetof
#include "CNIFWnd.h"
#include "SArenaRankEntry.h"

struct SGWndRuntimeClass;

// CNIFBattleArenaRankWnd (RTTI .?AVCNIFBattleArenaRankWnd@@, sriflib): the battle arena ranking panel
// at the right screen edge: five rows (controls 30..34) with the place, the team emblem, the name and
// the points of the SArenaRankEntry lines the arena packet handlers set. sizeof 0x404 (factory
// CreateObject 0x582F60 allocates 1028 bytes). Runtime-class record 0xEE80D0 (registered at 0xD66430),
// base CNIFWnd.
//
// Primary vtable 0xD8CD6C (CNIFWnd's layout); overrides:
//   0 0x582E90 GetClassMetadataAddress   1 0x582EB0 GetClassMetadataValue
//   2 0x582F40 ~CNIFBattleArenaRankWnd   3 0x582D10 GetSharedDispatchMetadata
//  38 0x582D20 MoveTo
// Message map 0xD8CD14: OnBindControls (0x582D50, stored by the dynamic initializer 0xD66443).
class CNIFBattleArenaRankWnd : public CNIFWnd
{
public:
    // --- CNIFWnd slot overrides ---
    // slot 0 (0x582E90): the CNIFBattleArenaRankWnd runtime-class record (0xEE80D0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x582EB0): the record's +0x0C dword (0xEE80DC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x582E10 (scalar deleting 0x582F40 frees through MemCacheFree).
    virtual ~CNIFBattleArenaRankWnd();
    // slot 3 (0x582D10): the message map 0xD8CD14.
    virtual void* GetSharedDispatchMetadata();
    // slot 38 (0x582D20): any move goes to (screen width - 262, 288).
    virtual void MoveTo(int x, int y);

public:
    // 0x582EC0
    CNIFBattleArenaRankWnd();

    // 0x582F60: factory create entry of the runtime-class record: MemCacheAlloc(0x404) + ctor; NULL
    // when the allocation fails.
    static CNIFBattleArenaRankWnd* CreateObject();
    // 0x582CF0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFBattleArenaRankWnd* pObject);

    // 0x582D50 (message-map handler): placed (the MoveTo override), mouse clicks pass through the
    // panel and its rows. 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);

    // 0x582FD0 (the arena packet handler): set line byIndex (0..4).
    void SetRankEntry(BYTE byIndex, BYTE byTeam, DWORD dwPoints, const LWString& strName);
    // 0x583010: show the lines up to the first one without points.
    void RefreshRankEntries();
    // 0x582DA0 (dead in the original): the two position values.
    void SetPositionData(int n3FC, int n400) { m_n3FC = n3FC; m_n400 = n400; }

    enum { RANK_COUNT = 5 };

private:
    enum
    {
        CONTROL_FIRST_ROW = 30,
        // in a row
        CONTROL_PLACE     = 100,
        CONTROL_EMBLEM    = 101,
        CONTROL_NAME      = 102,
        CONTROL_POINTS    = 103,
    };
    enum { TEAM_RED_DRAGON = 1 };
    enum { RIGHT_MARGIN = 262, TOP = 288 };

public:
    SArenaRankEntry m_aEntries[RANK_COUNT];   // +0x348
    int             m_n3FC;                   // +0x3FC SetPositionData (not set by the constructor)
    int             m_n400;                   // +0x400

private:
    CNIFBattleArenaRankWnd(const CNIFBattleArenaRankWnd&);            // not defined
    CNIFBattleArenaRankWnd& operator=(const CNIFBattleArenaRankWnd&); // not defined
};

C_ASSERT(sizeof(CNIFBattleArenaRankWnd) == 0x404);
C_ASSERT(offsetof(CNIFBattleArenaRankWnd, m_aEntries) == 0x348);
C_ASSERT(offsetof(CNIFBattleArenaRankWnd, m_n3FC)     == 0x3FC);

// 0x00EE80D0: the CNIFBattleArenaRankWnd runtime-class record (defined in CNIFBattleArenaRankWnd.cpp).
extern SGWndRuntimeClass g_CNIFBattleArenaRankWndRuntimeClass;
