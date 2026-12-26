#pragma once

#include <stddef.h>           // offsetof
#include "CIFWnd.h"

class CIFButton;
class CIFGauge;
class CIFStatic;
struct SGWndRuntimeClass;

// CIFPlayerInfo (RTTI .?AVCIFPlayerInfo@@): the character window's player page (layout
// resinfo\ifplayerinfo_trijob2.txt): name, level, experience, stat points with the STR / INT buttons,
// the training camp rank, HP / MP with their gauges, the derived stats and balances, and the job (alias,
// icon, name, grade, job experience). sizeof 0x3DC (the factory 0x6B8450 allocates 988 bytes).
// Runtime-class record 0xEEA7E8 (registered at 0xD6C790, deleter 0x6B81C0), base CIFWnd.
//
// Primary vtable 0xDA7A6C (CIFWnd's layout); overrides:
//   0 0x6B82E0 GetClassMetadataAddress   1 0x6B8440 GetClassMetadataValue
//   2 0x6B84C0 ~CIFPlayerInfo            3 0x6B8200 GetSharedDispatchMetadata (map 0xDA7A14)
//  10 0x6B84E0 OnCreate                 12 0x6B8910 UpdateChildrenAndOrder
//  23 0x6B8310 SetVisible
class CIFPlayerInfo : public CIFWnd
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x6B82E0): the CIFPlayerInfo runtime-class record (0xEEA7E8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6B8440): the record's +0x0C dword (0xEEA7F4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6B82F0 (scalar deleting 0x6B84C0 frees through MemCacheFree).
    virtual ~CIFPlayerInfo();
    // slot 3 (0x6B8200): the message map 0xDA7A14.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x6B84E0): the layout, the controls, the disabled pictures of the stat buttons, the
    // gauges empty, the derived stats. AL=1 (CIFWnd's OnCreate is not called).
    virtual char OnCreate(int nParam);
    // slot 12 (0x6B8910): while shown with a local player: every value of the page.
    virtual void UpdateChildrenAndOrder();
    // slot 23 (0x6B8310): shown with a local player of some strength: the gauges jump to a start value.
    // Then CIFWnd's.
    virtual int SetVisible(unsigned char bVisible);

public:
    // 0x6B8210
    CIFPlayerInfo();

    // 0x6B8450: factory create entry of the runtime-class record: MemCacheAlloc(0x3DC) + ctor; NULL
    // when the allocation fails.
    static CIFPlayerInfo* CreateObject();
    // 0x6B81C0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFPlayerInfo* pObject);

    // --- message-map handlers (0xDA7A14) ---
    // 0x6B83F0 / 0x6B8410: the STR / INT button: a stat point into STR / INT
    // (CGInterface::SendStatIncrease from window 75).
    void OnIncreaseStr();
    void OnIncreaseInt();

    enum
    {
        CONTROL_NAME          = 1,
        CONTROL_LEVEL         = 2,
        CONTROL_EXP           = 5,
        CONTROL_EXP_MAX       = 7,
        CONTROL_STAT_POINTS   = 9,
        CONTROL_HP            = 12,
        CONTROL_MP            = 13,
        CONTROL_INT_BUTTON    = 14,
        CONTROL_STR_BUTTON    = 15,
        CONTROL_STR           = 18,
        CONTROL_INT           = 19,
        CONTROL_HP_GAUGE      = 20,
        CONTROL_MP_GAUGE      = 21,
        CONTROL_PHY_ATTACK    = 34,
        CONTROL_PHY_DEFENSE   = 35,
        CONTROL_PHY_BALANCE   = 36,
        CONTROL_HIT_RATE      = 37,
        CONTROL_MAG_ATTACK    = 42,
        CONTROL_MAG_DEFENSE   = 43,
        CONTROL_MAG_BALANCE   = 44,
        CONTROL_PARRY_RATE    = 45,
        CONTROL_CAMP_ROW      = 50,
        CONTROL_CAMP_RANK     = 51,
        CONTROL_JOB_ALIAS     = 70,
        CONTROL_JOB_ICON      = 71,
        CONTROL_JOB_NAME      = 72,
        CONTROL_JOB_GRADE     = 73,
        CONTROL_JOB_GAUGE     = 74,
        CONTROL_JOB_EXP       = 75,
    };

