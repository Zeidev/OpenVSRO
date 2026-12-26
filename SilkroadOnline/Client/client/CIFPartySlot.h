#pragma once

#include <stddef.h>           // offsetof
#include "CIFWnd.h"

struct SGWndRuntimeClass;
struct SPartyMember;
class CIFStatic;
class CIFGauge;
class CIFSelectableArea;

// CIFPartySlot (RTTI .?AVCIFPartySlot@@, IFPartySlot.cpp): one member row of the party panel
// (resinfo\ifpartyslot.txt): the face, the kindred icon (control 10), the name (11), the guild (14),
// the level (13), the HP / MP gauges (16 / 17) and the ban / leave button (18). sizeof 0x39C (the
// factory CreateObject 0x6D7480 allocates 924 bytes). Runtime-class record 0xEEADF0 (registered at
// 0xD6D230, deleter 0x6D7270), base CIFWnd.
//
// Primary vtable 0xDA91D4 (CIFWnd's 49 slots); overrides:
//   0 0x6D72E0 GetClassMetadataAddress   1 0x6D7470 GetClassMetadataValue   2 0x6D7D60 ~CIFPartySlot
//   3 0x6D7290 GetSharedDispatchMetadata 10 0x6D7BE0 OnCreate             12 0x6D72F0 UpdateChildrenAndOrder
// Secondary (CTextBoard, 0xDA918C): only slot 0 0x6D7460 (dtor thunk).
// Message map 0xDA917C (entries 0xEB9350, handler filled by the dynamic initializer 0xD6D260):
//   control 18 -> OnBanButton (0x6D74F0).
class CIFPartySlot : public CIFWnd
{
public:
    enum
    {
        CONTROL_FACE        = 9,
        CONTROL_KINDRED     = 10,
        CONTROL_NAME        = 11,
        CONTROL_FRAME       = 12,
        CONTROL_LEVEL       = 13,
        CONTROL_GUILD       = 14,
        CONTROL_BACKGROUND  = 15,
        CONTROL_HP          = 16,
        CONTROL_MP          = 17,
        CONTROL_BAN         = 18,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x6D72E0): the CIFPartySlot runtime-class record (0xEEADF0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6D7470): the record's +0x0C dword (0xEEADFC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6D7B20 (scalar deleting 0x6D7D60 frees through MemCacheFree): the
    // shared face picture is released.
    virtual ~CIFPartySlot();
    // slot 3 (0x6D7290): the message map 0xDA917C.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x6D7BE0): the layout, the controls, the face picture; the row starts empty. AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x6D72F0): the local player's row follows the local character's HP / MP every frame;
    // the face follows the player mini info (own row) or the member's quick party slot. CIFWnd's
    // update (the text-board fade) is not called.
    virtual void UpdateChildrenAndOrder();

public:
    // 0x6D72A0
    CIFPartySlot();

    // 0x6D7480: factory create entry of the runtime-class record: MemCacheAlloc(0x39C) + ctor; NULL
    // when the allocation fails.
    static CIFPartySlot* CreateObject();
    // 0x6D7270: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFPartySlot* pObject);

    // --- message-map handler ---
    // 0x6D74F0 (control 18): the button reports the row's own control id to the party panel.
    void OnBanButton();

    // 0x6D7520: the row is emptied: every control hidden, the texts grey, no member.
    void Reset();
    // 0x6D7680: the row shows the party member *pMember: gauges, face, kindred icon, name (with "*"
    // in a matching party), level, guild, and the ban (leader) / leave (own row) button.
    void SetMember(const SPartyMember* pMember);

private:
    // The face of the player dwPlayerId: the player mini info's portrait for the local character,
    // else the member's quick party slot face.
    void UpdateFace(DWORD dwPlayerId);

public:
    BYTE                m_byReserved36C;    // +0x36C ctor 0, not read
    DWORD               m_dwPlayerId;       // +0x370 the member shown (0: none)
    DWORD               m_dwModelId;        // +0x374 its character model
    CIFStatic*          m_pName;            // +0x378 control 11
    CIFStatic*          m_pGuildName;       // +0x37C control 14
    CIFWnd*             m_pFrame;           // +0x380 control 12
    CIFStatic*          m_pLevel;           // +0x384 control 13
    CIFGauge*           m_pHPGauge;         // +0x388 control 16
    CIFGauge*           m_pMPGauge;         // +0x38C control 17
    // +0x390 control 9. Its type is inferred from the +0x380 picture slot OnCreate fills directly
    // (CIFSelectableArea::m_pSelectedTexture).
    CIFSelectableArea*  m_pFace;
    CIFWnd*             m_pBanButton;       // +0x394 control 18
    BYTE                m_bLocalPlayer;     // +0x398 the row shows the local player (gauges per frame)

private:
    CIFPartySlot(const CIFPartySlot&);            // not defined
    CIFPartySlot& operator=(const CIFPartySlot&); // not defined
};

C_ASSERT(sizeof(CIFPartySlot) == 0x39C);
C_ASSERT(offsetof(CIFPartySlot, m_dwPlayerId)   == 0x370);
C_ASSERT(offsetof(CIFPartySlot, m_pName)        == 0x378);
C_ASSERT(offsetof(CIFPartySlot, m_pFrame)       == 0x380);
C_ASSERT(offsetof(CIFPartySlot, m_pHPGauge)     == 0x388);
C_ASSERT(offsetof(CIFPartySlot, m_pFace)        == 0x390);
C_ASSERT(offsetof(CIFPartySlot, m_pBanButton)   == 0x394);
C_ASSERT(offsetof(CIFPartySlot, m_bLocalPlayer) == 0x398);

// 0x00EEADF0: the CIFPartySlot runtime-class record (defined in CIFPartySlot.cpp).
extern SGWndRuntimeClass g_CIFPartySlotRuntimeClass;
