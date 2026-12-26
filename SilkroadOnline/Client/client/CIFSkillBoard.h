#pragma once

#include <stddef.h>           // offsetof
#include "CIFFrame.h"

struct SGWndRuntimeClass;
class CIFSkillGroup;
class CIFScrollManager;
class CIFSlotWithHelp;
class CIFStatic;
class CMasteryData;

// CIFSkillBoard (RTTI .?AVCIFSkillBoard@@, IFSKillBoard.cpp): the skill board of the skill window
// (control 10 of CIFSkill): the selected mastery's icon (control 11, slot kind 80), its name and level
// texts (12 / 13), the level-up / withdraw button (14) and a scroll list (10) of CIFSkillGroup rows,
// one per skill group of the mastery (resinfo\ifskillboard.txt). Mode 1 is the skill window (learn),
// mode 2 the withdrawal window. sizeof 0x7D8 (the factory CreateObject 0x69BF80 allocates 2008
// bytes). Runtime-class record 0xEEA61C (registered at 0xD6C150, deleter 0x69BAD0), base CIFFrame.
//
// Primary vtable 0xDA5B44 (CIFFrame's 50 slots); overrides:
//   0 0x69BB40 GetClassMetadataAddress   1 0x69BF70 GetClassMetadataValue   2 0x69BFF0 ~CIFSkillBoard
//   3 0x69BAF0 GetSharedDispatchMetadata 10 0x69C4E0 OnCreate
// Message map 0xDA5AEC: the button (control 14) -> OpenMasteryDialog 0x69BCA0.
class CIFSkillBoard : public CIFFrame
{
public:
    // --- CIFFrame slot overrides ---
    // slot 0 (0x69BB40): the CIFSkillBoard runtime-class record (0xEEA61C).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x69BF70): the record's +0x0C dword (0xEEA628, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x69BB50 (scalar deleting 0x69BFF0 frees through MemCacheFree).
    virtual ~CIFSkillBoard();
    // slot 3 (0x69BAF0): the message map 0xDA5AEC.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x69C4E0): CIFFrame's, the layout, the scroll list (rows 55 high, 4 shown), the icon
    // (slot kind 80, not draggable); mode 1. AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x69BB00
    CIFSkillBoard();

    // 0x69BF80: factory create entry of the runtime-class record: MemCacheAlloc(0x7D8) + ctor; NULL
    // when the allocation fails.
    static CIFSkillBoard* CreateObject();
    // 0x69BAD0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFSkillBoard* pObject);

    // --- message-map handler ---
    // 0x69BCA0 (control 14): mode 1: the practice box for the next mastery level; mode 2: the removal
    // box with the levels that can be withdrawn.
    void OpenMasteryDialog();

    // 0x69BB90 (inline)
    DWORD GetMasteryId() const { return m_dwMasteryId; }
    // 0x69BBA0: a skill of the shown mastery: its slot shows it as kind nSlotKind.
    void UpdateSkill(DWORD dwSkillId, int nSlotKind);
    // 0x69BC20: the group rows deleted (the array freed).
    void ClearSkillGroups();
    // 0x69C5F0: the mastery's name, level, icon, and the button (shown when a level can be learned /
    // withdrawn).
    void RefreshMasteryControls();
    // 0x69D380: every slot of the mastery: the learned skills (mode 1: learn; mode 2: withdrawable or
    // not), the lines not learned at their first level (8 / 7).
    void UpdateSkillAvailability();
    // 0x69D790: the skill points changed: the controls and the slots.
    void OnSkillPointsChanged(int nUnused);
    // 0x69D7B0: the rows of the mastery dwMasteryId in mode nMode.
    void PopulateSkillGroups(DWORD dwMasteryId, int nMode);
    // 0x69D930: the board shows the mastery dwMasteryId (asserted); nMode 0 only clears it.
    void SetMastery(DWORD dwMasteryId, int nMode);

    enum
    {
        MODE_LEARN          = 1,
        MODE_WITHDRAW       = 2,
        CONTROL_GROUP_LIST  = 10,
        CONTROL_ICON        = 11,
        CONTROL_NAME        = 12,
        CONTROL_LEVEL       = 13,
        CONTROL_BUTTON      = 14,
        ICON_SLOT_KIND      = 80,
        CONTROL_GROUP_BASE  = 100,
    };

public:
    CIFSkillGroup**     m_ppGroups;         // +0x7B0 operator new array, one per skill group
    int                 m_nMode;            // +0x7B4 MODE_*
    DWORD               m_dwMasteryId;      // +0x7B8
    BYTE                m_byMasteryLevel;   // +0x7BC (ctor 1)
    BYTE                m_abyPad7BD[3];     // +0x7BD
    CMasteryData*       m_pMasteryData;     // +0x7C0 SetMastery
    CIFScrollManager*   m_pGroupList;       // +0x7C4 control 10
    CIFSlotWithHelp*    m_pIcon;            // +0x7C8 control 11
    CIFStatic*          m_pNameText;        // +0x7CC control 12
    CIFStatic*          m_pLevelText;       // +0x7D0 control 13
    CIFWnd*             m_pButton;          // +0x7D4 control 14

private:
    CIFSkillBoard(const CIFSkillBoard&);            // not defined
    CIFSkillBoard& operator=(const CIFSkillBoard&); // not defined
};

C_ASSERT(sizeof(CIFSkillBoard) == 0x7D8);
C_ASSERT(offsetof(CIFSkillBoard, m_ppGroups)       == 0x7B0);
C_ASSERT(offsetof(CIFSkillBoard, m_nMode)          == 0x7B4);
C_ASSERT(offsetof(CIFSkillBoard, m_dwMasteryId)    == 0x7B8);
C_ASSERT(offsetof(CIFSkillBoard, m_byMasteryLevel) == 0x7BC);
C_ASSERT(offsetof(CIFSkillBoard, m_pMasteryData)   == 0x7C0);
C_ASSERT(offsetof(CIFSkillBoard, m_pGroupList)     == 0x7C4);
C_ASSERT(offsetof(CIFSkillBoard, m_pButton)        == 0x7D4);

// 0x00EEA61C: the CIFSkillBoard runtime-class record (defined in CIFSkillBoard.cpp).
extern SGWndRuntimeClass g_CIFSkillBoardRuntimeClass;
