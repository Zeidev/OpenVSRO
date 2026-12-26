#pragma once

#include <stddef.h>           // offsetof
#include "CIFStatic.h"

struct SGWndRuntimeClass;
class CBufRender;
class CIFButton;
class CIFGauge;
class CIFSelectableArea;
class CIFDecoratedStatic;

// CIFPlayerMiniInfo (RTTI .?AVCIFPlayerMiniInfo@@, IFPlayerMiniInfo.cpp): the local player's info panel
// at the top left (CGInterface window 11, layout resinfo\ifplayerminiinfo.txt): the 3D face portrait
// (control 12, drawn into a 128 x 128 render target from the equipment window's preview model), the
// name, level, HP / MP texts and gauges, the stat points button (34), the party leader icon (14), the
// Hwan (berserk) gauge with its five orbs (7..11), flames (40..44) and release button (13), the
// ability page (toggle 20: the attack / defence / rate / balance texts), the PK penalty, fortress
// rank and fortress status icons with their tooltips (50 / 60 / 70) and the low HP / MP blink
// windows (77 / 78) with their alarm sound; it hosts the pet mini info (100). sizeof 0x470 (the
// factory CreateObject 0x7B54C0 allocates 1136 bytes). Runtime-class record 0xEEC248 (registered at
// 0xD71D30, deleter 0x7B49C0), base CIFStatic.
//
// Primary vtable 0xDBD4CC (CIFStatic's 52 slots); overrides:
//   0 0x7B4B00 GetClassMetadataAddress   1 0x7B54B0 GetClassMetadataValue   2 0x7B6080 ~CIFPlayerMiniInfo
//   3 0x7B49F0 GetSharedDispatchMetadata 5 0x7B7580 OnTimer                10 0x7B5600 OnCreate
//  12 0x7B7C60 UpdateChildrenAndOrder   13 0x7B4B10 DispatchEnabledPhases  23 0x7B4F10 SetVisible
//  30 0x7B4BE0 StubReturnZero30 (a click selects the local player)
// Secondary (CTextBoard): only slot 0 0x7B54A0 (dtor thunk).
// Message map 0xDBD474 (entries filled by the dynamic initializer 0xD71D40): message 0x801
// OnDeviceLost 0x7B4B20, 0x802 OnDeviceRestored 0x7B4B80, click on 34 OnStatPointsClicked 0x7B4C10,
// click on 20 OnAbilityToggleClicked 0x7B4C60, click on 13 OnHwanButtonClicked 0x7B4F00.
class CIFPlayerMiniInfo : public CIFStatic
{
public:
    enum
    {
        CONTROL_HP_GAUGE        = 0,
        CONTROL_MP_GAUGE        = 1,
        CONTROL_NAME            = 3,
        CONTROL_LEVEL           = 4,
        CONTROL_HP_TEXT         = 5,
        CONTROL_MP_TEXT         = 6,
        CONTROL_HWAN_ORB        = 7,        // 7 .. 11
        CONTROL_FACE            = 12,
        CONTROL_HWAN_BUTTON     = 13,
        CONTROL_PARTY_LEADER    = 14,
        CONTROL_KINDRED_ICON    = 15,
        CONTROL_ABILITY_TOGGLE  = 20,
        CONTROL_STAT_POINTS     = 34,
        CONTROL_HWAN_FLAME      = 40,       // 40 .. 44
        CONTROL_HWAN_FACE       = 45,
        CONTROL_HWAN_GLOW       = 46,
        CONTROL_PK_PENALTY      = 50,
        CONTROL_ICON_51         = 51,
        CONTROL_FORTRESS_RANK   = 60,
        CONTROL_FORTRESS_STATUS = 70,
        CONTROL_HP_LOW_BLINK    = 77,
        CONTROL_MP_LOW_BLINK    = 78,
        CONTROL_PET_MINI_INFO   = 100,
        CONTROL_TARGET_MARKER   = 200,

        HWAN_ORB_COUNT          = 5,
        ABILITY_LABEL_COUNT     = 11,
        FACE_TEXTURE_SIZE       = 128,
    };

