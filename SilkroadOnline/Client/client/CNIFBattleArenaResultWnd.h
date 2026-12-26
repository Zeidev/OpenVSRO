#pragma once

#include <stddef.h>           // offsetof
#include "CNIFMainFrame.h"

class CIFNumberWnd;

class CIFWnd;
struct SGWndRuntimeClass;

// CNIFBattleArenaResultWnd (RTTI .?AVCNIFBattleArenaResultWnd@@, sriflib): the battle arena result
// window (NIF interface 181): win / lose / draw (20), the two team scores as CIFNumberWnd digit windows
// (100 under 40 by the dragon team, 101 under 50 by the tiger team) and the honor medal / skill point
// rewards (21 / 22). Closing it removes the interface. sizeof 0x7A8 (factory CreateObject 0x583300
// allocates 1960 bytes). Runtime-class record 0xEE80F0 (registered at 0xD664B0), base CNIFMainFrame.
//
// Primary vtable 0xD8CEF4 (CNIFMainFrame's layout); overrides:
//   0 0x5831B0 GetClassMetadataAddress   1 0x5832F0 GetClassMetadataValue
//   2 0x583370 ~CNIFBattleArenaResultWnd 3 0x583170 GetSharedDispatchMetadata
//  10 0x583250 OnCreate                 43 0x5832C0 CloseWindow
// Message map 0xD8CE9C (stored by its dynamic initializer, 0xD664C1..): OnBindControls (0x5834C0),
// OnKeyDown (0x5832A0).
class CNIFBattleArenaResultWnd : public CNIFMainFrame
{
public:
    // --- CNIFMainFrame slot overrides ---
    // slot 0 (0x5831B0): the CNIFBattleArenaResultWnd runtime-class record (0xEE80F0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x5832F0): the record's +0x0C dword (0xEE80FC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5831C0 (scalar deleting 0x583370 frees through MemCacheFree).
    virtual ~CNIFBattleArenaResultWnd();
    // slot 3 (0x583170): the message map 0xD8CE9C.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x583250): CNIFMainFrame::OnCreate; accept (1).
    virtual char OnCreate(int nParam);
    // slot 43 (0x5832C0): remove the interface (181); 1.
    virtual char CloseWindow();

public:
    // 0x583180
    CNIFBattleArenaResultWnd();

    // 0x583300: factory create entry of the runtime-class record: MemCacheAlloc(0x7A8) + ctor; NULL
    // when the allocation fails.
    static CNIFBattleArenaResultWnd* CreateObject();
    // 0x583150: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFBattleArenaResultWnd* pObject);

    // --- message-map handlers ---
    // 0x5834C0: centred, the result picture (draw), the team emblems and the two digit windows (0). 1.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x5832A0: Escape closes the window; 1 for Escape, else 0.
    int  OnKeyDown(int nKey, int nArg2, int nArg3);

    // 0x583260 (the arena packet handler): the dragon team's and the tiger team's scores.
    void SetScores(int nDragonScore, int nTigerScore);
    // 0x583390 (stdcall in the original, this in ECX): the honor medal and skill point rewards.
    void SetRewardSummary(BYTE byHonorMedals, int nSkillPoints);
    // 0x583770 (stdcall in the original, this in ECX): RESULT_WIN / RESULT_LOSE / RESULT_DRAW
    // picture; another value changes nothing.
    void SetMatchResult(BYTE byResult);

    enum { RESULT_WIN = 1, RESULT_LOSE = 2, RESULT_DRAW = 3 };
    enum { NIF_BATTLE_ARENA_RESULT = 181 };

private:
    enum
    {
        CONTROL_DRAGON_EMBLEM = 10,
        CONTROL_TIGER_EMBLEM  = 15,
        CONTROL_RESULT        = 20,
        CONTROL_HONOR_MEDALS  = 21,
        CONTROL_SKILL_POINTS  = 22,
        CONTROL_DRAGON_NUMBER_HOST = 40,
        CONTROL_TIGER_NUMBER_HOST  = 50,
        CONTROL_COUNT_IMAGE   = 60,
        CONTROL_DRAGON_NUMBER = 100,
        CONTROL_TIGER_NUMBER  = 101,
    };
    enum { DIGIT_WIDTH = 21, DIGIT_HEIGHT = 31 };
    enum { HALF_WIDTH = 260, HALF_HEIGHT = 133 };

public:
    int     m_nDragonScore;    // +0x798 (not set by the constructor)
    int     m_nTigerScore;     // +0x79C
    CIFNumberWnd* m_pDragonNumber;   // +0x7A0 control 100 (ctor NULL)
    CIFNumberWnd* m_pTigerNumber;    // +0x7A4 control 101 (ctor NULL)

private:
    CNIFBattleArenaResultWnd(const CNIFBattleArenaResultWnd&);            // not defined
    CNIFBattleArenaResultWnd& operator=(const CNIFBattleArenaResultWnd&); // not defined
};

C_ASSERT(sizeof(CNIFBattleArenaResultWnd) == 0x7A8);
C_ASSERT(offsetof(CNIFBattleArenaResultWnd, m_nDragonScore)  == 0x798);
C_ASSERT(offsetof(CNIFBattleArenaResultWnd, m_pDragonNumber) == 0x7A0);

// 0x00EE80F0: the CNIFBattleArenaResultWnd runtime-class record (defined in CNIFBattleArenaResultWnd.cpp).
extern SGWndRuntimeClass g_CNIFBattleArenaResultWndRuntimeClass;
