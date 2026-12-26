#pragma once

#include <d3d9.h>             // D3DLIGHT9
#include <stddef.h>           // offsetof
#include "CIFWnd.h"
#include "CCObjCharacter.h"
#include "CSOItem.h"

struct SGWndRuntimeClass;
class CIFSlotWithHelp;
class CIFEquipSkillSlotWnd;

// CIFEquipment (RTTI .?AVCIFEquipment@@, IFEquipment.cpp): the equipment panel of the main popup
// (resinfo\ifequipment.txt). Thirteen equipment slots (controls 100..112, slot kind 71) over copies of
// the local player's equipped items, five avatar slots (controls 113..117, slot kind 78) over the
// avatar items, a lit 3D preview of the local character (an own CCObjCharacter turned by the rotate
// buttons 10 / 11 / 12) and the avatar view switch (buttons 13 / 14) that swaps the equipment slots
// for the avatar slots and the devil-spirit skill strip (control 500). An inventory item dropped on
// the panel is equipped through an item move request. sizeof 0x26C0 (the factory CreateObject
// 0x6ABBC0 allocates 9920 bytes). Runtime-class record 0xEEA75C (registered at 0xD6C560, deleter
// 0x6AB480), base CIFWnd.
//
// Primary vtable 0xDA6EDC (CIFWnd's 49 slots + 1 new); overrides:
//   0 0x6AB5B0 GetClassMetadataAddress   1 0x6ABBB0 GetClassMetadataValue   2 0x6ABC30 ~CIFEquipment
//   3 0x6AB4B0 GetSharedDispatchMetadata 10 0x6AC1C0 OnCreate             11 0x6ACB30 OnDestroy
//  12 0x6AB6B0 UpdateChildrenAndOrder   13 0x6AD860 DispatchEnabledPhases 23 0x6AC010 SetVisible
//  28 0x6AD180 DefaultReject            new: 49 0x6AB820 OnCreateComplete
// Secondary (CTextBoard, 0xDA6E94): only slot 0 0x6ABB20 (dtor thunk).
// Message map 0xDA6E88 (entries 0xEB82D8, handlers filled by the dynamic initializer 0xD6C570):
//   message 0x809 -> 0x6ABA10 (shared "return 1" stub), control 10 -> OnRotateLeft (0x6AB920),
//   11 -> OnRotateRight (0x6AB960), 12 -> OnRotateReset (0x6AB9A0), 13 and 14 -> ToggleAvatarView
//   (0x6ABF60).
class CIFEquipment : public CIFWnd
{
public:
    enum
    {
        EQUIP_SLOT_COUNT    = 13,
        AVATAR_SLOT_COUNT   = 5,
        // The equipment slot indices the panel tests by name.
        EQUIP_SLOT_WEAPON   = 6,
        EQUIP_SLOT_SHIELD   = 7,    // also the ammunition slot (SetAmmunitionQuantity / ConsumeAmmunition)
        EQUIP_SLOT_JOB_SUIT = 8,
        EQUIP_SLOT_RING_L   = 11,
        EQUIP_SLOT_RING_R   = 12,
        REPAIR_SLOT_COUNT   = 8,    // SumEquipmentRepairCost walks the first eight slots
        TOOLTIP_SLOT_COUNT  = 8,    // SetSlotTooltipContext sets the first eight slots
        // Controls.
        CONTROL_4                = 4,
        CONTROL_5                = 5,
        CONTROL_ROTATE_LEFT      = 10,
        CONTROL_ROTATE_RIGHT     = 11,
        CONTROL_ROTATE_RESET     = 12,
        CONTROL_AVATAR_VIEW      = 13,
        CONTROL_EQUIP_VIEW       = 14,
        CONTROL_EQUIP_SLOT_BASE  = 100,     // 100..112
        CONTROL_AVATAR_SLOT_BASE = 113,     // 113..117
        CONTROL_SKILL_STRIP      = 500,     // the CIFEquipSkillSlotWnd; also the id of the help overlay
        // The slot kinds of the slots.
        SLOT_KIND_INVENTORY = 70,
        SLOT_KIND_EQUIP     = 71,
        SLOT_KIND_AVATAR    = 78,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x6AB5B0): the CIFEquipment runtime-class record (0xEEA75C).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6ABBB0): the record's +0x0C dword (0xEEA768, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6AB5C0 (scalar deleting 0x6ABC30 frees through MemCacheFree).
    virtual ~CIFEquipment();
    // slot 3 (0x6AB4B0): the message map 0xDA6E88.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x6AC1C0): the layout, the button tooltips, the slot background textures, the slots,
    // the skill strip (hidden) and the preview light. AL=1 (the base hook is not called).
    virtual char OnCreate(int nParam);
    // slot 11 (0x6ACB30): the slot background textures are released. AL=1.
    virtual char OnDestroy();
    // slot 12 (0x6AB6B0): a shown panel advances the preview model by the frame time (the base
    // update is not called).
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x6AD860): the base draw; controls 4 / 5 drawn, the preview character in the window
    // (cleared depth, own light and camera), then the slot backgrounds of the current view.
    virtual int DispatchEnabledPhases();
    // slot 23 (0x6AC010): CIFWnd::SetVisible; hiding leaves the avatar view and hides the help
    // overlay; then the slot visibility.
    virtual int SetVisible(unsigned char bVisible);
    // slot 28 (0x6AD180): pSource was dropped on the panel. An inventory item is equipped in the slot
    // its kind belongs to (the job suit, an avatar piece, the weapon / shield / armor / accessory
    // slot); anything else gets its alpha back. Always handled.
    virtual char DefaultReject(CGWnd* pSource, INT_PTR arg2, int nDepth);
    // --- new slot ---
    // slot 49 (0x6AB820): 1.
    virtual char OnCreateComplete();