    // The timers (CObjChild::AddTimer ids).
    enum
    {
        TIMER_HWAN_FLAMES       = 1,        // 50 ms: the flames' next frame
        TIMER_HWAN_FADE         = 2,        // a fifth of the Hwan time: the next orb fades out
        TIMER_FORTRESS          = 3,        // 1000 ms: the fortress countdowns
    };

    // --- CIFStatic slot overrides ---
    // slot 0 (0x7B4B00): the CIFPlayerMiniInfo runtime-class record (0xEEC248).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7B54B0): the record's +0x0C dword (0xEEC254, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7B5530 (scalar deleting 0x7B6080 frees through MemCacheFree).
    virtual ~CIFPlayerMiniInfo();
    // slot 3 (0x7B49F0): the message map 0xDBD474.
    virtual void* GetSharedDispatchMetadata();
    // slot 5 (0x7B7580): the Hwan flames / fade timers and the fortress countdown (TIMER_*).
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x7B5600): the layout and its controls, the face render target, the gauges, the Hwan
    // flames, the ability page hidden, the pet mini info hidden. AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x7B7C60): the stats of the local player (the first time all of them), the low HP /
    // MP blink and alarm, then the face portrait when it is dirty.
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x7B4B10): CIFWnd's draw (CIFStatic's text pass skipped).
    virtual int DispatchEnabledPhases();
    // slot 23 (0x7B4F10): the ability toggle follows, then CIFWnd's.
    virtual int SetVisible(unsigned char bVisible);
    // slot 30 (0x7B4BE0): the local player becomes the target. 1.
    virtual int StubReturnZero30(int arg1, int arg2, int arg3);

public:
    // 0x7B4A00
    CIFPlayerMiniInfo();

    // 0x7B54C0: factory create entry of the runtime-class record: MemCacheAlloc(0x470) + ctor; NULL
    // when the allocation fails.
    static CIFPlayerMiniInfo* CreateObject();
    // 0x7B49C0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFPlayerMiniInfo* pObject);

    // 0x7B4C00 (inlined by CIFEquipment): the face portrait is drawn again on the next update.
    void SetPortraitDirty()                   { m_bPortraitDirty = 1; }
    // 0x7B5410 (CIFApprenticeShip, CIFParty, the item mall): the face portrait's render target.
    CBufRender* GetFaceRender() const         { return m_pFaceRender; }

    // 0x7B4F40 (CGInterface 0x778AE0, InitializePlayerStats): bAnimate: the Hwan gauge burns (the
    // flames, the face and glow fade in; timer 2 fades the orbs over the Hwan time); otherwise the
    // orbs show the player's Hwan count and the release button shows with five.
    void SetHwanAnimation(BYTE bAnimate);
    // 0x7B5300 (packets): a running Hwan time ends: the shown orbs and flames, the face and glow fade
    // out.
    void StopHwanAnimation();
    // 0x7B53E0 (packets, RefreshFortressStatus): the fortress countdown timer on / off.
    void SetFortressTimer(BYTE bOn);
    // 0x7B5420 (CIFPetMiniInfo users): the pet mini info (100) shown / hidden; shown, it binds the
    // COS dwCosId.
    void ShowPetMiniInfo(BYTE bShow, DWORD dwCosId);
    // 0x7B5460 (packets): the pet mini info when it is shown, else NULL.
    CIFWnd* GetVisiblePetMiniInfo();
    // 0x7B5DB0 (packets, RefreshFortressRank): the fortress rank icon hidden, the kill counters reset.
    void HideFortressRank();
    // 0x7B5E80 (packets, RefreshFortressStatus): the fortress status icon hidden.
    void HideFortressStatus();
    // 0x7B5F40 (InitializePlayerStats): bAdvanced: the advanced (second) Hwan pictures.
    void SetAdvancedHwanPictures(BYTE bAdvanced);
    // 0x7B60A0 (packets): the PK penalty icon and its tooltip (daily PKs, penalty points).
    void RefreshPkPenaltyTooltip();
    // 0x7B62C0 (packets): the fortress war rank icon and its tooltip (kills, deaths).
    void RefreshFortressRank();
    // 0x7B69A0 (packets, OnTimer): the fortress of the guild during a war: the icon's tooltip (name,
    // owner guild, the entry and fort stone countdowns, notified at whole minutes, 90 and <= 30 s).
    void RefreshFortressStatus();

    // --- message-map handlers ---
    // 0x7B4B20: the device is lost: the face render target released, the face loses its texture. 1.
    int  OnDeviceLost(int nParam1, int nParam2);
    // 0x7B4B80: the device is back: a new face render target, the portrait redrawn. 1.
    int  OnDeviceRestored(int nParam1, int nParam2);
    // 0x7B4C10: the stat points button: the character panel (75) of the main popup.
    void OnStatPointsClicked();
    // 0x7B4C60: the ability page shown / hidden.
    void OnAbilityToggleClicked();
    // 0x7B4F00: the Hwan button releases the Hwan gauge (CGInterface::ReleaseHwanIfFull).
    void OnHwanButtonClicked();

