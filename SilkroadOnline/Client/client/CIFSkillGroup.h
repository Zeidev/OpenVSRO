#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LMap
#include "CIFWnd.h"

struct SGWndRuntimeClass;
class CIFSkillSlot;
class CIFSlotWithHelp;

// CIFSkillGroup (RTTI .?AVCIFSkillGroup@@, IFSkillGroup.cpp): one row of the skill board (328 x 60, on
// the skl_mastery_bar picture): the skill group icon (control 10, slot kind 81) and one CIFSkillSlot per
// skill line of the row (36 pixels apart, ids column + 100); the empty columns up to 7 show
// skl_mastery_nothing (resinfo\ifskill_group.txt). sizeof 0x388 (the factory CreateObject 0x69F680
// allocates 904 bytes). Runtime-class record 0xEEA63C (registered at 0xD6C1D0, deleter 0x69D990),
// base CIFWnd.
//
// Primary vtable 0xDA5D74 (CIFWnd's 49 slots); overrides:
//   0 0x69F580 GetClassMetadataAddress   1 0x69F5A0 GetClassMetadataValue   2 0x69F660 ~CIFSkillGroup
//  10 0x69DFF0 OnCreate
class CIFSkillGroup : public CIFWnd
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x69F580): the CIFSkillGroup runtime-class record (0xEEA63C).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x69F5A0): the record's +0x0C dword (0xEEA648, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x69F4C0 (scalar deleting 0x69F660 frees through MemCacheFree).
    virtual ~CIFSkillGroup();
    // slot 10 (0x69DFF0): the layout; the group icon (slot kind 81, not draggable); mode 1. AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x69F5B0
    CIFSkillGroup();

    // 0x69F680: factory create entry of the runtime-class record: MemCacheAlloc(0x388) + ctor; NULL
    // when the allocation fails.
    static CIFSkillGroup* CreateObject();
    // 0x69D990: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFSkillGroup* pObject);

    // 0x69D9B0 (inline): the skill board mode (1: skill window, 2: withdrawal).
    BYTE SetMode(BYTE byMode) { m_byMode = byMode; return byMode; }
    // 0x69F380 (inline): the slot of column nColumn (created empty when there is none).
    CIFSkillSlot* GetSkillSlot(int nColumn) { return m_mapSlots[nColumn]; }
    // 0x69EF80: the row nRow of the mastery wMasteryId: the group icon (and its focus picture), the
    // name, a slot per skill line of the row, the empty columns.
    void SetSkillGroup(WORD wMasteryId, DWORD nRow);

    typedef LMap<int, CIFSkillSlot*>::Type SlotMap;

    enum
    {
        CONTROL_ICON        = 10,
        ICON_SLOT_KIND      = 81,
        CONTROL_SLOT_BASE   = 100,
        COLUMN_COUNT        = 8,
    };

public:
    BYTE                m_byMode;           // +0x36C SetMode
    BYTE                m_abyPad36D[3];     // +0x36D
    DWORD               m_dwMasteryId;      // +0x370 SetSkillGroup
    DWORD               m_nRow;             // +0x374
    CIFSlotWithHelp*    m_pIcon;            // +0x378 control 10
    SlotMap             m_mapSlots;         // +0x37C column -> slot

private:
    CIFSkillGroup(const CIFSkillGroup&);            // not defined
    CIFSkillGroup& operator=(const CIFSkillGroup&); // not defined
};

C_ASSERT(sizeof(CIFSkillGroup) == 0x388);
C_ASSERT(offsetof(CIFSkillGroup, m_byMode)      == 0x36C);
C_ASSERT(offsetof(CIFSkillGroup, m_dwMasteryId) == 0x370);
C_ASSERT(offsetof(CIFSkillGroup, m_nRow)        == 0x374);
C_ASSERT(offsetof(CIFSkillGroup, m_pIcon)       == 0x378);
C_ASSERT(offsetof(CIFSkillGroup, m_mapSlots)    == 0x37C);

// 0x00EEA63C: the CIFSkillGroup runtime-class record (defined in CIFSkillGroup.cpp).
extern SGWndRuntimeClass g_CIFSkillGroupRuntimeClass;
