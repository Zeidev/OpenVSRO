#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LMap, LWString
#include "CNIFFrame.h"
#include "CSOItem.h"

struct SGWndRuntimeClass;
class CAlchemyMgr;
class CNIFAlchemySubWnd;
class CIFDecoratedStatic;
class CNIFButton;
class CNIFMiniConfirm;
class CIFSlotWithHelp;

// CNIFAlchemyWnd (RTTI .?AVCNIFAlchemyWnd@@, sriflib; source NIFEnchantWnd.cpp): the alchemy page of
// the enchant window (CNIFEnchantWnd control 5). Four tabs (controls 9, 10, 7, 8: disjointing,
// dismantling, manufacturing, strengthening) select one of the four managers (CAlchemyMgr*); the
// disjointing / dismantling managers work on the page of control 28 (CNIFAlchemySubWndType1), the
// manufacturing / strengthening ones on control 12 (CNIFAlchemySubWndType2). The action button
// (control 22) starts the operation (dismantling and the 3/3/10/4 strengthening ask first in the
// CNIFMiniConfirm box, NIF 172); the result packets drive the effect (timer 10) and the progress
// (timer 11). sizeof 0x7B8 (the factory CreateObject 0x59E720 allocates 1976 bytes). Runtime-class
// record 0xEE82F4 (registered at 0xD66F40, deleter 0x591350), base CNIFFrame.
//
// Primary vtable 0xD907D4 (CNIFFrame's layout); overrides:
//   0 0x59D320 GetClassMetadataAddress   1 0x59D340 GetClassMetadataValue
//   2 0x59E530 ~CNIFAlchemyWnd           3 0x591510 GetSharedDispatchMetadata
//   5 0x59DD40 OnTimer                  28 0x59DCA0 DefaultReject (an item dropped)
//  43 0x591540 CloseWindow
// Message map 0xD8ECE4 (entries stored by the dynamic initializer 0xD66F50): OnBindControls
// (0x59D3A0), the tabs (0x59D980, 0x59DA30, 0x59DAF0, 0x59DBB0), OnActionClicked (0x59F910),
// OnConfirmResult (0x59CA70).
class CNIFAlchemyWnd : public CNIFFrame
{
public:
    // The pages (manager keys, s_byActivePage).
    enum
    {
        PAGE_DISJOINTING   = 0,
        PAGE_DISMANTLING   = 1,
        PAGE_MANUFACTURING = 2,
        PAGE_STRENGTHENING = 3,
        PAGE_COUNT         = 4,
    };
    // m_byResultKind (OnAlchemyStart).
    enum
    {
        RESULT_STARTED = 1,
        RESULT_FAILED  = 2,
    };

    // --- CNIFFrame slot overrides ---
    // slot 0 (0x59D320): the CNIFAlchemyWnd runtime-class record (0xEE82F4).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x59D340): the record's +0x0C dword (0xEE8300, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x59D200 (scalar deleting 0x59E530 frees through MemCacheFree).
    virtual ~CNIFAlchemyWnd();
    // slot 3 (0x591510): the message map 0xD8ECE4.
    virtual void* GetSharedDispatchMetadata();
    // slot 5 (0x59DD40): timer 10 animates the effect (success / fail sequence), timer 11 advances
    // the active manager's progress and finishes the operation when it is complete.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 28 (0x59DCA0): an inventory item (slot kind 70) dropped on the page is loaded by the
    // active manager. 0 while busy or when the item was refused.
    virtual char DefaultReject(CGWnd* pSource, INT_PTR arg2, int nDepth);
    // slot 43 (0x591540): remove interface 5. 1.
    virtual char CloseWindow();

public:
    // 0x59E390: the four managers.
    CNIFAlchemyWnd();

    // 0x59E720: factory create entry of the runtime-class record: MemCacheAlloc(0x7B8) + ctor; NULL
    // when the allocation fails.
    static CNIFAlchemyWnd* CreateObject();
    // 0x591350: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFAlchemyWnd* pObject);

