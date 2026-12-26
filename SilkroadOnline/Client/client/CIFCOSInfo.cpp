#include "CIFCOSInfo.h"
#include "CIFCosInfoSlot.h"
#include "CIFButton.h"
#include "CIFGauge.h"
#include "CIFMessageBox.h"                      // the rename boxes, g_CIFMessageBoxRuntimeClass
#include "CIFMainPopup.h"
#include "CIFInventory.h"                       // the summon item of an ability pet
#include "CSOItem.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CICPlayer.h"                          // g_pLocalPlayer: the COS manager
#include "CCOSDataMgr.h"
#include "SCOSInfo.h"
#include "SCosCooldown.h"
#include "CGlobalDataManager.h"                 // g_GlobalDataManager: the character data (max health)
#include "Data/CCharacterData.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CGame.h"                              // g_pMainFrame: the name filter; BeginNetRequest / SendNetMessage
#include "BSLib/Util/StringCheck.h"             // CStringCheck::IsAllowedName (0x8C3CB0)
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer
#include "StringConvert.h"                      // WideToLString
#include "SGWndRuntimeClass.h"
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <stdlib.h>                             // _countof
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC088 (registered at 0xD71320): "CIFCOSInfo", sizeof 0x3B4, base CIFWnd.
SGWndRuntimeClass g_CIFCOSInfoRuntimeClass("CIFCOSInfo", CIFCOSInfo::CreateObject, CIFCOSInfo::DestroyObject,
                                           &g_CIFWndRuntimeClass, sizeof(CIFCOSInfo), 0);

// 0xDBAA28: the CIFCOSInfo message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFCOSInfo, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 26, 26, MSGSIG_V, CIFCOSInfo::BeginRename)                          // 0x7A4500
    MSGMAP_ENTRY(0x8075, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFCOSInfo::OnRenameInputResult)   // 0x7A4550
    MSGMAP_ENTRY(0x8077, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFCOSInfo::OnRenameConfirmed)     // 0x7A4170
END_MSGMAP()

namespace
{
    const char* const    s_szLayout          = "resinfo\\ifcosinfo.txt";
    const char* const    s_szSectionCreate   = "Create";
    const char* const    s_szSourceFile      = "D:\\vss-od\\Silkroad\\Client\\client\\IFCOSInfo.cpp";
    const int            ASSERT_LINE_MSGBOX  = 617;
    const char* const    s_szParamCosGid     = "cos_gid";
    const char* const    s_szParamString     = "string";
    const wchar_t* const s_szDefaultTitle    = L"UIIT_STT_COSNEWUI_TITLE";      // off_DA4744
    const wchar_t* const s_szConfirmBox      = L"UIIT_STT_CONFIRM_BOX";         // off_D89140
    const wchar_t* const s_szNotRevisable    = L"UIIT_MSG_COSPET_NOTREVISION_NAME";
    const wchar_t* const s_szChooseName      = L"UIIT_MSG_COSPET_CHOOSE_NAME";
    const wchar_t* const s_szDay             = L"PARAM_DAY";                    // off_DA2A60
    const wchar_t* const s_szHour            = L"PARAM_HOUR";                   // off_D90028
    const wchar_t* const s_szMinute          = L"PARAM_MINUTE";                 // off_D824E8

    const WORD  OPCODE_COS_RENAME       = 0x7117;   // dwCosGid, the new name (narrow)
    const int   SYSMSG_INVALID_PET_NAME = 17422;
    const DWORD SYSMSG_COLOR            = 0xFFDBC99B;
    const DWORD STAT_COLOR_HUNGRY       = 0xFF999999;
    const DWORD STAT_COLOR_NORMAL       = 0xFFFFFFFF;
    const WORD  HUNGER_FULL             = 10000;
    const WORD  COS_HUNGRY_LIMIT        = 3000;     // SCOSInfo::wHunger at or below: hungry
    const int   PET_NAME_MIN            = 2;        // narrow characters
    const int   PET_NAME_MAX            = 12;
    const RECT  kRenameBoxRect          = { 0, 0, 280, 144 };
    const int   STATUS_SLOT_X           = 26;
    const int   STATUS_SLOT_Y           = 80;
    const int   STATUS_SLOT_CX          = 280;
    const int   STATUS_SLOT_CY          = 28;
    const int   STATUS_SLOT_STEP        = 35;
    const BYTE  LISTBUTTONS_YES_NO      = 1;
    const __int64 MS_PER_DAY            = 86400000;
    const DWORD MS_PER_HOUR             = 3600000;
    const DWORD MS_PER_MINUTE           = 60000;

