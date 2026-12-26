#pragma once

#include <stddef.h>           // offsetof
#include "CIFWnd.h"

class CIFSlotWithHelp;
class CIFStatic;
struct SGWndRuntimeClass;

// CIFUnderBar (RTTI .?AVCIFUnderBar@@; source IFUnderBar.cpp): the old quick bar at the bottom of the
// game screen, replaced by CNIFUnderMenuBar: 51 quick-bar slots (CIFSlotWithHelp) in four pages of ten
// (F1 .. F4), the page label and the activation effect. Its OnCreate schedules its own deletion, so the
// window never lives on; the quick-bar logic below is the predecessor of CNIFUnderMenuBar's. A change of
// a slot is saved to the server (request 0x7158). sizeof 0x484 (factory CreateObject 0x68CA60).
// Runtime-class record 0xEEA538 (registered at 0xD6BE40, deleter 0x68C3F0), base CIFWnd.
//
// Primary vtable 0xDA4DA4 (CIFWnd's layout); overrides:
//   0 0x68C470 GetClassMetadataAddress   1 0x68CA50 GetClassMetadataValue
//   2 0x68CAD0 ~CIFUnderBar              3 0x68C410 GetSharedDispatchMetadata
//  10 0x68D540 OnCreate                 11 0x68D570 OnDestroy
//  12 0x68C5F0 UpdateChildrenAndOrder (empty)  13 0x68D980 DispatchEnabledPhases (empty)
//  19 0x68C860 OnWndMessage (CIFWnd's)  23 0x68C850 SetVisible (empty)
//  26 0x68D140 OnDragEnd                28 0x68DD10 DefaultReject (a slot dropped on a slot)
// Secondary (CTextBoard, 0xDA4D5C): 0 dtor thunk.
// Message map 0xDA4D3C (dynamic initializer 0xD6BE50..): OnItemMallClicked (0x68D580),
// PrevQuickSlotPage (0x68CAF0), NextQuickSlotPage (0x68CB00).
// Dead in the original (no reference): 0x68C8F0, 0x68C920, 0x68C990, 0x68D190 (the only caller of
// ApplyPendingQuickSlots).
class CIFUnderBar : public CIFWnd
{
public:
    enum
    {
        QUICKSLOT_COUNT  = 51,   // MAX_QUICKSLOT
        SLOTS_PER_PAGE   = 10,
        PAGE_COUNT       = 4,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x68C470): the CIFUnderBar runtime-class record (0xEEA538).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x68CA50): the record's +0x0C dword (0xEEA544, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x68C480 (scalar deleting 0x68CAD0 frees through MemCacheFree).
    virtual ~CIFUnderBar();
    // slot 3 (0x68C410): the message map 0xDA4D3C.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x68D540): the window schedules its own deletion.
    virtual char OnCreate(int nParam);
    // slot 11 (0x68D570): 1.
    virtual char OnDestroy();
    // slot 12 (0x68C5F0): nothing.
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x68D980): nothing.
    virtual int DispatchEnabledPhases();
    // slot 19 (0x68C860): CIFWnd's (a jump thunk in the original).
    virtual void OnWndMessage(const MSG* pMsg);
    // slot 23 (0x68C850, `ret 4`): nothing; the window is never shown or hidden.
    virtual int SetVisible(unsigned char bVisible);
    // slot 26 (0x68D140): a quick-bar slot dragged off the bar (nParam: the slot) is cleared and saved,
    // unless a drop on the bar (DefaultReject) cleared the flag first.
    virtual void OnDragEnd(INT_PTR nParam);
    // slot 28 (0x68DD10): pSource (a slot) dropped on the quick-bar slot nTarget (a CIFSlotWithHelp): a
    // quick-bar slot swaps places, a skill / item / command / action is copied. 1.
    virtual char DefaultReject(CGWnd* pSource, INT_PTR nTarget, int nDepth);

