#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LVector
#include "CIFWnd.h"
#include "SAttachedEffectInfo.h"

struct SGWndRuntimeClass;
class CIFBuffViewer;
class CIFTargetWindowPlayer;
class CIFTargetWindowJobPlayer;
class CIFTargetWindowSpecialMob;
class CIFTargetWindowCommonEnemy;
class CIFTargetWindowFortressStructure;
class CICharactor;

// CIFTargetWindow (RTTI .?AVCIFTargetWindow@@): the window at the top of the screen that shows the
// selected object (interface window 16, layout resinfo\iftargetwindow.txt). It holds one page per kind
// of target -- a player (control 0), a job player (1), a monster with a rarity (2), a common enemy /
// pet / NPC (4), a fortress structure (8) -- of which SetTarget shows the fitting one, and the buff
// viewer (control 100) under it with the target's buffs and abnormal states (timer 1, every second).
// sizeof 0x38C (the factory CreateObject 0x698C70 allocates 908 bytes). Runtime-class record 0xEEA57C
// (registered at 0xD6C010, deleter 0x698A10), base CIFWnd.
//
// Primary vtable 0xDA50AC (CIFWnd's layout); overrides:
//   0 0x698AB0 GetClassMetadataAddress    1 0x698C60 GetClassMetadataValue   2 0x698CE0 ~CIFTargetWindow
//   3 0x698A50 GetSharedDispatchMetadata  5 0x6993A0 OnTimer                10 0x699080 OnCreate
//  12 0x698AE0 UpdateChildrenAndOrder    23 0x698B50 SetVisible             43 0x69A300 CloseWindow
// Message map 0xDA5054 (its entry is built by the dynamic initializer at 0xD6C020): 0x698BE0 OnClose.
class CIFTargetWindow : public CIFWnd
{
public:
    enum
    {
        CONTROL_PLAYER              = 0,    // CIFTargetWindowPlayer
        CONTROL_JOB_PLAYER          = 1,    // CIFTargetWindowJobPlayer
        CONTROL_SPECIAL_MOB         = 2,    // CIFTargetWindowSpecialMob
        CONTROL_COMMON_ENEMY        = 4,    // CIFTargetWindowCommonEnemy
        CONTROL_FORTRESS_STRUCTURE  = 8,    // CIFTargetWindowFortressStructure
        CONTROL_DECORATION          = 11,   // the ornament right of the name, moved per page
        CONTROL_BUFF_VIEWER         = 100,  // CIFBuffViewer
    };
    enum
    {
        TIMER_BUFFS                 = 1,    // every second: the buff viewer follows the target
        BUFF_REFRESH_MS             = 1000,
    };

    typedef LVector<SAttachedEffectInfo>::Type EffectVector;

    // --- CIFWnd slot overrides ---
    // slot 0 (0x698AB0): the CIFTargetWindow runtime-class record (0xEEA57C).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x698C60): the record's +0x0C dword (0xEEA588, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x698AC0 (scalar deleting 0x698CE0 frees through MemCacheFree).
    virtual ~CIFTargetWindow();
    // slot 3 (0x698A50): the message map 0xDA5054.
    virtual void* GetSharedDispatchMetadata();
    // slot 5 (0x6993A0): TIMER_BUFFS: the buff viewer follows the target's effects (emptied when the
    // target is gone). CIFWnd's timer is not called.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x699080): the layout, the pages and the buff viewer, all hidden. AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x698AE0): hide the window when the target is gone, or when a character target may no
    // longer be shown (then the interface drops the selection too). CIFWnd's update is not called.
    virtual void UpdateChildrenAndOrder();
    // slot 23 (0x698B50): hiding hides the pages (not the player page) and the buff viewer first.
    virtual int SetVisible(unsigned char bVisible);
    // slot 43 (0x69A300): drop the target, hide, give the focus back to the parent, tell the
    // interface and stop the buff timer. AL=1.
    virtual char CloseWindow();

public:
    // 0x698A60
    CIFTargetWindow();

    // 0x698C70: factory create entry of the runtime-class record: MemCacheAlloc(0x38C) + ctor; NULL
    // when the allocation fails.
    static CIFTargetWindow* CreateObject();
    // 0x698A10: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFTargetWindow* pObject);

    // 0x699540 (CGInterface::OnTargetChanged, CloseWindow): show the object dwTargetId on its page,
    // centre the window at the top of the screen and fill the buff viewer under it (characters only).
    // dwTargetId 0 / an unknown object: only the pages are hidden.
    void SetTarget(DWORD dwTargetId);
    // 0x699480 (SetTarget): the buff viewer from scratch: the skill effects *pEffects and the abnormal
    // states of dwStateMask (levels from pOwner), arranged eight per row.
    void SetTargetStatusIcons(const EffectVector* pEffects, DWORD dwStateMask, CICharactor* pOwner);

    // --- message-map handlers ---
    // 0x698BE0: CloseWindow (slot 43).
    char OnClose();

public:
    DWORD                               m_dwRefObjId;           // +0x36C the target's ref object id (SetTarget)
    DWORD                               m_dwTargetId;           // +0x370 the target's GID
    CIFTargetWindowCommonEnemy*         m_pCommonEnemyPage;     // +0x374 control 4
    CIFTargetWindowPlayer*              m_pPlayerPage;          // +0x378 control 0
    CIFTargetWindowJobPlayer*           m_pJobPlayerPage;       // +0x37C control 1
    CIFTargetWindowSpecialMob*          m_pSpecialMobPage;      // +0x380 control 2
    CIFTargetWindowFortressStructure*   m_pFortressPage;        // +0x384 control 8
    CIFBuffViewer*                      m_pBuffViewer;          // +0x388 control 100

private:
    CIFTargetWindow(const CIFTargetWindow&);            // not defined
    CIFTargetWindow& operator=(const CIFTargetWindow&); // not defined
};

C_ASSERT(sizeof(CIFTargetWindow) == 0x38C);
C_ASSERT(offsetof(CIFTargetWindow, m_dwRefObjId)      == 0x36C);
C_ASSERT(offsetof(CIFTargetWindow, m_dwTargetId)      == 0x370);
C_ASSERT(offsetof(CIFTargetWindow, m_pCommonEnemyPage) == 0x374);
C_ASSERT(offsetof(CIFTargetWindow, m_pPlayerPage)     == 0x378);
C_ASSERT(offsetof(CIFTargetWindow, m_pJobPlayerPage)  == 0x37C);
C_ASSERT(offsetof(CIFTargetWindow, m_pSpecialMobPage) == 0x380);
C_ASSERT(offsetof(CIFTargetWindow, m_pFortressPage)   == 0x384);
C_ASSERT(offsetof(CIFTargetWindow, m_pBuffViewer)     == 0x388);

// 0x00EEA57C: the CIFTargetWindow runtime-class record (defined in CIFTargetWindow.cpp).
extern SGWndRuntimeClass g_CIFTargetWindowRuntimeClass;