    // The text of the UIIT_ / PARAM_ key pszKey.
    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    // The COS dwCosId of the local player (NULL when unknown).
    SCOSInfo* FindCos(DWORD dwCosId)
    {
        return g_pLocalPlayer->GetCosDataMgr()->FindCos(dwCosId);
    }

    // The two halves of a 64-bit packet value of SCOSInfo.
    __int64 MakeInt64(DWORD dwLow, DWORD dwHigh)
    {
        return (__int64)(((unsigned __int64)dwHigh << 32) | dwLow);
    }

    // The gauge shows fRatio (no easing: the current and the target fill).
    void SetGaugeRatio(CIFWnd* pWnd, float fRatio)
    {
        CIFGauge* pGauge = static_cast<CIFGauge*>(pWnd);
        pGauge->m_fTarget  = fRatio;
        pGauge->m_fCurrent = fRatio;
    }
}

// 0x7A5C20
CIFCOSInfo::CIFCOSInfo()   // : CIFWnd() (0x654520)
    : m_dwCosId(0)
    , m_bGrowthPet(0)
    , m_pMsgBox(NULL)
{
    // m_rcNextSlot / m_nStatusSlotCount are left for ClearStatusSlots (BuildStatusSlots starts with it).
    m_mapStatusSlots.clear();
}

// 0x7A5AF0 (scalar deleting 0x7A5D00): the slot map and the pending name free themselves (the rows
// are child windows); then ~CIFWnd (0x653720).
CIFCOSInfo::~CIFCOSInfo()
{
}

// 0x7A5D20
CIFCOSInfo* CIFCOSInfo::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFCOSInfo));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFCOSInfo();
}

// 0x7A2E20
void CIFCOSInfo::DestroyObject(CIFCOSInfo* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFCOSInfo();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7A5BF0)
void* CIFCOSInfo::GetClassMetadataAddress()
{
    return &g_CIFCOSInfoRuntimeClass;
}

// slot 1 (0x7A5C10): the dword at record+0x0C (0xEEC094).
INT_PTR CIFCOSInfo::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFCOSInfoRuntimeClass.pParent;
}

// slot 3 (0x7A2E40)
void* CIFCOSInfo::GetSharedDispatchMetadata()
{
    return &g_CIFCOSInfoMessageMap;
}

// slot 10 (0x7A48D0)
char CIFCOSInfo::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString(s_szSectionCreate), this);
    SetPetNameText(*g_TextStringManager.GetText(s_szDefaultTitle));
    static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_RENAME, true))->SetEnabled(false);
    m_bGrowthPet = 0;
    RefreshPetInfo();
    return 1;
}

// slot 12 (0x7A55F0)
void CIFCOSInfo::UpdateChildrenAndOrder()
{
    UpdateHealth();
    UpdateHunger();
    UpdateRemainingLifetime();
    UpdateStatusSlots();
}

// slot 13 (0x7A2E50)
int CIFCOSInfo::DispatchEnabledPhases()
{
    return CIFWnd::DispatchEnabledPhases();
}

