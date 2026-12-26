#pragma once

#include <stddef.h>           // offsetof
#include "CIFWnd.h"
#include "BSLib/PoolStl.h"    // LWString

struct SGWndRuntimeClass;
class CIFSlotWithHelp;
class CIFDecoratedStatic;
class CSOItem;

// CIFAlchemyReinforce (RTTI .?AVCIFAlchemyReinforce@@): the strengthening pane of the alchemy window
// (layout resinfo\ifnewalchemyreinforce.txt). Slot 0 (control 38) holds the equipment piece, slot 1
// (39) the elixir or the attribute / magic stone, slot 2 (40) the lucky powder of an elixir, slots 3
// and 4 (41, 42) stay closed. The start button (message map) checks the slots, plays the "prepare"
// effect (control 50) and, when it has run (timer 11), sends the request with the inventory slots of
// the loaded items: the elixir request (s_byReinforceKind 0) or the attribute (1) / magic (2) stone
// one. sizeof 0x388 (the factory CreateObject 0x7276B0 allocates 904 bytes). Runtime-class record
// 0xEEB654 (registered at 0xD6F8F0, deleter 0x727540), base CIFWnd.
//
// Primary vtable 0xDB2F3C (CIFWnd's 49 slots); overrides:
//   0 0x7275C0 GetClassMetadataAddress   1 0x7276A0 GetClassMetadataValue   2 0x727720 ~CIFAlchemyReinforce
//   3 0x727560 GetSharedDispatchMetadata 5 0x72FE30 OnTimer   10 0x7279B0 OnCreate   23 0x727CE0 SetVisible
//   28 0x72E5C0 DefaultReject (an item dropped on the pane)
// Secondary (CTextBoard) 0xDB2EF4. Message map 0xDB2EE4 (entries 0xEBC460, filled by 0xD6F900): one
// button, BeginMagicStoneReinforcement 0x72DE50.
// Not ported (no caller in the binary): 0x727D00 (reset by slot) and its ResetMaterialSlots 0x727BD0.
class CIFAlchemyReinforce : public CIFWnd
{
public:
    enum
    {
        SLOT_COUNT          = 5,
        SLOT_TARGET         = 0,        // the equipment piece
        SLOT_INGREDIENT     = 1,        // the elixir / the stone
        SLOT_POWDER         = 2,        // the lucky powder (elixirs only)
        CONTROL_FIRST_SLOT  = 38,       // slots 38 .. 42
        CONTROL_EFFECT      = 50,       // CIFDecoratedStatic
        CONTROL_BUTTON_30   = 30,
    };

    // Timers.
    enum
    {
        TIMER_EFFECT        = 10,       // the effect picture's frames (the result shown)
        TIMER_REQUEST       = 11,       // the "prepare" effect; at its end the request goes out
    };

    // s_byReinforceKind: the request the loaded ingredient selects.
    enum
    {
        REINFORCE_ELIXIR          = 0,
        REINFORCE_ATTRIBUTE_STONE = 1,
        REINFORCE_MAGIC_STONE     = 2,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x7275C0): the CIFAlchemyReinforce runtime-class record (0xEEB654).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7276A0): the record's +0x0C dword (0xEEB660, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7275D0 (scalar deleting 0x727720 frees through MemCacheFree).
    virtual ~CIFAlchemyReinforce();
    // slot 3 (0x727560): the message map 0xDB2EE4.
    virtual void* GetSharedDispatchMetadata();
    // slot 5 (0x72FE30): TIMER_*.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x7279B0): the layout, the five slots (kind 112), the effect picture.
    virtual char OnCreate(int nParam);
    // slot 23 (0x727CE0): shown: the slots emptied.
    virtual int SetVisible(unsigned char bVisible);
    // slot 28 (0x72E5C0): an inventory item dropped on the pane goes into the slot its kind selects;
    // other slots are given back.
    virtual char DefaultReject(CGWnd* pSource, INT_PTR arg2, int nDepth);

