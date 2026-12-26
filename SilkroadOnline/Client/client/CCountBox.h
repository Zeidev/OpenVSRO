#pragma once

#include <windows.h>          // DWORD
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString
#include "CIFStatic.h"

// CCountBox (RTTI .?AVCCountBox@@, source layout resinfo\ifbattery.txt): the battery / power gauge window of
// the interface. A CIFStatic with a layout of four controls (1 the power indicator, an atlas picture of
// sigpower.ddj; 2 the battery frame; 3 / 4 the tens and units digit of the level), anchored to the bottom
// right of the screen. Its state getters (the main frame's 0x835620 .. 0x835670) are constant stubs in this
// client build, so the battery part never shows. sizeof 0x4B8 (the factory CreateObject 0x4F5040 allocates
// 1208 bytes, and the registration at 0xD651D0 records 0x4B8). Runtime-class record 0xEE7480 (registered
// under CIFStatic's 0xEE9720).
//
// Primary vtable 0xD8226C (52 slots = CIFStatic's); overrides:
//   0 0x4F4D60 GetClassMetadataAddress   1 0x4F4D80 GetClassMetadataValue   2 0x4F4D90 ~CCountBox
//   3 0x4F4690 GetSharedDispatchMetadata (the message map 0xD821C0)   5 0x4F4810 OnTimer   10 0x4F4E90 OnCreate
// Secondary (CTextBoard, 0xD82224): only slot 0 (dtor thunk).
class CCountBox : public CIFStatic
{
public:
    // Timers (CObjChild::AddTimer ids).
    enum
    {
        TIMER_POWER   = 1,    // every 5 s with a power indicator: refresh the power picture, then as TIMER_BATTERY
        TIMER_BATTERY = 2,    // every 5 s without one: refresh the battery state
        TIMER_BLINK   = 3,    // every second at a low battery: blink the battery frame
    };
    // Control ids of the layout (CInterfaceResource::FindValueByKey).
    enum
    {
        CONTROL_POWER = 1,
        CONTROL_FRAME = 2,
        CONTROL_TENS  = 3,
        CONTROL_UNITS = 4,
    };
    enum
    {
        BATTERY_TEXTURE_COUNT = 10,   // battery_0.ddj .. battery_9.ddj
    };

    // slot 0 (0x4F4D60): the CCountBox runtime-class record (0xEE7480).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x4F4D80): the record's +0x0C dword (0xEE748C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x4F4D90 (scalar deleting 0x4F50B0 frees through MemCacheFree): the ten digit
    // textures and sigpower.ddj are released from the texture cache.
    virtual ~CCountBox();
    // slot 3 (0x4F4690): the CCountBox message map (0xD821C0).
    virtual void* GetSharedDispatchMetadata();
    // slot 5 (0x4F4810): TIMER_POWER / TIMER_BATTERY / TIMER_BLINK (see above).
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x4F4E90): build the layout resinfo\ifbattery.txt, read the (stub) state getters, start the
    // poll timers, hide the parts that do not apply and anchor to the screen's bottom right. 1.
    virtual char OnCreate(int nParam);

public:
    // 0x4F4B50: CIFStatic base, both vptrs, the ten battery_%d.ddj names (acquired from the texture cache),
    // and one acquire of sigpower.ddj.
    CCountBox();

    // 0x4F5040: factory create entry of the runtime-class record: MemCacheAlloc(0x4B8) + ctor; NULL when the
    // allocation fails.
    static CCountBox* CreateObject();
    // 0x4F4670: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CCountBox* pObject);

    // 0x4F46A0: put the power indicator 10 px left of the anchor and above it, and above the battery frame as
    // well when bAboveFrame is set.
    void PositionPowerIndicator(int bAboveFrame);
    // 0x4F4730: remember the anchor (the screen's bottom right) and place the battery frame and the power
    // indicator against it. 0.
    int SetAnchorPosition(int nX, int nY);

public:
    WORD    m_wBatteryLevel;        // +0x380 battery level in percent (100)
    WORD    m_wPad382;              // +0x382
    DWORD   m_dwBlinking;           // +0x384 the battery frame is shown by the blink / low battery state
    DWORD   m_dwHasBatteryUi;       // +0x388 the battery part is available (0)
    DWORD   m_dwBatteryActive;      // +0x38C a battery is in use (0)
    DWORD   m_dwHasPowerIndicator;  // +0x390 the power indicator is available
    int     m_nPowerValue;          // +0x394 TIMER_POWER: the power value of the main frame (-1)
    int     m_nAnchorX;             // +0x398 SetAnchorPosition
    int     m_nAnchorY;             // +0x39C
    LString m_astrBatteryTexture[BATTERY_TEXTURE_COUNT];   // +0x3A0 icon\item\etc\battery_<digit>.ddj

private:
    CCountBox(const CCountBox&);              // not defined
    CCountBox& operator=(const CCountBox&);   // not defined
};

C_ASSERT(sizeof(CCountBox) == 0x4B8);
C_ASSERT(offsetof(CCountBox, m_wBatteryLevel)       == 0x380);
C_ASSERT(offsetof(CCountBox, m_wPad382)             == 0x382);
C_ASSERT(offsetof(CCountBox, m_dwBlinking)          == 0x384);
C_ASSERT(offsetof(CCountBox, m_dwHasBatteryUi)      == 0x388);
C_ASSERT(offsetof(CCountBox, m_dwBatteryActive)     == 0x38C);
C_ASSERT(offsetof(CCountBox, m_dwHasPowerIndicator) == 0x390);
C_ASSERT(offsetof(CCountBox, m_nPowerValue)         == 0x394);
C_ASSERT(offsetof(CCountBox, m_nAnchorX)            == 0x398);
C_ASSERT(offsetof(CCountBox, m_nAnchorY)            == 0x39C);
C_ASSERT(offsetof(CCountBox, m_astrBatteryTexture)  == 0x3A0);

// 0x00EE7480: the CCountBox runtime-class record (defined in CCountBox.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CCountBoxRuntimeClass;