public:
    // 0x6AB4C0
    CIFEquipment();

    // 0x6ABBC0: factory create entry of the runtime-class record: MemCacheAlloc(0x26C0) + ctor; NULL
    // when the allocation fails.
    static CIFEquipment* CreateObject();
    // 0x6AB480: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFEquipment* pObject);

    // --- message-map handlers ---
    // 0x6ABA10: command 0x809: consumed (1).
    int OnMessage809(int wParam, int lParam);
    // 0x6AB920 / 0x6AB960 (controls 10 / 11, held): the preview turns by 0.0015 rad per millisecond.
    void OnRotateLeft();
    void OnRotateRight();
    // 0x6AB9A0 (control 12): the preview faces the front again.
    void OnRotateReset();
    // 0x6ABF60 (controls 13 / 14): the avatar view switches.
    void ToggleAvatarView();

    // --- the equipment slots ---
    // 0x6AB6E0: the equipment item nSlot (0 .. 12; not checked).
    CSOItem* GetEquipSlotObject(int nSlot)          { return &m_aEquipItems[nSlot]; }
    // 0x6AB850: the slot window nIndex (0 .. 12), NULL past it.
    CIFSlotWithHelp* GetEquipSlotWnd(unsigned int nIndex);
    // 0x6AB830: the shield-slot item (the ammunition) takes the quantity dwQuantity when it is there.
    void SetAmmunitionQuantity(DWORD dwQuantity);
    // 0x6AE4E0: nUsed of the ammunition in the shield slot are spent; the slot empties at 0.
    void ConsumeAmmunition(int nUsed);
    // 0x6AE1B0: the equipment slot nSlot takes a copy of pItem; a two-handed weapon blocks the
    // shield slot with its picture.
    void UpdateEquipSlot(int nSlot, CSOItem* pItem);
    // 0x6AB870: the tooltip context of the first eight slots.
    void SetSlotTooltipContext(int nContext);
    // 0x6AB8A0 / 0x6AB8C0: the slot window nSlot flashes (CIFSlotWithHelp::StartFlash1 / 2).
    void StartSlotFlash1(int nSlot);
    void StartSlotFlash2(int nSlot);
    // 0x6AB8E0: the slots whose item used a reinforce charge refresh their quantity state.
    void RefreshChangedItems();
    // 0x6ABD50: the repair cost of the repairable equipment in the first eight slots (the armor /
    // weapon / shield kinds; not the accessories).
    int  SumEquipmentRepairCost();
    // 0x6AC0A0: the Hwan bonus of the equipped items: the second parameter of every socket stone
    // SKILL_ITEM_ETC_SOCKET_STONE_HWAN_E_01 .. _03 in their magic options.
    int  GetHwanSocketBonus();
    // 0x6AB9C0: the first six equipment slots (0 .. 5, the armor) all hold items of TypeID3
    // byTypeId3 (the garment / armor set test).
    bool HasArmorSet(BYTE byTypeId3);
    // 0x6ABF80: byTypeId4 0: HasArmorSet(byTypeId3); else one equipment slot holds TypeID3
    // byTypeId3 / TypeID4 byTypeId4.
    bool HasEquipmentType(BYTE byTypeId3, BYTE byTypeId4);
    // 0x6AD0B0: every equipment and avatar item set to state 0 and every slot picture cleared.
    void ClearEquipment();

    // --- the avatar slots ---
    // 0x6AB780: the avatar slot window nIndex (0 .. 4), NULL past it.
    CIFSlotWithHelp* GetAvatarSlotWnd(unsigned int nIndex);
    // 0x6AB800: the avatar item nSlot, NULL from 5 on.
    CSOItem* GetAvatarSlotItem(int nSlot);
    // 0x6AB7D0: the avatar slot (0 .. 4) whose item is pItem, -1.
    int  GetAvatarItemIndex(CSOItem* pItem);
    // 0x6AB7A0: no avatar item.
    BYTE AreAvatarSlotsEmpty();
    // 0x6AB700: the avatar slot window whose item is the same item as avatar item nSlot (0 .. 4).
    CIFSlotWithHelp* FindMatchingEquippedSlot(unsigned int nSlot);
    // 0x6AE5B0: avatar item bySlot takes a copy of pItem; its slot window (by the item kind) shows
    // it. A dress may block the attachment slot; a devil spirit fills the skill strip.
    void SetAvatarSlotItem(BYTE bySlot, CSOItem* pItem);
    // 0x6AEA80: the avatar items are emptied and refilled from the local player's avatar items,
    // which the player then drops.
    void RefreshAvatarEquipment();

    // --- the views ---
    // 0x6AC080: the avatar view on / off (the slots follow on a change).
    void SetAvatarMode(BYTE bAvatarMode);
    // 0x6ABDE0: the equipment or the avatar slots (and their buttons, the skill strip) are shown.
    void UpdateSlotVisibility();
    // 0x6ABA20: the skill strip shown / hidden; hiding first takes its skills off the quick slots.
    void ShowEquipSkills(BYTE bShow);
    // 0x6ABA50: the help overlay (a CIFPopupWnd, id 500, created on first use in the parent).
    CGWnd* GetHelpOverlay();

    // --- the preview ---
    // 0x6ABC50: the preview takes the local character's model and equipment, idles at the origin;
    // the player mini info redraws its portrait.
    void UpdateCharacterPreview();
    // 0x6AB690: the preview model's per-frame update (active, 1 ms).
    void UpdatePreviewModel();

    // --- static helpers ---
    // 0x6ABCD0: the avatar slot of an avatar item type word: TypeID3 13 -> TypeID4 - 1, TypeID3 14
    // -> TypeID4 + 3; 0 for anything else.
    static BYTE GetAvatarSlotIndex(WORD wTypeBits);

