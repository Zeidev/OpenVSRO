#include "CIFBuffViewer.h"
#include "CIFStateSlot.h"
#include "CIFMagicStateBoard.h"                 // GetAbnormalStateInfo
#include "CICharactor.h"                        // FindAbnormalState
#include "CICPlayer.h"                          // g_pLocalPlayer, GetCosDataMgr
#include "CCOSDataMgr.h"                        // FindCos, SCOSInfo
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "SGroupWorldConfig.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "StringConvert.h"                      // MultiToLWString
#include "SAbnormalState.h"
#include "Data/CSkillData.h"                    // CSkillData / SSkillRecord
#include "Data/SSkillTooltipInfo.h"
#include "Data/CItemData.h"                     // SItemRecord
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <string.h>                             // memset
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC908 (registered at 0xD73BE0): "CIFBuffViewer", sizeof 0x3A8, base CIFWnd.
SGWndRuntimeClass g_CIFBuffViewerRuntimeClass("CIFBuffViewer", CIFBuffViewer::CreateObject,
                                              CIFBuffViewer::DestroyObject, &g_CIFWndRuntimeClass,
                                              sizeof(CIFBuffViewer), 0);

namespace
{
    const DWORD SPECIAL_OPERATION_SKILL = 0xC0000000;  // the "operation stop" pseudo skill
    const BYTE  TOOLTIP_PARTS_ALL      = 7;            // CSkillData::BuildSkillTooltip parts
    const int   STATE_ROW_GAP          = 2;            // pixels between the buff and the state rows
    const DWORD TOOLTIP_STYLE          = CIFWnd::STYLE_TOOLTIP;
    const int   SECONDS_PER_DAY        = 86400;
    const int   SECONDS_PER_HOUR       = 3600;
    const int   SECONDS_PER_MINUTE     = 60;

    // The skills whose tooltip title has no level.
    const wchar_t* const s_aszNoLevelSkills[] =
    {
        L"SN_SKILL_ELITE_ASSAULTING_SOILDER",
        L"SN_SKILL_CENTURION",
        L"SN_SKILL_ASSAULTING_LEADER",
        L"SN_SKILL_ELITE_IMPERIAL_GUARD",
        L"SN_SKILL_COMBAT_COMMANDER",
        L"SN_SKILL_MALL_PET_SKILL_COLD",
        L"SN_SKILL_MALL_PET_SKILL_FIRE",
        L"SN_SKILL_MALL_PET_SKILL_LIGHTNING",
        L"SN_SKILL_MALL_PET_WATCH_CHULHYEN",
        L"SN_SKILL_MALL_PET_WATCH_AGOL",
        L"SN_SKILL_MALL_PET_GROWTH_POTION",
    };

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    const wchar_t* Text(const LWString& strKey)
    {
        return g_TextStringManager.GetText(strKey)->c_str();
    }

    bool IsNoLevelSkill(const LWString& strName)
    {
        if ( strName == L"SN_SKILL_ASSAULTING_SOILDER" )
            return true;
        for ( int i = 0; i < (int)(sizeof(s_aszNoLevelSkills) / sizeof(s_aszNoLevelSkills[0])); ++i )
        {
            if ( strName == s_aszNoLevelSkills[i] )
                return true;
        }
        return false;
    }

    // The "remaining time" line of nSeconds (> 0) in the largest units it needs.
    void FormatRemainingTime(wchar_t* pszBuffer, size_t nCount, int nSeconds)
    {
        const int nDays    = nSeconds / SECONDS_PER_DAY;
        const int nHours   = nSeconds % SECONDS_PER_DAY / SECONDS_PER_HOUR;
        const int nMinutes = nSeconds % SECONDS_PER_DAY % SECONDS_PER_HOUR / SECONDS_PER_MINUTE;
        const int nSecs    = nSeconds % SECONDS_PER_DAY % SECONDS_PER_HOUR % SECONDS_PER_MINUTE;
        if ( nDays )
            swprintf_s(pszBuffer, nCount, L"\n%s %d%s %d%s %d%s %d%s", Text(L"UIIT_STT_REMAIN_TIME"),
                       nDays, Text(L"PARAM_DAY"), nHours, Text(L"PARAM_HOUR"), nMinutes,
                       Text(L"PARAM_MINUTE"), nSecs, Text(L"PARAM_SECOND"));
        else if ( nHours )
            swprintf_s(pszBuffer, nCount, L"\n%s %d%s %d%s %d%s", Text(L"UIIT_STT_REMAIN_TIME"), nHours,
                       Text(L"PARAM_HOUR"), nMinutes, Text(L"PARAM_MINUTE"), nSecs, Text(L"PARAM_SECOND"));
        else if ( nMinutes )
            swprintf_s(pszBuffer, nCount, L"\n%s %d%s %d%s", Text(L"UIIT_STT_REMAIN_TIME"), nMinutes,
                       Text(L"PARAM_MINUTE"), nSecs, Text(L"PARAM_SECOND"));
        else if ( nSecs )
            swprintf_s(pszBuffer, nCount, L"\n%s %d%s", Text(L"UIIT_STT_REMAIN_TIME"), nSecs,
                       Text(L"PARAM_SECOND"));
    }
}

// 0x7FB820
CIFBuffViewer::CIFBuffViewer()   // : CIFWnd() (0x654520)
    : m_nMaxBuffRows(0)
    , m_nMaxStateRows(0)
    , m_nColumns(8)
    , m_nCellWidth(21)
    , m_nCellHeight(21)
    , m_nIconWidth(20)
    , m_nIconHeight(20)
    , m_nBuffCount(0)
    , m_nStateCount(0)
{
}

// 0x7FB460 (scalar deleting 0x7FB8F0): the two lists (the icons stay with the window tree), then
// ~CIFWnd (0x653720).
CIFBuffViewer::~CIFBuffViewer()
{
}

// 0x7FBAD0
CIFBuffViewer* CIFBuffViewer::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFBuffViewer));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFBuffViewer();
}

// 0x7FAB60
void CIFBuffViewer::DestroyObject(CIFBuffViewer* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFBuffViewer();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7FB4D0)
void* CIFBuffViewer::GetClassMetadataAddress()
{
    return &g_CIFBuffViewerRuntimeClass;
}

// slot 1 (0x7FB4F0): the dword at record+0x0C (0xEEC914).
INT_PTR CIFBuffViewer::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFBuffViewerRuntimeClass.pParent;
}

// slot 10 (0x7FAB80)
char CIFBuffViewer::OnCreate(int /*nParam*/)
{
    return 1;
}

CIFBuffViewer::EntryList::iterator CIFBuffViewer::RemoveEntry(EntryList& list, EntryList::iterator it)
{
    it->dwId = 0;
    it->strTargetName.clear();
    if ( it->pSlot )
        CGWnd::DestroyWnd(it->pSlot);
    return list.erase(it);
}

CIFStateSlot* CIFBuffViewer::CreateEntrySlot(int nSlotId)
{
    RECT rcSlot = { 0, 0, m_nIconWidth, m_nIconHeight };
    CIFStateSlot* pSlot = static_cast<CIFStateSlot*>(
        CGWnd::CreateWnd(this, &g_CIFStateSlotRuntimeClass, &rcSlot, nSlotId + 1, 0));
    pSlot->SetIconSize(m_nIconWidth, m_nIconHeight);
    pSlot->AddStyle(TOOLTIP_STYLE);
    return pSlot;
}

// 0x7FBCF0
void CIFBuffViewer::ClearBuffViewerEntries()
{
    for ( EntryList::iterator it = m_listBuffs.begin(); it != m_listBuffs.end(); ++it )
    {
        it->dwId = 0;
        it->strTargetName.clear();
        if ( it->pSlot )
            CGWnd::DestroyWnd(it->pSlot);
    }
    m_listBuffs.clear();
    for ( EntryList::iterator it = m_listStates.begin(); it != m_listStates.end(); ++it )
    {
        it->dwId = 0;
        it->strTargetName.clear();
        if ( it->pSlot )
            CGWnd::DestroyWnd(it->pSlot);
    }
    m_listStates.clear();
    m_nBuffCount = 0;
    m_nStateCount = 0;
}