// 0x7A5610
bool CIFCOSInfo::SetPet(DWORD dwCosId)
{
    if ( !g_pLocalPlayer || !dwCosId )
    {
        m_dwCosId = 0;
        return true;
    }
    SCOSInfo* pCos = FindCos(dwCosId);
    if ( !pCos )
        return false;
    m_dwCosId = dwCosId;

    // The hunger and experience controls of a growth pet.
    static const int s_anGrowthControls[] = { 31, 32, CONTROL_HUNGER_GAUGE, 42, CONTROL_HUNGER_TEXT,
                                              CONTROL_EXP_GAUGE, 44, CONTROL_EXP_TEXT };
    m_bGrowthPet = (pCos->byType == COS_TYPE_GROWTH);
    for ( int i = 0; i < _countof(s_anGrowthControls); ++i )
        m_resource.FindValueByKey(s_anGrowthControls[i], true)->SetVisible(m_bGrowthPet);

    // An ability pet shows its lifetime (50..52) instead of the health (30, 35, 40, 41).
    static const int s_anHealthControls[]   = { 30, CONTROL_HEALTH_GAUGE, 40, CONTROL_HEALTH_TEXT };
    static const int s_anLifetimeControls[] = { 50, 51, CONTROL_LIFETIME };
    const BYTE bAbility = (pCos->byType == COS_TYPE_ABILITY);
    for ( int i = 0; i < _countof(s_anHealthControls); ++i )
        m_resource.FindValueByKey(s_anHealthControls[i], true)->SetVisible(!bAbility);
    for ( int i = 0; i < _countof(s_anLifetimeControls); ++i )
        m_resource.FindValueByKey(s_anLifetimeControls[i], true)->SetVisible(bAbility);
    if ( bAbility )
    {
        UpdateRemainingLifetime();
        BuildStatusSlots();
    }
    else
    {
        // The rows go, but the next-row place is not reset (BuildStatusSlots resets it).
        for ( LMap<int, CIFCosInfoSlot*>::Type::iterator it = m_mapStatusSlots.begin();
              it != m_mapStatusSlots.end(); ++it )
            CGWnd::DestroyWnd(it->second);
        m_mapStatusSlots.clear();
    }

    UpdateDetailVisibility();
    RefreshPetInfo();
    return true;
}

// 0x7A3520
void CIFCOSInfo::UpdateDetailVisibility()
{
    static const int s_anDetailControls[] = { 60, 62, 63, 61, 72, 73, 71, CONTROL_LEVEL, CONTROL_PHYS_ATTACK,
                                              CONTROL_PHYS_DEFENCE, CONTROL_STAT_HP, CONTROL_MAG_ATTACK,
                                              CONTROL_MAG_DEFENCE, CONTROL_STAT_MP };
    for ( int i = 0; i < _countof(s_anDetailControls); ++i )
        m_resource.FindValueByKey(s_anDetailControls[i], true)->SetVisible(m_bGrowthPet);
    m_resource.FindValueByKey(CONTROL_DETAIL_HIDDEN, true)->SetVisible(!m_bGrowthPet);
}

// 0x7A3DC0
void CIFCOSInfo::SetPetNameText(const LWString& strName)
{
    m_resource.FindValueByKey(CONTROL_NAME, true)->SetText(strName.c_str());
}

// 0x7A3E60
void CIFCOSInfo::RefreshPetInfo()
{
    SCOSInfo* pCos = FindCos(m_dwCosId);
    if ( !pCos )
        return;
    CIFButton* pRename = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_RENAME, true));
    pRename->SetEnabled(false);
    if ( pCos->strName.size() )
    {
        SetPetNameText(pCos->strName);
    }
    else
    {
        SetPetNameText(*g_TextStringManager.GetText(s_szDefaultTitle));
        if ( pCos->IsStateTwoOrThree() )
            pRename->SetEnabled(true);
    }
    UpdateHealth();
    if ( pCos->byType == COS_TYPE_GROWTH )
        UpdateHunger();
    if ( m_bGrowthPet )
    {
        UpdateStatTexts();
        UpdateHpAndLevelDisplay(false);
    }
}

// 0x7A3F20
void CIFCOSInfo::RefreshPetName()
{
    SCOSInfo* pCos = FindCos(m_dwCosId);
    if ( !pCos )
        return;
    CIFButton* pRename = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_RENAME, true));
    pRename->SetEnabled(false);
    if ( pCos->strName.size() )
    {
        SetPetNameText(pCos->strName);
    }
    else
    {
        SetPetNameText(*g_TextStringManager.GetText(s_szDefaultTitle));
        if ( pCos->byType == COS_TYPE_GROWTH )
            pRename->SetEnabled(true);
    }
}

