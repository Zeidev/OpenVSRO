#pragma once

#include <stddef.h>           // offsetof
#include "CIFWnd.h"

struct SGWndRuntimeClass;
class CIFSkillSlot;

// CIFEquipSkillSlotWnd (RTTI .?AVCIFEquipSkillSlotWnd@@, IFEquipment.cpp): the skill strip of the
// equipment window (control 500 of CIFEquipment, resinfo\ifequipskillslotwnd.txt): four skill slots
// (controls 1..4, CIFSkillSlot, slot kind 9) with their frames (controls 21..24). The equipment window
// fills it with the skills of the worn devil spirit (CIFEquipment::SetAvatarSlotItem) and shows it in
// the avatar view. sizeof 0x38C (the factory CreateObject 0x6AED50 allocates 908 bytes).
// Runtime-class record 0xEEA780 (registered at 0xD6C660, deleter 0x6AEBA0), base CIFWnd.
//
// Primary vtable 0xDA7554 (CIFWnd's 49 slots); overrides:
//   0 0x6AEC00 GetClassMetadataAddress   1 0x6AED40 GetClassMetadataValue   2 0x6AEDC0 ~CIFEquipSkillSlotWnd
//   3 0x6AEBD0 GetSharedDispatchMetadata 10 0x6AEDE0 OnCreate
// Secondary (CTextBoard, 0xDA750C): only slot 0 0x6AED30 (dtor thunk). Message map 0xDA7500.
class CIFEquipSkillSlotWnd : public CIFWnd
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x6AEC00): the CIFEquipSkillSlotWnd runtime-class record (0xEEA780).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6AED40): the record's +0x0C dword (0xEEA78C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6AEC10 (scalar deleting 0x6AEDC0 frees through MemCacheFree).
    virtual ~CIFEquipSkillSlotWnd();
    // slot 3 (0x6AEBD0): the message map 0xDA7500.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x6AEDE0): the layout; the four skill slots (kind 9, no skill) and their frames. AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x6AEBE0
    CIFEquipSkillSlotWnd();

    // 0x6AED50: factory create entry of the runtime-class record: MemCacheAlloc(0x38C) + ctor; NULL
    // when the allocation fails.
    static CIFEquipSkillSlotWnd* CreateObject();
    // 0x6AEBA0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFEquipSkillSlotWnd* pObject);

    // 0x6AEC30: slot byIndex shows dwSkillId (0: the slot and its frame hide).
    void SetSkill(DWORD dwSkillId, BYTE byIndex);
    // 0x6AECA0: every slot emptied and hidden with its frame.
    void ClearSkills();
    // 0x6AECE0: the skills of the slots leave the quick slots of the under-menu bar.
    void ClearQuickSlotSkills();

    enum
    {
        SKILL_SLOT_COUNT    = 4,
        CONTROL_SLOT_BASE   = 1,    // controls 1..4
        CONTROL_FRAME_BASE  = 21,   // controls 21..24
        SLOT_KIND_SKILL     = 9,    // the slot kind of CIFSkillSlot::SetSkill
    };

public:
    CIFSkillSlot* m_apSkillSlots[SKILL_SLOT_COUNT]; // +0x36C controls 1..4
    CIFWnd*     m_apFrames[SKILL_SLOT_COUNT];       // +0x37C controls 21..24

private:
    CIFEquipSkillSlotWnd(const CIFEquipSkillSlotWnd&);            // not defined
    CIFEquipSkillSlotWnd& operator=(const CIFEquipSkillSlotWnd&); // not defined
};

C_ASSERT(sizeof(CIFEquipSkillSlotWnd) == 0x38C);
C_ASSERT(offsetof(CIFEquipSkillSlotWnd, m_apSkillSlots) == 0x36C);
C_ASSERT(offsetof(CIFEquipSkillSlotWnd, m_apFrames)     == 0x37C);

// 0x00EEA780: the CIFEquipSkillSlotWnd runtime-class record (defined in CIFEquipSkillSlotWnd.cpp).
extern SGWndRuntimeClass g_CIFEquipSkillSlotWndRuntimeClass;
