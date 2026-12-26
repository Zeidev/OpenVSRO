#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LVector, LMap
#include "CIFQuestSlot.h"

struct SGWndRuntimeClass;
struct SQuest;
struct __SQuestContents;
class CIFQuestSlotSub;
class CIFDropDownButton;
class CIFScrollManager;

// CIFQuestSlotMain (RTTI .?AVCIFQuestSlotMain@@, IFQuestSlotMain.cpp): a quest row of the older (CIF)
// quest window (layout resinfo\ifquestslotmain.txt section "Create"): the colour bar of the quest's
// state, the title "<name> (<n>/<m>)", the remaining time (a countdown by timers), the content view
// button (its picture by the quest level against the player's), the selection mark and the expand
// button that shows / hides the objective rows (CIFQuestSlotSub) below it in the window's scroll
// list. sizeof 0x3A0 (the factory CreateObject 0x6E7E30 allocates 928 bytes). Runtime-class record
// 0xEEAF18 (registered at 0xD6D7D0, deleter 0x6E6030), base CIFQuestSlot.
//
// Primary vtable 0xDAA5EC (CIFWnd's 49 slots); overrides:
//   0 0x6E6A10 GetClassMetadataAddress   1 0x6E6A30 GetClassMetadataValue   2 0x6E6A70 ~CIFQuestSlotMain
//   3 0x6E6060 GetSharedDispatchMetadata 5 0x6E6E60 OnTimer               10 0x6E6D80 OnCreate
//  17 0x6E6070 DispatchInputTree
// Secondary (CTextBoard): only the destructor thunk (0x6E6A20).
// Message map 0xDAA55C (entries stored by the dynamic initializer 0xD6D7E0): OnToggleExpand
// (0x6E7D40, the expand button 11), OnContentView (0x6E6100, the content view button 13).
//
// SQuestInfo::m_param0C of a timed quest packs the remaining time: bits 10..14 days, 15..19 hours,
// 20..25 minutes, 26..31 seconds of the last minute (-1 unlimited, 0 the default time).
class CIFQuestSlotMain : public CIFQuestSlot
{
public:
    enum
    {
        CONTROL_COLOR_BAR    = 5,
        CONTROL_SELECTION    = 6,
        CONTROL_EXPAND       = 11,
        CONTROL_CONTENT_VIEW = 13,
        CONTROL_TITLE        = 21,
        CONTROL_TIME         = 22,
    };
    // Timers.
    enum
    {
        TIMER_MINUTE      = 1,   // 60000 ms: one minute off
        TIMER_TEN_SECONDS = 2,   // 10000 ms: the last minute, 10 seconds off
        TIMER_SECOND      = 3,   // 1000 ms: the last 10 seconds
    };
    // SetQuest modes.
    enum
    {
        SET_NEW    = 0,   // the bar, the title, the level picture, the time
        SET_UPDATE = 1,   // the objectives (and the time of a quest that sends it)
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x6E6A10): the CIFQuestSlotMain runtime-class record (0xEEAF18).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6E6A30): the record's +0x0C dword (0xEEAF24, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6E69B0 (scalar deleting 0x6E6A70 frees through MemCacheFree).
    virtual ~CIFQuestSlotMain();
    // slot 3 (0x6E6060): the message map 0xDAA55C.
    virtual void* GetSharedDispatchMetadata();
    // slot 5 (0x6E6E60): the countdown of the remaining time (TIMER_*).
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x6E6D80): the controls of resinfo\ifquestslotmain.txt; not selected, no quest. 1.
    virtual char OnCreate(int nParam);
    // slot 17 (0x6E6070): a left button release on a row with a quest goes to the window as this
    // row's message. 1 (CIFWnd's input is not called).
    virtual char DispatchInputTree(MSG* pMsg);

