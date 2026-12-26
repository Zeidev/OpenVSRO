#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString, LMap
#include "CIFWnd.h"

struct SGWndRuntimeClass;
class CIFMessageBox;
class CIFCosInfoSlot;

// CIFCOSInfo (RTTI .?AVCIFCOSInfo@@, IFCOSInfo.cpp): the information page of the COS window
// (CIFCOS control 121, resinfo\ifcosinfo.txt): the COS name with its rename button, the health bar,
// for a growth pet (COS type 3) the hunger bar, the experience bar, the level and the stats (shown
// grey while it is hungry), for an ability pet (type 2) the remaining lifetime of its summon item and
// the status rows (CIFCosInfoSlot: the skill cooldown, the inventory time) stacked 35 pixels apart.
// The rename runs through an input box (control 1000) and a confirmation box; the confirmed name is
// sent with request 0x7117. sizeof 0x3B4 (the factory CreateObject 0x7A5D20 allocates 948 bytes).
// Runtime-class record 0xEEC088 (registered at 0xD71320, deleter 0x7A2E20), base CIFWnd.
//
// Primary vtable 0xDBABD4 (CIFWnd's 49 slots); overrides:
//   0 0x7A5BF0 GetClassMetadataAddress   1 0x7A5C10 GetClassMetadataValue   2 0x7A5D00 ~CIFCOSInfo
//   3 0x7A2E40 GetSharedDispatchMetadata 10 0x7A48D0 OnCreate               12 0x7A55F0 UpdateChildrenAndOrder
//  13 0x7A2E50 DispatchEnabledPhases (a jump to CIFWnd's)
// Secondary (CTextBoard, 0xDBAB8C): only slot 0 (dtor thunk).
// Message map 0xDBAA28 (entries 0xEBE530.., filled by the dynamic initializer 0xD71350):
//   click on 26 BeginRename (0x7A4500)   0x8075 OnRenameInputResult (0x7A4550)
//   0x8077 OnRenameConfirmed (0x7A4170)
class CIFCOSInfo : public CIFWnd
{
public:
    enum
    {
        CONTROL_RENAME          = 26,
        CONTROL_NAME            = 27,
        CONTROL_HEALTH_GAUGE    = 35,
        CONTROL_HUNGER_GAUGE    = 36,
        CONTROL_EXP_GAUGE       = 37,
        CONTROL_HEALTH_TEXT     = 41,
        CONTROL_HUNGER_TEXT     = 43,
        CONTROL_EXP_TEXT        = 45,
        CONTROL_LIFETIME        = 52,
        CONTROL_LEVEL           = 65,
        CONTROL_STAT_HP         = 66,   // wStat4C
        CONTROL_PHYS_ATTACK     = 67,   // dwField38 ~ dwField3C
        CONTROL_PHYS_DEFENCE    = 68,   // wStat48
        CONTROL_STAT_MP         = 76,   // wStat4E
        CONTROL_MAG_ATTACK      = 77,   // dwField40 ~ dwField44
        CONTROL_MAG_DEFENCE     = 78,   // wStat4A
        CONTROL_DETAIL_HIDDEN   = 100,  // shown instead of the details of a non-growth COS
        CONTROL_STATUS_SLOT     = 200,  // 200.. the status rows
        CONTROL_RENAME_INPUT    = 1000, // the rename input box (CIFMessageBox)
        CONTROL_RENAME_CONFIRM  = 1001, // the rename confirmation (a simple message box)
    };
    // SCOSInfo::byType.
    enum
    {
        COS_TYPE_ABILITY        = 2,    // tied to a summon item with a lifetime
        COS_TYPE_GROWTH         = 3,    // hunger, experience, level and stats
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x7A5BF0): the CIFCOSInfo runtime-class record (0xEEC088).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7A5C10): the record's +0x0C dword (0xEEC094, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7A5AF0 (scalar deleting 0x7A5D00 frees through MemCacheFree).
    virtual ~CIFCOSInfo();
    // slot 3 (0x7A2E40): the message map 0xDBAA28.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x7A48D0): the layout, the default name, the rename button disabled, RefreshPetInfo.
    // AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x7A55F0): every frame: the health, hunger, lifetime and status rows (not CIFWnd's
    // update).
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x7A2E50): CIFWnd's draw.
    virtual int DispatchEnabledPhases();