// 0x7A2E60
void CIFCOSInfo::UpdateHealth()
{
    CIFWnd* pGauge = m_resource.FindValueByKey(CONTROL_HEALTH_GAUGE, true);
    SCOSInfo* pCos = FindCos(m_dwCosId);
    if ( pCos )
    {
        CCharacterData* pCharData = g_GlobalDataManager.FindCharacterDataOnDemand(pCos->dwRefId);
        if ( pCharData && pCharData->GetRecord()->dwExt1C8 )
        {
            const int   nMaxHealth = (int)pCharData->GetRecord()->dwExt1C8;
            const float fRatio     = (float)((double)pCos->dwField08 / (double)nMaxHealth);
            SetGaugeRatio(pGauge, fRatio);
            m_resource.FindValueByKey(CONTROL_HEALTH_TEXT, true)->SetText(
                FormatToStaticWString(L"%d/%d (%d%%)", pCos->dwField08, nMaxHealth, (int)(fRatio * 100.0)));
            return;
        }
    }
    SetGaugeRatio(pGauge, 1.0f);
    m_resource.FindValueByKey(CONTROL_HEALTH_TEXT, true)->SetText(L"100%");
}

// 0x7A2FC0
void CIFCOSInfo::UpdateHunger()
{
    CIFGauge* pGauge = static_cast<CIFGauge*>(m_resource.FindValueByKey(CONTROL_HUNGER_GAUGE, true));
    SCOSInfo* pCos = FindCos(m_dwCosId);
    if ( !pCos || pCos->wHunger == HUNGER_FULL )
        SetGaugeRatio(pGauge, 1.0f);
    else
        SetGaugeRatio(pGauge, (float)((double)pCos->wHunger / 10000.0));

    // Rounded up: one more than an exact percentage (clamped to 100).
    int nPercent = 1 - (int)(pGauge->m_fCurrent * -100.0);
    if ( nPercent >= 100 )
        nPercent = 100;
    // Without a COS the hunger shows as full (the original reads it from the NULL record).
    m_resource.FindValueByKey(CONTROL_HUNGER_TEXT, true)->SetText(
        FormatToStaticWString(L"%d%% (%d)", nPercent, pCos ? (int)pCos->wHunger : (int)HUNGER_FULL));
}

// 0x7A30A0
void CIFCOSInfo::UpdateHpAndLevelDisplay(bool bLevelUp)
{
    CIFWnd* pGauge = m_resource.FindValueByKey(CONTROL_EXP_GAUGE, true);
    SCOSInfo* pCos = FindCos(m_dwCosId);
    if ( !pCos )
    {
        SetGaugeRatio(pGauge, 1.0f);
        m_resource.FindValueByKey(CONTROL_EXP_TEXT, true)->SetText(L"100%");
        return;
    }

    const __int64 n64Exp    = MakeInt64(pCos->dwField50, pCos->dwField54);
    const __int64 n64ExpMax = MakeInt64(pCos->dwField58, pCos->dwField5C);
    const float fRatio = (float)((double)n64Exp / (double)n64ExpMax);
    SetGaugeRatio(pGauge, fRatio);
    double dPercent = fRatio * 100.0;
    if ( dPercent >= 99.98999786376953 )
        dPercent = 99.98999786376953;
    const float fPercent = (float)dPercent;

    wchar_t szText[256];
    swprintf_s(szText, _countof(szText), L"%I64d/%I64d (%.2f%%)", n64Exp, n64ExpMax, (double)fPercent);
    m_resource.FindValueByKey(CONTROL_EXP_TEXT, true)->SetText(szText);
    if ( bLevelUp )
        m_resource.FindValueByKey(CONTROL_LEVEL, true)->SetText(FormatToStaticWString(L"%d", pCos->byField12));
}

