#pragma once

#include <stddef.h>           // offsetof
#include <d3d9.h>             // IDirect3DTexture9
#include "CIFWnd.h"
#include "BSLib/PoolStl.h"    // LVector

class CIFStatic;

// CIFEvent2006WorldCup (RTTI .?AVCIFEvent2006WorldCup@@): the 2006 World Cup event board: five letter
// icons G, O, A, L, E (controls 10 .. 14, stacked vertically, hidden until the letter is collected).
// With all five shown the event is complete: the completion sound plays and an animated sparkle (11
// frames of 33 pixels in e060607_worldcup_effect.ddj, 150 ms each) loops over the window. sizeof 0x388
// (registration call 0xD73AC0, factory 0x7F7DD0, deleter 0x7F6C00). Runtime-class record 0xEEC888, base
// CIFWnd.
//
// Primary vtable 0xDCED74 (CIFWnd's 49 slots); overrides:
//   0 0x7F76E0 GetClassMetadataAddress   1 0x7F7700 GetClassMetadataValue   2 0x7F7890 ~CIFEvent2006WorldCup
//   5 0x7F6C20 OnTimer   10 0x7F7E40 OnCreate   13 0x7F8370 DispatchEnabledPhases   43 0x7F6C50 CloseWindow
// Secondary (CTextBoard) 0xDCED2C: only the dtor thunk.
class CIFEvent2006WorldCup : public CIFWnd
{
public:
    typedef LVector<CIFStatic*>::Type LetterVector;

    enum
    {
        LETTER_COUNT         = 5,
        CONTROL_LETTER_FIRST = 10,
        TIMER_EFFECT         = 1,     // the sparkle's frames (150 ms)
        EFFECT_FRAMES        = 11,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x7F76E0): the CIFEvent2006WorldCup runtime-class record (0xEEC888).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7F7700): the record's +0x0C dword (0xEEC894, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7F75E0 (scalar deleting 0x7F7890 frees through MemCacheFree); the
    // sparkle picture is released.
    virtual ~CIFEvent2006WorldCup();
    // slot 5 (0x7F6C20): TIMER_EFFECT: the sparkle's previous frame (wrapping to the last).
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x7F7E40): the five hidden letter icons and the sparkle picture. AL=1.
    virtual char OnCreate(int nParam);
    // slot 13 (0x7F8370): CIFWnd's draw, then the sparkle.
    virtual int DispatchEnabledPhases();
    // slot 43 (0x7F6C50): the board is not closed. AL=1.
    virtual char CloseWindow();

public:
    // 0x7F7A90
    CIFEvent2006WorldCup();

    // 0x7F7DD0: factory create entry of the runtime-class record: MemCacheAlloc(0x388) + ctor; NULL
    // when the allocation fails.
    static CIFEvent2006WorldCup* CreateObject();
    // 0x7F6C00: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFEvent2006WorldCup* pObject);

    // 0x7F7B10: every letter icon hidden.
    void HideLetterIcons();
    // 0x7F7B70: the completion state; completed: the letters hide, the sparkle starts and the
    // completion sound plays at the player.
    void SetCompleted(BYTE bCompleted);
    // 0x7F80D0: letter nLetter (0 .. 4) shown; the fifth one completes the event.
    void CollectLetter(int nLetter);
    // 0x7F81F0: the sparkle's current frame over the window quad.
    void RenderCompletionEffect();

public:
    LetterVector        m_vecLetters;       // +0x36C the five letter icons
    BYTE                m_bCompleted;       // +0x37C (ctor 0)
    BYTE                m_pad37D[3];        // +0x37D
    int                 m_nEffectFrame;     // +0x380 counts down from EFFECT_FRAMES (0: not drawn)
    IDirect3DTexture9*  m_pEffectTexture;   // +0x384 e060607_worldcup_effect.ddj

private:
    CIFEvent2006WorldCup(const CIFEvent2006WorldCup&);            // not defined
    CIFEvent2006WorldCup& operator=(const CIFEvent2006WorldCup&); // not defined
};

C_ASSERT(sizeof(CIFEvent2006WorldCup) == 0x388);
C_ASSERT(offsetof(CIFEvent2006WorldCup, m_vecLetters) == 0x36C);
C_ASSERT(offsetof(CIFEvent2006WorldCup, m_bCompleted) == 0x37C);
C_ASSERT(offsetof(CIFEvent2006WorldCup, m_nEffectFrame) == 0x380);
C_ASSERT(offsetof(CIFEvent2006WorldCup, m_pEffectTexture) == 0x384);

// 0x00EEC888: the CIFEvent2006WorldCup runtime-class record (defined in CIFEvent2006WorldCup.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFEvent2006WorldCupRuntimeClass;