    // --- message-map handlers ---
    // 0x59D3A0: the pages, the action button, the managers' slots / gauges / labels, the tab
    // tooltips, the effect window (CIFDecoratedStatic 1004, 96 x 96), the confirmation box (NIF 172);
    // the active page shown and its tab selected. 1.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x59D980 / 0x59DA30 / 0x59DAF0 / 0x59DBB0: switch to the page (unless it is active).
    void OnDisjointingTab();
    void OnDismantlingTab();
    void OnManufacturingTab();
    void OnStrengtheningTab();
    // 0x59F910: the action button: while busy it cancels; idle (and no logout countdown, the player
    // alive) it starts the active page's operation (dismantling and a 3/3/10/4 strengthening ask
    // first).
    void OnActionClicked();
    // 0x59CA70: the confirmation box answered (nResult 1 ok): start or reset the dismantling /
    // strengthening. The box hides, the tabs are enabled again. 1.
    int  OnConfirmResult(DWORD wParam, int nResult);

    // --- members (the enchant window, the inventory and the result packets) ---
    // 0x591530 (inline): the server's answer arrived.
    BYTE SetResultReceived(BYTE bReceived) { m_bResultReceived = bReceived; return bReceived; }
    // 0x591550 (CNIFEnchantWnd::OnSocketTab): close the shown confirmation box.
    void CloseConfirmBox();
    // 0x591580: enable / disable the four tabs.
    void SetTabsEnabled(BYTE bEnabled);
    // 0x593350 (the reinforce result packet): the fail effect and sound.
    void PlayFailEffect();
    // 0x59C5B0 (CGInterface::ToggleEnchantWnd): the active manager's processing flag.
    BYTE IsActiveProcessing();
    // 0x59C5D0 (the reinforce result packets): the answer arrived; without a running progress the page
    // resets and the effect stops.
    void CancelAlchemyProgress();
    // 0x59C640 (the system / option windows, CGInterface): the active manager cancels on the server.
    void SendActiveCancelRequest();
    // 0x59C680 (the alchemy start packets 0x872810 / 0x872940): byKind RESULT_STARTED (the answer
    // nValue) or RESULT_FAILED: the prepare / fail effect over the active manager's slots and the
    // progress (timers 10 and 11).
    void OnAlchemyStart(BYTE byKind, int nValue);
    // 0x59C810: the help label shows the active manager's status text.
    void RefreshStatusText();
    // 0x59C8E0 (OnTimer, frame 8 of the strengthening fail effect): the ingredient and powder slots
    // empty; idle, the button disabled with its text.
    void ResetReinforcementResult();
    // 0x59D350 (0x872810): the answer arrived; without a running effect the page resets.
    void OnOperationResult();
    // 0x59D940 (the tabs, CNIFEnchantWnd::OnSocketTab): not busy; the active manager cancels on the
    // server unless it is processing.
    void CancelOperation();
    // 0x59DC70 (CNIFEnchantWnd::OnSocketTab): the active page resets.
    void ResetActiveSubwindow();
    // 0x59E130 (CIFSlotWithHelp::OnSlotAction, CIFInventory): the item of pSlot was taken off the page.
    void OnItemUpdated(CIFSlotWithHelp* pSlot);
    // 0x59EB20 (the reinforce result packets 0x8729E0 / 0x872CD0): the result byFlags
    // (CNIFEnchantWnd::RESULT_*, 0x80 an error) of the strengthening of the item in inventory slot
    // bySlot: effect, sound and the result lines; a broken item (0x40) is dropped on the page again.
    void OnAlchemyResult(BYTE bySlot, BYTE byFlags, int nPrevDurability, int nPrevOptLevel);