// 0x7FBEA0
void CIFBuffViewer::ArrangeBuffSlots()
{
    POINT ptOrigin;
    GetPosition(&ptOrigin);
    m_nBuffCount = 0;
    for ( EntryList::iterator it = m_listBuffs.begin(); it != m_listBuffs.end(); ++it, ++m_nBuffCount )
    {
        it->pSlot->MoveTo(ptOrigin.x + m_nCellWidth * (m_nBuffCount % m_nColumns),
                          ptOrigin.y + m_nBuffCount / m_nColumns * m_nCellHeight);
    }
    int nBuffRows = 0;
    if ( m_nBuffCount )
        nBuffRows = (m_nBuffCount - 1 <= 0 ? 0 : m_nBuffCount - 1) / m_nColumns + 1;

    m_nStateCount = 0;
    for ( EntryList::iterator it = m_listStates.begin(); it != m_listStates.end(); ++it, ++m_nStateCount )
    {
        it->pSlot->MoveTo(ptOrigin.x + m_nCellWidth * (m_nStateCount % m_nColumns),
                          m_nCellHeight * (nBuffRows + m_nStateCount / m_nColumns) + ptOrigin.y
                              + STATE_ROW_GAP);
    }
    const int nStateRows = (m_nStateCount - 1 <= 0 ? 0 : m_nStateCount - 1) / m_nColumns + 1;
    SetExtentAlias(m_nColumns * m_nCellWidth, m_nCellHeight * (nStateRows + nBuffRows));
}

// 0x7FC1A0
void CIFBuffViewer::RefreshAdmittanceStates()
{
    SBuffViewerEntry* pLastActive = NULL;
    for ( EntryList::iterator it = m_listBuffs.begin(); it != m_listBuffs.end(); ++it )
    {
        if ( it->byKind != SBuffViewerEntry::KIND_SKILL )
            continue;
        CSkillData* pSkill = g_GlobalDataManager.FindSkillDataOnDemand(it->dwId);
        if ( pSkill->m_params.pHste )
        {
            it->pSlot->SetAdmittanceState(1);
            if ( *pSkill->m_params.pHste )
                pLastActive = &*it;
        }
        if ( pSkill->m_params.pHst2 )
        {
            it->pSlot->SetAdmittanceState(1);
            if ( *pSkill->m_params.pHst2 )
                pLastActive = &*it;
        }
    }
    if ( pLastActive )
        pLastActive->pSlot->SetAdmittanceState(0);
}

// 0x7FCE20
int CIFBuffViewer::FindAvailableSlotId()
{
    int nLast = 0;
    bool bAny = false;
    for ( EntryList::iterator it = m_listBuffs.begin(); it != m_listBuffs.end(); ++it )
    {
        const int nId = it->pSlot->GetControlId();
        if ( (unsigned int)(nId - nLast) > 3 )
            return nLast + 2;
        nLast = nId;
        bAny = true;
    }
    for ( EntryList::iterator it = m_listStates.begin(); it != m_listStates.end(); ++it )
    {
        const int nId = it->pSlot->GetControlId();
        if ( (unsigned int)(nId - nLast) > 3 )
            return nLast + 2;
        nLast = nId;
        bAny = true;
    }
    return bAny ? nLast + 2 : 0;
}

// 0x7FD020
void CIFBuffViewer::AddSkillBuff(const SAttachedEffectInfo* pInfo, char bArrange)
{
    const int nSlotId = FindAvailableSlotId();
    BYTE bFramed = 0;
    SBuffViewerEntry entry;
    entry.byKind = SBuffViewerEntry::KIND_SKILL;
    entry.dwId = pInfo->nSkillId;
    CSkillData* pSkill = g_GlobalDataManager.FindSkillDataOnDemand(pInfo->nSkillId);
    if ( !pInfo->byKind && pSkill->m_params.pBbuf )
    {
        // A server debuff: the state rows.
        entry.bBuff = 0;
        if ( m_nMaxStateRows && m_nStateCount >= m_nMaxStateRows * m_nColumns )
            return;
    }
    else
    {
        entry.bBuff = 1;
        if ( m_nMaxBuffRows && m_nBuffCount >= m_nMaxBuffRows * m_nColumns )
            return;
    }
    if ( pInfo->byKind )
    {
        bFramed = 1;
        entry.strTargetName = *pInfo->pName;
    }
    else if ( pSkill->m_params.pLnks )
    {
        bFramed = 1;
    }
    CIFStateSlot* pSlot = CreateEntrySlot(nSlotId);
    entry.pSlot = pSlot;
    pSlot->CreateSlotContents(0, 0, bFramed, pInfo->byKind, 1);
    pSlot->SetIcon(GetStateIconPath(entry.byKind, entry.dwId, 1));
    pSlot->SetAdmittanceState(pInfo->bDetected);
    BuildBuffTooltip(&entry);
    if ( entry.bBuff )
    {
        m_listBuffs.push_back(entry);
        ++m_nBuffCount;
    }
    else
    {
        m_listStates.push_back(entry);
        ++m_nStateCount;
    }
    if ( bArrange )
        ArrangeBuffSlots();
}

