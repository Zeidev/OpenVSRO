#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString / LWString / LList
#include "CIFWnd.h"
#include "CSOItem.h"

struct IDirect3DTexture9;
struct SGWndRuntimeClass;
class CIFHelperBubbleWindow;
class CItemReuseDelayManager;
struct SItemRecord;
struct SMagicOptionRecord;
class CSOPackageItem;

// CIFSlotWithHelp (RTTI .?AVCIFSlotWithHelp@@; source IFSlotWithHelp.cpp): the item / skill slot
// widget of the inventory, storage, shop, stall, quick-bar and skill windows - an icon with the
// stack count, the plus value, the slot number and cool-down overlays, and the item / skill tooltip
// ("help") it builds in the helper bubble. sizeof 0x6C8 (the factory CreateObject 0x674A50
// allocates 1736 bytes). Base CIFWnd (CGWnd at +0, CTextBoard at +0x84); own members from +0x36C.
// Runtime-class record 0xEE9B18 (base CIFWnd).
//
// Primary vtable 0xDA18E4 (49 slots, no new virtuals); overrides:
//   0 0x66B430 GetClassMetadataAddress   1 0x66B450 GetClassMetadataValue   2 0x673E60 ~CIFSlotWithHelp
//   5 0x66BCF0 OnTimer                  10 0x66B460 OnCreate              12 0x666550 (empty)
//  13 0x685E50 Render                   19 0x667820 OnWndMessage          25 0x667FA0 OnDragBegin
//  26 0x666590 OnDragEnd               28 0x666560 DefaultReject          29 0x680FA0 OnSlotAction
//  32 0x6665B0 StubReturnZero32        33 0x685EE0 OnRightButtonDown      48 0x686DB0 ShowTooltip
// Secondary (CTextBoard, 0xDA189C): 0 0x66B440 (dtor thunk), 13 0x670CE0 SetPrimaryTextureName.
//
// Not ported yet (units C_CIFSlotWithHelp_1 .. _3 of the port queue): the two large tooltip builders
// (AppendEquipmentStats 0x66C5B0, AppendMagicOptionHelp 0x670DD0), the per-kind tooltip builders the
// assemblers call (declared below).
class CIFSlotWithHelp : public CIFWnd
{
public:
    // Slot kinds (m_dwSlotKind, set by the owning window through SetSlotKind 0x6666F0). Only the
    // kinds this file tests are listed; the names follow what the code does with them.
    enum
    {
        SLOT_KIND_QUICKBAR        = 12,    // a quick-bar slot: the real kind is m_dwSubKind
        SLOT_KIND_SKILL           = 25,    // a skill (the help target is a skill id)
        SLOT_KIND_COS_COMMAND     = 37,    // a pet (COS) command icon
        SLOT_KIND_ITEM_51         = 51,    // RefreshQuantityState checks these item kinds (51, 70,
        SLOT_KIND_ITEM_167        = 167,   //   71, 167) for a worn-out equipment piece
        SLOT_KIND_REUSE_ITEM      = 70,    // an item with an item / group reuse delay (timer 15)
        SLOT_KIND_REUSE_ITEM_2    = 71,
        SLOT_KIND_SKILL_2         = 73,    // a skill, like SLOT_KIND_SKILL
        SLOT_KIND_ACTION          = 74,    // an action / teleport link (the action window cool-down)
        SLOT_KIND_RENT_ITEM       = 78,    // timer 200 ends: the equipment window's skill list
        SLOT_KIND_HOVER_TEXTURE   = 80,    // hover swaps the icon to the highlight texture
        SLOT_KIND_HOVER_TEXTURE_2 = 81,
        SLOT_KIND_HOVER_REFRESH   = 110,   // RefreshQuantityState re-shows the tooltip
    };

    // m_apOverlayTex indices (the shared overlay pictures loaded by OnCreate).
    enum
    {
        OVERLAY_SELECT = 0,              // interface\ifcommon\com_item_select.ddj
        OVERLAY_EXCHANGE,                // interface\ifcommon\com_item_exchange.ddj
        OVERLAY_SKILL_DELAY,             // interface\skill\skill_delay.ddj
        OVERLAY_SKILL_CHARGE,            // interface\skill\skill_charge.ddj
        OVERLAY_ITEM_BROKEN,             // icon\icon_item_broken.ddj
        OVERLAY_DISABLE,                 // icon\icon_disable.ddj
        OVERLAY_ITEM_WARNING,            // icon\icon_item_warning.ddj
        OVERLAY_MALL_REPAIR,             // icon\icon_mall_repair.ddj
        OVERLAY_MALL_TRANSGENDER,        // icon\icon_mall_transgender.ddj
        OVERLAY_EDGE_RARE,               // icon\item\etc\icon_edge_rare.ddj
        OVERLAY_PET_EDGE,                // interface\pet\pt_edge_effect.ddj
        OVERLAY_PET_LIFE,                // interface\pet\pt_life_effect.ddj
        OVERLAY_EDGE_NASRUN,             // icon\item\etc\icon_edge_nasrun.ddj
        OVERLAY_COUNT
    };

