#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "CIFWnd.h"

class CIFStatic;

struct SGWndRuntimeClass;

// CIFTimerSummonedMob (RTTI .?AVCIFTimerSummonedMob@@): interface window 151, the countdown of a
// summoned monster ("m:ss" in a 41 x 17 static, control 100): timer 1 ticks every second; in the last
// minute timer 2 blinks the text red / light yellow every 300 ms; at zero the window closes itself.
// sizeof 0x378 (the factory CreateObject 0x7BC5E0 allocates 888 bytes). Runtime-class record 0xEEC288
// (registered at 0xD71EB0, deleter 0x7BC3C0), base CIFWnd.
//
// Primary vtable 0xDC84DC (CIFWnd's 49 slots); overrides:
//   0 0x7BC420 GetClassMetadataAddress   1 0x7BC5D0 GetClassMetadataValue   2 0x7BC650 ~CIFTimerSummonedMob
//   5 0x7BC670 OnTimer                  10 0x7BC450 OnCreate               43 0x7BC540 CloseWindow
// Secondary (CTextBoard): only the destructor thunk (0x7BC5C0).
class CIFTimerSummonedMob : public CIFWnd
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x7BC420): the CIFTimerSummonedMob runtime-class record (0xEEC288).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7BC5D0): the record's +0x0C dword (its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7BC430 (scalar deleting 0x7BC650 frees through MemCacheFree).
    virtual ~CIFTimerSummonedMob();
    // slot 5 (0x7BC670): timer 1: one second less (the window closes below zero, the blinking starts in the last minute) and the text refreshed; timer 2: the text toggles between red and light yellow.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x7BC450): the time static (41 x 17, no margins, font 4, centred) shown. (CIFWnd::OnCreate is not called.) AL=1.
    virtual char OnCreate(int nParam);
    // slot 43 (0x7BC540): both timers stopped and the window removed through the interface. AL=1.
    virtual char CloseWindow();

public:
    // 0x7BC3E0
    CIFTimerSummonedMob();

    // 0x7BC5E0: factory create entry of the runtime-class record: MemCacheAlloc(0x378) + ctor; NULL
    // when the allocation fails.
    static CIFTimerSummonedMob* CreateObject();
    // 0x7BC3C0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFTimerSummonedMob* pObject);

    enum
    {
        CONTROL_TIME   = 100,   // created by OnCreate
        TIMER_SECOND   = 1,
        TIMER_BLINK    = 2,
    };

    // 0x7BC710 (CGInterface::ShowSummonedMobTimer): count down from nSeconds; the text light yellow,
    // the blinking stopped.
    void StartCountdown(int nSeconds);

private:
    // 0x7BC570: the time text "m:ss" of the seconds left.
    void RefreshTimeText();

public:
    int         m_nSecondsLeft;     // +0x36C (ctor -1)
    bool        m_bBlinkRed;        // +0x370 the blink phase (ctor false)
    BYTE        m_abyPad371[3];     // +0x371
    CIFStatic*  m_pTimeText;        // +0x374 control 100 (ctor NULL)

private:
    CIFTimerSummonedMob(const CIFTimerSummonedMob&);            // not defined
    CIFTimerSummonedMob& operator=(const CIFTimerSummonedMob&); // not defined
};

C_ASSERT(sizeof(CIFTimerSummonedMob) == 0x378);
C_ASSERT(offsetof(CIFTimerSummonedMob, m_nSecondsLeft) == 0x36C);
C_ASSERT(offsetof(CIFTimerSummonedMob, m_bBlinkRed)    == 0x370);
C_ASSERT(offsetof(CIFTimerSummonedMob, m_pTimeText)    == 0x374);

// 0xEEC288: the CIFTimerSummonedMob runtime-class record (defined in CIFTimerSummonedMob.cpp).
extern SGWndRuntimeClass g_CIFTimerSummonedMobRuntimeClass;
