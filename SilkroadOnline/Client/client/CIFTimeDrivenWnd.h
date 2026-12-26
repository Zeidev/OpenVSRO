#pragma once

#include <stddef.h>           // offsetof
#include "CIFFrame.h"
#include "BSLib/PoolStl.h"    // LWString

// CIFTimeDrivenWnd (RTTI .?AVCIFTimeDrivenWnd@@): a framed message with a countdown (layout
// resinfo\iftimedrivenwnd.txt): the text (control 11) reads "<time> <m_strText>", the window sizes
// itself around it, two optional buttons (13 / 14, flags 0x100 / 0x200) and the frame pieces 12 / 15 /
// 16; at 0 the window closes. Only one is open at a time (s_pInstance). sizeof 0x7D4 (the factory
// 0x4F7980 allocates 2004 bytes; registration call 0xD652D0, deleter 0x4F6E80). Runtime-class record
// 0xEE75A4, base CIFFrame.
//
// Primary vtable 0xD8257C (CIFFrame's 50 slots); overrides:
//   0 0x4F7840 GetClassMetadataAddress   1 0x4F7860 GetClassMetadataValue   2 0x4F79F0 ~CIFTimeDrivenWnd
//   3 0x4F6EB0 GetSharedDispatchMetadata 5 0x4F7690 OnTimer   10 0x4F7CE0 OnCreate   43 0x4F6EC0 CloseWindow
// Secondary (CTextBoard) 0xD82534: only the dtor thunk. Message map 0xD82448 (handlers stored by
// 0xD652E0): OnTimeExpired 0x4F6EE0 and 0x4F6EF0 (both CloseWindow).
class CIFTimeDrivenWnd : public CIFFrame
{
public:
    enum
    {
        CONTROL_TEXT        = 11,
        CONTROL_FRAME_12    = 12,
        CONTROL_BUTTON_1    = 13,
        CONTROL_BUTTON_2    = 14,
        CONTROL_FRAME_15    = 15,
        CONTROL_FRAME_16    = 16,

        FLAG_BUTTON_1       = 0x100,
        FLAG_BUTTON_2       = 0x200,

        TIMER_COUNTDOWN     = 10000,    // 1000 ms
    };

    // --- CIFFrame slot overrides ---
    // slot 0 (0x4F7840): the CIFTimeDrivenWnd runtime-class record (0xEE75A4).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x4F7860): the record's +0x0C dword (0xEE75B0, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x4F7870 (scalar deleting 0x4F79F0 frees through MemCacheFree).
    virtual ~CIFTimeDrivenWnd();
    // slot 3 (0x4F6EB0): the CIFTimeDrivenWnd message map (0xD82448).
    virtual void* GetSharedDispatchMetadata();
    // slot 5 (0x4F7690): TIMER_COUNTDOWN takes the time since the timer last fired off the countdown
    // and shows it; at 0 the window closes.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x4F7CE0): the open one closes; CIFFrame's, the layout, the buttons hidden; this one is
    // the open one. AL=1.
    virtual char OnCreate(int nParam);
    // slot 43 (0x4F6EC0): CIFWnd's close; the open window is deleted and forgotten. AL=1.
    virtual char CloseWindow();

public:
    // 0x4F7800
    CIFTimeDrivenWnd();

    // 0x4F7980: factory create entry of the runtime-class record: MemCacheAlloc(0x7D4) + ctor; NULL
    // when the allocation fails.
    static CIFTimeDrivenWnd* CreateObject();
    // 0x4F6E80: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFTimeDrivenWnd* pObject);

    // 0x4F6F00: the countdown timer runs (started once).
    void EnsureCountdownTimer();
    // 0x4F74F0: the text shows the remaining time and m_strText.
    void UpdateTimeText();
    // 0x4F7D80: the frame pictures, the text sized to itself, the window and its pieces sized around
    // it and its buttons.
    void UpdateLayout();
    // 0x4F8010: count dwMs down with the flags dwFlags (the buttons) and the text *pText.
    void SetCountdown(DWORD dwMs, DWORD dwFlags, const LWString* pText);

    // --- message-map handler ---
    // 0x4F6EE0 (also called at 0): CloseWindow (slot 43).
    void OnTimeExpired();

public:
    // 0xEE75A0: the open window (one at a time).
    static CIFTimeDrivenWnd* s_pInstance;

    DWORD       m_dwRemainingMs;    // +0x7B0 (ctor 0)
    DWORD       m_dwFlags;          // +0x7B4 FLAG_*
    LWString    m_strText;          // +0x7B8 the text after the time

private:
    CIFTimeDrivenWnd(const CIFTimeDrivenWnd&);            // not defined
    CIFTimeDrivenWnd& operator=(const CIFTimeDrivenWnd&); // not defined
};

C_ASSERT(sizeof(CIFTimeDrivenWnd) == 0x7D4);
C_ASSERT(offsetof(CIFTimeDrivenWnd, m_dwRemainingMs) == 0x7B0);
C_ASSERT(offsetof(CIFTimeDrivenWnd, m_dwFlags) == 0x7B4);
C_ASSERT(offsetof(CIFTimeDrivenWnd, m_strText) == 0x7B8);

// 0x00EE75A4: the CIFTimeDrivenWnd runtime-class record (defined in CIFTimeDrivenWnd.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFTimeDrivenWndRuntimeClass;
