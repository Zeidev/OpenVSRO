#pragma once

#include <stddef.h>           // offsetof
#include "CNIFWnd.h"

class CIFWnd;
struct SGWndRuntimeClass;

// CNIFBattleArenaScoreWnd (RTTI .?AVCNIFBattleArenaScoreWnd@@, sriflib): the small score board of a
// battle arena match at the right screen edge: the red dragon emblem (11) with a number (100 under 10)
// and the blue tiger emblem (13) with a number (101 under 14), drawn by CIFNumberWnd digit windows.
// sizeof 0x358 (factory CreateObject 0x584FB0 allocates 856 bytes). Runtime-class record 0xEE8130
// (registered at 0xD66630), base CNIFWnd.
//
// Primary vtable 0xD8D5AC (CNIFWnd's layout); overrides:
//   0 0x584E50 GetClassMetadataAddress   1 0x584FA0 GetClassMetadataValue
//   2 0x585020 ~CNIFBattleArenaScoreWnd  3 0x584E00 GetSharedDispatchMetadata
//  38 0x584EF0 MoveTo
// Message map 0xD8D554 (stored by its dynamic initializer, 0xD66641..): OnBindControls (0x585040),
// OnMoveRequest (0x584F10).
class CNIFBattleArenaScoreWnd : public CNIFWnd
{
public:
    // --- CNIFWnd slot overrides ---
    // slot 0 (0x584E50): the CNIFBattleArenaScoreWnd runtime-class record (0xEE8130).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x584FA0): the record's +0x0C dword (0xEE813C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x584E60 (scalar deleting 0x585020 frees through MemCacheFree).
    virtual ~CNIFBattleArenaScoreWnd();
    // slot 3 (0x584E00): the message map 0xD8D554.
    virtual void* GetSharedDispatchMetadata();
    // slot 38 (0x584EF0): x is taken as the screen width: the board goes to (x - 262, 258).
    virtual void MoveTo(int x, int y);

public:
    // 0x584E10
    CNIFBattleArenaScoreWnd();

    // 0x584FB0: factory create entry of the runtime-class record: MemCacheAlloc(0x358) + ctor; NULL
    // when the allocation fails.
    static CNIFBattleArenaScoreWnd* CreateObject();
    // 0x584DE0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFBattleArenaScoreWnd* pObject);

    // --- message-map handlers ---
    // 0x585040: placed for the screen size, clicks pass through, the emblems and the two digit windows
    // (both 0). 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x584F10: MoveTo(x, y) (the screen size changed). 0.
    int  OnMoveRequest(int x, int y);

    // 0x584F30 (the arena packet handlers): the two scores (the first under the tiger, the second
    // under the dragon).
    void SetScores(int nScoreA, int nScoreB);
    // 0x584F70: the two scores.
    void GetScores(int* pScoreA, int* pScoreB) const;

private:
    enum
    {
        CONTROL_PASS_THROUGH  = 9,
        CONTROL_DRAGON_NUMBER_HOST = 10,
        CONTROL_DRAGON_EMBLEM = 11,
        CONTROL_COUNT_IMAGE   = 12,
        CONTROL_TIGER_EMBLEM  = 13,
        CONTROL_TIGER_NUMBER_HOST = 14,
        CONTROL_DRAGON_NUMBER = 100,
        CONTROL_TIGER_NUMBER  = 101,
    };
    enum { DIGIT_WIDTH = 12, DIGIT_HEIGHT = 24 };
    enum { RIGHT_MARGIN = 262, TOP = 258 };

public:
    int     m_nScoreA;         // +0x348 (ctor 0)
    int     m_nScoreB;         // +0x34C (ctor 0)
    CIFWnd* m_pTigerNumber;    // +0x350 CIFNumberWnd 101 (shows m_nScoreA)
    CIFWnd* m_pDragonNumber;   // +0x354 CIFNumberWnd 100 (shows m_nScoreB)

private:
    CNIFBattleArenaScoreWnd(const CNIFBattleArenaScoreWnd&);            // not defined
    CNIFBattleArenaScoreWnd& operator=(const CNIFBattleArenaScoreWnd&); // not defined
};

C_ASSERT(sizeof(CNIFBattleArenaScoreWnd) == 0x358);
C_ASSERT(offsetof(CNIFBattleArenaScoreWnd, m_nScoreA)      == 0x348);
C_ASSERT(offsetof(CNIFBattleArenaScoreWnd, m_pTigerNumber) == 0x350);

// 0x00EE8130: the CNIFBattleArenaScoreWnd runtime-class record (defined in CNIFBattleArenaScoreWnd.cpp).
extern SGWndRuntimeClass g_CNIFBattleArenaScoreWndRuntimeClass;
