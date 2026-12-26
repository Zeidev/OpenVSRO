#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "CIFWnd.h"

struct SGWndRuntimeClass;

// CIFTimerWnd (RTTI .?AVCIFTimerWnd@@): the arena / event countdown (resinfo\iftimerwnd.txt): five digit
// pictures (minutes tens / ones, the colon, seconds tens / ones: controls 1..5) showing the remaining
// time, and three stage pictures (controls 11..13: "go", "start", "end") shown in the screen centre for
// the last seconds. The remaining time ticks down in OnUpdate (g_dwElapsedTime) and is redrawn by a
// one second timer (id 1); timer id 2 hides the stage pictures again.
// sizeof 0x3AC (the factory CreateObject 0x5662E0 allocates 940 bytes).
// Runtime-class record 0xEE7B20 (registered at 0xD65EF0), base CIFWnd.
//
// Primary vtable 0xD8A59C (CIFWnd's 49 slots); overrides:
//   0 0x5661C0 GetClassMetadataAddress   1 0x5662D0 GetClassMetadataValue   2 0x566350 ~CIFTimerWnd
//   3 0x566160 GetSharedDispatchMetadata (message map 0xD8A544)   5 0x566D40 OnTimer
//  10 0x5664C0 OnCreate   12 0x566DE0 UpdateChildrenAndOrder
class CIFTimerWnd : public CIFWnd
{
public:
    // The timer state (m_byState).
    enum
    {
        STATE_RUNNING = 1,
        STATE_STOPPED = 2
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x5661C0): the CIFTimerWnd runtime-class record (0xEE7B20).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x5662D0): the record's +0x0C dword (0xEE7B2C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5661D0 (scalar deleting 0x566350 frees through MemCacheFree).
    virtual ~CIFTimerWnd();
    // slot 3 (0x566160): the message map 0xD8A544.
    virtual void* GetSharedDispatchMetadata();
    // slot 5 (0x566D40): timer 1 redraws the time (the count reached zero: the end stage, state stopped),
    // timer 2 hides the three stage pictures.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x5664C0): the layout ("Create"), the digit and stage pictures (stages hidden). AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x566DE0): tick the remaining time and the start delay down by g_dwElapsedTime.
    virtual void UpdateChildrenAndOrder();

public:
    // 0x566170
    CIFTimerWnd();

    // 0x5662E0: factory create entry of the runtime-class record: MemCacheAlloc(0x3AC) + ctor; NULL
    // when the allocation fails.
    static CIFTimerWnd* CreateObject();
    // 0x566130: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFTimerWnd* pObject);

    // 0x566240: the countdown lasts dwDuration ms after a start delay of dwDelay ms.
    void SetTimeRange(DWORD dwDuration, DWORD dwDelay);
    // 0x566270: the remaining time into *pdwRemaining; FALSE (nothing written) when the timer is stopped.
    char GetRemainingTime(DWORD* pdwRemaining);
    // 0x5662A0: STATE_RUNNING / STATE_STOPPED.
    BYTE GetTimerState();
    // 0x5662B0: 2 = the last minute turns the digits red and ticks a sound every 5 seconds.
    void SetCountdownMode(BYTE byMode);
    // 0x566970: start (after the delay, when there is one); FALSE when it already runs.
    char Start();
    // 0x5669C0: stop, the time shown is 0; FALSE when it was stopped already.
    char Stop();
    // 0x566ED0: Stop and, when the start delay was still pending, cancel it with the end stage.
    void StopTimer();
    // 0x5665D0: the digit pictures for the remaining time; in the countdown mode the last minute turns
    // them red (restored at 0) with a tick sound.
    void UpdateTimeDisplay();
    // 0x566A50: show the stage picture byStage (1: the seconds of the start delay, 2: start, 3: end)
    // in the screen centre with its sound; the other stage pictures are hidden first.
    void ShowCountdownStage(BYTE byStage);

public:
    DWORD     m_dwDuration;          // +0x36C total time of the range (ms, SetTimeRange)
    DWORD     m_dwRemaining;         // +0x370 remaining time (ms)
    DWORD     m_dwStartDelay;        // +0x374 start delay (ms)
    DWORD     m_dwSavedColor;        // +0x378 the digit colour before the red countdown
    BYTE      m_byState;             // +0x37C STATE_RUNNING / STATE_STOPPED (ctor 2)
    BYTE      m_byCountdownMode;     // +0x37D (ctor 1)
    BYTE      m_abyPadding37E[2];
    DWORD     m_bDigitsRed;          // +0x380 the digits are red
    DWORD     m_bTicking;            // +0x384 the remaining time counts down
    DWORD     m_bDelayPending;       // +0x388 the start delay still runs
    CIFWnd*   m_pMinuteTens;         // +0x38C control 1
    CIFWnd*   m_pMinuteOnes;         // +0x390 control 2
    CIFWnd*   m_pColon;              // +0x394 control 3
    CIFWnd*   m_pSecondTens;         // +0x398 control 4
    CIFWnd*   m_pSecondOnes;         // +0x39C control 5
    CIFWnd*   m_pStageGo;            // +0x3A0 control 11 (shown for the stage 1 seconds)
    CIFWnd*   m_pStageStart;         // +0x3A4 control 12
    CIFWnd*   m_pStageEnd;           // +0x3A8 control 13

private:
    CIFTimerWnd(const CIFTimerWnd&);            // not defined
    CIFTimerWnd& operator=(const CIFTimerWnd&); // not defined
};

C_ASSERT(sizeof(CIFTimerWnd) == 0x3AC);
C_ASSERT(offsetof(CIFTimerWnd, m_dwDuration)      == 0x36C);
C_ASSERT(offsetof(CIFTimerWnd, m_dwRemaining)     == 0x370);
C_ASSERT(offsetof(CIFTimerWnd, m_dwStartDelay)    == 0x374);
C_ASSERT(offsetof(CIFTimerWnd, m_dwSavedColor)    == 0x378);
C_ASSERT(offsetof(CIFTimerWnd, m_byState)         == 0x37C);
C_ASSERT(offsetof(CIFTimerWnd, m_byCountdownMode) == 0x37D);
C_ASSERT(offsetof(CIFTimerWnd, m_bDigitsRed)      == 0x380);
C_ASSERT(offsetof(CIFTimerWnd, m_bTicking)        == 0x384);
C_ASSERT(offsetof(CIFTimerWnd, m_bDelayPending)   == 0x388);
C_ASSERT(offsetof(CIFTimerWnd, m_pMinuteTens)     == 0x38C);
C_ASSERT(offsetof(CIFTimerWnd, m_pStageGo)        == 0x3A0);
C_ASSERT(offsetof(CIFTimerWnd, m_pStageEnd)       == 0x3A8);

// 0x00EE7B20: the CIFTimerWnd runtime-class record (defined in CIFTimerWnd.cpp).
extern SGWndRuntimeClass g_CIFTimerWndRuntimeClass;
