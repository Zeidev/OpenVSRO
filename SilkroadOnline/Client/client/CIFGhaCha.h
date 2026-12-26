#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LVector
#include "CIFMainFrame.h"
#include "SGhachaItemEntry.h"
#include "TypeID.h"           // STypeID

struct SGWndRuntimeClass;
struct SItemRecord;
class CIFSlotWithHelp;
class CIFSelectableArea;
class CIFSpinButtonCtrl;
class CIFDecoratedStatic;
class CIFButton;
class CIFStatic;
class CSOItem;

// CIFGhaCha (RTTI .?AVCIFGhaCha@@, IFGhaCha.cpp): the gacha (lucky draw) window of a gacha NPC
// (CGInterface window 140, layout resinfo\ifghacha.txt). The left half lists the NPC's rewards of the
// chosen category, twelve per page (reward slots 100..111, page control 700); the right half mirrors
// the inventory, 32 slots per page (slots 200.., tabs 500..). The player picks a reward, drops a gacha
// coin (expendable 3/3/14/1) on the coin slot (112) and presses play (10): two roll pictures spin and
// after four seconds the draw request 0x7118 goes to the server; ShowDrawResult shows the outcome.
// While a draw runs (s_bDrawing) the window cannot be closed and takes no clicks or drops. The
// category picker (CIFGhachaSelectWnd, control 600 of the "GhachaSelect" section) sets the filter
// through SetCategoryFilter and then calls InitializeControls. sizeof 0x920 (the factory CreateObject
// 0x7485C0 allocates 2336 bytes). Runtime-class record 0xEEB9B0 (registered at 0xD70060, deleter
// 0x7455C0), base CIFMainFrame.
//
// Primary vtable 0xDB484C (CIFMainFrame's 50 slots); overrides:
//   0 0x7464A0 GetClassMetadataAddress   1 0x7464C0 GetClassMetadataValue   2 0x7464D0 ~CIFGhaCha
//   3 0x7455E0 GetSharedDispatchMetadata 4 0x745950 ReturnMinusOneForArgument (tab ids)
//   5 0x746C70 OnTimer                  10 0x746BE0 OnCreate               28 0x749A30 DefaultReject
//  43 0x7481F0 CloseWindow
// Secondary (CTextBoard): only slot 0 0x7464B0 (dtor thunk).
// Message map 0xDB47A8 (entries filled by the dynamic initializer 0xD70090): click on 500.. (the
// inventory tabs) OnInventoryTabClicked 0x747E30, click on 10 OnPlayClicked 0x7459B0, message 200
// (slot selected) OnRewardSlotSelected 0x747DD0, click on 700 (page) OnRewardPageChanged 0x749000.
class CIFGhaCha : public CIFMainFrame
{
public:
    enum
    {
        CONTROL_PLAY_BUTTON     = 10,
        CONTROL_ROLL_LEFT       = 20,
        CONTROL_ROLL_RIGHT      = 21,
        CONTROL_ROLL_FRAME      = 33,
        CONTROL_STATUS_TEXT     = 36,
        CONTROL_GOLD_TEXT       = 40,
        CONTROL_EFFECT_IMAGE    = 50,
        CONTROL_RESULT_ANIM     = 51,
        CONTROL_REWARD_SLOT     = 100,      // 100 .. 111
        CONTROL_COIN_SLOT       = 112,
        CONTROL_INVENTORY_SLOT  = 200,      // 200 .. (one per inventory slot)
        CONTROL_INVENTORY_TAB   = 500,      // 500 .. (one per inventory tab)
        CONTROL_SELECT_WINDOW   = 600,      // the CIFGhachaSelectWnd of the "GhachaSelect" section
        CONTROL_REWARD_PAGE     = 700,

        REWARD_SLOT_COUNT       = 12,
        INVENTORY_SLOTS_PER_PAGE = 32,
        INVENTORY_SLOTS_PER_ROW = 4,

        SLOT_KIND_GHACHA        = 140,      // CIFSlotWithHelp::SetSlotKind of the window's slots
        SLOT_SUBKIND_INVENTORY  = 70,
    };

    // The play button state (m_byPlayState).
    enum
    {
        PLAY_NO_REWARD          = 0,        // no reward chosen
        PLAY_NEED_COIN          = 1,        // a reward chosen, no coin on the coin slot
        PLAY_READY              = 2,        // a coin on the coin slot: play is enabled
    };