public:
    // 0x7A5C20
    CIFCOSInfo();

    // 0x7A5D20: factory create entry of the runtime-class record: MemCacheAlloc(0x3B4) + ctor; NULL
    // when the allocation fails.
    static CIFCOSInfo* CreateObject();
    // 0x7A2E20: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFCOSInfo* pObject);

    // 0x7A3510 (CIFCOS 0x79FC20; returned through a hidden pointer): the COS shown.
    DWORD GetCosId() const { return m_dwCosId; }

    // 0x7A5610 (CIFCOS 0x79FC20): show the COS dwCosId: the controls of its type, the status rows of
    // an ability pet, the details of a growth pet. 0 dwCosId (or no local player) only forgets the
    // COS; 0 when the COS is unknown.
    bool SetPet(DWORD dwCosId);
    // 0x7A3E60 (also packet 0x8AA340): the name (or the default title; an unnamed ability / growth pet
    // may be renamed), health, hunger, stats and experience.
    void RefreshPetInfo();
    // 0x7A3F20 (packet 0x8AA340): the name (or the default title; an unnamed growth pet may be
    // renamed).
    void RefreshPetName();
    // 0x7A2E60: the health bar and "<hp>/<max> (<percent>%)" (the max from the character data).
    void UpdateHealth();
    // 0x7A2FC0 (also 0x810560): the hunger bar and "<percent>% (<hunger>)".
    void UpdateHunger();
    // 0x7A30A0 (also packet 0x8AA340): the experience bar and "<exp>/<max> (<percent>%)";
    // bLevelUp also the level.
    void UpdateHpAndLevelDisplay(bool bLevelUp);
    // 0x7A3200 (also SCOSInfo 0x9A0D70): the level and the stats (grey while hungry).
    void UpdateStatTexts();
    // 0x7A3BD0: an ability pet: the remaining time of its summon item.
    void UpdateRemainingLifetime();
    // 0x7A4FC0 (also packet 0x89F710): delete every status row; the next row goes to the top.
    void ClearStatusSlots();
    // 0x7A5420 (also packets 0x899CF0 / 0x899E60 / 0x8A5360): the status rows anew: the skill
    // cooldown (when one runs), then each inventory timed entry.
    void BuildStatusSlots();
    // 0x7A52A0: the times of the status rows.
    void UpdateStatusSlots();

    // --- message-map handlers ---
    // 0x7A4500 (click on 26): the rename input box (the old box is deleted first).
    void BeginRename();
    // 0x7A4550 (0x8075): the rename input box closed: "ok" with a valid name (2..12 narrow
    // characters, the name filter) asks for confirmation; an invalid name is announced (the box stays).
    int  OnRenameInputResult(CIFMessageBox* pBox, int nResult);
    // 0x7A4170 (0x8077): the confirmation closed: "yes" sends the new name (0x7117). The box goes.
    int  OnRenameConfirmed(DWORD wParam, int nResult);

private:
    // 0x7A3520: the details of a growth pet shown, otherwise control 100.
    void UpdateDetailVisibility();
    // 0x7A37D0: delete the rename box: the input box is scheduled for deletion, the confirmation
    // closed; 0 for a box of another id (kept).
    bool CloseMessageBox();
    // 0x7A3DC0: the name text (27).
    void SetPetNameText(const LWString& strName);
    // 0x7A4350: the rename box nControlId (1000 input, 1001 confirmation); 0 when the old box stays.
    bool CreateRenameDialog(int nControlId);

public:
    DWORD                   m_dwCosId;          // +0x36C the COS shown
    BYTE                    m_bGrowthPet;       // +0x370 the COS is a growth pet (type 3)
    BYTE                    m_abyPad371[3];
    CIFMessageBox*          m_pMsgBox;          // +0x374 the rename box (input or confirmation)
    LWString                m_strNewName;       // +0x378 the name waiting for confirmation
    LMap<int, CIFCosInfoSlot*>::Type m_mapStatusSlots;   // +0x394 status kind -> row
    RECT                    m_rcNextSlot;       // +0x3A0 {x, y, cx, cy} of the next row (y += 35 first)
    int                     m_nStatusSlotCount; // +0x3B0 rows created (control id 200 + n)

private:
    CIFCOSInfo(const CIFCOSInfo&);            // not defined
    CIFCOSInfo& operator=(const CIFCOSInfo&); // not defined
};

C_ASSERT(sizeof(CIFCOSInfo) == 0x3B4);
C_ASSERT(offsetof(CIFCOSInfo, m_dwCosId)         == 0x36C);
C_ASSERT(offsetof(CIFCOSInfo, m_bGrowthPet)      == 0x370);
C_ASSERT(offsetof(CIFCOSInfo, m_pMsgBox)         == 0x374);
C_ASSERT(offsetof(CIFCOSInfo, m_strNewName)      == 0x378);
C_ASSERT(offsetof(CIFCOSInfo, m_mapStatusSlots)  == 0x394);
C_ASSERT(offsetof(CIFCOSInfo, m_rcNextSlot)      == 0x3A0);
C_ASSERT(offsetof(CIFCOSInfo, m_nStatusSlotCount) == 0x3B0);

// 0x00EEC088: the CIFCOSInfo runtime-class record (defined in CIFCOSInfo.cpp).
extern SGWndRuntimeClass g_CIFCOSInfoRuntimeClass;