// 0x7FD2E0
void CIFBuffViewer::AddAbnormalState(DWORD dwStateBit, char bArrange, CICharactor* pOwner)
{
    if ( m_nMaxStateRows && m_nStateCount >= m_nMaxStateRows * m_nColumns )
        return;
    const int nSlotId = FindAvailableSlotId();
    SBuffViewerEntry entry;
    entry.byKind = SBuffViewerEntry::KIND_ABNORMAL;
    entry.dwId = dwStateBit;
    entry.bBuff = 0;
    if ( pOwner && pOwner->FindAbnormalState(dwStateBit) )
        entry.byLevel = pOwner->FindAbnormalState(dwStateBit)->byLevel;
    CIFStateSlot* pSlot = CreateEntrySlot(nSlotId);
    entry.pSlot = pSlot;
    pSlot->CreateSlotContents(0, 0, 0, 0, 0);
    pSlot->SetIcon(GetStateIconPath(entry.byKind, entry.dwId, 1));
    BuildBuffTooltip(&entry);
    m_listStates.push_back(entry);
    ++m_nStateCount;
    if ( bArrange )
        ArrangeBuffSlots();
}

// 0x7FD4F0
void CIFBuffViewer::RefreshAbnormalStateLevels(CICharactor* pOwner)
{
    if ( !pOwner )
        return;
    for ( EntryList::iterator it = m_listStates.begin(); it != m_listStates.end(); ++it )
    {
        if ( pOwner->FindAbnormalState(it->dwId) )
        {
            it->byLevel = pOwner->FindAbnormalState(it->dwId)->byLevel;
            BuildBuffTooltip(&*it);
        }
    }
}

// 0x7FD570
void CIFBuffViewer::RefreshCOSBuffDurations(DWORD dwCosId)
{
    for ( EntryList::iterator it = m_listBuffs.begin(); it != m_listBuffs.end(); ++it )
    {
        SCOSInfo* pCos = g_pLocalPlayer->GetCosDataMgr()->FindCos(dwCosId);
        if ( !pCos )
            continue;
        LMap<DWORD, int>::Type::iterator itCooldown = pCos->m_mapSkillCooldown.find(it->dwId);   // 0x99DE00
        if ( itCooldown != pCos->m_mapSkillCooldown.end() )
        {
            it->dwRemainingSeconds = itCooldown->second;
            BuildBuffTooltip(&*it);
        }
    }
}