    // The timers (CObjChild::AddTimer ids).
    enum
    {
        TIMER_ROLL              = 1,        // 100 ms: the roll pictures spin
        TIMER_DRAW              = 2,        // 4000 ms: the rolls stop, the draw request goes out
        TIMER_EFFECT            = 3,        // 100 ms: the effect picture frames
        TIMER_RESULT            = 4,        // 100 ms: the success animation
    };

    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x7464A0): the CIFGhaCha runtime-class record (0xEEB9B0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7464C0): the record's +0x0C dword (0xEEB9BC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x746350 (scalar deleting 0x7464D0 frees through MemCacheFree).
    virtual ~CIFGhaCha();
    // slot 3 (0x7455E0): the message map 0xDB47A8.
    virtual void* GetSharedDispatchMetadata();
    // slot 4 (0x745950): the inventory tab ids 500.. share the message-map id 500; others -1.
    virtual int ReturnMinusOneForArgument(void* pId);
    // slot 5 (0x746C70): the roll, draw, effect and result timers (TIMER_*).
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x746BE0): CIFMainFrame's, the layout's "Create" and "Inventory" sections, then the
    // category picker. AL=1.
    virtual char OnCreate(int nParam);
    // slot 28 (0x749A30): an inventory slot (pSource) dropped on the window: a gacha coin goes to the
    // coin slot. 1.
    virtual char DefaultReject(CGWnd* pSource, INT_PTR arg2, int nDepth);
    // slot 43 (0x7481F0): not while drawing (0); leaves the NPC (CGInterface::SendNpcCloseRequest,
    // when the NPC state 17 is set) and closes the window. 1.
    virtual char CloseWindow();

public:
    // 0x748100
    CIFGhaCha();

    // 0x7485C0: factory create entry of the runtime-class record: MemCacheAlloc(0x920) + ctor; NULL
    // when the allocation fails.
    static CIFGhaCha* CreateObject();
    // 0x7455C0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFGhaCha* pObject);

    // 0x745630 (0x680FA0): a draw runs (between the play click and the result).
    static BYTE IsDrawing()                   { return s_bDrawing; }

    // 0x745640 (CIFGhachaSelectWnd 0x74A2B0): the reward category: the type of the rewards and their
    // degree (0: any degree).
    WORD SetCategoryFilter(WORD wTypeBits, BYTE byDegree);
    // 0x749560 (CIFGhachaSelectWnd 0x74A2B0): the controls of the chosen category: the reward list
    // and slots, the coin slot, the texts, the inventory tabs and slots, the animations.
    void InitializeControls();
    // 0x747890 (packet 0x88BF30): the inventory slot nSlot flashes.
    void FlashInventorySlot(int nSlot);
    // 0x749030 (CIFInventory, InitializeControls): the inventory slot nSlot mirrors the inventory
    // (an empty slot shows nothing; a changed coin leaves the coin slot); then the gold.
    void RefreshInventorySlot(int nSlot);
    // 0x748270 (packet 0x88D690): the draw outcome byResult (1: won) in the status text, the coin
    // slot shows the inventory item again; the draw ends.
    void ShowDrawResult(BYTE byResult);

    // --- message-map handlers ---
    // 0x747E30: an inventory tab clicked: its page.
    void OnInventoryTabClicked();
    // 0x7459B0: play: with a coin and a chosen reward the rolls start (timers 1 .. 3); a coin slot
    // without a coin is emptied.
    void OnPlayClicked();
    // 0x747DD0: a reward slot (pSlot, 100..111, with an item) selected: it glows and becomes the
    // chosen reward. 1; 0 while drawing or for other slots.
    int  OnRewardSlotSelected(CIFSlotWithHelp* pSlot, int nParam);
    // 0x749000: the reward page changed: the selection is cleared and the page refilled.
    void OnRewardPageChanged();

private:
    // 0x7455F0 (free __stdcall): pRecord has the type of the filter (TypeID1 .. TypeID4; the bionic
    // and cash bits are ignored).
    static bool MatchesTypeFilter(const STypeID* pFilter, const SItemRecord* pRecord);
    // 0x7464F0: the twelve reward slots reset (kind 140, empty, no effect) and their items deleted.
    void ResetRewardSlots();
    // 0x7465D0: show (bShow, once) / remove the category picker (section "GhachaSelect", window 600).
public:   // CIFGhachaSelectWnd closes the picker
    void ShowCategoryPicker(BYTE bShow);
private:
    // 0x7477C0: the chosen reward (the selected slot of the current page; its reward id kept); the
    // other reward slots lose their highlight. Whether a reward slot is selected.
    bool UpdateSelectedReward();
    // 0x7478C0: pSource may be dropped on pTarget: not one of the first 32 inventory slots dropped
    // elsewhere than on the coin slot, and there are rewards.
    bool CanDrop(CGWnd* pSource, CGWnd* pTarget);
    // 0x747940: the play state (PLAY_*), the status text and the play button.
    void UpdatePlayButton();
    // 0x747A40: inventory page byPage: its tab selected, its 32 slots shown, the others hidden.
    void SelectInventoryPage(BYTE byPage);
    // 0x748790: one tab per inventory tab (500.., "belonging" then "extension").
    void CreateInventoryTabs();
    // 0x748A30: the NPC's rewards of the category (m_vecRewards), the page count, the reward slots of
    // the current page; the NPC window is hidden.
    void RefreshRewardList();