private:
    // 0x7B5490 (inlined): the target marker (200) shown / hidden.
    void ShowTargetMarker(BYTE bShow);
    // 0x7B6FD0: every stat of the local player into the controls (the first update).
    void InitializePlayerStats();
    // 0x7B7740: the face of the equipment window's preview model into the face render target, with a
    // camera on the head and a grey directional light.
    void RenderPortrait();

public:
    // 0x7B4C00: RenderPortrait on the next update.
    void MarkPortraitDirty()                        { m_bPortraitDirty = 1; }

    CIFWnd*                 m_pTargetMarker;        // +0x380 control 200
    BYTE                    m_bStatsInitialized;    // +0x384 InitializePlayerStats ran
    BYTE                    m_abyPad385[3];
    CBufRender*             m_pFaceRender;          // +0x388 128 x 128 (operator new 0x28)
    BYTE                    m_bPortraitDirty;       // +0x38C RenderPortrait on the next update (ctor 1)
    BYTE                    m_abyPad38D[3];
    CIFButton*              m_pStatPointsButton;    // +0x390 control 34
    CIFGauge*               m_pHpGauge;             // +0x394 control 0
    CIFGauge*               m_pMpGauge;             // +0x398 control 1
    CIFWnd*                 m_pPartyLeaderIcon;     // +0x39C control 14
    CIFWnd*                 m_apHwanOrbs[HWAN_ORB_COUNT];   // +0x3A0 controls 7 .. 11
    CIFWnd*                 m_pHwanButton;          // +0x3B4 control 13
    CIFStatic*              m_pNameText;            // +0x3B8 control 3
    CIFStatic*              m_pLevelText;           // +0x3BC control 4
    CIFStatic*              m_pHpText;              // +0x3C0 control 5
    CIFStatic*              m_pMpText;              // +0x3C4 control 6
    CIFSelectableArea*      m_pFace;                // +0x3C8 control 12
    CIFWnd*                 m_pAbilityToggle;       // +0x3CC control 20
    CIFWnd*                 m_apAbilityLabels[ABILITY_LABEL_COUNT]; // +0x3D0 controls 21, 35, 36, 22 .. 27, 52, 53
    CIFStatic*              m_pStrengthText;        // +0x3FC control 37
    CIFStatic*              m_pIntellectText;       // +0x400 control 38
    CIFStatic*              m_pPhyAttackText;       // +0x404 control 28
    CIFStatic*              m_pPhyDefenseText;      // +0x408 control 29
    CIFStatic*              m_pMagAttackText;       // +0x40C control 30
    CIFStatic*              m_pMagDefenseText;      // +0x410 control 31
    CIFStatic*              m_pHitRateText;         // +0x414 control 32
    CIFStatic*              m_pParryRateText;       // +0x418 control 33
    CIFStatic*              m_pPhyBalanceText;      // +0x41C control 54
    CIFStatic*              m_pMagBalanceText;      // +0x420 control 55
    CIFWnd*                 m_pHwanFace;            // +0x424 control 45
    CIFWnd*                 m_pHwanGlow;            // +0x428 control 46
    CIFWnd*                 m_pPkPenaltyIcon;       // +0x42C control 50
    CIFWnd*                 m_pIcon51;              // +0x430 control 51 (hidden by OnCreate)
    CIFWnd*                 m_pFortressRankIcon;    // +0x434 control 60
    CIFWnd*                 m_pFortressStatusIcon;  // +0x438 control 70
    CIFDecoratedStatic*     m_apHwanFlames[HWAN_ORB_COUNT]; // +0x43C controls 40 .. 44
    DWORD                   m_dwHwanFadeStep;       // +0x450 the orbs faded out by timer 2
    BOOL                    m_bHpAlarm;             // +0x454 the HP is low (blink, alarm played)
    BOOL                    m_bMpAlarm;             // +0x458
    DWORD                   m_dwUnused45C;          // +0x45C (ctor 0)
    DWORD                   m_dwBlinkTime;          // +0x460 the low HP / MP blink position (ms)
    BYTE                    m_byUnused464;          // +0x464 (ctor 0)
    BYTE                    m_abyPad465[3];
    CIFWnd*                 m_pHpLowBlink;          // +0x468 control 77
    CIFWnd*                 m_pMpLowBlink;          // +0x46C control 78

