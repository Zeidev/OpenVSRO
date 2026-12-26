#pragma once

#include <stddef.h>           // offsetof
#include "CIFFrame.h"

struct SGWndRuntimeClass;
class CIFScrollManager;
class CIFGameOptionSlot;

// CIFOption_Game (RTTI .?AVCIFOption_Game@@, IFOption_Game.cpp): the game page of the option window
// (CIFOption, resinfo\ifoption_game.txt): two scroll lists of switches (CIFGameOptionSlot, two columns
// each): the view list (1: the name / mark / status-bar switches, 11 rows) and the game list (2: the
// guide, refusals, window mode, blinds and warnings, 16 rows). ApplySettings writes the switches into
// the game's options. sizeof 0x7C0 (the factory CreateObject 0x6F0550 allocates 1984 bytes). Runtime-
// class record 0xEEB098 (registered at 0xD6E000, deleter 0x6EFD30), base CIFFrame.
//
// Primary vtable 0xDABB7C (CIFFrame's 50 slots); overrides:
//   0 0x6EFD90 GetClassMetadataAddress   1 0x6F0540 GetClassMetadataValue   2 0x6F05C0 ~CIFOption_Game
//   3 0x6EFD50 GetSharedDispatchMetadata 10 0x6F0890 OnCreate
// Secondary (CTextBoard): only slot 0 0x6F0530 (dtor thunk).
// Message map 0xDABB24 (entries 0xEBA4B0.., filled by the dynamic initializer 0xD6E030): WM_KEYUP
// OnKeyUp (0x6F04E0).
class CIFOption_Game : public CIFFrame
{
public:
    enum
    {
        CONTROL_VIEW_LIST       = 1,
        CONTROL_GAME_LIST       = 2,
        CONTROL_SLOT_FIRST      = 200,  // both lists number their rows from 200
    };
    enum
    {
        VIEW_SLOT_COUNT         = 11,
        GAME_SLOT_COUNT         = 16,
    };
    // The rows of the view list (m_ppViewSlots).
    enum
    {
        VIEW_OWN_NAME = 0, VIEW_PLAYER_NAMES, VIEW_MONSTER_NAMES, VIEW_NPC_NAMES, VIEW_GUILD_NAMES,
        VIEW_BEGINNER_MARK, VIEW_SIEGE_ICONS, VIEW_OWN_BARS, VIEW_COS_BARS, VIEW_PARTY_BARS, VIEW_TARGET_BARS,
    };
    // The rows of the game list (m_ppGameSlots; 13 .. 15 are made but not used).
    enum
    {
        GAME_GUIDE = 0, GAME_PARTY_INVITE, GAME_EXCHANGE_REQUEST, GAME_WHISPER, GAME_SYSTEM_MESSAGES,
        GAME_QUICK_PARTY_BUFFS, GAME_WINDOW_MODE, GAME_INTRO_BLIND, GAME_HIDE_PICK_PETS, GAME_CAUTION_HP,
        GAME_CAUTION_MP, GAME_CAUTION_SOUND, GAME_QUICK_PARTY_GUIDE,
    };

    // --- CIFFrame slot overrides ---
    // slot 0 (0x6EFD90): the CIFOption_Game runtime-class record (0xEEB098).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6F0540): the record's +0x0C dword (0xEEB0A4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6EFDA0 (scalar deleting 0x6F05C0 frees through MemCacheFree).
    virtual ~CIFOption_Game();
    // slot 3 (0x6EFD50): the message map 0xDABB24.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x6F0890): CIFFrame's, the layout, both lists and their rows, then ResetDefaults. AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x6EFD60
    CIFOption_Game();

    // 0x6F0550: factory create entry of the runtime-class record: MemCacheAlloc(0x7C0) + ctor; NULL
    // when the allocation fails.
    static CIFOption_Game* CreateObject();
    // 0x6EFD30: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFOption_Game* pObject);

    // 0x6EFE00 (CIFGameOptionSlot 0x6ECCB0 / 0x6ECD00): the sound warning is enabled while the HP or
    // the MP warning is on.
    void UpdateDependentOptions();
    // 0x6EFE60 (CIFOption 0x6EE330; also through the jump 0x6F04D0; IDA has no function there): the
    // switches from g_Game.m_gameOptions (the beginner mark from the local player's name flag).
    void LoadSettings();
    // 0x6F0210 (CIFOption 0x6EEDC0): the switches into g_Game.m_gameOptions; the quick party window
    // is refreshed and a changed window mode applied.
    void ApplySettings();
    // 0x6F05E0 (also OnCreate): every switch to its default (the beginner mark only up to level 19).
    void ResetDefaults();

    // --- message-map handlers ---
    // 0x6F04E0 (WM_KEYUP): Esc closes the option window (the parent, when it is a CIFOption). 1 for
    // Esc, else 0.
    int  OnKeyUp(int nKey, int nParam2, int nParam3);

public:
    CIFScrollManager*       m_pViewList;        // +0x7B0 control 1
    CIFScrollManager*       m_pGameList;        // +0x7B4 control 2
    CIFGameOptionSlot**     m_ppViewSlots;      // +0x7B8 operator new array of VIEW_SLOT_COUNT
    CIFGameOptionSlot**     m_ppGameSlots;      // +0x7BC operator new array of GAME_SLOT_COUNT

private:
    CIFOption_Game(const CIFOption_Game&);            // not defined
    CIFOption_Game& operator=(const CIFOption_Game&); // not defined
};

C_ASSERT(sizeof(CIFOption_Game) == 0x7C0);
C_ASSERT(offsetof(CIFOption_Game, m_pViewList)   == 0x7B0);
C_ASSERT(offsetof(CIFOption_Game, m_ppViewSlots) == 0x7B8);
C_ASSERT(offsetof(CIFOption_Game, m_ppGameSlots) == 0x7BC);

// 0x00EEB098: the CIFOption_Game runtime-class record (defined in CIFOption_Game.cpp).
extern SGWndRuntimeClass g_CIFOption_GameRuntimeClass;