    // m_apEffectTex indices.
    enum
    {
        EFFECT_INT = 0,                  // effect\icon\int_effect.ddj
        EFFECT_INT_02,                   // effect\icon\int_effect_02.ddj
        EFFECT_ICON,                     // effect\icon\icon_effect.ddj
        EFFECT_COUNT
    };

    enum
    {
        NUMBER_TEXTURE_COUNT    = 10,    // interface\item_number\item_number_%d.ddj
        ALCHEMY_TEXTURE_COUNT   = 20,    // interface\alchemy\alcm_cha_%02d.ddj (1 .. 20)
        COOLTIME_TEXTURE_COUNT  = 10,    // effect\icon\cool_time_%d.ddj
    };

    // Timer ids of OnTimer.
    enum
    {
        TIMER_FLASH_1      = 1,     // StartFlash1: 20 ticks of 50 ms
        TIMER_FLASH_2      = 2,     // StartFlash2: 16 ticks of 50 ms
        TIMER_SPARKLE      = 3,     // StartSparkle: frames 32 .. 1 every 40 ms
        TIMER_EFFECT       = 4,     // SetEffectAnimation: frames 9 .. 1 every 50 ms
        TIMER_5            = 5,     // StartTimer5: 8 ticks of 80 ms
        TIMER_REMAIN_TIME  = 11,    // the item's remaining time counts down
        TIMER_SKILL_LINK   = 12,    // the linked skill's cool-down number
        TIMER_ACTION       = 14,    // the action window cool-down
        TIMER_REUSE_DELAY  = 15,    // the item / group reuse delay
        TIMER_TIMED_EFFECT = 16,    // the item's timed effects count down
        TIMER_SPARKLE_2    = 20,    // StartSparkle2: frames 12 .. 1 every 80 ms
        TIMER_RENT_PERIOD  = 21,    // the rental period ends
        TIMER_RENT_DURATION = 22,   // the rental duration counts down
        TIMER_EFFECT_2     = 32,    // as TIMER_EFFECT
        TIMER_GACHA        = 50,    // the gacha question-mark animation
        TIMER_REMAIN_200   = 200,   // the 3/1/14 item's remaining time
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x66B430): the CIFSlotWithHelp runtime-class record (0xEE9B18).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x66B450): the record's +0x0C dword (0xEE9B24, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x66ABC0 (scalar deleting 0x673E60 frees through MemCacheFree).
    virtual ~CIFSlotWithHelp();
    // slot 5 (0x66BCF0): the flash / sparkle counters, the item time and reuse-delay timers.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x66B460): acquire the shared overlay / number / cool-down pictures; hit margin 2.
    virtual char OnCreate(int nParam);
    // slot 12 (0x666550): no per-frame update (not even CIFWnd's fade).
    virtual void UpdateChildrenAndOrder();
    // slot 19 (0x667820): hover kinds 80 / 81 swap the icon to the highlight picture; hover enter
    // shows the tooltip (unless the related-item tooltip is open), leave hides both bubbles; then
    // CIFWnd's handling.
    virtual void OnWndMessage(const MSG* pMsg);
    // slot 25 (0x667FA0): a slot without an icon cannot be dragged; else the parent decides.
    virtual char OnDragBegin(INT_PTR nParam);
    // slot 26 (0x666590, `ret 4`): forwarded to the parent with this slot.
    virtual void OnDragEnd(INT_PTR nParam);
    // slot 28 (0x666560): forwarded to the parent with this slot and one more depth.
    virtual char DefaultReject(CGWnd* pSource, INT_PTR arg2, int nDepth);
    // slot 29 (0x680FA0, the left button released): the item actions of a click - under a cursor mode
    // (slot selection 166, repair 150, socket 174 / 175) the mode's action; Ctrl with a store open the
    // quick sale / purchase; Shift on an inventory slot the stack split; Alt the move to the open
    // storage / pet / exchange / alchemy window; else the exchange / socket selection marks.
    virtual int StubReturnZero29(int nFlags, int x, int y);
    // slot 32 (0x6665B0): take the mouse capture; handled.
    virtual int StubReturnZero32(int arg1, int arg2, int arg3);
    // slot 13 (0x685E50): CIFWnd's draw, then the overlays (unless the gacha mark runs), the stack
    // count and plus mark, the slot number.
    virtual int DispatchEnabledPhases();
    // slot 33 (0x685EE0, the right button press): release the capture; OnRightClick on a slot with
    // an icon (not for kind 39). 1 (0 for kind 39).
    virtual int StubReturnZero33(int arg1, int arg2, int arg3);

    // --- CTextBoard (secondary) slot override ---
    // secondary slot 13 (0x670CE0): set the icon by name; a non-empty name that did not load shows
    // icon\icon_default.ddj.
    virtual void SetPrimaryTextureName(LString nameByValue, int option1, int option2);