// 0x7A3200
void CIFCOSInfo::UpdateStatTexts()
{
    SCOSInfo* pCos = FindCos(m_dwCosId);
    if ( !pCos )
        return;

    static const int s_anStatControls[] = { CONTROL_PHYS_ATTACK, CONTROL_PHYS_DEFENCE, CONTROL_STAT_HP,
                                            CONTROL_MAG_ATTACK, CONTROL_MAG_DEFENCE, CONTROL_STAT_MP };
    const bool bHungry = pCos->wHunger <= COS_HUNGRY_LIMIT;     // inline 0x99DD40
    for ( int i = 0; i < _countof(s_anStatControls); ++i )
        m_resource.FindValueByKey(s_anStatControls[i], true)->FontTexture().SetAllColorSlots(
            bHungry ? STAT_COLOR_HUNGRY : STAT_COLOR_NORMAL);

    m_resource.FindValueByKey(CONTROL_LEVEL, true)->SetText(FormatToStaticWString(L"%d", pCos->byField12));
    CIFWnd* pPhysAttack = m_resource.FindValueByKey(CONTROL_PHYS_ATTACK, true);
    if ( pCos->dwField3C )
        pPhysAttack->SetText(FormatToStaticWString(L"%d ~ %d", pCos->dwField38, pCos->dwField3C));
    else
        pPhysAttack->SetText(L"0");
    m_resource.FindValueByKey(CONTROL_PHYS_DEFENCE, true)->SetText(FormatToStaticWString(L"%d", pCos->wStat48));
    m_resource.FindValueByKey(CONTROL_STAT_HP, true)->SetText(FormatToStaticWString(L"%d", pCos->wStat4C));
    CIFWnd* pMagAttack = m_resource.FindValueByKey(CONTROL_MAG_ATTACK, true);
    if ( pCos->dwField44 )
        pMagAttack->SetText(FormatToStaticWString(L"%d ~ %d", pCos->dwField40, pCos->dwField44));
    else
        pMagAttack->SetText(L"0");
    m_resource.FindValueByKey(CONTROL_MAG_DEFENCE, true)->SetText(FormatToStaticWString(L"%d", pCos->wStat4A));
    m_resource.FindValueByKey(CONTROL_STAT_MP, true)->SetText(FormatToStaticWString(L"%d", pCos->wStat4E));
}

// 0x7A3BD0
void CIFCOSInfo::UpdateRemainingLifetime()
{
    SCOSInfo* pCos = FindCos(m_dwCosId);
    if ( !pCos || pCos->byType != COS_TYPE_ABILITY )
        return;

    // Without the summon item the lifetime is left as it is (the original reads a NULL item).
    CSOItem* pItem = g_pCGInterface->GetMainPopup()->GetInventory()->FindItemByCosUniqueId(pCos->dwCosId);
    if ( !pItem )
        return;
    const __int64 n64RemainMs = pItem->GetRemainTime();
    wchar_t szText[512];
    if ( n64RemainMs <= 0 )
    {
        swprintf_s(szText, _countof(szText), L"0%s 0%s 0%s", Text(s_szDay), Text(s_szHour), Text(s_szMinute));
    }
    else
    {
        const DWORD dwDays      = (DWORD)(n64RemainMs / MS_PER_DAY);
        const DWORD dwDayRemain = (DWORD)(n64RemainMs % MS_PER_DAY);
        swprintf_s(szText, _countof(szText), L"%d%s %d%s %d%s", dwDays, Text(s_szDay),
                   dwDayRemain / MS_PER_HOUR, Text(s_szHour),
                   dwDayRemain % MS_PER_HOUR / MS_PER_MINUTE, Text(s_szMinute));
    }
    m_resource.FindValueByKey(CONTROL_LIFETIME, true)->SetText(szText);
}

// 0x7A4FC0
void CIFCOSInfo::ClearStatusSlots()
{
    m_rcNextSlot.left   = STATUS_SLOT_X;
    m_rcNextSlot.top    = STATUS_SLOT_Y;
    m_rcNextSlot.right  = STATUS_SLOT_CX;
    m_rcNextSlot.bottom = STATUS_SLOT_CY;
    m_nStatusSlotCount  = 0;
    for ( LMap<int, CIFCosInfoSlot*>::Type::iterator it = m_mapStatusSlots.begin();
          it != m_mapStatusSlots.end(); ++it )
        CGWnd::DestroyWnd(it->second);
    m_mapStatusSlots.clear();
}

