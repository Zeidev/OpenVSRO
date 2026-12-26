#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString
#include "CIFWnd.h"

struct SGWndRuntimeClass;
class CIFSlotWithHelp;
class CSkillData;

// CIFSkillSlot (RTTI .?AVCIFSkillSlot@@, IFSkillSlot.cpp): one skill of the skill window's mastery
// boards and of the equipment window's skill strip (CIFEquipSkillSlotWnd): the skill icon (control 1,
// a CIFSlotWithHelp of slot kind 73), the upgrade / withdraw button (control 2) and the level digits
// (controls 3..6, resinfo\ifskill_slot.txt). sizeof 0x3E0 (the factory CreateObject 0x6A08F0
// allocates 992 bytes). Runtime-class record 0xEEA69C (registered at 0xD6C2B0, deleter 0x6A0690),
// base CIFWnd.
//
// Primary vtable 0xDA61FC (CIFWnd's 49 slots + 1 new); overrides:
//   0 0x6A0860 GetClassMetadataAddress   1 0x6A0880 GetClassMetadataValue   2 0x6A0960 ~CIFSkillSlot
//   3 0x6A06B0 GetSharedDispatchMetadata 10 0x6A0980 OnCreate
//  13 0x6A06C0 DispatchEnabledPhases (a plain call of CIFWnd's)
//  new: 49 0x6A06D0 SetDragEnabled
// Secondary (CTextBoard, 0xDA61B4): only slot 0 0x6A0870 (dtor thunk). Message map 0xDA61A4: control 2
// clicked (code 1, command 0, signature 0xC) -> OnUpgradeClicked 0x6A0700.
class CIFSkillSlot : public CIFWnd
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x6A0860): the CIFSkillSlot runtime-class record (0xEEA69C).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6A0880): the record's +0x0C dword (0xEEA6A8, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6A0890 (scalar deleting 0x6A0960 frees through MemCacheFree).
    virtual ~CIFSkillSlot();
    // slot 3 (0x6A06B0): the message map 0xDA61A4.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x6A0980): the layout; the icon (slot kind 73) and the button. AL=1.
    virtual char OnCreate(int nParam);
    // slot 13 (0x6A06C0): CIFWnd's draw.
    virtual int DispatchEnabledPhases();

    // --- new virtual slot 49 ---
    // slot 49 (0x6A06D0): the icon can be dragged out (bEnabled); the slot itself never.
    virtual void SetDragEnabled(unsigned char bEnabled);

public:
    // 0x6A07F0
    CIFSkillSlot();

    // 0x6A08F0: factory create entry of the runtime-class record: MemCacheAlloc(0x3E0) + ctor; NULL
    // when the allocation fails.
    static CIFSkillSlot* CreateObject();
    // 0x6A0690: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFSkillSlot* pObject);

    // --- message-map handler ---
    // 0x6A0700 (control 2): withdraw kind: the skill removal box for the skill (with the levels that
    // can be withdrawn); else the skill practice box for the next level.
    void OnUpgradeClicked();

    // 0x6A06F0 (inline; no caller in the client)
    void SetSlotIndex(int nIndex) { m_nSlotIndex = nIndex; }

    // 0x6A0A00: no skill: the icon picture cleared.
    void ClearSkill();
    // 0x6A0A50: the level digits of the skill (hidden for the kinds 7 / 8).
    void UpdateLevelDigits();
    // 0x6A0F20: the button: the withdraw picture (kinds 5..7), or the next level when it can be learned
    // (requirements met, enough skill points) with its tooltip; hidden otherwise; "max level" when the
    // line has no next level.
    void UpdateUpgradeButton();
    // 0x6A15F0: show the skill dwSkillId as a skill of kind bySlotKind (0: the button hides).
    void SetSkill(BYTE bySlotKind, DWORD dwSkillId);

    // Slot kinds (m_bySlotKind).
    enum
    {
        SLOT_KIND_LEARN          = 0,   // skill window: learn the next level
        SLOT_KIND_WITHDRAW       = 5,   // skill withdrawal window: withdraw levels
        SLOT_KIND_WITHDRAW_HIDDEN = 6,  // withdrawal variants: the button hides
        SLOT_KIND_WITHDRAW_LEARNED = 7, // ... and only a learned skill shows its icon
        SLOT_KIND_NEXT_LEVEL     = 8,   // shows the skill as the next level of its line
        SLOT_KIND_DISPLAY        = 9,   // icon only (the equipment window's skill strip)
        ICON_SLOT_KIND           = 73,  // CIFSlotWithHelp::SetSlotKind of the icon
        CONTROL_ICON             = 1,
        CONTROL_BUTTON           = 2,
        CONTROL_LEVEL_BACK       = 3,
        CONTROL_LEVEL_DIGIT      = 4,   // level 1..9
        CONTROL_LEVEL_TENS       = 5,   // level 10..
        CONTROL_LEVEL_ONES       = 6,
    };

public:
    BYTE                m_abyUnused36C[0x28];   // +0x36C (not touched by the class)
    BYTE                m_bySlotKind;           // +0x394 SLOT_KIND_*
    BYTE                m_abyPad395[3];         // +0x395
    DWORD               m_dwSkillId;            // +0x398 the skill shown (0: none)
    BYTE                m_byLevel;              // +0x39C its Basic_Level
    BYTE                m_abyPad39D[3];         // +0x39D
    DWORD               m_dwUpgradeSkillId;     // +0x3A0 the skill the practice box learns
    DWORD               m_dw3A4;                // +0x3A4 (not touched by the class)
    CIFWnd*             m_pButton;              // +0x3A8 control 2
    CIFSlotWithHelp*    m_pIcon;                // +0x3AC control 1
    LString             m_strUnused;            // +0x3B0 (only built and destroyed)
    int                 m_anUnused3CC[2];       // +0x3CC ctor -1
    int                 m_nSlotIndex;           // +0x3D4 ctor -1 (SetSlotIndex)
    int                 m_n3D8;                 // +0x3D8 ctor -1
    CSkillData*         m_pSkillData;           // +0x3DC the data of m_dwSkillId

private:
    CIFSkillSlot(const CIFSkillSlot&);            // not defined
    CIFSkillSlot& operator=(const CIFSkillSlot&); // not defined
};

C_ASSERT(sizeof(CIFSkillSlot) == 0x3E0);
C_ASSERT(offsetof(CIFSkillSlot, m_bySlotKind)       == 0x394);
C_ASSERT(offsetof(CIFSkillSlot, m_dwSkillId)        == 0x398);
C_ASSERT(offsetof(CIFSkillSlot, m_byLevel)          == 0x39C);
C_ASSERT(offsetof(CIFSkillSlot, m_dwUpgradeSkillId) == 0x3A0);
C_ASSERT(offsetof(CIFSkillSlot, m_pButton)          == 0x3A8);
C_ASSERT(offsetof(CIFSkillSlot, m_pIcon)            == 0x3AC);
C_ASSERT(offsetof(CIFSkillSlot, m_strUnused)        == 0x3B0);
C_ASSERT(offsetof(CIFSkillSlot, m_anUnused3CC)      == 0x3CC);
C_ASSERT(offsetof(CIFSkillSlot, m_nSlotIndex)       == 0x3D4);
C_ASSERT(offsetof(CIFSkillSlot, m_pSkillData)       == 0x3DC);

// 0x00EEA69C: the CIFSkillSlot runtime-class record (defined in CIFSkillSlot.cpp).
extern SGWndRuntimeClass g_CIFSkillSlotRuntimeClass;
