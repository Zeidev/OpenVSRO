#pragma once

#include <stddef.h>           // offsetof
#include "CIFStatic.h"
#include "CIFBuffViewer.h"    // CIFBuffViewer::EffectVector

class CIFSelectableArea;
class CIFGauge;

// CIFPetMiniInfo (RTTI .?AVCIFPetMiniInfo@@): the mini info of the player's summoned pet (layout
// resinfo\ifpetminiinfo.txt): the pet's portrait (control 20, over the pet face frame), its name
// (control 15), level (control 16), HP gauge (control 10), hunger gauge (control 11, a growth pet),
// its buffs (control 30, a CIFBuffViewer refreshed every second) and the low-HP warning (control 100,
// blinking in step with the player mini info). sizeof 0x3A4 (registration 0xD71CE0, factory
// 0x7B4360, deleter 0x7B4170). Runtime-class record 0xEEC228, base CIFStatic; no message map.
//
// Primary vtable 0xDBD34C (CIFStatic's 52 slots); overrides:
//   0 0x7B41E0 GetClassMetadataAddress   1 0x7B4350 GetClassMetadataValue   2 0x7B4630 ~CIFPetMiniInfo
//   5 0x7B4650 OnTimer   10 0x7B4490 OnCreate   12 0x7B41F0 UpdateChildrenAndOrder
// Secondary (CTextBoard) 0xDBD304: only the dtor thunk.
class CIFPetMiniInfo : public CIFStatic
{
public:
    enum
    {
        CONTROL_HP_GAUGE     = 10,
        CONTROL_HUNGER_GAUGE = 11,
        CONTROL_NAME         = 15,
        CONTROL_LEVEL        = 16,
        CONTROL_PORTRAIT     = 20,
        CONTROL_BUFFS        = 30,
        CONTROL_HP_WARNING   = 100,
    };

    enum
    {
        TIMER_BUFFS = 1,   // the buffs again (1000 ms)
    };

    // --- CIFStatic slot overrides ---
    // slot 0 (0x7B41E0): the CIFPetMiniInfo runtime-class record (0xEEC228).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7B4350): the record's +0x0C dword (0xEEC234, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7B43D0 (scalar deleting 0x7B4630 frees through MemCacheFree); the
    // pet face frame is released.
    virtual ~CIFPetMiniInfo();
    // slot 5 (0x7B4650): TIMER_BUFFS: the buffs of the pet in sight (none when it is not).
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x7B4490): the controls; the portrait gets the pet face frame, both gauges start
    // empty. AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x7B41F0): the HP (and a growth pet's hunger) gauge from the COS data; below 30 % HP
    // the warning blinks.
    virtual void UpdateChildrenAndOrder();

public:
    // 0x7B4190
    CIFPetMiniInfo();

    // 0x7B4360: factory create entry of the runtime-class record: MemCacheAlloc(0x3A4) + ctor; NULL
    // when the allocation fails.
    static CIFPetMiniInfo* CreateObject();
    // 0x7B4170: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFPetMiniInfo* pObject);

    // 0x7B4730: the buff viewer shows *pEffects and the abnormal states of dwStateMask (one row each,
    // 7 icons of 14 x 14 per row).
    void UpdateStatusEffects(CIFBuffViewer::EffectVector* pEffects, DWORD dwStateMask);
    // 0x7B4800: show the COS dwCosId: its portrait, name (the default title when unnamed), level, and
    // buffs; the buff timer starts.
    void BindPet(DWORD dwCosId);

public:
    DWORD               m_dwCosId;          // +0x380 the pet shown (ctor 0)
    CIFSelectableArea*  m_pPortrait;        // +0x384 control 20 (its frame: the pet face picture)
    CIFWnd*             m_pName;            // +0x388 control 15
    CIFWnd*             m_pLevel;           // +0x38C control 16
    CIFGauge*           m_pHPGauge;         // +0x390 control 10
    CIFGauge*           m_pHungerGauge;     // +0x394 control 11
    CIFBuffViewer*      m_pBuffViewer;      // +0x398 control 30
    int                 m_bHPWarning;       // +0x39C the warning blinks
    CIFWnd*             m_pHPWarning;       // +0x3A0 control 100

private:
    CIFPetMiniInfo(const CIFPetMiniInfo&);            // not defined
    CIFPetMiniInfo& operator=(const CIFPetMiniInfo&); // not defined
};

C_ASSERT(sizeof(CIFPetMiniInfo) == 0x3A4);
C_ASSERT(offsetof(CIFPetMiniInfo, m_dwCosId) == 0x380);
C_ASSERT(offsetof(CIFPetMiniInfo, m_pHPGauge) == 0x390);
C_ASSERT(offsetof(CIFPetMiniInfo, m_pBuffViewer) == 0x398);
C_ASSERT(offsetof(CIFPetMiniInfo, m_pHPWarning) == 0x3A0);

// 0x00EEC228: the CIFPetMiniInfo runtime-class record (defined in CIFPetMiniInfo.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFPetMiniInfoRuntimeClass;
