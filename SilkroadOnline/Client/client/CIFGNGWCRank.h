#pragma once

#include <stddef.h>           // offsetof
#include <d3d9.h>             // IDirect3DTexture9
#include "CIFWnd.h"

struct SGWndRuntimeClass;
class CIFButton;
class CIFMessageBox;
class CIFGNGWCRankSlot;

// CIFGNGWCRank (RTTI .?AVCIFGNGWCRank@@, IFGNGWCRank.cpp): the guild-war (GNGWC) rank panel (layout
// resinfo\ifgngwcrank.txt): eight rank rows (controls 1..8, CIFGNGWCRankSlot), the local player's own
// row (9), the "return to party" button (15) and a countdown drawn with the cool-time digit icons. The
// selected target's row is highlighted every frame; the party summon questions (simple message boxes
// of type 100 / 101) are opened through the message map. sizeof 0x3E0 (the factory CreateObject
// 0x55A620 allocates 992 bytes). Runtime-class record 0xEE78D4 (registered at 0xD659E0, deleter
// 0x55A060), base CIFWnd.
//
// Primary vtable 0xD88FAC (CIFWnd's 49 slots); overrides:
//   0 0x55A120 GetClassMetadataAddress   1 0x55A610 GetClassMetadataValue
//   2 0x55A690 ~CIFGNGWCRank             3 0x55A0C0 GetSharedDispatchMetadata
//   5 0x55C000 OnTimer                   10 0x55AF10 OnCreate
//   12 0x55A840 UpdateChildrenAndOrder   15 0x55B980 OnPhaseLast (the countdown)
//
// Message map 0xD88F44 (entries 0xEAF8E0, filled at 0xD65A10): 0x55B150 OnPartyCallRequest and
// 0x55A6B0 OnMessageBoxResult.
//
// Dead in the original (no callers, not ported): SetCountdown 0x55A230, ShowPartyNotification
// 0x55A390, SetNotificationTiming 0x55A460, SetRankEntries 0x55B420 and the unreferenced code
// fragments 0x55A250 / 0x55A290 / 0x55A2D0 / 0x55A330 / 0x55A3F8 / 0x55B160 (the countdown and battle
// timer starters). With them dead, the countdown, the battle-timer flag and the notification timings
// are never set in this build.
class CIFGNGWCRank : public CIFWnd
{
public:
    enum
    {
        CONTROL_FIRST_SLOT    = 1,     // the rank rows 1..8
        CONTROL_MY_SLOT       = 9,
        CONTROL_RETURN_BUTTON = 15,
    };
    enum
    {
        SLOT_COUNT          = 8,
        DIGIT_TEXTURE_COUNT = 10,
    };
    enum
    {
        TIMER_COUNTDOWN      = 1,      // 1000 ms tick of m_dwCountdownMs
        TIMER_SAVE_SNAPSHOT  = 2,      // write Setting\GNGWCRank.txt
        TIMER_CLOSE_MSGBOX   = 3,      // the member call box closes itself
    };
    enum
    {
        MSGBOX_PARTY_CALL        = 100,   // UIIT_STT_GNGWC_PARTY_CALL
        MSGBOX_PARTY_MEMBER_CALL = 101,   // UIIT_STT_GNGWC_PARTY_MEMBER_CALL (the leader's name)
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x55A120): the CIFGNGWCRank runtime-class record (0xEE78D4).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x55A610): the record's +0x0C dword (0xEE78E0, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x55A130 (scalar deleting 0x55A690 frees through MemCacheFree).
    virtual ~CIFGNGWCRank();
    // slot 3 (0x55A0C0): the CIFGNGWCRank message map (0xD88F44).
    virtual void* GetSharedDispatchMetadata();
    // slot 5 (0x55C000): 1 countdown tick, 2 rank snapshot, 3 the message box closes.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x55AF10): the layout, the rows, the return button and the digit textures. AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x55A840): the selected target's row is highlighted; a finished battle timer stops
    // timer 2. (No CIFWnd::UpdateChildrenAndOrder call.)
    virtual void UpdateChildrenAndOrder();
    // slot 15 (0x55B980): the running countdown is drawn in the client area.
    virtual int OnPhaseLast();

