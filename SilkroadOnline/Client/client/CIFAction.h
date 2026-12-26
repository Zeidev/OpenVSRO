#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LMap, LWString
#include "CIFWnd.h"

struct SGWndRuntimeClass;
class CIFSlotWithHelp;

// CIFAction (RTTI .?AVCIFAction@@; IFAction.cpp): the action panel of the main popup (control 74,
// CIFMainPopup::GetActionWnd; layout resinfo\ifaction.txt). Four slot groups (tabs 1..4: controls
// 100.., 200.., 300.., 400..) hold the actions of actionwnddata.txt by the record's tab and index;
// m_mapCommandID_WndPtr finds the slot of an action id. The action cool-down counts down once a second
// (timer 10). sizeof 0x398 (the factory CreateObject 0x6A5060 allocates 920 bytes). Runtime-class
// record 0xEEA71C (registered at 0xD6C480, deleter 0x6A29C0), base CIFWnd.
//
// Primary vtable 0xDA6AD4 (CIFWnd's 49 slots); overrides:
//   0 0x6A4F60 GetClassMetadataAddress   1 0x6A4F80 GetClassMetadataValue   2 0x6A5040 ~CIFAction
//   5 0x6A2BA0 OnTimer                  10 0x6A4870 OnCreate
class CIFAction : public CIFWnd
{
public:
    enum
    {
        SLOT_TAB_COUNT          = 4,
        TIMER_COOLDOWN          = 10,
        COOLDOWN_TICK_MS        = 1000,
    };
    // Action ids (actionwnddata.txt) with their own icon or caption.
    enum
    {
        ACTION_SIT_STAND        = 1000,     // sit / stand toggle
        ACTION_RUN_WALK         = 1001,     // run / walk toggle
        ACTION_PICKUP           = 1008,
        ACTION_TRAINING_CAMP    = 1014,
        ACTION_NO_TOOLTIP       = 1015,     // its slot shows no tooltip
        ACTION_PARTY_MATCH      = 1016,
        ACTION_FREE_PVP         = 1017,     // free PvP on / off
    };
    // SetActionIcon events.
    enum
    {
        ICON_SIT                = 0,
        ICON_RUN                = 2,
        ICON_WALK               = 3,
        ICON_STAND              = 4,
        ICON_FREE_PVP_ON        = 84,
        ICON_FREE_PVP_OFF       = 85,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x6A4F60): the CIFAction runtime-class record (0xEEA71C).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6A4F80): the record's +0x0C dword (0xEEA728, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6A4E30 (scalar deleting 0x6A5040 frees through MemCacheFree).
    virtual ~CIFAction();
    // slot 5 (0x6A2BA0): timer 10 counts the cool-down down; at 0 the timer stops.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x6A4870): the layout, the four slot groups and the action slots. AL=1. (No
    // CIFWnd::OnCreate call.)
    virtual char OnCreate(int nParam);

public:
    // 0x6A4F90
    CIFAction();

    // 0x6A5060: factory create entry of the runtime-class record: MemCacheAlloc(0x398) + ctor; NULL
    // when the allocation fails.
    static CIFAction* CreateObject();
    // 0x6A29C0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFAction* pObject);

    // 0x6A29E0: the slot of action dwActionId (group 1, 2, 3, then 4); NULL when none.
    CIFSlotWithHelp* FindActionSlot(DWORD dwActionId);
    // 0x6A2B40: the cool-down nSeconds, counted down by timer 10.
    void  StartCooldown(int nSeconds);
    // 0x6A2B60 (inlined): the cool-down seconds left.
    int   GetCooldown() const { return m_nCooldown; }
    // 0x6A2B70: the cool-down left as a fraction of 600 seconds; 0 when none.
    float GetCooldownRatio();
    // 0x6A3FB0: the icon and tooltip of the sit / run / walk / stand / free-PvP toggle (ICON_*).
    void  SetActionIcon(int nIcon);
    // 0x6A4320: the tooltips naming the bound key of the sit, pick-up, training-camp and party-match
    // actions.
    void  RefreshActionCaptions();
    // 0x6A4760: the tooltip of the slot of action dwActionId; an empty text when none.
    const LWString* GetActionTooltip(DWORD dwActionId);

private:
    typedef LMap<DWORD, CIFSlotWithHelp*>::Type CommandSlotMap;

    // The icon and tooltip of the slot of dwActionId (SetActionIcon).
    void  ShowActionIcon(DWORD dwActionId, const char* pszIcon, const wchar_t* pszTooltipKey);
    // The tooltip pszFormatKey with the caption of the bound key dwVirtualKey (RefreshActionCaptions).
    static void ShowKeyTooltip(CIFSlotWithHelp* pSlot, const wchar_t* pszFormatKey, DWORD dwVirtualKey);

public:
    CommandSlotMap      m_mapCommandID_WndPtr;              // +0x36C action id -> its slot
    CIFSlotWithHelp**   m_appSlotTabs[SLOT_TAB_COUNT];      // +0x378 groups 1..4 (18, 8, 8, 18 slots)
    DWORD               m_dw388;                            // +0x388 (ctor 0; not read here)
    DWORD               m_dw38C;                            // +0x38C (not written by the ctor)
    int                 m_nCooldown;                        // +0x390 seconds left (timer 10)
    DWORD               m_dw394;                            // +0x394 (ctor 0; not read here)

private:
    CIFAction(const CIFAction&);            // not defined
    CIFAction& operator=(const CIFAction&); // not defined
};

C_ASSERT(sizeof(CIFAction) == 0x398);
C_ASSERT(offsetof(CIFAction, m_mapCommandID_WndPtr) == 0x36C);
C_ASSERT(offsetof(CIFAction, m_appSlotTabs)         == 0x378);
C_ASSERT(offsetof(CIFAction, m_dw388)               == 0x388);
C_ASSERT(offsetof(CIFAction, m_nCooldown)           == 0x390);
C_ASSERT(offsetof(CIFAction, m_dw394)               == 0x394);

// 0x00EEA71C: the CIFAction runtime-class record (defined in CIFAction.cpp).
extern SGWndRuntimeClass g_CIFActionRuntimeClass;