public:
    // 0x673C80
    CIFSlotWithHelp();

    // 0x674A50: factory create entry of the runtime-class record: MemCacheAlloc(0x6C8) + ctor; NULL
    // when the allocation fails.
    static CIFSlotWithHelp* CreateObject();
    // 0x666390 (deleter of the record): deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFSlotWithHelp* pObject);

    // --- state ---
    // 0x6666F0 (inlined) / 0x666700 (inlined)
    DWORD SetSlotKind(DWORD dwKind)           { m_dwSlotKind = dwKind; return dwKind; }
    DWORD GetSlotKind() const                 { return m_dwSlotKind; }
    // 0x666720 (inlined): the real kind of a quick-bar slot.
    DWORD GetSubKind() const                  { return m_dwSubKind; }
    // 0x666730 (inlined): the help target (skill / command / action id) of SetHelpTarget.
    DWORD GetHelpTargetId() const             { return m_dwHelpTargetId; }
    // 0x666770: the stack count drawn over the icon.
    short GetOverlapCount() const             { return m_wOverlapCount; }
    // 0x666790: the low byte of the slot index.
    BYTE  GetSlotIndex() const                { return (BYTE)m_nSlotIndex; }
    // 0x6665C0
    int   SetTooltipContext(int nContext)     { m_nTooltipContext = nContext; return nContext; }
    // 0x6667A0: set the package object when pObject is not NULL.
    void  SetPackageObject(CSOPackageItem* pObject) { if ( pObject ) m_pPackageObject = pObject; }
    // 0x674AC0: pSlot joins the dimmed slots (the exchange / socket selection marks).
    static void AddToDimmedList(CIFSlotWithHelp* pSlot);
    // 0x674B00: every dimmed slot is opaque again (alpha 255); the list is emptied.
    static void ResetAllSlotAlpha();
    // 0x666850 (index SetBlinkTimer200): nOn 1 starts TIMER_REMAIN_200 (every second), else stops it.
    void  SetRemainTimer(int nOn);
    // 0x666820
    BYTE  ReadSlotState() const               { return m_bSlotEnabled; }
    // 0x666830: the exchange-window mark (com_item_exchange overlay).
    BYTE  SetExchangeMarked(BYTE bMarked)     { m_bExchangeMarked = bMarked; return bMarked; }
    // 0x6668B0
    BYTE  SetSlotState(BYTE bState)           { m_bSlotState = bState; return bState; }
    // 0x6668C0 (inlined): the number shown over the icon (-1: none).
    int   SetShownNumber(int nNumber)         { m_nShownNumber = nNumber; return nNumber; }
    // 0x6668D0 / 0x6668E0 (cdecl): the item operation lock s_bItemOperationLocked (set while an item move
    // waits for its answer, CGInterface::SetItemMovePending; CGInterface's item moves are refused while
    // it is set).
    static BYTE SetItemOperationLocked(BYTE bLocked) { s_bItemOperationLocked = bLocked; return bLocked; }
    static BYTE IsItemOperationLocked()       { return s_bItemOperationLocked; }
    // 0x666900 / 0x666910
    DWORD SetSlotWindowKind(DWORD dwKind)     { m_dwSlotWindowKind = dwKind; return dwKind; }
    DWORD GetSlotWindowKind() const           { return m_dwSlotWindowKind; }
    // 0x667AB0 (inlined): no icon picture name.
    bool  HasNoIcon() const                   { return m_primaryTextureName.empty(); }

    // --- animation timers ---
    // 0x6665D0: flash 1 (20 ticks of 50 ms).
    void  StartFlash1();
    // 0x6665F0: flash 2 (16 ticks of 50 ms).
    void  StartFlash2();
    // 0x666610: the sparkle at a random frame (< 32), every 40 ms.
    void  StartSparkle();
    // 0x666640: the second sparkle at a random frame (< 12), every 80 ms.
    void  StartSparkle2();
    // 0x666680: start (random frame < 9, every 50 ms) or stop the effect animation.
    void  SetEffectAnimation(BYTE bOn);
    // 0x6666D0: timer 5 (8 ticks of 80 ms).
    void  StartTimer5();

    // --- slot state ---
    // 0x666890: put the help text into the bubble (one colour).
    char  AppendHelpText(CIFHelperBubbleWindow* pBubble);
    // 0x666920: hide the parent equipment window's help overlay; forget the related tooltip.
    void  HideHelpOverlay();
    // 0x666A00: the rental state of the item becomes nState; restart the rental timers 21 / 22.
    void  UpdateStateTimers(DWORD dwState);
    // 0x6678F0: tooltip-shown flag; the "broken" mark of a worn-out equipment item; kind 110 re-shows
    // the tooltip when hovered.
    void  RefreshQuantityState();
    // 0x667AC0: the item state byState (2 effect animation, 3 timer 5 for state-4 items, 4 the red
    // front colour); a running remaining time starts timer 11.
    void  ApplySlotState(BYTE byState);
    // 0x668F70: the action-window slot of the help target: its icon and tooltip.
    char  LoadSlotIconAndTooltip();
    // 0x66C3C0: the help target dwTargetId (skill / COS command / action id): icon, cool-down timer.
    void  SetHelpTarget(DWORD dwTargetId);
    // 0x670BE0: the icon and tooltip of the summoned pet's command m_dwHelpTargetId.
    void  RefreshSlotIconFromPlayer();
    // 0x670DB0: the plain help text (AppendHelpText shows it).
    void  SetHelpText(const LWString& strText) { m_wstrHelpText.assign(strText, 0, LWString::npos); }
    // 0x6725E0: drop the effect child; a CObjChild-exact item that cannot be repaired gets a new
    // CIFStatic child (control 20, the slot's size) showing the window_all.ddj warning frame.
    void  RefreshItemOverlay();

    // --- tooltip builders (each adds its lines to the bubble pBubble) ---
    // 0x66E030: "<max magic options>: <n><unit>" of an avatar item (record +0x534).
    void  AppendMagicOptionCapacity(CIFHelperBubbleWindow* pBubble);
    // 0x66EC40 (index AppendSalePrice): in the alchemy window (slot kind 168) on its disjoint /
    // dismantle tab: the rondo yield of the item (price / 20000 + 1 rondo 02 for equipment, price /
    // 1000 + 1 rondo 01 for the 3/3/11/4 stones), times the stack count.
    void  AppendAlchemyRondoYield(CIFHelperBubbleWindow* pBubble);
    // 0x66EEA0: the fortress portal action (help kind 100, action 1015): its name and the remaining
    // cool-down of the action window (timer 14 refreshes it).
    void  AppendFortressPortalCooldown(CIFHelperBubbleWindow* pBubble);
    // 0x66F0C0: "class <n>" of an item with a degree ((degree - 1) / 3 + 1).
    void  AppendEquipmentClass(CIFHelperBubbleWindow* pBubble);
    // 0x66F210: the item's (or its cool-down group's) remaining reuse time (timer 15 refreshes it), or
    // the record's cool-down when none runs.
    void  AppendItemCooldown(CIFHelperBubbleWindow* pBubble);
    // 0x66F400: a god item: its level range, class, party summon count and cool-down.
    void  AppendGodItemProperties(CIFHelperBubbleWindow* pBubble);
    // 0x66F850: the item description (the "<desc>_<plus>" text of the highest plus level that exists
    // for 3/1/14 items); PML text goes to the PML child. 0 when there is none.
    char  AppendItemDescription(CIFHelperBubbleWindow* pBubble);
    // 0x66FA60: the rare (seal) grade line and the set name of a set item. 1 when a line was added.
    char  AppendItemRarity(CIFHelperBubbleWindow* pBubble);
    // 0x66FD60: the socket reinforcement (advanced) level, or the "not used" line. 1.
    char  AppendSocketReinforcementStatus(CIFHelperBubbleWindow* pBubble);
    // 0x66FEB0: the max stack size and the amount line of the stacking slot kinds. 1 when the amount
    // line was added.
    char  AppendItemQuantity(CIFHelperBubbleWindow* pBubble);
    // 0x672740: the three sockets (stone name and level, or empty) and the socket help line.
    void  AppendSocketHelp(CIFHelperBubbleWindow* pBubble);
    // 0x673E80: a pet summon scroll (3/3/13/15): the inventory size bonus and its duration, the
    // summon duration in seconds.
    void  AppendPetInventoryHelp(CIFHelperBubbleWindow* pBubble);
    // 0x66E220 (index AppendItemUsageRestrictions): the effect lines of a consumable: the HP / MP
    // heal amounts of a potion (or its group cool-down), the cure grades of a cure pill, the cured
    // abnormal states (Param1 .. Param6) of the other items.
    void  AppendConsumableEffects(CIFHelperBubbleWindow* pBubble);
    // 0x6703A0 (index AppendSkillHelp): the mastery help of the help target (a mastery id): name and
    // level, description, the weapon / mastery attack bonus, and below level 120 the next level's
    // character level and SP requirement (red when the player lacks them).
    void  AppendMasteryHelp(CIFHelperBubbleWindow* pBubble);
    // 0x672990 (index AppendBindingRestrictions): the rental terms of the item: the period, the time
    // left, the end date, "deleted when over", "renewable".
    void  AppendRentalInfo(CIFHelperBubbleWindow* pBubble);

    // --- the slot object (the item shown) ---
    // 0x6667C0 (inlined): the item shown.
    CSOItem* GetSlotObject() const            { return m_pItem; }
    // 0x666710 (inlined): the real kind of a quick-bar slot.
    void  SetSubKind(DWORD dwKind)            { m_dwSubKind = dwKind; }
    // 0x6667E0 / 0x6667F0 / 0x666800 (inlined): the source position of the item.
    int   GetSourceIndex() const              { return m_nSourceIndex; }
    void  SetSourceSlot(int nSlot)            { m_nSourceSlot = nSlot; }
    int   GetSourceSlot() const               { return m_nSourceSlot; }
    // 0x666740 / 0x666750 (inlined)
    void  SetHelpKind(int nKind)              { m_nHelpKind = nKind; }
    int   GetHelpKind() const                 { return m_nHelpKind; }
    // 0x6871D0: show pItem (NULL: empty): the icon, the time-limited / rental / pet states, the
    // charge fraction of a pet scroll, the sparkle of a rare item; the tooltip is re-shown when the
    // slot is hovered.
    void  SetSlotObject(CSOItem* pItem);
    // 0x687710: show a copy of pSource (kept in m_slotItem).
    void  SetSlotObjectFromValue(const CSOItem* pSource);
    // 0x687800: show the item of the inventory / equipment / avatar slot m_dwHelpTargetId the
    // quick-bar slot links to (sub kind 70 / 71 / 78); the sub kind becomes 0 when it is gone.
    void  RefreshFromSourceWindow();
    // 0x687A10: take over pSource's item, kind, help target, help kind, tooltip and source slot.
    void  CopyFromSlot(CIFSlotWithHelp* pSource);
    // 0x687BC0: set the sub kind and the help target, then refresh the icon of that kind.
    void  SetKindAndTarget(BYTE bySubKind, DWORD dwTargetId);
    // 0x687C70: a quick-bar (GDR_UNDERBAR) slot takes over pSource.
    void  SetUnderbarSlotItem(CIFSlotWithHelp* pSource);
    // 0x67ECE0: the empty slot (no item, icon, number, cool-down, effect child or tooltip).
    void  ClearSlot();
    // 0x6809A0: the icon of the skill m_dwHelpTargetId (the learned higher level of its line when
    // the skill window knows one); an unknown skill clears the slot.
    void  RefreshSlotTexture();

    // --- render helpers ---
    // 0x680DA0: the stack count is drawn (a stacking item kind with an item).
    bool  CanRenderOverlapCount();
    // 0x67BD70: the stack count nCount at the top left (digit textures, 5 pixels apart); not for a
    // pet summon scroll (3/3/13/15) with the charge flag.
    void  RenderOverlapCount(int nCount);
    // 0x67C010: the class (degree) mark of the stones / alchemy items at the bottom left.
    void  RenderEquipmentDegree();
    // 0x67C2D0: the slot number nNumber at the top right.
    void  RenderSlotNumber(int nNumber);
    // 0x67C540: nValue centred over the icon in dwColor (the cool-down seconds / minutes / hours).
    void  RenderCenteredNumber(int nValue, DWORD dwColor);
    // 0x67C920: the cool-down sweep and its number for nRemainMs left (0: nothing).
    void  RenderCooldown(int nRemainMs);
    // 0x67CBF0: the reuse delay of pItem's kind / group / item id, drawn by RenderCooldown.
    void  UpdateItemCooldown(CSOItem* pItem);
    // 0x67CFB0: the overlay pictures: disabled / exchange marks, rental shade, pet / rare / Nasrun
    // edges, the skill and item cool-down sweeps, the requirement marks, the flashes, the action
    // cool-down, the darkening picture.
    void  RenderItemOverlays();
    // Parts of 0x67CFB0: the reuse-delay part still to run of pItem (false: no sweep for its kind);
    // the cool-down group's or the item's own delay.
    bool  GetReuseDelayRatio(CSOItem* pItem, float* pfRatio);
    float GetGroupOrItemRatio(CItemReuseDelayManager* pDelays, CSOItem* pItem);

    // --- item use ---
    // 0x682040: the right click: cancel a cursor action, else by slot kind run the quick-bar entry,
    // cast the skill, give the COS command, use the item, toggle the related tooltip, run the action.
    char  OnRightClick();
    // 0x676570: use the inventory item GetSourceIndex (message box, UseItem, or the use packet).
    char  ActivateInventoryItem();
    // Parts of 0x676570: select inventory slot nSlot with the slot-selection cursor; the storage
    // expansion confirmation box of pRecord.
    char  SelectInventorySlot(CGWnd* pInventoryWnd, int nSlot);
    char  OpenStorageExpansionBox(SItemRecord* pRecord, int nSlot);
    // 0x674B90: the fortress items (war / owner scrolls, the battle camp and barricade manuals, the
    // targeted items); 1 when used or its targeting started.
    char  UseItem();
    // 0x680B20: the equipment window's popup with one entry per magic option slot of the item (the
    // skill it carries, or an empty kind-73 entry), anchored at this slot. FALSE when it has none.
    BOOL  BuildRelatedItemTooltip();
    // 0x680CF0: open / close that popup (the tooltip bubbles step aside while it is open).
    void  ToggleRelatedItemTooltip();

    // --- the tooltip assembly ---
    // slot 48 (0x686DB0): the slot's help in the helper bubble next to the slot (text, skill,
    // mastery, action or item help); the set / socket lines in the second bubble beside it.
    virtual void ShowTooltip();
    // 0x686C50: the item help of m_pItem (equipment / expendable / COS item builders, the alchemy
    // yield, the rental terms).
    void  AppendItemHelp(CIFHelperBubbleWindow* pBubble);
    // 0x685F20: the equipment builders by TypeID3; the set and socket lines in the second bubble.
    void  AppendEquipmentHelp(CIFHelperBubbleWindow* pBubble);
    // The per-kind builders the assemblers call (the armor / shield / accessory / weapon / job suit
    // ones are ported; the others not yet: units C_CIFSlotWithHelp_1 .. _3). The names follow the
    // TypeID3 each one is called for.
    void  AppendItemSkillHelp(CIFHelperBubbleWindow* pBubble);           // 0x67A480 (the skill an item casts)
    void  AppendSkillDetails(CIFHelperBubbleWindow* pBubble);            // 0x67A970
    void  AppendEquipmentSetHelp(CIFHelperBubbleWindow* pBubble);        // 0x67A330
    void  AppendSpecialEquipmentHelp(CIFHelperBubbleWindow* pBubble);    // 0x67B460 (TypeID3 14)
    void  AppendJobSuitHelp(CIFHelperBubbleWindow* pBubble);             // 0x6821F0 (TypeID3 7; index BuildEquipmentTooltip)
    void  AppendAvatarItemHelp(CIFHelperBubbleWindow* pBubble);          // 0x682410 (TypeID3 13)
    void  AppendArmorHelp(CIFHelperBubbleWindow* pBubble);               // 0x6827C0 (TypeID3 1-3, 9-11)
    void  AppendAccessoryHelp(CIFHelperBubbleWindow* pBubble);           // 0x682BA0 (TypeID3 5 / 12; index AppendWeaponHelp)
    void  AppendWeaponHelp(CIFHelperBubbleWindow* pBubble);              // 0x682DF0 (TypeID3 6; index AppendAccessoryHelp)
    void  AppendShieldHelp(CIFHelperBubbleWindow* pBubble);              // 0x683040 (TypeID3 4)
    void  AppendCosItemHelp(CIFHelperBubbleWindow* pBubble);             // 0x684740 (3/2/1)
    void  AppendSpecialConsumableHelp(CIFHelperBubbleWindow* pBubble);   // 0x685B80 (3/2/2)
    void  AppendMiscItemHelp(CIFHelperBubbleWindow* pBubble);            // 0x6860A0 (expendables, TypeID2 3)
    void  AppendAlchemyItemHelp(CIFHelperBubbleWindow* pBubble);         // 0x683290 (expendable TypeID3 11 / TypeID4 1, 2, 7)
    char  AppendPetHelp(CIFHelperBubbleWindow* pBubble);                 // 0x6771C0 (summon scrolls; 1: lines added)
    void  AppendQuestItemHelp(CIFHelperBubbleWindow* pBubble);           // 0x677980 (expendable TypeID3 11)
    void  AppendGachaRewardHelp(CIFHelperBubbleWindow* pBubble);         // 0x677E70 (expendable TypeID3 14, TypeID4 2)
    // 0x679E40: the reinforcement level the free gacha shows for a preview slot (kind 140).
    int   GetPreviewReinforcementLevel();
    char  AppendItemName(CIFHelperBubbleWindow* pBubble);                // 0x67A570 (1: a line was added)
    char  AppendItemRequirements(CIFHelperBubbleWindow* pBubble);        // 0x67EEC0 (1: a strength / intellect / gender / country line was added)
    void  AppendMagicOptions(CIFHelperBubbleWindow* pBubble);            // 0x6780C0
    // 0x670DD0: the line of one magic option (pOption, value dwValue in nMin..nMax) of an item of
    // TypeID wTypeBits and degree byDegree, in dwColor.
    void  AppendMagicOptionHelp(CIFHelperBubbleWindow* pBubble, WORD wTypeBits, BYTE byDegree,
                                SMagicOptionRecord* pOption, int nMax, int nMin, DWORD dwValue, DWORD dwColor);
    void  AppendItemPriceInfo(CIFHelperBubbleWindow* pBubble);           // 0x6784A0
    void  AppendEquipmentStats(CIFHelperBubbleWindow* pBubble);          // 0x66C5B0
    // Parts of the equipment builders: the item type line (szLine: 256 characters, kept for the
    // armor position line); the common body of the armor / shield / accessory / weapon builders.
    void  AppendItemTypeLine(CIFHelperBubbleWindow* pBubble, wchar_t* szLine);
    void  AppendGearHelp(CIFHelperBubbleWindow* pBubble, bool bArmor);