public:
    // 0x727570
    CIFAlchemyReinforce();

    // 0x7276B0: factory create entry of the runtime-class record: MemCacheAlloc(0x388) + ctor; NULL
    // when the allocation fails.
    static CIFAlchemyReinforce* CreateObject();
    // 0x727540: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFAlchemyReinforce* pObject);

    // 0x727610: no request running any more.
    void ResetPending();
    // 0x727650: the slots usable again, the timer nTimerId stopped.
    void UnlockSlots(DWORD nTimerId);
    // 0x727900 (CIFAlchemy, the pane hidden or switched): stop the running request; bNotify also
    // tells the player when one was still waiting for its answer.
    void CancelReinforcement(bool bNotify);
    // 0x727B50: every slot emptied, slots 1 .. 4 closed.
    void ResetSlots();
    // 0x72DCB0: a magic stone (3/3/11/7, 3/3/11/1) may go onto the equipment piece: it has a free
    // magic option place or already carries the stone's option.
    BOOL CanApplyMagicStone();
    // 0x72DE50 (message map, the start button): check the slots, then run the "prepare" effect.
    void BeginMagicStoneReinforcement();
    // 0x72E3F0: the equipment piece and the stone's option kept for the result message.
    void SnapshotTargetItem();
    // 0x72E4D0: the reinforcement request with the inventory slots of the loaded items.
    void SendReinforcementRequest();

private:
    // (inlined in DefaultReject) the dropped inventory slot pSource shown in the pane slot pTarget.
    void MoveIntoSlot(CIFSlotWithHelp* pTarget, CIFSlotWithHelp* pSource);
    // (inlined in DefaultReject) the lucky powder slot emptied and closed.
    void CloseSlot(CIFSlotWithHelp* pSlot);

public:
    BYTE                    m_by36C;                // +0x36C
    BYTE                    m_abyPad36D[3];         // +0x36D
    DWORD                   m_dwSnapshotDurability; // +0x370 the equipment piece before the request
    DWORD                   m_dwSnapshotOptLevel;   // +0x374
    BYTE                    m_bTimerRunning;        // +0x378 TIMER_REQUEST runs
    BYTE                    m_bProcessing;          // +0x379 a request runs (drops refused)
    BYTE                    m_bResultReceived;      // +0x37A the answer arrived
    BYTE                    m_byPad37B;             // +0x37B
    CIFDecoratedStatic*     m_pEffect;              // +0x37C control 50
    CIFSlotWithHelp**       m_ppSlots;              // +0x380 the five slots (operator new 0x14)
    CIFWnd*                 m_pButton30;            // +0x384 control 30

    // 0x00EEB650: the request the loaded ingredient selects (REINFORCE_*).
    static BYTE             s_byReinforceKind;
    // 0x00EEB678: the equipment piece as it was when the request went out (static ctor 0xD6F950).
    static CSOItem          s_TargetSnapshot;
    // 0x00EBC42C: the option name (param 1) of the stone of the request.
    static LWString         s_strStoneOptionName;

private:
    CIFAlchemyReinforce(const CIFAlchemyReinforce&);            // not defined
    CIFAlchemyReinforce& operator=(const CIFAlchemyReinforce&); // not defined
};

C_ASSERT(offsetof(CIFAlchemyReinforce, m_by36C)               == 0x36C);
C_ASSERT(offsetof(CIFAlchemyReinforce, m_dwSnapshotDurability) == 0x370);
C_ASSERT(offsetof(CIFAlchemyReinforce, m_bTimerRunning)       == 0x378);
C_ASSERT(offsetof(CIFAlchemyReinforce, m_bProcessing)         == 0x379);
C_ASSERT(offsetof(CIFAlchemyReinforce, m_bResultReceived)     == 0x37A);
C_ASSERT(offsetof(CIFAlchemyReinforce, m_pEffect)             == 0x37C);
C_ASSERT(offsetof(CIFAlchemyReinforce, m_ppSlots)             == 0x380);
C_ASSERT(offsetof(CIFAlchemyReinforce, m_pButton30)           == 0x384);
C_ASSERT(sizeof(CIFAlchemyReinforce) == 0x388);

// 0x00EEB654: the CIFAlchemyReinforce runtime-class record (defined in CIFAlchemyReinforce.cpp).
extern SGWndRuntimeClass g_CIFAlchemyReinforceRuntimeClass;