private:
    CIFPlayerMiniInfo(const CIFPlayerMiniInfo&);            // not defined
    CIFPlayerMiniInfo& operator=(const CIFPlayerMiniInfo&); // not defined
};

C_ASSERT(sizeof(CIFPlayerMiniInfo) == 0x470);
C_ASSERT(offsetof(CIFPlayerMiniInfo, m_pTargetMarker)       == 0x380);
C_ASSERT(offsetof(CIFPlayerMiniInfo, m_pFaceRender)         == 0x388);
C_ASSERT(offsetof(CIFPlayerMiniInfo, m_bPortraitDirty)      == 0x38C);
C_ASSERT(offsetof(CIFPlayerMiniInfo, m_pHpGauge)            == 0x394);
C_ASSERT(offsetof(CIFPlayerMiniInfo, m_apHwanOrbs)          == 0x3A0);
C_ASSERT(offsetof(CIFPlayerMiniInfo, m_pHwanButton)         == 0x3B4);
C_ASSERT(offsetof(CIFPlayerMiniInfo, m_pFace)               == 0x3C8);
C_ASSERT(offsetof(CIFPlayerMiniInfo, m_apAbilityLabels)     == 0x3D0);
C_ASSERT(offsetof(CIFPlayerMiniInfo, m_pStrengthText)       == 0x3FC);
C_ASSERT(offsetof(CIFPlayerMiniInfo, m_pMagBalanceText)     == 0x420);
C_ASSERT(offsetof(CIFPlayerMiniInfo, m_pHwanFace)           == 0x424);
C_ASSERT(offsetof(CIFPlayerMiniInfo, m_pPkPenaltyIcon)      == 0x42C);
C_ASSERT(offsetof(CIFPlayerMiniInfo, m_pFortressStatusIcon) == 0x438);
C_ASSERT(offsetof(CIFPlayerMiniInfo, m_apHwanFlames)        == 0x43C);
C_ASSERT(offsetof(CIFPlayerMiniInfo, m_dwHwanFadeStep)      == 0x450);
C_ASSERT(offsetof(CIFPlayerMiniInfo, m_bHpAlarm)            == 0x454);
C_ASSERT(offsetof(CIFPlayerMiniInfo, m_dwBlinkTime)         == 0x460);
C_ASSERT(offsetof(CIFPlayerMiniInfo, m_pHpLowBlink)         == 0x468);
C_ASSERT(offsetof(CIFPlayerMiniInfo, m_pMpLowBlink)         == 0x46C);

// 0x00EEC248: the CIFPlayerMiniInfo runtime-class record (defined in CIFPlayerMiniInfo.cpp).
extern SGWndRuntimeClass g_CIFPlayerMiniInfoRuntimeClass;