// 0x7FD640
void CIFBuffViewer::SynchronizeBuffs(EffectVector* pEffects, DWORD dwStateMask, CICharactor* pOwner)
{
    bool bChanged = false;

    // The buffs: an effect still there keeps its icon (and is consumed), the others go.
    for ( EntryList::iterator it = m_listBuffs.begin(); it != m_listBuffs.end(); )
    {
        EffectVector::iterator itEffect = pEffects->begin();
        for ( ; itEffect != pEffects->end(); ++itEffect )
        {
            if ( it->dwId == (DWORD)itEffect->nSkillId )
                break;
        }
        if ( itEffect != pEffects->end() )
        {
            it->pSlot->SetAdmittanceState(itEffect->bDetected);
            pEffects->erase(itEffect);
            ++it;
            continue;
        }
        bChanged = true;
        it = RemoveEntry(m_listBuffs, it);
        --m_nBuffCount;
    }
    RefreshAdmittanceStates();

    // The states: skill debuffs as above; abnormal states stay while their bit is set (the bit is then
    // taken out of the mask).
    for ( EntryList::iterator it = m_listStates.begin(); it != m_listStates.end(); )
    {
        if ( it->byKind == SBuffViewerEntry::KIND_SKILL )
        {
            EffectVector::iterator itEffect = pEffects->begin();
            for ( ; itEffect != pEffects->end(); ++itEffect )
            {
                if ( it->dwId == (DWORD)itEffect->nSkillId )
                    break;
            }
            if ( itEffect != pEffects->end() )
            {
                pEffects->erase(itEffect);
                ++it;
                continue;
            }
            bChanged = true;
            it = RemoveEntry(m_listStates, it);
            --m_nStateCount;
            continue;
        }
        if ( it->byKind == SBuffViewerEntry::KIND_ABNORMAL )
        {
            if ( !(it->dwId & dwStateMask) )
            {
                bChanged = true;
                it = RemoveEntry(m_listStates, it);
                --m_nStateCount;
                continue;
            }
            dwStateMask &= ~it->dwId;
        }
        ++it;
    }

    // The effects left are new.
    if ( !pEffects->empty() )
    {
        for ( EffectVector::iterator itEffect = pEffects->begin(); itEffect != pEffects->end(); ++itEffect )
            AddSkillBuff(&*itEffect, 0);
        bChanged = true;
    }
    if ( dwStateMask )
    {
        for ( DWORD dwBit = 1, i = 0; i < 32; ++i, dwBit <<= 1 )
        {
            if ( dwBit & dwStateMask )
                AddAbnormalState(dwBit, 0, pOwner);
        }
        ArrangeBuffSlots();
    }
    else
    {
        RefreshAbnormalStateLevels(pOwner);
        if ( bChanged )
            ArrangeBuffSlots();
    }
}

// 0x7FC260
void CIFBuffViewer::BuildBuffTooltip(SBuffViewerEntry* pEntry)
{
    LWString strText;
    wchar_t szBuffer[512];
    if ( pEntry->byKind == SBuffViewerEntry::KIND_SKILL )
    {
        CSkillData* pSkill = g_GlobalDataManager.FindSkillDataOnDemand(pEntry->dwId);
        SSkillTooltipInfo info;
        pSkill->BuildSkillTooltip(TOOLTIP_PARTS_ALL, &info, 0);
        const SSkillRecord* pRecord = pSkill->GetRecord();
        if ( pEntry->dwId == SPECIAL_OPERATION_SKILL )
        {
            swprintf_s(szBuffer, 512, L"%s \n\n", Text(pRecord->strUISkillName));
            strText.append(szBuffer);
            // The "operation stop" line is formatted but never appended (the buffer is dropped).
            swprintf_s(szBuffer, 512, L"(%s)", Text(L"UIIT_TOOLTIP_OPERATION_STOP"));
            strText.append(Text(pRecord->strUISkillToolTip));
        }
        else
        {
            if ( IsNoLevelSkill(pRecord->strUISkillName) )
                swprintf_s(szBuffer, 512, L"%s\n\n", Text(pRecord->strUISkillName));
            else
                swprintf_s(szBuffer, 512, L"%s Lv %d\n\n", Text(pRecord->strUISkillName),
                           pRecord->byBasicLevel);
            strText.append(szBuffer);
            LWString strDescription(*g_TextStringManager.GetText(pRecord->strUISkillToolTipDesc));
            if ( !strDescription.empty() )
            {
                strDescription.append(L"\n\n");
                strText.append(strDescription);
            }
            strText.append(info.strEffect);
            if ( pEntry->dwRemainingSeconds )
            {
                FormatRemainingTime(szBuffer, 512, (int)pEntry->dwRemainingSeconds);
                strText.append(szBuffer);
            }
        }
        if ( !pEntry->strTargetName.empty() )
        {
            const LWString strTarget = MultiToLWString(pEntry->strTargetName);
            swprintf_s(szBuffer, 512, L"%s : %s", Text(L"UIIT_STT_TARGETTING"), strTarget.c_str());
            strText.append(szBuffer);
        }
    }
    else if ( pEntry->byKind == SBuffViewerEntry::KIND_ITEM2 || pEntry->byKind == SBuffViewerEntry::KIND_ITEM )
    {
        SItemRecord* pItem = g_GlobalDataManager.GetItemData(pEntry->dwId);
        swprintf_s(szBuffer, 512, L"%s", Text(pItem->strNameStrID));
        strText.append(szBuffer);
    }
    else if ( pEntry->byKind == SBuffViewerEntry::KIND_ABNORMAL )
    {
        // "PARAM_<state>" (the name), the grade, the description and the curse text.
        LWString strKey(L"PARAM_");
        const LWString strName = MultiToLWString(GetAbnormalStateInfo(pEntry->dwId, 1));
        strKey.append(strName.c_str());
        strText.append(*g_TextStringManager.GetText(strKey));
        memset(szBuffer, 0, sizeof(szBuffer));
        if ( pEntry->byLevel )
            swprintf_s(szBuffer, 512, L" %d%s", pEntry->byLevel, Text(L"UIIT_STT_GRADE"));
        strText.append(szBuffer);
        const LWString strDescriptionKey = MultiToLWString(GetAbnormalStateInfo(pEntry->dwId, 2));
        {
            const LWString strDescription(strDescriptionKey.c_str());
            swprintf_s(szBuffer, 512, L"\n%s %s", Text(strDescription), Text(L"UIIT_STT_MACROPOTION_ABNORMAL"));
            strText.append(szBuffer);
        }
        strKey = L"DE_UIIT_MSG_STATE_SKILL_CURSING_";
        strKey.append(strName.c_str());
        strText.append(L"\n\n");
        strText.append(*g_TextStringManager.GetText(strKey));
    }
    pEntry->pSlot->SetTooltipText(&strText);
}