// 0x7A5420
void CIFCOSInfo::BuildStatusSlots()
{
    SCOSInfo* pCos = FindCos(m_dwCosId);
    if ( !pCos )
        return;
    ClearStatusSlots();

    if ( pCos->m_mapSkillCooldown.size() )      // inline 0x99E6D0
    {
        m_rcNextSlot.top += STATUS_SLOT_STEP;
        CIFCosInfoSlot* pSlot = static_cast<CIFCosInfoSlot*>(CGWnd::CreateWnd(
            this, &g_CIFCosInfoSlotRuntimeClass, &m_rcNextSlot, m_nStatusSlotCount + CONTROL_STATUS_SLOT, 0));
        pSlot->SetStatusDuration(CIFCosInfoSlot::STATUS_SKILL_COOLDOWN, pCos->GetCooldown(0, 0));
        m_mapStatusSlots.insert(std::make_pair((int)CIFCosInfoSlot::STATUS_SKILL_COOLDOWN, pSlot));
        ++m_nStatusSlotCount;
    }

    for ( LMap<BYTE, SCosCooldown*>::Type::iterator it = pCos->m_mapCooldown.begin();
          it != pCos->m_mapCooldown.end(); ++it )
    {
        SCosCooldown* pEntry = it->second;
        if ( pEntry->byField4 != CIFCosInfoSlot::STATUS_INVENTORY )
            continue;
        m_rcNextSlot.top += STATUS_SLOT_STEP;
        CIFCosInfoSlot* pSlot = static_cast<CIFCosInfoSlot*>(CGWnd::CreateWnd(
            this, &g_CIFCosInfoSlotRuntimeClass, &m_rcNextSlot, m_nStatusSlotCount + CONTROL_STATUS_SLOT, 0));
        pSlot->SetStatusDuration(pEntry->byField4, pEntry->nRemaining);
        ++m_nStatusSlotCount;
        m_mapStatusSlots.insert(std::make_pair((int)pEntry->byField4, pSlot));
    }
}

// 0x7A52A0
void CIFCOSInfo::UpdateStatusSlots()
{
    // Nothing without the COS (the original walks the maps of the NULL record).
    SCOSInfo* pCos = FindCos(m_dwCosId);
    if ( !pCos )
        return;
    for ( LMap<BYTE, SCosCooldown*>::Type::iterator it = pCos->m_mapCooldown.begin();
          it != pCos->m_mapCooldown.end(); ++it )
    {
        const BYTE bySlot   = it->second->byField4;
        const int  nSeconds = pCos->GetTimedEntryDuration(bySlot);
        LMap<int, CIFCosInfoSlot*>::Type::iterator itSlot = m_mapStatusSlots.find(bySlot);
        if ( itSlot != m_mapStatusSlots.end() )
            itSlot->second->UpdateRemainingDuration(bySlot, nSeconds);
    }
    if ( pCos->m_mapSkillCooldown.size() )      // inline 0x99E6D0
    {
        const int nSeconds = pCos->GetCooldown(0, 0);
        LMap<int, CIFCosInfoSlot*>::Type::iterator itSlot =
            m_mapStatusSlots.find(CIFCosInfoSlot::STATUS_SKILL_COOLDOWN);
        if ( itSlot != m_mapStatusSlots.end() )
            itSlot->second->UpdateRemainingDuration(CIFCosInfoSlot::STATUS_SKILL_COOLDOWN, nSeconds);
    }
}

// --- the rename ---

// 0x7A37D0
bool CIFCOSInfo::CloseMessageBox()
{
    if ( !m_pMsgBox )
        return true;
    const int nId = m_pMsgBox->GetControlId();
    if ( nId == CONTROL_RENAME_INPUT )
    {
        CGWnd::ScheduleWindowDelete(m_pMsgBox);
        m_pMsgBox = NULL;
        return true;
    }
    // Any other box is the confirmation, a simple message box (control id 10000 + its box id; the
    // original tests 1001, never matches and keeps pointing at the box).
    g_pCGInterface->CloseSimpleMsgBox(m_pMsgBox->m_dwPayloadWndId);
    m_pMsgBox = NULL;
    return true;
}