public:
    DWORD                m_dwSlotKind;           // +0x36C SLOT_KIND_* (ctor 0)
    DWORD                m_dwSubKind;            // +0x370 the real kind of a quick-bar slot (ctor 0)
    int                  m_nSourceIndex;         // +0x374 (ctor -1; OnSlotAction, GetSourceIndex)
    int                  m_nSourceSlot;          // +0x378 (ctor -1; SetSourceSlot / GetSourceSlot)
    int                  m_nSlotIndex;           // +0x37C (ctor -1; GetSlotIndex)
    short                m_wOverlapCount;        // +0x380 the stack count drawn over the icon
    BYTE                 m_ab382[2];             // +0x382
    CIFSlotWithHelp*     m_pDragOrigin;          // +0x384 a storage slot dropped on the inventory: the slot it
                                                 //        came from (CIFInventory::DefaultReject 0x6B5B80)
    BYTE                 m_ab388[8];             // +0x388 .. +0x38F
    CSOItem*             m_pItem;                // +0x390 the item shown (ctor NULL)
    DWORD                m_dw394;                // +0x394
    CSOItem              m_slotItem;             // +0x398 the slot's own item object
    CSOPackageItem*      m_pPackageObject;       // +0x568 the package of a package slot (SetPackageObject; ctor NULL)
    int                  m_nIconWidth;           // +0x56C 64
    int                  m_nIconHeight;          // +0x570 64
    BYTE                 m_bSlotEnabled;         // +0x574 (ctor 1)
    BYTE                 m_ab575[3];             // +0x575
    LWString             m_wstrHelpText;         // +0x578 the plain help text (AppendHelpText)
    BYTE                 m_bSlotState;           // +0x594 (SetSlotState; ctor 0)
    BYTE                 m_bExchangeMarked;      // +0x595 (SetExchangeMarked; ctor 0)
    BYTE                 m_b596;                 // +0x596 (ctor 0)
    BYTE                 m_b597;                 // +0x597
    int                  m_nShownNumber;         // +0x598 number over the icon, -1 none (ctor -1)
    BYTE                 m_bBroken;              // +0x59C a worn-out equipment item (RefreshQuantityState)
    BYTE                 m_ab59D[3];             // +0x59D
    IDirect3DTexture9*   m_apNumberTex[NUMBER_TEXTURE_COUNT];     // +0x5A0 the digits 0 .. 9
    IDirect3DTexture9*   m_apAlchemyTex[ALCHEMY_TEXTURE_COUNT];   // +0x5C8 the alchemy marks 1 .. 20
    IDirect3DTexture9*   m_apOverlayTex[OVERLAY_COUNT];           // +0x618 OVERLAY_*
    BYTE                 m_bGachaAnimating;      // +0x64C the gacha question mark runs (timer 50)
    BYTE                 m_byGachaFrame;         // +0x64D its frame (0 .. 5)
    BYTE                 m_ab64E[2];             // +0x64E
    int                  m_nTooltipContext;      // +0x650 (SetTooltipContext; ctor 0)
    BYTE                 m_bTooltipShown;        // +0x654 (RefreshQuantityState sets; ctor 0)
    BYTE                 m_ab655[3];             // +0x655
    int                  m_nHelpKind;            // +0x658 (ctor -1; SetHelpKind; 100: a fortress portal action)
    DWORD                m_dwHelpTargetId;       // +0x65C SetHelpTarget (ctor -1)
    int                  m_nFlashTick1;          // +0x660 TIMER_FLASH_1 ticks left
    int                  m_nFlashTick2;          // +0x664 TIMER_FLASH_2 ticks left
    int                  m_nSparkleFrame;        // +0x668 TIMER_SPARKLE / TIMER_SPARKLE_2 frame
    int                  m_nEffectFrame;         // +0x66C TIMER_EFFECT frame
    int                  m_nTick5;               // +0x670 TIMER_5 ticks left
    int                  m_n674;                 // +0x674 (ctor 0)
    BYTE                 m_b678;                 // +0x678 (ctor 0)
    BYTE                 m_bShowOverlapCount;    // +0x679 (ctor 1)
    BYTE                 m_bShowDegree;          // +0x67A the plus value is drawn (ctor 1)
    BYTE                 m_b67B;                 // +0x67B
    IDirect3DTexture9*   m_apEffectTex[EFFECT_COUNT];             // +0x67C EFFECT_*
    IDirect3DTexture9*   m_apCoolTimeTex[COOLTIME_TEXTURE_COUNT]; // +0x688 the cool-down sweep
    DWORD                m_dw6B0;                // +0x6B0 (ctor 0)
    float                m_fOverlayAlpha;        // +0x6B4 (ctor 0)
    CGWnd*               m_pEffectWnd;           // +0x6B8 the effect child (deleted with the slot)
    DWORD                m_dwSlotWindowKind;     // +0x6BC (SetSlotWindowKind; ctor 0)
    BOOL                 m_bRelatedTooltipShown; // +0x6C0 the magic-option skill popup is open (ctor 0)
    DWORD                m_dw6C4;                // +0x6C4

    // 0x00EE9B0C: live slot count; the last destructor frees s_pSharedList.
    static int                 s_nInstanceCount;
    // 0x00EE9B10: the item operation lock (SetItemOperationLocked / IsItemOperationLocked).
    static BYTE                s_bItemOperationLocked;
    // 0x00EE9B14: the hovered slot rebuilds its tooltip (set after an equipment change; CGInterface
    // 0x77B140 refreshes the hover window and clears it).
    static BOOL                s_bRefreshHoverTooltip;
    // 0x00EE9B08: the dimmed slots (12-byte nodes; AddToDimmedList, ResetAllSlotAlpha), created by the
    // first constructor.
    static LList<CIFSlotWithHelp*>::Type* s_pSharedList;