public:
    // 0x68C420
    CIFUnderBar();

    // 0x68CA60: factory create entry of the runtime-class record: MemCacheAlloc(0x484) + ctor; NULL
    // when the allocation fails.
    static CIFUnderBar* CreateObject();
    // 0x68C3F0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFUnderBar* pObject);

    // --- message-map handlers ---
    // 0x68C4A0: button 4: toggle the main popup.
    void OnMainMenuClicked();
    // 0x68C4B0: button 5: toggle the guild window.
    void OnGuildClicked();
    // 0x68C4C0: button 6: toggle the system menu.
    void OnSystemMenuClicked();
    // 0x68D580: the item mall asks first (message box 30) unless its window is open.
    void OnItemMallClicked();
    // 0x68CAF0 / 0x68CB00: the previous / next quick-bar page.
    void PrevQuickSlotPage();
    void NextQuickSlotPage();

    // --- the quick bar ---
    // 0x68C4D0: show quick-bar page nPage (below 0: page 3, above 3: page 0).
    void SetQuickSlotPage(int nPage);
    // 0x68C600: quick-bar slot byIndex takes kind bySubKind and target dwData (the server's quick-bar
    // list); 0 for a bad index or kind.
    int  SetQuickSlotData(BYTE byIndex, BYTE bySubKind, DWORD dwData);
    // 0x68C740: clear the slots, then apply the quick-bar list received before the bar existed.
    void ApplyPendingQuickSlots();
    // 0x68CB10: quick-bar slot nIndex holds a potion / cure pill of the inventory.
    bool CanUseQuickSlotItem(int nIndex);
    // 0x68CE70: the hotkey of quick-bar entry nIndex (1 .. 10 on the current page; other values
    // direct): flash the slot, then use it.
    void ActivatePageQuickSlot(int nIndex);
    // 0x68D200: skill dwSkillId was learned (bLevelUp: its previous level is replaced) or removed: the
    // skill slots follow.
    void UpdateSkillQuickSlots(DWORD dwSkillId, char bLevelUp);
    // 0x68D3A0: the item of inventory slot nInventorySlot (record dwRefItemId) moved (bSearch: find it
    // anywhere in the inventory): its slots follow it or are cleared.
    void UpdateItemQuickSlots(int nInventorySlot, DWORD dwRefItemId, char bSearch);
    // 0x68D870: the mode icon's (control 18) tooltip for nMode 0 / 1 / 2 (empty otherwise).
    void SetStatusText(int nMode);
    // 0x68D990: inventory / equipment slots changed: the quick-bar slots on (byOldKind, byOldSlot) move
    // to (byNewKind, byNewSlot) (or are cleared when byNewKind is 0) and the ones on the new place move
    // to the old one (bUseNewSlot: their source is the new slot).
    void RemapQuickSlots(BYTE byOldKind, BYTE byOldSlot, BYTE byNewKind, BYTE byNewSlot, char bUseNewSlot);

private:
    // 0x68C870: flash the activation effect over the shown slot nPageSlot (0 .. 9).
    void ShowQuickSlotHighlight(int nPageSlot);
    // 0x68CB90: use quick-bar slot nIndex by its kind (equipment skill, item, skill, action, COS
    // command).
    void ActivateQuickSlot(int nIndex);
    // 0x68CEC0: send quick-bar slot byIndex to the server (request 0x7158).
    void SaveQuickSlot(BYTE byIndex);

    enum
    {
        CONTROL_MODE_ICON = 18,
    };

public:
    DWORD               m_adwReserved36C[8];    // +0x36C no reader in the live code
    CIFStatic*          m_pPageLabel;           // +0x38C "F%d"
    DWORD               m_adwReserved390[4];    // +0x390
    CIFWnd*             m_pActivationEffect;    // +0x3A0
    int                 m_nPage;                // +0x3A4 the quick-bar page (ctor 0)
    BYTE                m_byReserved3A8;        // +0x3A8 0 (ctor)
    BYTE                m_abyPad3A9[3];
    DWORD               m_dwReserved3AC;        // +0x3AC 0 (ctor)
    BYTE                m_byReserved3B0;        // +0x3B0 0 (ctor)
    BYTE                m_bClearOnDragEnd;      // +0x3B1 OnDragEnd clears the dragged slot (ctor 1)
    BYTE                m_abyPad3B2[2];
    CIFSlotWithHelp*    m_apSlots[QUICKSLOT_COUNT];   // +0x3B4
    CIFSlotWithHelp*    m_pScratchSlot;         // +0x480 the swap buffer of DefaultReject

private:
    CIFUnderBar(const CIFUnderBar&);            // not defined
    CIFUnderBar& operator=(const CIFUnderBar&); // not defined
};

C_ASSERT(sizeof(CIFUnderBar) == 0x484);
C_ASSERT(offsetof(CIFUnderBar, m_pPageLabel)        == 0x38C);
C_ASSERT(offsetof(CIFUnderBar, m_pActivationEffect) == 0x3A0);
C_ASSERT(offsetof(CIFUnderBar, m_nPage)             == 0x3A4);
C_ASSERT(offsetof(CIFUnderBar, m_byReserved3A8)     == 0x3A8);
C_ASSERT(offsetof(CIFUnderBar, m_dwReserved3AC)     == 0x3AC);
C_ASSERT(offsetof(CIFUnderBar, m_bClearOnDragEnd)   == 0x3B1);
C_ASSERT(offsetof(CIFUnderBar, m_apSlots)           == 0x3B4);
C_ASSERT(offsetof(CIFUnderBar, m_pScratchSlot)      == 0x480);

// 0x00EEA538: the CIFUnderBar runtime-class record (defined in CIFUnderBar.cpp).
extern SGWndRuntimeClass g_CIFUnderBarRuntimeClass;