// 0x7FF240
LString GetStateIconPath(BYTE byKind, DWORD dwId, BYTE bOffIcon)
{
    LString strPath("");
    switch ( byKind )
    {
    case 1:     // a skill
        strPath = g_GlobalDataManager.FindSkillDataOnDemand(dwId)->GetRecord()->strUIIconFile;
        break;
    case 2:     // an abnormal state
        strPath = GetAbnormalStateInfo(dwId, 0);
        break;
    case 3:
    case 4:
    case 5:
        if ( bOffIcon == 1 )
        {
            // The item icon with "_off.ddj" for its ".ddj".
            LString strIcon = g_GlobalDataManager.GetItemData(dwId)->strAssocFileIcon;
            strIcon = strIcon.substr(0, strIcon.find(".ddj", 0, 4));
            strIcon.append("_off.ddj", 8);
            strPath = strIcon;
        }
        else
        {
            strPath = g_GlobalDataManager.GetItemData(dwId)->strAssocFileIcon;
        }
        break;
    case 6:
        strPath = "icon\\etc\\icon_trade_timer.ddj";
        break;
    case 7:
        strPath = "icon\\skill\\etc\\tc_reserve_buff.ddj";
        break;
    case 8:
        strPath = "icon\\skill\\etc\\tc_amends_buff.ddj";
        break;
    case 9:     // the Vietnam fatigue condition
        if ( dwId == 0 )
            strPath = "icon\\skill\\etc\\vietnam_condition_100.ddj";
        else if ( dwId == 1 )
            strPath = "icon\\skill\\etc\\vietnam_condition_50.ddj";
        else if ( dwId == 2 )
            strPath = "icon\\skill\\etc\\vietnam_condition_0.ddj";
        break;
    case 10:
    case 13:
        strPath = g_GlobalDataManager.GetItemData(dwId)->strAssocFileIcon;
        break;
    case 11:
        strPath = "icon\\etc\\icon_safetrade_progress.ddj";
        break;
    case 12:
        strPath = "icon\\item\\etc\\etc_japan_event_giftbox.ddj";
        break;
    case 14:    // a timed job of the group world config
        if ( SGroupWorldConfig* pConfig = g_GlobalDataManager.FindRecordAt2132(dwId) )
            strPath = pConfig->strIconUrl;
        break;
    default:
        break;
    }
    return strPath;
}