private:
    CIFSlotWithHelp(const CIFSlotWithHelp&);            // not defined
    CIFSlotWithHelp& operator=(const CIFSlotWithHelp&); // not defined
};

C_ASSERT(sizeof(CIFSlotWithHelp) == 0x6C8);
C_ASSERT(offsetof(CIFSlotWithHelp, m_dwSlotKind)        == 0x36C);
C_ASSERT(offsetof(CIFSlotWithHelp, m_dwSubKind)         == 0x370);
C_ASSERT(offsetof(CIFSlotWithHelp, m_nSlotIndex)        == 0x37C);
C_ASSERT(offsetof(CIFSlotWithHelp, m_wOverlapCount)     == 0x380);
C_ASSERT(offsetof(CIFSlotWithHelp, m_pDragOrigin)       == 0x384);
C_ASSERT(offsetof(CIFSlotWithHelp, m_pItem)             == 0x390);
C_ASSERT(offsetof(CIFSlotWithHelp, m_slotItem)          == 0x398);
C_ASSERT(offsetof(CIFSlotWithHelp, m_pPackageObject)    == 0x568);
C_ASSERT(offsetof(CIFSlotWithHelp, m_nIconWidth)        == 0x56C);
C_ASSERT(offsetof(CIFSlotWithHelp, m_bSlotEnabled)      == 0x574);
C_ASSERT(offsetof(CIFSlotWithHelp, m_wstrHelpText)      == 0x578);
C_ASSERT(offsetof(CIFSlotWithHelp, m_bSlotState)        == 0x594);
C_ASSERT(offsetof(CIFSlotWithHelp, m_bExchangeMarked)   == 0x595);
C_ASSERT(offsetof(CIFSlotWithHelp, m_nShownNumber)      == 0x598);
C_ASSERT(offsetof(CIFSlotWithHelp, m_bBroken)           == 0x59C);
C_ASSERT(offsetof(CIFSlotWithHelp, m_apNumberTex)       == 0x5A0);
C_ASSERT(offsetof(CIFSlotWithHelp, m_apAlchemyTex)      == 0x5C8);
C_ASSERT(offsetof(CIFSlotWithHelp, m_apOverlayTex)      == 0x618);
C_ASSERT(offsetof(CIFSlotWithHelp, m_bGachaAnimating)   == 0x64C);
C_ASSERT(offsetof(CIFSlotWithHelp, m_nTooltipContext)   == 0x650);
C_ASSERT(offsetof(CIFSlotWithHelp, m_bTooltipShown)     == 0x654);
C_ASSERT(offsetof(CIFSlotWithHelp, m_dwHelpTargetId)    == 0x65C);
C_ASSERT(offsetof(CIFSlotWithHelp, m_nFlashTick1)       == 0x660);
C_ASSERT(offsetof(CIFSlotWithHelp, m_nTick5)            == 0x670);
C_ASSERT(offsetof(CIFSlotWithHelp, m_b678)              == 0x678);
C_ASSERT(offsetof(CIFSlotWithHelp, m_bShowOverlapCount) == 0x679);
C_ASSERT(offsetof(CIFSlotWithHelp, m_bShowDegree)       == 0x67A);
C_ASSERT(offsetof(CIFSlotWithHelp, m_apEffectTex)       == 0x67C);
C_ASSERT(offsetof(CIFSlotWithHelp, m_apCoolTimeTex)     == 0x688);
C_ASSERT(offsetof(CIFSlotWithHelp, m_dw6B0)             == 0x6B0);
C_ASSERT(offsetof(CIFSlotWithHelp, m_fOverlayAlpha)     == 0x6B4);
C_ASSERT(offsetof(CIFSlotWithHelp, m_pEffectWnd)        == 0x6B8);
C_ASSERT(offsetof(CIFSlotWithHelp, m_dwSlotWindowKind)  == 0x6BC);
C_ASSERT(offsetof(CIFSlotWithHelp, m_bRelatedTooltipShown) == 0x6C0);

// 0x00EE9B18: the CIFSlotWithHelp runtime-class record (defined in CIFSlotWithHelp.cpp).
extern SGWndRuntimeClass g_CIFSlotWithHelpRuntimeClass;