public:
    CCObjCharacter      m_preview;                          // +0x36C the preview character (no owner)
    D3DLIGHT9           m_light;                            // +0x510 the preview's directional light
    float               m_fPreviewYaw;                      // +0x578 the preview's yaw (the rotate buttons)
    DWORD               m_adw57C[6];                        // +0x57C (not touched by the class)
    IDirect3DTexture9*  m_apEquipSlotTextures[EQUIP_SLOT_COUNT];    // +0x594 the slot backgrounds
    DWORD               m_adw5C8[2];                        // +0x5C8 (not touched by the class)
    IDirect3DTexture9*  m_apAvatarSlotTextures[AVATAR_SLOT_COUNT];  // +0x5D0
    CIFSlotWithHelp*    m_apAvatarSlots[AVATAR_SLOT_COUNT]; // +0x5E4 controls 113..117
    CSOItem             m_aAvatarItems[AVATAR_SLOT_COUNT];  // +0x5F8
    BYTE                m_bAvatarMode;                      // +0xF08 the avatar view is shown
    BYTE                m_padF09[3];                        // +0xF09
    CIFEquipSkillSlotWnd* m_pSkillStrip;                    // +0xF0C control 500
    CSOItem             m_aEquipItems[EQUIP_SLOT_COUNT];    // +0xF10
    CIFSlotWithHelp**   m_ppEquipSlots;                     // +0x26A0 the 13 slot windows (operator new, freed by the dtor)
    CIFWnd*             m_pRotateLeftButton;                // +0x26A4 control 10
    CIFWnd*             m_pRotateRightButton;               // +0x26A8 control 11
    CIFWnd*             m_pRotateResetButton;               // +0x26AC control 12
    CIFWnd*             m_pAvatarViewButton;                // +0x26B0 control 13
    CIFWnd*             m_pEquipViewButton;                 // +0x26B4 control 14
    CGWnd*              m_pHelpOverlay;                     // +0x26B8 GetHelpOverlay
    DWORD               m_dw26BC;                           // +0x26BC (not touched by the class)

private:
    CIFEquipment(const CIFEquipment&);            // not defined
    CIFEquipment& operator=(const CIFEquipment&); // not defined
};

C_ASSERT(sizeof(CIFEquipment) == 0x26C0);
C_ASSERT(offsetof(CIFEquipment, m_preview)              == 0x36C);
C_ASSERT(offsetof(CIFEquipment, m_light)                == 0x510);
C_ASSERT(offsetof(CIFEquipment, m_fPreviewYaw)          == 0x578);
C_ASSERT(offsetof(CIFEquipment, m_apEquipSlotTextures)  == 0x594);
C_ASSERT(offsetof(CIFEquipment, m_apAvatarSlotTextures) == 0x5D0);
C_ASSERT(offsetof(CIFEquipment, m_apAvatarSlots)        == 0x5E4);
C_ASSERT(offsetof(CIFEquipment, m_aAvatarItems)         == 0x5F8);
C_ASSERT(offsetof(CIFEquipment, m_bAvatarMode)          == 0xF08);
C_ASSERT(offsetof(CIFEquipment, m_pSkillStrip)          == 0xF0C);
C_ASSERT(offsetof(CIFEquipment, m_aEquipItems)          == 0xF10);
C_ASSERT(offsetof(CIFEquipment, m_ppEquipSlots)         == 0x26A0);
C_ASSERT(offsetof(CIFEquipment, m_pAvatarViewButton)    == 0x26B0);
C_ASSERT(offsetof(CIFEquipment, m_pHelpOverlay)         == 0x26B8);

// 0x00EEA75C: the CIFEquipment runtime-class record (defined in CIFEquipment.cpp).
extern SGWndRuntimeClass g_CIFEquipmentRuntimeClass;
