#pragma once

#include <stddef.h>           // offsetof
#include "CIFItemMallShop.h"
#include "SMallNotifyRecord.h"

// CIFMallEventPopup (RTTI .?AVCIFMallEventPopup@@): the event notice page of the old item mall (layout
// section "ShopMallEventPopup", shop type 12): the notice picture (control 67), the man / woman item
// lines and the selling time (controls 65 / 66 / 64) or, for a type-1 notice, a button (control 68)
// that opens the notice's mall tab. The notice comes from event\mall_notify.txt (SMallNotifyRecord,
// CIFItemMall::LoadMallNotify). sizeof 0x4EC (the factory CreateObject 0x7D1600 allocates 1260 bytes).
// Runtime-class record 0xEEC4C8 (registered at 0xD726F0, deleter 0x7D0F30), base CIFItemMallShop.
//
// Primary vtable 0xDCAF84 (CIFItemMallShop's 55 slots); overrides:
//   0 0x7D1010 GetClassMetadataAddress   1 0x7D1030 GetClassMetadataValue   2 0x7D1040 ~CIFMallEventPopup
//   3 0x7D0F50 GetSharedDispatchMetadata 10 0x7D1180 OnCreate              11 0x7D0F60 OnDestroy
// Secondary (CTextBoard) 0xDCAF3C: only slot 0 0x7D1020 (dtor thunk).
// Message map 0xDCAF30 (dynamic initializer 0xD72700 ..): OnOpenEventPopup (0x7D0F70),
// OpenEventCategory (0x7D0F90, the button).
class CIFMallEventPopup : public CIFItemMallShop
{
public:
    enum
    {
        CONTROL_SELLING_TIME   = 64,
        CONTROL_MAN_ITEM       = 65,
        CONTROL_WOMAN_ITEM     = 66,
        CONTROL_PICTURE        = 67,
        CONTROL_BUTTON         = 68,
    };

    // --- CIFItemMallShop slot overrides ---
    // slot 0 (0x7D1010): the CIFMallEventPopup runtime-class record (0xEEC4C8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7D1030): the record's +0x0C dword (0xEEC4D4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7D0FE0 (scalar deleting 0x7D1040 frees through MemCacheFree).
    virtual ~CIFMallEventPopup();
    // slot 3 (0x7D0F50): the message map 0xDCAF30.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x7D1180): the shop page (type 12), the notice controls with their text styles. AL=1.
    virtual char OnCreate(int nParam);
    // slot 11 (0x7D0F60): 1.
    virtual char OnDestroy();

public:
    // 0x7D1110
    CIFMallEventPopup();

    // 0x7D1600: factory create entry of the runtime-class record: MemCacheAlloc(0x4EC) + ctor; NULL
    // when the allocation fails.
    static CIFMallEventPopup* CreateObject();
    // 0x7D0F30: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFMallEventPopup* pObject);

    // 0x7D1290 (CIFItemMall::LoadMallNotify): keep the notice pRecord and show it.
    void ApplyEventRecord(const SMallNotifyRecord* pRecord);

    // --- message-map handlers ---
    // 0x7D0F70: the mall shows its featured page.
    void OnOpenEventPopup();
    // 0x7D0F90: the notice button: the mall shows the notice's main tab and selects its sub tab there.
    void OpenEventCategory();

public:
    SMallNotifyRecord   m_record;               // +0x428 the notice shown (ApplyEventRecord)

private:
    CIFMallEventPopup(const CIFMallEventPopup&);            // not defined
    CIFMallEventPopup& operator=(const CIFMallEventPopup&); // not defined
};

C_ASSERT(sizeof(CIFMallEventPopup) == 0x4EC);
C_ASSERT(offsetof(CIFMallEventPopup, m_record) == 0x428);

// 0x00EEC4C8: the CIFMallEventPopup runtime-class record (defined in CIFMallEventPopup.cpp).
extern SGWndRuntimeClass g_CIFMallEventPopupRuntimeClass;
