#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString / LWString
#include "CIFWnd.h"

struct SGWndRuntimeClass;
class CIFGauge;

// CIFTargetWindowSpecialMob (RTTI .?AVCIFTargetWindowSpecialMob@@): the target window page of a
// monster with a rarity (champion, unique, giant, titan, elite, strong) (layout
// resinfo\iftw_specialmob.txt): the name (control 0), the health gauge (control 1), the rarity label
// (control 2), the rarity icon (control 3), the level (control 4) and the icon (control 10). Filled by
// CIFTargetWindow::SetTarget. sizeof 0x37C (the factory CreateObject 0x69B2F0 allocates 892 bytes).
// Runtime-class record 0xEEA5FC (registered at 0xD6C120, deleter 0x69B1D0), base CIFWnd.
//
// Primary vtable 0xDA57DC (CIFWnd's layout); overrides: 0 0x69B210 GetClassMetadataAddress,
// 1 0x69B2E0 GetClassMetadataValue, 2 0x69B360 ~CIFTargetWindowSpecialMob, 10 0x69B410 OnCreate,
// 12 0x69B240 UpdateChildrenAndOrder.
class CIFTargetWindowSpecialMob : public CIFWnd
{
public:
    enum
    {
        CONTROL_NAME        = 0,
        CONTROL_HEALTH      = 1,
        CONTROL_RARITY      = 2,
        CONTROL_RARITY_ICON = 3,
        CONTROL_LEVEL       = 4,
        CONTROL_ICON        = 10,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x69B210): the CIFTargetWindowSpecialMob runtime-class record (0xEEA5FC).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x69B2E0): the record's +0x0C dword (0xEEA608, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x69B220 (scalar deleting 0x69B360 frees through MemCacheFree).
    virtual ~CIFTargetWindowSpecialMob();
    // slot 10 (0x69B410): the layout, the name, the rarity label and the gauge (ease 0.1, 208x4).
    // AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x69B240): while shown: the gauge follows the target's health. CIFWnd's update is not
    // called.
    virtual void UpdateChildrenAndOrder();

public:
    // 0x69B1F0
    CIFTargetWindowSpecialMob();

    // 0x69B2F0: factory create entry of the runtime-class record: MemCacheAlloc(0x37C) + ctor; NULL
    // when the allocation fails.
    static CIFTargetWindowSpecialMob* CreateObject();
    // 0x69B1D0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFTargetWindowSpecialMob* pObject);

    // 0x69B4C0 (CIFTargetWindow::SetTarget): show the monster dwTargetId: the rarity icon and label,
    // its health, the party-monster suffix, its level, and show the page.
    void SetTargetObject(DWORD dwTargetId);
    // 0x69B380: the name strName in the colour dwColor.
    void SetTargetName(const LWString& strName, DWORD dwColor);
    // 0x69B3C0: the icon picture strIcon.
    void SetIconTexture(const LString& strIcon);

public:
    DWORD               m_dwTargetId;           // +0x36C the target's GID (SetTargetObject)
    CIFWnd*             m_pName;                // +0x370 control 0
    CIFGauge*           m_pHealthGauge;         // +0x374 control 1
    CIFWnd*             m_pRarityLabel;         // +0x378 control 2

private:
    CIFTargetWindowSpecialMob(const CIFTargetWindowSpecialMob&);            // not defined
    CIFTargetWindowSpecialMob& operator=(const CIFTargetWindowSpecialMob&); // not defined
};

C_ASSERT(sizeof(CIFTargetWindowSpecialMob) == 0x37C);
C_ASSERT(offsetof(CIFTargetWindowSpecialMob, m_dwTargetId)   == 0x36C);
C_ASSERT(offsetof(CIFTargetWindowSpecialMob, m_pName)        == 0x370);
C_ASSERT(offsetof(CIFTargetWindowSpecialMob, m_pHealthGauge) == 0x374);
C_ASSERT(offsetof(CIFTargetWindowSpecialMob, m_pRarityLabel) == 0x378);

// 0x00EEA5FC: the CIFTargetWindowSpecialMob runtime-class record (defined in CIFTargetWindowSpecialMob.cpp).
extern SGWndRuntimeClass g_CIFTargetWindowSpecialMobRuntimeClass;
