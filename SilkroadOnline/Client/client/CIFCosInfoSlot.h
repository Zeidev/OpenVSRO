#pragma once

#include "CIFWnd.h"

struct SGWndRuntimeClass;

// CIFCosInfoSlot (RTTI .?AVCIFCosInfoSlot@@, IFCOSInfo.cpp): one status row of the COS information
// page (resinfo\ifcosinfoslot.txt): the label 2 (the skill cooldown or the COS inventory) and the
// remaining time 3 as "<d><day> <h><hour> <m><minute>" (the two largest non-zero units below a day,
// the seconds below a minute). CIFCOSInfo stacks these rows 35 pixels apart. No members of its own:
// sizeof 0x36C (the factory CreateObject 0x7A5E60 allocates 876 bytes). Runtime-class record
// 0xEEC0A8 (registered at 0xD71410, deleter 0x7A5D90), base CIFWnd.
//
// Primary vtable 0xDBACF4 (CIFWnd's 49 slots); overrides:
//   0 0x7A5DD0 GetClassMetadataAddress   1 0x7A5E50 GetClassMetadataValue   2 0x7A5ED0 ~CIFCosInfoSlot
//  10 0x7A66E0 OnCreate
// Secondary (CTextBoard, 0xDBACAC): only slot 0 0x7A5E40 (dtor thunk).
class CIFCosInfoSlot : public CIFWnd
{
public:
    // The status kinds (CIFCOSInfo's slot map keys; SCosCooldown::byField4).
    enum
    {
        STATUS_SKILL_COOLDOWN   = 0,    // SCOSInfo::m_mapSkillCooldown
        STATUS_INVENTORY        = 1,    // a timed entry of slot 1 (the COS inventory)
    };
    enum
    {
        CONTROL_LABEL           = 2,
        CONTROL_TIME            = 3,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x7A5DD0): the CIFCosInfoSlot runtime-class record (0xEEC0A8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7A5E50): the record's +0x0C dword (0xEEC0B4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7A5DE0 (scalar deleting 0x7A5ED0 frees through MemCacheFree).
    virtual ~CIFCosInfoSlot();
    // slot 10 (0x7A66E0): the layout resinfo\ifcosinfoslot.txt. AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x7A5DB0
    CIFCosInfoSlot();

    // 0x7A5E60: factory create entry of the runtime-class record: MemCacheAlloc(0x36C) + ctor; NULL
    // when the allocation fails.
    static CIFCosInfoSlot* CreateObject();
    // 0x7A5D90: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFCosInfoSlot* pObject);

    // 0x7A5EF0 (CIFCOSInfo::BuildStatusSlots): the label of nKind (STATUS_*) and the time nSeconds.
    // The inventory row only while the COS window is open.
    void SetStatusDuration(int nKind, int nSeconds);
    // 0x7A62B0 (CIFCOSInfo::UpdateStatusSlots): the time nSeconds of the row of nKind.
    void UpdateRemainingDuration(int nKind, int nSeconds);

private:
    CIFCosInfoSlot(const CIFCosInfoSlot&);            // not defined
    CIFCosInfoSlot& operator=(const CIFCosInfoSlot&); // not defined
};

C_ASSERT(sizeof(CIFCosInfoSlot) == 0x36C);

// 0x00EEC0A8: the CIFCosInfoSlot runtime-class record (defined in CIFCosInfoSlot.cpp).
extern SGWndRuntimeClass g_CIFCosInfoSlotRuntimeClass;