public:
    CIFStatic*          m_pLevelText;           // +0x36C control 2
    CIFStatic*          m_pExpText;             // +0x370 control 5
    CIFStatic*          m_pExpMaxText;          // +0x374 control 7
    CIFStatic*          m_pStatPointsText;      // +0x378 control 9
    CIFStatic*          m_pCampRankText;        // +0x37C control 51
    CIFWnd*             m_pCampRow;             // +0x380 control 50
    CIFStatic*          m_pHpText;              // +0x384 control 12
    CIFStatic*          m_pStrengthText;        // +0x388 control 18
    CIFStatic*          m_pMpText;              // +0x38C control 13
    CIFStatic*          m_pIntellectText;       // +0x390 control 19
    CIFButton*          m_pStrengthButton;      // +0x394 control 15
    CIFButton*          m_pIntellectButton;     // +0x398 control 14
    CIFGauge*           m_pHpGauge;             // +0x39C control 20
    CIFGauge*           m_pMpGauge;             // +0x3A0 control 21
    CIFStatic*          m_pPhyAttackText;       // +0x3A4 control 34
    CIFStatic*          m_pPhyDefenseText;      // +0x3A8 control 35
    CIFStatic*          m_pPhyBalanceText;      // +0x3AC control 36
    CIFStatic*          m_pHitRateText;         // +0x3B0 control 37
    CIFStatic*          m_pMagAttackText;       // +0x3B4 control 42
    CIFStatic*          m_pMagDefenseText;      // +0x3B8 control 43
    CIFStatic*          m_pMagBalanceText;      // +0x3BC control 44
    CIFStatic*          m_pParryRateText;       // +0x3C0 control 45
    CIFStatic*          m_pJobAliasText;        // +0x3C4 control 70
    CIFWnd*             m_pJobIcon;             // +0x3C8 control 71
    CIFStatic*          m_pJobNameText;         // +0x3CC control 72
    CIFStatic*          m_pJobGradeText;        // +0x3D0 control 73
    CIFStatic*          m_pJobExpText;          // +0x3D4 control 75
    CIFGauge*           m_pJobExpGauge;         // +0x3D8 control 74

private:
    CIFPlayerInfo(const CIFPlayerInfo&);            // not defined
    CIFPlayerInfo& operator=(const CIFPlayerInfo&); // not defined
};

C_ASSERT(sizeof(CIFPlayerInfo) == 0x3DC);
C_ASSERT(offsetof(CIFPlayerInfo, m_pLevelText)       == 0x36C);
C_ASSERT(offsetof(CIFPlayerInfo, m_pCampRow)         == 0x380);
C_ASSERT(offsetof(CIFPlayerInfo, m_pStrengthButton)  == 0x394);
C_ASSERT(offsetof(CIFPlayerInfo, m_pHpGauge)         == 0x39C);
C_ASSERT(offsetof(CIFPlayerInfo, m_pPhyAttackText)   == 0x3A4);
C_ASSERT(offsetof(CIFPlayerInfo, m_pParryRateText)   == 0x3C0);
C_ASSERT(offsetof(CIFPlayerInfo, m_pJobAliasText)    == 0x3C4);
C_ASSERT(offsetof(CIFPlayerInfo, m_pJobExpGauge)     == 0x3D8);

// 0x00EEA7E8: the CIFPlayerInfo runtime-class record (defined in CIFPlayerInfo.cpp).
extern SGWndRuntimeClass g_CIFPlayerInfoRuntimeClass;