    // The active manager.
    CAlchemyMgr* GetActiveManager();

public:
    // 0x00EB1428: the active page (PAGE_*; 3 at start).
    static BYTE     s_byActivePage;
    // 0x00EE8318 / 0x00EB14D4: the strengthened item and its ingredient's first param when the
    // strengthening started (OnActionClicked).
    static CSOItem  s_reinforceItem;
    static LWString s_strReinforceParam;

private:
    // Switch to page byPage (the four tab handlers).
    void SelectPage(BYTE byPage);
    // Show the effect over the active manager's effect position and start timers 10 / 11
    // (inlined in OnAlchemyStart, OnActionClicked, OnConfirmResult).
    void StartEffect();
    // The confirmation box for page byMode with the item of pSlot, by the pane (OnActionClicked).
    void ShowConfirmBox(CIFSlotWithHelp* pSlot, BYTE byMode);

    enum
    {
        CONTROL_TYPE2_PAGE     = 12,
        CONTROL_TYPE1_PAGE     = 28,
        CONTROL_ACTION_BUTTON  = 22,
        CONTROL_TAB_DISJOINT   = 9,
        CONTROL_TAB_DISMANTLE  = 10,
        CONTROL_TAB_MANUFACTURE = 7,
        CONTROL_TAB_STRENGTHEN = 8,
        CONTROL_EFFECT         = 1004,
        NIF_CONFIRM_BOX        = 172,
    };
    enum
    {
        TIMER_EFFECT   = 10,
        TIMER_PROGRESS = 11,
        TIMER_TICK_MS  = 50,
    };

public:
    LMap<BYTE, CAlchemyMgr*>::Type  m_mapManagers;      // +0x78C the managers by page
    CNIFAlchemySubWnd*              m_pType2Page;       // +0x798 control 12 (manufacturing / strengthening)
    CNIFAlchemySubWnd*              m_pType1Page;       // +0x79C control 28 (disjointing / dismantling)
    CIFDecoratedStatic*             m_pEffect;          // +0x7A0 control 1004 (created)
    CNIFButton*                     m_pActionButton;    // +0x7A4 control 22
    CNIFMiniConfirm*                m_pConfirmBox;      // +0x7A8 NIF 172
    BYTE                            m_bBusy;            // +0x7AC an operation runs
    BYTE                            m_bResultReceived;  // +0x7AD the server's answer arrived
    BYTE                            m_bEffectPlaying;   // +0x7AE the effect / progress runs
    BYTE                            m_bFailEffect;      // +0x7AF the fail effect plays
    BYTE                            m_byResultKind;     // +0x7B0 RESULT_* of OnAlchemyStart
    BYTE                            m_abyPad7B1[3];
    int                             m_nResultValue;     // +0x7B4 the value of OnAlchemyStart

private:
    CNIFAlchemyWnd(const CNIFAlchemyWnd&);            // not defined
    CNIFAlchemyWnd& operator=(const CNIFAlchemyWnd&); // not defined
};

C_ASSERT(sizeof(CNIFAlchemyWnd) == 0x7B8);
C_ASSERT(offsetof(CNIFAlchemyWnd, m_mapManagers)     == 0x78C);
C_ASSERT(offsetof(CNIFAlchemyWnd, m_pType2Page)      == 0x798);
C_ASSERT(offsetof(CNIFAlchemyWnd, m_pType1Page)      == 0x79C);
C_ASSERT(offsetof(CNIFAlchemyWnd, m_pEffect)         == 0x7A0);
C_ASSERT(offsetof(CNIFAlchemyWnd, m_pActionButton)   == 0x7A4);
C_ASSERT(offsetof(CNIFAlchemyWnd, m_pConfirmBox)     == 0x7A8);
C_ASSERT(offsetof(CNIFAlchemyWnd, m_bBusy)           == 0x7AC);
C_ASSERT(offsetof(CNIFAlchemyWnd, m_bFailEffect)     == 0x7AF);
C_ASSERT(offsetof(CNIFAlchemyWnd, m_byResultKind)    == 0x7B0);
C_ASSERT(offsetof(CNIFAlchemyWnd, m_nResultValue)    == 0x7B4);

// 0x00EE82F4: the CNIFAlchemyWnd runtime-class record (defined in CNIFAlchemyWnd.cpp).
extern SGWndRuntimeClass g_CNIFAlchemyWndRuntimeClass;