public:
    // 0x55A0D0
    CIFGNGWCRank();

    // 0x55A620: factory create entry of the runtime-class record: MemCacheAlloc(0x3E0) + ctor; NULL
    // when the allocation fails.
    static CIFGNGWCRank* CreateObject();
    // 0x55A060: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFGNGWCRank* pObject);

    // 0x55A150: the open message box is closed (a simple box through the interface).
    void CloseMessageBox();
    // 0x55A1E0: the return button follows bEnabled, but stays disabled while the local player is dead
    // or the countdown runs.
    void SetReturnButtonEnabled(bool bEnabled);
    // 0x55A420: every row (and the own row) unhighlighted.
    void ClearHighlights();
    // 0x55A6B0 (message map): the answer of the simple message box dwBoxId closes it. 1.
    int  OnMessageBoxResult(DWORD dwBoxId, DWORD dwAnswer);
    // 0x55A720: the rows of the character dwTargetId highlighted (the own row when it is the local
    // player), all cleared when none matches.
    void HighlightCharacter(DWORD dwTargetId);
    // 0x55AAE0: the party summon question byType (MSGBOX_*) as a simple message box; its id is kept.
    CIFMessageBox* ShowPartyMessageBox(BYTE byType);
    // 0x55B150 (message map): ShowPartyMessageBox(MSGBOX_PARTY_CALL).
    CIFMessageBox* OnPartyCallRequest();
    // 0x55B640: the decimal digits of nValue drawn right to left with the cool-time icons, centred in
    // rcArea {x, y, cx, cy} and tinted with dwColor.
    void RenderNumber(int nValue, D3DCOLOR dwColor, RECT rcArea);
    // 0x55BA00 (cdecl, no window): the rank list is written to <program dir>\Setting\GNGWCRank.txt
    // (with the remaining battle time); in the debug build of the settings the remaining time is also
    // shown as a system message. 0 when the file cannot be created.
    static BOOL SaveRankSnapshot();

public:
    DWORD              m_dwNotifyDelayMs;       // +0x36C SetNotificationTiming (dead)
    DWORD              m_dwNotifyDurationMs;    // +0x370 SetNotificationTiming (dead)
    DWORD              m_dwMemberCallCloseMs;   // +0x374 timer 3 interval of the member call box; only the
                                                //        dead SetNotificationTiming writes it
    DWORD              m_dwReserved378;         // +0x378 ctor 0 (only the dead fragments write it)
    CIFButton*         m_pReturnButton;         // +0x37C control 15
    DWORD              m_bCountdownActive;      // +0x380 the countdown is drawn
    DWORD              m_bBattleTimerRunning;   // +0x384 timer 2 stops when the arena timer finishes
    DWORD              m_dwSimpleMsgBoxId;      // +0x388 the open simple message box (0 for none)
    CIFMessageBox*     m_pMsgBox;               // +0x38C the open message box
    DWORD              m_dwCountdownMs;         // +0x390 the countdown left (ms)
    CIFGNGWCRankSlot*  m_apSlots[SLOT_COUNT];   // +0x394 controls 1..8
    CIFGNGWCRankSlot*  m_pMySlot;               // +0x3B4 control 9
    IDirect3DTexture9* m_apDigitTextures[DIGIT_TEXTURE_COUNT];  // +0x3B8 effect\icon\cool_time_<n>.ddj

private:
    CIFGNGWCRank(const CIFGNGWCRank&);            // not defined
    CIFGNGWCRank& operator=(const CIFGNGWCRank&); // not defined
};

C_ASSERT(sizeof(CIFGNGWCRank) == 0x3E0);
C_ASSERT(offsetof(CIFGNGWCRank, m_dwNotifyDelayMs)     == 0x36C);
C_ASSERT(offsetof(CIFGNGWCRank, m_dwMemberCallCloseMs) == 0x374);
C_ASSERT(offsetof(CIFGNGWCRank, m_pReturnButton)       == 0x37C);
C_ASSERT(offsetof(CIFGNGWCRank, m_bCountdownActive)    == 0x380);
C_ASSERT(offsetof(CIFGNGWCRank, m_dwSimpleMsgBoxId)    == 0x388);
C_ASSERT(offsetof(CIFGNGWCRank, m_pMsgBox)             == 0x38C);
C_ASSERT(offsetof(CIFGNGWCRank, m_dwCountdownMs)       == 0x390);
C_ASSERT(offsetof(CIFGNGWCRank, m_apSlots)             == 0x394);
C_ASSERT(offsetof(CIFGNGWCRank, m_pMySlot)             == 0x3B4);
C_ASSERT(offsetof(CIFGNGWCRank, m_apDigitTextures)     == 0x3B8);

// 0x00EE78D4: the CIFGNGWCRank runtime-class record (defined in CIFGNGWCRank.cpp).
extern SGWndRuntimeClass g_CIFGNGWCRankRuntimeClass;
