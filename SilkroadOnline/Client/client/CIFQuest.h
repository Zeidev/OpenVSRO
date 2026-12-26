#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LMap, LList
#include "CIFWnd.h"

struct SGWndRuntimeClass;
struct SQuest;
class CIFQuestSlotMain;
class CIFScrollManager;

// CIFQuest (RTTI .?AVCIFQuest@@, IFQuest.cpp): the quest panel of the older (CIF) main popup (panel 76,
// layout resinfo\ifquest.txt section "Create"): a scroll list (control 50, 12 rows of 340 x 27) of the
// player's quests (CIFQuestSlotMain rows, ids 100 + index from 1) with their objective rows
// (CIFQuestSlotSub, ids from 200) and empty rows (CIFQuestSlot) that keep the list at 12 rows; a
// click selects a quest (the world map shows its NPCs). sizeof 0x39C (the factory CreateObject
// 0x6E4480 allocates 924 bytes). Runtime-class record 0xEEAE94 (registered at 0xD6D5A0, deleter
// 0x6DBDA0), base CIFWnd.
//
// Primary vtable 0xDA9C84 (CIFWnd's 49 slots); overrides:
//   0 0x6E42A0 GetClassMetadataAddress   1 0x6E42C0 GetClassMetadataValue   2 0x6E4430 ~CIFQuest
//   3 0x6DBEB0 GetSharedDispatchMetadata 4 0x6DBEC0 ReturnMinusOneForArgument
//  10 0x6DF820 OnCreate                 23 0x6E12D0 SetVisible
// Secondary (CTextBoard): only the destructor thunk.
// Message map 0xDA9B24 (entries stored by the dynamic initializer 0xD6D5B0): OnSlotClicked (0x6E2B10,
// the rows 100 .. 299).
// The list fillers RefreshQuestList (0x6E3E50), RemoveQuest (0x6E3340) and RefreshQuestSlot
// (0x6E2690) have no callers in the client (dead) and are not ported.
class CIFQuest : public CIFWnd
{
public:
    enum
    {
        CONTROL_LIST      = 50,
        ROW_ID_BASE       = 100,   // the rows' control ids: ROW_ID_BASE + their index
        SUB_ROW_INDEX_BASE = 200,  // the objective rows' indexes (and control ids) start above it
        ROW_ID_END        = 300,
        ROW_COUNT         = 12,
        ROW_WIDTH         = 340,
        ROW_HEIGHT        = 27,
    };
    typedef LMap<int, CIFWnd*>::Type                RowMap;     // index -> row
    typedef LMap<DWORD, CIFQuestSlotMain*>::Type    QuestSlotMap;

    // --- CIFWnd slot overrides ---
    // slot 0 (0x6E42A0): the CIFQuest runtime-class record (0xEEAE94).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6E42C0): the record's +0x0C dword (0xEEAEA0, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6E4140 (scalar deleting 0x6E4430 frees through MemCacheFree).
    virtual ~CIFQuest();
    // slot 3 (0x6DBEB0): the message map 0xDA9B24.
    virtual void* GetSharedDispatchMetadata();
    // slot 4 (0x6DBEC0, stdcall shape): the rows 100 .. 299 share the message-map id 100; others -1.
    virtual int ReturnMinusOneForArgument(void* pId);
    // slot 10 (0x6DF820): the controls of resinfo\ifquest.txt; the list keeps its rows' visibility, 27
    // pixel rows, 12 shown, no offset or margins; nothing selected. 1. (CIFWnd::OnCreate is not called.)
    virtual char OnCreate(int nParam);
    // slot 23 (0x6E12D0): CIFWnd::SetVisible; shown, the quest rows' level pictures follow the player.
    virtual int SetVisible(unsigned char bVisible);

public:
    // 0x6E4350
    CIFQuest();

    // 0x6E4480: factory create entry of the runtime-class record: MemCacheAlloc(0x39C) + ctor; NULL
    // when the allocation fails.
    static CIFQuest* CreateObject();
    // 0x6DBDA0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFQuest* pObject);

    // --- message-map handler ---
    // 0x6E2B10: a quest row was clicked: after an expand change the empty rows follow; its quest is
    // selected (or unselected).
    void OnSlotClicked();

    // 0x6DBEF0 (stdcall): the local player's quest dwQuestId.
    static SQuest* FindPlayerQuest(DWORD dwQuestId);
    // 0x6DBF10 (inline): the quest selected last (0: none).
    DWORD GetSelectedQuestId() const { return m_dwSelectedQuestId; }

    // 0x6E2440 (ecx = this): every row out of the list and deleted; nothing selected.
    void ClearRows();
    // 0x6E2720 (ecx = this): the first free index of the quest and empty rows (from 1).
    int  NextMainRowIndex();
    // 0x6E27C0 (ecx = this): the first free index of the objective rows (above 200).
    int  NextSubRowIndex();
    // 0x6E2870 (ecx = this): empty rows at the end until the list holds 12 rows.
    void FillEmptyRows();
    // 0x6E2950 (ecx = this): empty rows taken out while the list holds more than 12 rows.
    void TrimEmptyRows();
    // 0x6E2A50: dwQuestId selected (its row marked); selecting the selected quest again unselects it.
    void SelectQuest(DWORD dwQuestId);
    // 0x6E3100: a row for the quest dwQuestId (pQuest, or the player's quest), placed by quest id, and
    // its objective rows; then the list is trimmed to 12 rows.
    void AddQuest(DWORD dwQuestId, SQuest* pQuest);

public:
    RowMap              m_mapRows;               // +0x36C every row by index (control id - 100; sub rows by id)
    QuestSlotMap        m_mapSlotsByQuest;       // +0x378 the quest rows by quest id
    LList<CIFWnd*>::Type m_listEmptyRows;        // +0x384 the empty rows (CIFQuestSlot)
    CIFScrollManager*   m_pList;                 // +0x390 control 50
    void*               m_pBuffer394;            // +0x394 freed with free by the destructor (never set)
    DWORD               m_dwSelectedQuestId;     // +0x398

private:
    CIFQuest(const CIFQuest&);            // not defined
    CIFQuest& operator=(const CIFQuest&); // not defined
};

C_ASSERT(sizeof(CIFQuest) == 0x39C);
C_ASSERT(offsetof(CIFQuest, m_mapRows)           == 0x36C);
C_ASSERT(offsetof(CIFQuest, m_mapSlotsByQuest)   == 0x378);
C_ASSERT(offsetof(CIFQuest, m_listEmptyRows)     == 0x384);
C_ASSERT(offsetof(CIFQuest, m_pList)             == 0x390);
C_ASSERT(offsetof(CIFQuest, m_pBuffer394)        == 0x394);
C_ASSERT(offsetof(CIFQuest, m_dwSelectedQuestId) == 0x398);

// 0x00EEAE94: the CIFQuest runtime-class record (defined in CIFQuest.cpp).
extern SGWndRuntimeClass g_CIFQuestRuntimeClass;