// 0x7A4350
bool CIFCOSInfo::CreateRenameDialog(int nControlId)
{
    if ( m_pMsgBox && !CloseMessageBox() )
        return false;

    if ( nControlId == CONTROL_RENAME_INPUT )
    {
        m_pMsgBox = static_cast<CIFMessageBox*>(
            CGWnd::CreateWnd(this, &g_CIFMessageBoxRuntimeClass, &kRenameBoxRect, CONTROL_RENAME_INPUT, 0));
        m_pMsgBox->SwitchBoxType(CIFMessageBox::LAYOUT_INSERT_MSG);
        m_pMsgBox->SetInputBoxLayout(CIFMessageBox::INPUTBOX_PET_NAME);
        m_pMsgBox->SetVisible(1);
        m_pMsgBox->SetNotifyTarget(this);
        g_pCGInterface->CenterWndOnScreen(m_pMsgBox, 0);
        return true;
    }
    if ( nControlId != CONTROL_RENAME_CONFIRM )
        return false;

    m_pMsgBox = g_pCGInterface->CreateSimpleMsgBox(this, LWString(Text(s_szNotRevisable)), LWString(s_szConfirmBox),
                                                   LISTBUTTONS_YES_NO, NULL);
    if ( !m_pMsgBox )
        return false;
    m_pMsgBox->SetMessageText(LWString(Text(s_szChooseName)), 0xFFFFFFFF, 1);
    return true;
}

// 0x7A4500
void CIFCOSInfo::BeginRename()
{
    if ( m_pMsgBox )
    {
        CGWnd::ScheduleWindowDelete(m_pMsgBox);
        m_pMsgBox = NULL;
    }
    if ( CreateRenameDialog(CONTROL_RENAME_INPUT) )
        m_pMsgBox->SetParam(s_szParamCosGid, m_dwCosId);
}

// 0x7A4550
int CIFCOSInfo::OnRenameInputResult(CIFMessageBox* pBox, int nResult)
{
    bool bClose = true;
    if ( pBox->m_byLayout == CIFMessageBox::LAYOUT_INSERT_MSG                 // inline 0x63B5D0
         && pBox->m_byInputBoxType == CIFMessageBox::INPUTBOX_PET_NAME         // inline 0x63BE20
         && nResult == 1 )
    {
        // The "string" parameter holds the address of the typed name.
        const LWString strName(reinterpret_cast<const wchar_t*>(pBox->GetParam(s_szParamString)));
        const int nLength = (int)WideToLString(strName).size();
        CStringCheck* pFilter = static_cast<CGame*>(g_pMainFrame)->m_pStringCheck;   // 0x4F9C90 (inline)
        if ( nLength < PET_NAME_MIN || nLength > PET_NAME_MAX || !pFilter->IsAllowedName(strName) )
        {
            g_pCGInterface->ShowSystemMessage(12, SYSMSG_INVALID_PET_NAME, SYSMSG_COLOR, 0, 1);
            return 1;
        }
        const DWORD dwCosGid = (DWORD)pBox->GetParam(s_szParamCosGid);
        if ( dwCosGid != (DWORD)-1 && CreateRenameDialog(CONTROL_RENAME_CONFIRM) )
        {
            m_pMsgBox->SetParam(s_szParamCosGid, dwCosGid);
            m_strNewName.assign(strName, 0, LWString::npos);
            bClose = false;
        }
    }
    if ( bClose && m_pMsgBox )
        CloseMessageBox();
    return 1;
}

// 0x7A4170
int CIFCOSInfo::OnRenameConfirmed(DWORD wParam, int nResult)
{
    if ( m_pMsgBox != g_pCGInterface->GetSimpleMsgBox(wParam)
         && !BSAssertDialog(ASSERT_LINE_MSGBOX, s_szSourceFile, "m_pMsgBox == pMsgBox") )
        __debugbreak();

    if ( nResult == 1 )
    {
        DWORD dwCosGid = (DWORD)m_pMsgBox->GetParam(s_szParamCosGid);
        if ( dwCosGid != (DWORD)-1 && m_strNewName.size() && BeginNetRequest(OPCODE_COS_RENAME, FALSE) )
        {
            CMsgStreamBuffer msg(OPCODE_COS_RENAME);
            msg.BeginWrite();
            msg << dwCosGid;
            msg.WriteString(WideToLString(m_strNewName).c_str());
            msg.BeginRead();
            SendNetMessage(&msg);
        }
    }
    m_strNewName.clear();
    CloseMessageBox();
    return 1;
}
