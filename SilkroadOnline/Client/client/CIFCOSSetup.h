#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "CIFWnd.h"

struct SCOSInfo;

struct SGWndRuntimeClass;

// CIFCOSSetup (RTTI .?AVCIFCOSSetup@@; source IFCOSSetup.cpp, layout resinfo\ifcossetup.txt): the
// settings page of a cash pet's window (CIFCOS control 123): the auto pick-up switch (radio control
// 20: on / off, flag 0x80), the pick-up owner (radio 22: own / all, flag 0x40) and the item filters
// (check boxes 25 / 26 / 27, flags 1 / 2 / 4); Apply (40, enabled while the edited flags differ from
// the pet's) sends request 0x7420, Reset (41) reloads the pet's flags. sizeof 0x374 (the factory
// CreateObject 0x7A8630 allocates 884 bytes). Runtime-class record 0xEEC0E8 (registered at 0xD71550,
// deleter 0x7A8200), base CIFWnd.
//
// Primary vtable 0xDBB14C (CIFWnd's 49 slots); overrides:
//   0 0x7A8260 GetClassMetadataAddress   1 0x7A8620 GetClassMetadataValue   2 0x7A86A0 ~CIFCOSSetup
//   3 0x7A8220 GetSharedDispatchMetadata 10 0x7A86C0 OnCreate
// Secondary (CTextBoard, 0xDBB104): only the destructor thunk (0x7A8610).
// Message map 0xDBB0E4 (entries 0xEBE7B0, dynamic initializer 0xD71560): controls 20 / 22 ->
// OnPickupOptionChanged (0x7A83E0), 25 / 26 / 27 -> OnItemFilterChanged (0x7A84C0), 40 -> ApplySettings
// (0x7A85C0), 41 -> ResetSettings (0x7A8600).
class CIFCOSSetup : public CIFWnd
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x7A8260): the CIFCOSSetup runtime-class record (0xEEC0E8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7A8620): the record's +0x0C dword (its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7A8270 (scalar deleting 0x7A86A0 frees through MemCacheFree).
    virtual ~CIFCOSSetup();
    // slot 3 (0x7A8220): the message map 0xDBB0E4.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x7A86C0): the layout and the two radio groups (pick-up on / off, own / all items). (CIFWnd::OnCreate is not called.) AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x7A8230
    CIFCOSSetup();

    // 0x7A8630: factory create entry of the runtime-class record: MemCacheAlloc(0x374) + ctor; NULL
    // when the allocation fails.
    static CIFCOSSetup* CreateObject();
    // 0x7A8200: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFCOSSetup* pObject);

    enum
    {
        CONTROL_PICKUP_SWITCH   = 20,
        CONTROL_PICKUP_OWNER    = 22,
        CONTROL_FILTER_1        = 25,
        CONTROL_FILTER_2        = 26,
        CONTROL_FILTER_3        = 27,
        CONTROL_APPLY           = 40,
        CONTROL_RESET           = 41,

        FLAG_FILTER_1           = 0x01,
        FLAG_FILTER_2           = 0x02,
        FLAG_FILTER_3           = 0x04,
        FLAG_PICKUP_ALL         = 0x40,
        FLAG_PICKUP_ON          = 0x80,

        COS_TYPE_CASH_PET       = 2,
        SETTINGS_KIND           = 2,    // request 0x7420's second value
    };

    // 0x7A8290 (CIFCOS, the 0xB0C9 handler, ResetSettings): show the settings of the cash pet dwCosId;
    // 0 when the player has no such pet.
    char SetPet(DWORD dwCosId);
    // 0x7A83D0 (inlined): the pet shown.
    DWORD GetCosId() const { return m_dwCosId; }

    // --- message-map handlers ---
    // 0x7A83E0 (controls 20 / 22): the pick-up switch / owner choice into the edited flags.
    void OnPickupOptionChanged();
    // 0x7A84C0 (controls 25 / 26 / 27): the filter box into the edited flags.
    void OnItemFilterChanged();
    // 0x7A85C0 (control 40): request 0x7420 (the pet, 2, the edited flags).
    void ApplySettings();
    // 0x7A8600 (control 41): the pet's flags shown again.
    void ResetSettings();

private:
    // Apply is enabled exactly while the edited flags differ from the pet's.
    void UpdateApplyButton(const SCOSInfo* pCos);

public:
    DWORD m_dwCosId;        // +0x36C the pet shown (ctor 0)
    DWORD m_dwFlags;        // +0x370 the edited settings (ctor 0)

private:
    CIFCOSSetup(const CIFCOSSetup&);            // not defined
    CIFCOSSetup& operator=(const CIFCOSSetup&); // not defined
};

C_ASSERT(sizeof(CIFCOSSetup) == 0x374);
C_ASSERT(offsetof(CIFCOSSetup, m_dwCosId) == 0x36C);
C_ASSERT(offsetof(CIFCOSSetup, m_dwFlags) == 0x370);

// 0xEEC0E8: the CIFCOSSetup runtime-class record (defined in CIFCOSSetup.cpp).
extern SGWndRuntimeClass g_CIFCOSSetupRuntimeClass;