public:
    // 0x6E78F0
    CIFQuestSlotMain();

    // 0x6E7E30: factory create entry of the runtime-class record: MemCacheAlloc(0x3A0) + ctor; NULL
    // when the allocation fails.
    static CIFQuestSlotMain* CreateObject();
    // 0x6E6030: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFQuestSlotMain* pObject);

    // --- message-map handlers ---
    // 0x6E7D40: the objective rows follow the expand button; the layout changed; the window gets
    // this row's message.
    void OnToggleExpand();
    // 0x6E6100: a quest of state 1, 2, 7 or 8 opens its reward window.
    void OnContentView();

    // 0x6E60B0 / 0x6E60C0: the layout changed (the window adds / trims its empty rows).
    BYTE SetLayoutDirty(BYTE bDirty) { m_bLayoutDirty = bDirty; return bDirty; }
    BYTE IsLayoutDirty() const       { return m_bLayoutDirty; }
    // 0x6E60D0: the expand button is down (the objective rows are shown).
    BYTE IsExpanded() const;
    // 0x6E60E0: the selection mark (control 6) shows or hides.
    void SetSelected(BYTE bSelected);
    // 0x6E6450: the remaining time of pQuest (unlimited, the default time, or days / hours /
    // minutes) and the countdown timer it needs.
    void UpdateRemainingTime(SQuest* pQuest);
    // 0x6E6A90 (stdcall): in the last minute, the "quest time out" notice with nSeconds.
    static void ShowQuestTimeoutWarning(DWORD nSeconds);
    // 0x6E7220: the content view picture by the quest level against the player's (red above it,
    // blue 10 or more below it).
    void UpdateDifficultyIcon();
    // 0x6E7970: show pQuest by nMode (SET_*).
    void SetQuest(SQuest* pQuest, int nMode);
    // 0x6E7BB0: the objective rows shown in the scroll list after this row (bExpand), or taken out;
    // the scroll position stays; the expand button follows.
    void ExpandObjectives(BYTE bExpand);
    // 0x6E7EA0: a new objective row nControlId for pContents (shown after the last one when
    // expanded); the row.
    CIFQuestSlotSub* CreateObjectiveSlot(__SQuestContents* pContents, int nControlId);
    // 0x6E7FB0: every objective row out of the scroll list (when expanded) and out of the window's
    // rows *pRows, then deleted.
    void RemoveObjectiveSlots(LMap<int, CIFWnd*>::Type* pRows);
    // 0x6E8090 (fastcall): the control id of the last objective row when expanded, else this row's.
    int  GetLastVisibleSlotId();

private:
    // 0x6E6450 / 0x6E6E60 (part): the time label from the packed time (hours and minutes, or
    // minutes).
    void ShowRemainingTime(DWORD dwPackedTime);
    CIFScrollManager* GetScrollManager() const;

public:
    SQuest*             m_pQuest;                 // +0x36C
    DWORD               m_dwQuestId;              // +0x370
    BYTE                m_b374;                   // +0x374 (ctor 0, never read)
    BYTE                m_bLayoutDirty;           // +0x375
    BYTE                m_bSelected;              // +0x376
    BYTE                m_pad377;                 // +0x377
    CIFDropDownButton*  m_pExpandButton;          // +0x378 control 11
    CIFWnd*             m_pContentViewButton;     // +0x37C control 13
    CIFWnd*             m_pTitle;                 // +0x380 control 21
    CIFWnd*             m_pTimeLabel;             // +0x384 control 22
    CIFWnd*             m_pSelectionMark;         // +0x388 control 6
    BYTE                m_ab38C[4];               // +0x38C (+0x38D ctor 0, never read)
    LVector<CIFQuestSlotSub*>::Type m_vecObjectives; // +0x390 the objective rows

private:
    CIFQuestSlotMain(const CIFQuestSlotMain&);            // not defined
    CIFQuestSlotMain& operator=(const CIFQuestSlotMain&); // not defined
};

C_ASSERT(sizeof(CIFQuestSlotMain) == 0x3A0);
C_ASSERT(offsetof(CIFQuestSlotMain, m_pQuest)             == 0x36C);
C_ASSERT(offsetof(CIFQuestSlotMain, m_dwQuestId)          == 0x370);
C_ASSERT(offsetof(CIFQuestSlotMain, m_bLayoutDirty)       == 0x375);
C_ASSERT(offsetof(CIFQuestSlotMain, m_bSelected)          == 0x376);
C_ASSERT(offsetof(CIFQuestSlotMain, m_pExpandButton)      == 0x378);
C_ASSERT(offsetof(CIFQuestSlotMain, m_pTimeLabel)         == 0x384);
C_ASSERT(offsetof(CIFQuestSlotMain, m_pSelectionMark)     == 0x388);
C_ASSERT(offsetof(CIFQuestSlotMain, m_vecObjectives)      == 0x390);

// 0x00EEAF18: the CIFQuestSlotMain runtime-class record (defined in CIFQuestSlotMain.cpp).
extern SGWndRuntimeClass g_CIFQuestSlotMainRuntimeClass;