public:
    DWORD                   m_dwSelectedRewardId;   // +0x7BC the chosen reward (SGhachaItemEntry::dwValue14)
    DWORD                   m_adwUnused7C0[36];     // +0x7C0 never touched by the class
    CIFSlotWithHelp*        m_apRewardSlots[REWARD_SLOT_COUNT]; // +0x850 controls 100 .. 111
    CIFSlotWithHelp*        m_pSelectedRewardSlot;  // +0x880
    CIFSlotWithHelp*        m_pCoinSlot;            // +0x884 control 112
    CSOItem*                m_apRewardItems[REWARD_SLOT_COUNT]; // +0x888 the items of the reward slots
    CIFButton*              m_pPlayButton;          // +0x8B8 control 10
    CIFWnd*                 m_pStatusText;          // +0x8BC control 36
    CIFWnd*                 m_pRollLeft;            // +0x8C0 control 20
    CIFWnd*                 m_pRollRight;           // +0x8C4 control 21
    CIFStatic*              m_pGoldText;            // +0x8C8 control 40
    CIFWnd*                 m_pEffectImage;         // +0x8CC control 50
    CIFDecoratedStatic*     m_pResultAnimation;     // +0x8D0 control 51
    CIFSpinButtonCtrl*      m_pRewardPage;          // +0x8D4 control 700
    BYTE                    m_byPlayState;          // +0x8D8 PLAY_*
    BYTE                    m_abyPad8D9[3];
    int                     m_nRollFrame;           // +0x8DC gacha_roll%04d (0 .. 20, step 2)
    int                     m_nEffectFrame;         // +0x8E0 ga_effect_%02d (ctor 1)
    BYTE                    m_bWon;                 // +0x8E4 the last draw won
    BYTE                    m_byInventoryPage;      // +0x8E5
    BYTE                    m_abyPad8E6[2];
    DWORD                   m_dwNpcRefObjId;        // +0x8E8 the gacha NPC (CIF_NPCWindow::GetNpcRefObjId)
    STypeID                 m_filterType;           // +0x8EC SetCategoryFilter
    BYTE                    m_byFilterDegree;       // +0x8EE 0: any degree
    BYTE                    m_byPad8EF;
    LVector<SGhachaItemEntry>::Type m_vecRewards;   // +0x8F0 the NPC's rewards of the category
    LVector<CIFSelectableArea*>::Type m_vecInventoryTabs;  // +0x900 controls 500..
    LVector<CIFSlotWithHelp*>::Type m_vecInventorySlots;   // +0x910 controls 200..

    // 0x00EEB9AC: a draw runs.
    static BYTE s_bDrawing;
    // 0x00EEB9D0: the ticks of the effect timer.
    static int  s_nEffectTicks;

private:
    CIFGhaCha(const CIFGhaCha&);            // not defined
    CIFGhaCha& operator=(const CIFGhaCha&); // not defined
};

C_ASSERT(sizeof(CIFGhaCha) == 0x920);
C_ASSERT(offsetof(CIFGhaCha, m_dwSelectedRewardId)  == 0x7BC);
C_ASSERT(offsetof(CIFGhaCha, m_apRewardSlots)       == 0x850);
C_ASSERT(offsetof(CIFGhaCha, m_pSelectedRewardSlot) == 0x880);
C_ASSERT(offsetof(CIFGhaCha, m_pCoinSlot)           == 0x884);
C_ASSERT(offsetof(CIFGhaCha, m_apRewardItems)       == 0x888);
C_ASSERT(offsetof(CIFGhaCha, m_pPlayButton)         == 0x8B8);
C_ASSERT(offsetof(CIFGhaCha, m_pGoldText)           == 0x8C8);
C_ASSERT(offsetof(CIFGhaCha, m_pRewardPage)         == 0x8D4);
C_ASSERT(offsetof(CIFGhaCha, m_byPlayState)         == 0x8D8);
C_ASSERT(offsetof(CIFGhaCha, m_nRollFrame)          == 0x8DC);
C_ASSERT(offsetof(CIFGhaCha, m_bWon)                == 0x8E4);
C_ASSERT(offsetof(CIFGhaCha, m_byInventoryPage)     == 0x8E5);
C_ASSERT(offsetof(CIFGhaCha, m_dwNpcRefObjId)       == 0x8E8);
C_ASSERT(offsetof(CIFGhaCha, m_filterType)          == 0x8EC);
C_ASSERT(offsetof(CIFGhaCha, m_byFilterDegree)      == 0x8EE);
C_ASSERT(offsetof(CIFGhaCha, m_vecRewards)          == 0x8F0);
C_ASSERT(offsetof(CIFGhaCha, m_vecInventoryTabs)    == 0x900);
C_ASSERT(offsetof(CIFGhaCha, m_vecInventorySlots)   == 0x910);

// 0x00EEB9B0: the CIFGhaCha runtime-class record (defined in CIFGhaCha.cpp).
extern SGWndRuntimeClass g_CIFGhaChaRuntimeClass;
