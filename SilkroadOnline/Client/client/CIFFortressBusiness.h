#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString
#include "CIFMainFrame.h"
#include "SUIEventInfo.h"

struct SGWndRuntimeClass;

// CIFFortressBusiness (RTTI .?AVCIFFortressBusiness@@): the fortress business window
// ("resinfo\iffortressbusiness.txt", the interface's panel 302): the two siege-war schedule times
// (controls 520 / 521, "month / day (weekday) hour:minute") and whether a guild applied for the war
// (text 510, picture 513), from the server's fortress information (SUIEventInfo).
// sizeof 0x8A8 (the factory CreateObject 0x755520 allocates 2216 bytes). Runtime-class record 0xEEBAF8
// (registered at 0xD70670, deleter 0x754CD0), base CIFMainFrame.
//
// Primary vtable 0xDB61FC (CIFMainFrame's 50 slots); overrides:
//   0 0x755460 GetClassMetadataAddress   1 0x755480 GetClassMetadataValue   2 0x755490 ~CIFFortressBusiness
//   3 0x754CF0 GetSharedDispatchMetadata 10 0x755190 OnCreate              43 0x754D10 CloseWindow
// Message map 0xDB5E18 (base CIFMainFrame's 0xDD1ED0, entries 0xEEBB18): no entries of its own.
class CIFFortressBusiness : public CIFMainFrame
{
public:
    enum
    {
        CONTROL_APPLY_TEXT    = 510,
        CONTROL_APPLY_PICTURE = 513,
        CONTROL_SCHEDULE_1    = 520,
        CONTROL_SCHEDULE_2    = 521,
        SCHEDULE_COUNT        = 2,
    };

    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x755460): the CIFFortressBusiness runtime-class record (0xEEBAF8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x755480): the record's +0x0C dword (0xEEBB04, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x755430 (scalar deleting 0x755490 frees through MemCacheFree).
    virtual ~CIFFortressBusiness();
    // slot 3 (0x754CF0): the CIFFortressBusiness message map (0xDB5E18).
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x755190): CIFMainFrame's, then the "Create" controls of the layout. AL=1.
    virtual char OnCreate(int nParam);
    // slot 43 (0x754D10): CIFWnd's, then the interface closes the panel. 1.
    virtual char CloseWindow();

public:
    // 0x7554B0
    CIFFortressBusiness();

    // 0x755520: factory create entry of the runtime-class record: MemCacheAlloc(0x8A8) + ctor; NULL
    // when the allocation fails.
    static CIFFortressBusiness* CreateObject();
    // 0x754CD0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFFortressBusiness* pObject);

    // 0x755590: the fortress information received: kept and shown.
    void OnBusinessInfoReceived(const SUIEventInfo* pInfo);
    // 0x7551F0: the two schedule times and the war application state shown.
    void RefreshBusinessInfo();
    // 0x754D30: schedule time bySchedule (0 / 1) as "UIIT_STT_SCHEDULE_WEEKDAY" text (month, day, the
    // weekday's name, hour, minute).
    LWString FormatScheduleTime(BYTE bySchedule);

public:
    SUIEventInfo    m_info;   // +0x7C0 the fortress information (aSchedule[0..1], byField7A: applied)

private:
    CIFFortressBusiness(const CIFFortressBusiness&);            // not defined
    CIFFortressBusiness& operator=(const CIFFortressBusiness&); // not defined
};

C_ASSERT(offsetof(CIFFortressBusiness, m_info) == 0x7C0);
C_ASSERT(sizeof(CIFFortressBusiness) == 0x8A8);

// 0x00EEBAF8: the CIFFortressBusiness runtime-class record (defined in CIFFortressBusiness.cpp).
extern SGWndRuntimeClass g_CIFFortressBusinessRuntimeClass;
