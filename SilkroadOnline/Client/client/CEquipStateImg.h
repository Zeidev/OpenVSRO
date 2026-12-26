#pragma once

#include <windows.h>          // DWORD
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString
#include "CIFStatic.h"

// CEquipStateImg (RTTI .?AVCEquipStateImg@@): the equipment-condition overlay of the avatar window. A
// CIFStatic that lays eight CIFStatic icon children (the six avatar parts, sword and shield) over the
// equipment slots. Each icon shows the yellow picture of its part when the equipped item is worn down
// (durability 1 .. 6) and the red one when it is broken (durability 0); the window itself shows the
// summary picture com_re_avatar.ddj as soon as one part is not intact. sizeof 0x568 (the factory
// CreateObject 0x65CAB0 allocates 1384 bytes). Runtime-class record 0xEE99C8 (registered under
// CIFStatic's 0xEE9720).
//
// Primary vtable 0xD9FBBC (52 slots = CIFStatic's); overrides:
//   0 0x65C9E0 GetClassMetadataAddress   1 0x65CA00 GetClassMetadataValue   2 0x65CA10 ~CEquipStateImg
//  10 0x65CEB0 OnCreate
// Secondary (CTextBoard): only slot 0 (dtor thunk 0x65C9F0).
class CEquipStateImg : public CIFStatic
{
public:
    enum
    {
        ICON_COUNT      = 8,                  // one icon per checked equipment slot (0 .. 7)
        ICON_PATH_COUNT = 2 * ICON_COUNT,     // 8 yellow (worn) pictures, then 8 red (broken) ones
    };
    // The state of one equipment slot (m_abyState).
    enum
    {
        STATE_NONE   = 0,    // nothing to show: no item, not armour / weapon, or durability above 6
        STATE_WORN   = 1,    // durability 1 .. 6: the yellow picture
        STATE_BROKEN = 2,    // durability 0: the red picture
    };

    // slot 0 (0x65C9E0): the CEquipStateImg runtime-class record (0xEE99C8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x65CA00): the record's +0x0C dword (0xEE99D4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x65CA10 (scalar deleting 0x65CB20 frees through MemCacheFree): the eight
    // icon windows are scheduled for deletion.
    virtual ~CEquipStateImg();
    // slot 10 (0x65CEB0): create the icons and show the state of the equipment. 1.
    virtual char OnCreate(int nParam);

public:
    // 0x65C940: CIFStatic base, both vptrs, sixteen empty picture names, no icons, all states none.
    CEquipStateImg();

    // 0x65CAB0: factory create entry of the runtime-class record: MemCacheAlloc(0x568) + ctor; NULL
    // when the allocation fails.
    static CEquipStateImg* CreateObject();
    // 0x65C920: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CEquipStateImg* pObject);

    // 0x65CB40: show each icon's picture for its state (yellow / red / none) and the summary picture of
    // this window when one slot is not none.
    void RefreshEquipmentIcons();
    // 0x65CC50: read the state of the eight equipment slots from the equipment window, then refresh.
    void UpdateEquipmentCondition();
    // 0x65CD20: set the sixteen picture names, create the eight hidden icons, then update.
    void CreateEquipmentIcons();

public:
    LString     m_astrIconPath[ICON_PATH_COUNT];   // +0x380 the pictures: 0 .. 7 yellow, 8 .. 15 red
    CIFStatic*  m_apIcon[ICON_COUNT];              // +0x540 the icon windows
    BYTE        m_abyState[ICON_COUNT];            // +0x560 STATE_* of each slot
};

C_ASSERT(sizeof(CEquipStateImg) == 0x568);
C_ASSERT(offsetof(CEquipStateImg, m_astrIconPath) == 0x380);
C_ASSERT(offsetof(CEquipStateImg, m_apIcon)       == 0x540);
C_ASSERT(offsetof(CEquipStateImg, m_abyState)     == 0x560);

// 0x00EE99C8: the CEquipStateImg runtime-class record (defined in CEquipStateImg.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CEquipStateImgRuntimeClass;
