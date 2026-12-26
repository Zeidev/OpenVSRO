#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString / LWString
#include "CIFWnd.h"

struct SGWndRuntimeClass;
class CIFGauge;

// CIFTargetWindowCommonEnemy (RTTI .?AVCIFTargetWindowCommonEnemy@@): the target window page of a
// monster, an NPC or a pet (layout resinfo\iftw_commonenemy.txt): the name (control 0), the health
// gauge (control 1) and the icon (control 10); the frame picture and the sizes follow the kind of the
// target. Filled by CIFTargetWindow::SetTarget. sizeof 0x378 (the factory CreateObject 0x69A4C0
// allocates 888 bytes). Runtime-class record 0xEEA59C (registered at 0xD6C090, deleter 0x69A350), base
// CIFWnd.
//
// Primary vtable 0xDA533C (CIFWnd's layout); overrides: 0 0x69A390 GetClassMetadataAddress,
// 1 0x69A4B0 GetClassMetadataValue, 2 0x69A530 ~CIFTargetWindowCommonEnemy, 10 0x69AAA0 OnCreate,
// 12 0x69A550 UpdateChildrenAndOrder.
class CIFTargetWindowCommonEnemy : public CIFWnd
{
public:
    enum
    {
        CONTROL_NAME    = 0,
        CONTROL_HEALTH  = 1,
        CONTROL_ICON    = 10,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x69A390): the CIFTargetWindowCommonEnemy runtime-class record (0xEEA59C).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x69A4B0): the record's +0x0C dword (0xEEA5A8, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x69A3A0 (scalar deleting 0x69A530 frees through MemCacheFree).
    virtual ~CIFTargetWindowCommonEnemy();
    // slot 10 (0x69AAA0): the layout, the name and the gauge (ease 0.1). AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x69A550): while shown: the gauge follows the target's health (full for an NPC that is
    // not a guard, empty for a transport pet). CIFWnd's update is not called.
    virtual void UpdateChildrenAndOrder();

public:
    // 0x69A370
    CIFTargetWindowCommonEnemy();

    // 0x69A4C0: factory create entry of the runtime-class record: MemCacheAlloc(0x378) + ctor; NULL
    // when the allocation fails.
    static CIFTargetWindowCommonEnemy* CreateObject();
    // 0x69A350: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFTargetWindowCommonEnemy* pObject);

    // 0x69A6C0 (CIFTargetWindow::SetTarget): show the target dwTargetId: its health and the frame of
    // its kind (an NPC, a monster, a pet).
    void SetTarget(DWORD dwTargetId);
    // 0x69AA10: the name strName in the colour dwColor.
    void SetTargetName(const LWString& strName, DWORD dwColor);
    // 0x69AA50: the icon picture strIcon.
    void SetIconTexture(const LString& strIcon);

public:
    DWORD               m_dwTargetId;           // +0x36C the target's GID (SetTarget)
    CIFWnd*             m_pName;                // +0x370 control 0
    CIFGauge*           m_pHealthGauge;         // +0x374 control 1

private:
    CIFTargetWindowCommonEnemy(const CIFTargetWindowCommonEnemy&);            // not defined
    CIFTargetWindowCommonEnemy& operator=(const CIFTargetWindowCommonEnemy&); // not defined
};

C_ASSERT(sizeof(CIFTargetWindowCommonEnemy) == 0x378);
C_ASSERT(offsetof(CIFTargetWindowCommonEnemy, m_dwTargetId)   == 0x36C);
C_ASSERT(offsetof(CIFTargetWindowCommonEnemy, m_pName)        == 0x370);
C_ASSERT(offsetof(CIFTargetWindowCommonEnemy, m_pHealthGauge) == 0x374);

// 0x00EEA59C: the CIFTargetWindowCommonEnemy runtime-class record (defined in CIFTargetWindowCommonEnemy.cpp).
extern SGWndRuntimeClass g_CIFTargetWindowCommonEnemyRuntimeClass;
