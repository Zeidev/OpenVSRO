#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString
#include "CNIFSlot.h"

class CNIFCheckBox;
struct SQuest;
struct __SQuestContents;

// CNIFQuestSlot (RTTI .?AVCNIFQuestSlot@@, sriflib): one row of the NIF quest window (CNIFQuest, its
// parent). A row is either a quest row (the kind colour bar 19, "title (n/m)" in control 16, the
// "track in the mini quest list" check box 8, the remaining time 75) or, below it, one objective row of
// that quest (status 11 "[in progress]" / "[done]", the objective text 16). sizeof 0x360 (the factory
// CreateObject 0x6E5350 allocates 864 bytes). Runtime-class record 0xEEAED8 (registered at 0xD6D6D0),
// base CNIFSlot.
//
// Primary vtable 0xDAA1B4 (CNIFSlot's layout); overrides:
//   0 0x6E51A0 GetClassMetadataAddress   1 0x6E5340 GetClassMetadataValue   2 0x6E5440 ~CNIFQuestSlot
//   3 0x6E5140 GetSharedDispatchMetadata 10 0x6E51D0 OnCreate              12 0x6E5A60 UpdateChildrenAndOrder
// Message map 0xDAA15C (base CNIFWnd's 0xE15F38, entries 0xEB98D0), stored by the dynamic initializer
// 0xD6D6E0: OnBindControls (0x6E5A10), OnSelect (0x6E51E0), OnClickReward (0x6E5290),
// OnToggleQuestTracking (0x6E55D0).
class CNIFQuestSlot : public CNIFSlot
{
public:
    // --- CNIFSlot slot overrides ---
    // slot 0 (0x6E51A0): the CNIFQuestSlot runtime-class record (0xEEAED8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6E5340): the record's +0x0C dword (0xEEAEE4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6E51B0 (scalar deleting 0x6E5440 frees through MemCacheFree).
    virtual ~CNIFQuestSlot();
    // slot 3 (0x6E5140): the message map 0xDAA15C.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x6E51D0): no layout of its own. AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x6E5A60): every frame: the remaining time of a timed quest row (control 75), shown once
    // a second has passed and while no objective is open outside the quest area 0x10001.
    virtual void UpdateChildrenAndOrder();

public:
    // 0x6E5150
    CNIFQuestSlot();

    // 0x6E5350: factory create entry of the runtime-class record: MemCacheAlloc(0x360) + ctor; NULL
    // when the allocation fails.
    static CNIFQuestSlot* CreateObject();
    // 0x6E5100: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFQuestSlot* pObject);

    // 0x6E5BF0: show pQuest as a quest row (NULL: hide the row): its kind bar, title and progress, the
    // tracking check box; each objective takes the parent's next row while there is one.
    void SetQuest(SQuest* pQuest);
    // 0x6E5480: show the row as an objective: bInProgress 1 "[in progress]" (else "[done]") in its
    // colour, and strText.
    void SetObjectiveText(BYTE bInProgress, LWString strText);
    // 0x6E5830: switch between a quest row (0: check box, bar, button and the sub window frame) and an
    // objective row (1: the status label, no frame).
    void SetObjectiveMode(BYTE bObjective);
    // 0x6E5760: the content-view button by the level difference (player - quest): below 0 red, 10 or
    // more blue, else plain.
    void UpdateDifficultyIcon();

    // --- message-map handlers ---
    // 0x6E5A10: the check box (8), unchecked; register the row with the quest window; a quest row,
    // hidden. 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x6E51E0: the quest becomes the selected one; when the world map knows a destination for it, the
    // world map (or its guide) is brought up showing the quest's target locations.
    void OnSelect();
    // 0x6E5290: open the quest reward window for the quest.
    void OnClickReward();
    // 0x6E55D0: the check box was clicked: track the quest in the mini quest list (at most 3, the list
    // window is loaded on first use) or stop tracking it (the list is closed with the last one).
    void OnToggleQuestTracking();

    // 0x00EEAED4: the quests tracked in the mini quest list (kept in step with
    // CNIFMiniQuestWnd::GetTrackedQuestCount).
    static BYTE s_byTrackedQuestCount;

private:
    enum
    {
        CONTROL_COLOR_BAR     = 19,
        CONTROL_TITLE         = 16,   // also the objective text of an objective row
        CONTROL_STATUS        = 11,
        CONTROL_TRACK_CHECK   = 8,
        CONTROL_BUTTON        = 7,
        CONTROL_SUB_TITLE     = 18,
        CONTROL_REMAINING     = 75,
        CONTROL_DIFFICULTY    = 19,
    };

    CNIFQuestSlot(const CNIFQuestSlot&);            // not defined
    CNIFQuestSlot& operator=(const CNIFQuestSlot&); // not defined

public:
    SQuest*           m_pQuest;             // +0x348 the quest of the row (ctor NULL)
    __SQuestContents* m_pContents;          // +0x34C the objective SetQuest handled last (ctor NULL)
    BYTE              m_byte350;            // +0x350 (ctor 0)
    BYTE              m_pad351[3];
    CNIFCheckBox*     m_pTrackCheck;        // +0x354 control 8 (OnBindControls)
    BYTE              m_bObjectiveMode;     // +0x358 an objective row (ctor 0)
    BYTE              m_pad359[3];
    int               m_nElapsedMs;         // +0x35C time since the row was created (ctor 0)
};

C_ASSERT(sizeof(CNIFQuestSlot) == 0x360);
C_ASSERT(offsetof(CNIFQuestSlot, m_pQuest)         == 0x348);
C_ASSERT(offsetof(CNIFQuestSlot, m_pContents)      == 0x34C);
C_ASSERT(offsetof(CNIFQuestSlot, m_byte350)        == 0x350);
C_ASSERT(offsetof(CNIFQuestSlot, m_pTrackCheck)    == 0x354);
C_ASSERT(offsetof(CNIFQuestSlot, m_bObjectiveMode) == 0x358);
C_ASSERT(offsetof(CNIFQuestSlot, m_nElapsedMs)     == 0x35C);

// 0x00EEAED8: the CNIFQuestSlot runtime-class record (defined in CNIFQuestSlot.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFQuestSlotRuntimeClass;
