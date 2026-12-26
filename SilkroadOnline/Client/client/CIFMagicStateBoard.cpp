#include "CIFMagicStateBoard.h"
#include "SOwnedTimerData.h"            // the owned data of the kind-12 states
#include "CIFStateSlot.h"
#include "CIFGauge.h"
#include "CIFBuffViewer.h"                      // GetStateIconPath
#include "CIFMessageBox.h"
#include "CIFHelperBubbleWindow.h"
#include "CCharacterDependentData.h"             // g_charDependentData
#include "STrainingCampMember.h"
#include "STrainingCampValue.h"
#include "STrainingCampInfo.h"
#include "SGroupWorldConfig.h"
#include "UsedObjectLimit.h"                   // the skill state stream (UIL / USL / UQL)
#include "CGame.h"                              // g_Game (its settings' language)
#include "Data/SSkillTooltipInfo.h"
#include "CICPlayer.h"                          // g_pLocalPlayer, g_dwLocalPlayerGID
#include "CGInterface.h"                        // g_pCGInterface
#include "CMessageBoxManager.h"
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "CGEffSoundBody.h"                     // g_pSoundBody
#include "CTextureCache.h"                      // AcquireCachedTextureByName / ReleaseCachedTextureByName
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "SAbnormalState.h"
#include "SAttachedEffectInfo.h"
#include "StringConvert.h"                      // WideToLString
#include "Data/CSkillData.h"
#include "Data/CItemData.h"
#include "EngineCommon/EngineMath.h"            // Vector3
#include "gfx/gfxmainframe/FrameTime.h"         // g_dwElapsedTime
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s, vswprintf_s
#include <stdarg.h>                             // va_list
#include <string.h>                             // memset
#include <stdlib.h>                             // free
#include <new>                                  // placement new, operator new

// --- runtime-class record ---
// 0x00EEC928 (registered at 0xD73C50): "CIFMagicStateBoard", sizeof 0x3A0, base CIFWnd.
SGWndRuntimeClass g_CIFMagicStateBoardRuntimeClass("CIFMagicStateBoard", CIFMagicStateBoard::CreateObject,
                                                   CIFMagicStateBoard::DestroyObject, &g_CIFWndRuntimeClass,
                                                   sizeof(CIFMagicStateBoard), 0);

// --- unported callees ---

namespace
{
    const char* const    s_szBuffEffect      = "icon\\buf_effect.ddj";
    const char* const    s_szDisappearSound  = "prim\\snd\\ui\\buf_disappear.wav";
    const DWORD          SPECIAL_OPERATION_SKILL = 0xC0000000;   // the "operation stop" pseudo skill
    const DWORD          STATE_TIME_BOMB     = 0x1000000;        // its duration is unknown
    const __int64        NO_END              = -1;
    const __int64        ONE_HOUR_MS         = 3600000;
    const __int64        ONE_DAY_MS          = 86400000;
    const __int64        TEN_MINUTES_MS      = 600000;
    const DWORD          BUFF_STATUS_CODE    = 0x55493031;        // passed to SItemExtraData::FindStream (unused)
    const int            MSGBOX_CONFIRM_CANCEL_BUFF = 32;          // CMessageBoxManager type
    const int            SIMPLE_MSGBOX_TC_PASS  = 9;               // "simple_msgbox_type" of the boxes
    const int            SIMPLE_MSGBOX_GOLDTIME = 10;

    // The rows a list of nCount icons takes.
    int RowCount(int nCount)
    {
        return (nCount - 1 <= 0 ? 0 : nCount - 1) / CIFMagicStateBoard::COLUMN_COUNT + 1;
    }

    // Both gauges of the icon show fFill.
    void SetGaugeFill(CIFGauge* pGauge, float fFill)
    {
        pGauge->m_fCurrent = fFill;
        pGauge->m_fTarget = fFill;
    }

    // The confirmation box (layout "simple") with the title UIIT_STT_CONFIRM_BOX and the buttons yes / no.
    CIFMessageBox* CreateConfirmBox()
    {
        return g_pCGInterface->CreateSimpleMsgBox(g_pCGInterface, LWString(L""), LWString(L"UIIT_STT_CONFIRM_BOX"),
                                                  CIFMessageBox::LISTBUTTONS_YES_NO, NULL);
    }

    // --- BuildHoveredStateTooltip ---
    const BYTE    TOOLTIP_PARTS_ALL         = 7;            // CSkillData::BuildSkillTooltip parts
    const __int64 ONE_MINUTE_MS             = 60000;
    const DWORD   COLOR_WHITE               = 0xFFFFFFFF;
    const DWORD   COLOR_OPERATION_STOP      = 0xFFFF4A4A;
    const DWORD   LANGUAGE_PREFERRED_ACCESS = 4;            // SClientSettings::dwLanguage of the global service

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    const wchar_t* Text(const LWString& strKey)
    {
        return g_TextStringManager.GetText(strKey)->c_str();
    }

    // The skills whose tooltip title has no level.
    const wchar_t* const s_aszNoLevelSkills[] =
    {
        L"SN_SKILL_MALL_PRE_APRU_4W",
        L"SN_SKILL_ASSAULTING_SOILDER",
        L"SN_SKILL_ELITE_ASSAULTING_SOILDER",
        L"SN_SKILL_CENTURION",
        L"SN_SKILL_ASSAULTING_LEADER",
        L"SN_SKILL_ELITE_IMPERIAL_GUARD",
        L"SN_SKILL_COMBAT_COMMANDER",
        L"SN_SKILL_MALL_PET_GROWTH_POTION",
        L"SN_SKILL_MALL_PET_SKILL_COLD",
        L"SN_SKILL_MALL_PET_SKILL_FIRE",
        L"SN_SKILL_MALL_PET_SKILL_LIGHTNING",
        L"SN_SKILL_MALL_PET_WATCH_CHULHYEN",
        L"SN_SKILL_MALL_PET_WATCH_AGOL",
    };

    bool IsNoLevelSkill(const LWString& strName)
    {
        for ( int i = 0; i < (int)(sizeof(s_aszNoLevelSkills) / sizeof(s_aszNoLevelSkills[0])); ++i )
        {
            if ( strName == s_aszNoLevelSkills[i] )
                return true;
        }
        return false;
    }

    // The state of list whose icon is (or holds) the hover window; NULL when none.
    SMagicState* FindHoveredState(CIFMagicStateBoard::StateList& list)
    {
        for ( CIFMagicStateBoard::StateList::iterator it = list.begin(); it != list.end(); ++it )
        {
            if ( it->pSlot->IsAncestorOf(CGWnd::GetHoverWindow()) )
                return &*it;
        }
        return NULL;
    }

    // The bubble text of BuildHoveredStateTooltip: a 128-character format buffer, the title (SetTipText)
    // and the white lines (AddTextLine), " " as the empty separator line.
    struct STooltipWriter
    {
        explicit STooltipWriter(CIFHelperBubbleWindow* pBubble) : m_pBubble(pBubble), m_strSeparator(L" ") {}

        void Format(const wchar_t* pszFormat, ...)
        {
            va_list args;
            va_start(args, pszFormat);
            vswprintf_s(m_szBuffer, 128, pszFormat, args);
            va_end(args);
        }
        // The formatted buffer as the title / as a line.
        void Title()
        {
            m_strLine.assign(m_szBuffer);
            m_pBubble->SetTipText(m_strLine, 0, COLOR_WHITE, 1);
        }
        void Line(DWORD dwColor = COLOR_WHITE)
        {
            m_strLine.assign(m_szBuffer);
            m_pBubble->AddTextLine(m_strLine, 0, dwColor, 0, 1);
        }
        void TitleString(const LWString& strText) { m_pBubble->SetTipText(strText, 0, COLOR_WHITE, 1); }
        void AddLine(const LWString& strText)     { m_pBubble->AddTextLine(strText, 0, COLOR_WHITE, 0, 1); }
        void Separator()                          { AddLine(m_strSeparator); }

        CIFHelperBubbleWindow*  m_pBubble;
        LWString                m_strSeparator;
        LWString                m_strLine;
        wchar_t                 m_szBuffer[128];

    private:
        STooltipWriter& operator=(const STooltipWriter&); // not defined
    };
}

// 0x806350
CIFMagicStateBoard::CIFMagicStateBoard()   // : CIFWnd() (0x654520)
    : m_pSkillData(NULL)
{
}

// 0x806210 (scalar deleting 0x806440, CTextBoard thunk 0x806330): the two maps (their values are not
// freed), the two lists (the icons stay with the window tree), then ~CIFWnd (0x653720).
CIFMagicStateBoard::~CIFMagicStateBoard()
{
}

// 0x806460
CIFMagicStateBoard* CIFMagicStateBoard::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFMagicStateBoard));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFMagicStateBoard();
}

// 0x7FD9B0
void CIFMagicStateBoard::DestroyObject(CIFMagicStateBoard* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFMagicStateBoard();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x806320)
void* CIFMagicStateBoard::GetClassMetadataAddress()
{
    return &g_CIFMagicStateBoardRuntimeClass;
}

// slot 1 (0x806340): the dword at record+0x0C (0xEEC934).
INT_PTR CIFMagicStateBoard::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFMagicStateBoardRuntimeClass.pParent;
}

// slot 5 (0x8050A0)
void CIFMagicStateBoard::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId != TIMER_REFRESH )
        return;
    if ( IsAncestorOf(CGWnd::GetHoverWindow()) )
        ShowStateTooltip();
    if ( !g_pLocalPlayer )
        return;
    LVector<SAttachedEffectInfo>::Type vecEffects;
    if ( g_pLocalPlayer->CollectAttachedEffectInfos(&vecEffects) )
    {
        for ( LVector<SAttachedEffectInfo>::Type::iterator it = vecEffects.begin(); it != vecEffects.end(); ++it )
            SetSkillAdmittanceState(it->nSkillId, it->bDetected);
        RefreshAdmittanceStates();
    }
}

// slot 10 (0x7FEDA0)
char CIFMagicStateBoard::OnCreate(int /*nParam*/)
{
    AddTimer(TIMER_REFRESH, 1000);
    AcquireCachedTextureByName(LString(s_szBuffEffect));
    return 1;
}

// slot 11 (0x7FEE40)
char CIFMagicStateBoard::OnDestroy()
{
    m_listTimed.clear();
    m_listLower.clear();
    m_mapSkillStates.clear();
    m_mapItemStates.clear();
    ReleaseCachedTextureByName(LString(s_szBuffEffect));
    return 1;
}

// slot 12 (0x8056A0)
void CIFMagicStateBoard::UpdateChildrenAndOrder()
{
    CIFWnd::UpdateChildrenAndOrder();

    // The timed list. A skill buff whose disappear effect has ended and a timed event whose time is up
    // leave the board.
    DWORD dwFrameTime = g_dwElapsedTime;
    StateList::iterator it = m_listTimed.begin();
    while ( it != m_listTimed.end() )
    {
        SMagicState& state = *it;
        CIFGauge* pGauge = state.pSlot->m_pGauge;
        if ( state.llDuration == NO_END )
        {
            SetGaugeFill(pGauge, 1.0f);
        }
        else
        {
            state.llElapsed += dwFrameTime;
            if ( state.llElapsed > state.llDuration )
            {
                state.llElapsed = state.llDuration;
                if ( state.dwId == SPECIAL_OPERATION_SKILL )
                {
                    RemoveSkillState(SPECIAL_OPERATION_SKILL, 0);
                    break;
                }
            }
            SetGaugeFill(pGauge, (float)((double)(state.llDuration - state.llElapsed) / (double)state.llDuration));
        }

        CIFStateSlot* pSlot = state.pSlot;
        if ( pSlot->m_byEffectMode == CIFStateSlot::EFFECT_MODE_DISAPPEAR
             && pSlot->m_byEffectState == CIFStateSlot::EFFECT_STATE_DONE )
        {
            ReleaseStateSlot(&state);
            it = m_listTimed.erase(it);
            LayoutStateIcons();
            continue;
        }
        if ( state.byKind == SMagicState::KIND_PREMIUM_ITEM )
        {
            // The premium timers run only while the player fights; the second one first.
            CIFGauge* pSecondGauge = pSlot->m_pSecondGauge;
            if ( state.llSecondTotal == NO_END )
            {
                SetGaugeFill(pSecondGauge, 1.0f);
            }
            else if ( !state.bPaused )
            {
                DWORD dwFirst = state.dwFirstTimer;
                DWORD dwSecond = state.dwSecondTimer;
                if ( g_pLocalPlayer->GetInCombat() == 1 )
                {
                    DWORD dwSpent = dwFrameTime;
                    bool bFirstRuns = true;
                    if ( dwSecond )
                    {
                        if ( dwSecond > dwFrameTime )
                        {
                            dwSecond -= dwFrameTime;
                            bFirstRuns = false;
                        }
                        else
                        {
                            dwSpent = dwFrameTime - dwSecond;
                            dwSecond = 0;
                        }
                    }
                    if ( bFirstRuns )
                        dwFirst = dwFirst <= dwSpent ? 0 : dwFirst - dwSpent;
                }
                const __int64 llLeft = (__int64)dwFirst + (__int64)dwSecond;
                SetGaugeFill(pSecondGauge, llLeft < state.llSecondTotal
                                               ? (float)((double)llLeft / (double)state.llSecondTotal) : 1.0f);
                state.dwFirstTimer = dwFirst;
                state.dwSecondTimer = dwSecond;
            }
        }
        if ( state.byKind == SMagicState::KIND_TIMED_EVENT && state.llElapsed >= state.llDuration )
        {
            ReleaseStateSlot(&state);
            it = m_listTimed.erase(it);
            LayoutStateIcons();
            continue;
        }
        ++it;
    }

    // The lower list: the gauges only.
    const DWORD dwLowerFrameTime = g_dwElapsedTime;
    for ( StateList::iterator itLower = m_listLower.begin(); itLower != m_listLower.end(); ++itLower )
    {
        SMagicState& state = *itLower;
        CIFGauge* pGauge = state.pSlot->m_pGauge;
        if ( state.llDuration == NO_END )
        {
            SetGaugeFill(pGauge, 1.0f);
            continue;
        }
        state.llElapsed += dwLowerFrameTime;
        if ( state.llElapsed > state.llDuration )
            state.llElapsed = state.llDuration;
        SetGaugeFill(pGauge, (float)((double)(state.llDuration - state.llElapsed) / (double)state.llDuration));
    }
}

// slot 29 (0x800430)
int CIFMagicStateBoard::StubReturnZero29(int /*nFlags*/, int x, int y)
{
    for ( StateList::iterator it = m_listTimed.begin(); it != m_listTimed.end(); ++it )
    {
        if ( !it->pSlot->HitTestPoint(x, y) )
            continue;
        SMagicState& state = *it;
        if ( !m_mapSkillStates.empty() && state.byKind == SMagicState::KIND_COMPOSITE )
            g_pCGInterface->ToggleCompositeItemWnd(1, state.dwId);
        if ( state.byKind == SMagicState::KIND_TC_BUFF && state.llElapsed >= ONE_HOUR_MS )
        {
            if ( CIFMessageBox* pBox = CreateConfirmBox() )
            {
                wchar_t szText[128];
                swprintf_s(szText, 128, g_TextStringManager.GetText(L"UIIT_CTL_TC_PASS_BUFF")->c_str());
                pBox->SetMessageText(LWString(szText), 0xFFFFFFFF, 1);
                pBox->SetParam("simple_msgbox_type", SIMPLE_MSGBOX_TC_PASS);
            }
        }
        if ( state.byKind == SMagicState::KIND_PREMIUM_ITEM && !state.dwPremiumFlag )
        {
            if ( CIFMessageBox* pBox = CreateConfirmBox() )
            {
                pBox->SetParam("simple_msgbox_type", SIMPLE_MSGBOX_GOLDTIME);
                wchar_t szText[128];
                szText[0] = L'\0';   // another pause value: an empty text (uninitialised in the original)
                if ( state.bPaused == 0 || state.bPaused == 1 )
                {
                    const wchar_t* pszKey = state.bPaused ? L"UIIT_STT_GOLDTIME_PAUSE_STOP"
                                                          : L"UIIT_STT_GOLDTIME_PAUSE_START";
                    swprintf_s(szText, 128, g_TextStringManager.GetText(pszKey)->c_str());
                    pBox->SetParam("active_state", state.bPaused ? 0 : 1);
                    pBox->SetParam("category_premium_item", state.byPremiumCategory);
                    pBox->SetParam("id", state.dwId);
                }
                pBox->SetMessageText(LWString(szText), 0xFFFFFFFF, 1);
            }
        }
    }
    return 1;
}

// slot 32 (0x7FDA40)
int CIFMagicStateBoard::StubReturnZero32(int /*nFlags*/, int /*x*/, int /*y*/)
{
    SetCapture();
    return 1;
}

// slot 33 (0x800820)
int CIFMagicStateBoard::StubReturnZero33(int /*nFlags*/, int x, int y)
{
    if ( !IsCapture() )
        return 1;
    ReleaseCapture();
    StateList::iterator it = m_listTimed.begin();
    for ( ; it != m_listTimed.end(); ++it )
    {
        if ( it->pSlot->HitTestPoint(x, y) )
            break;
    }
    if ( it == m_listTimed.end() )
        return 1;
    SMagicState& state = *it;
    if ( state.pSlot->m_byEffectMode == CIFStateSlot::EFFECT_MODE_DISAPPEAR )
        return 1;
    const DWORD dwSkillId = state.dwId;
    if ( state.byKind != SMagicState::KIND_SKILL )
        return 1;
    CSkillData* pSkill = g_GlobalDataManager.FindSkillDataOnDemand(dwSkillId);
    if ( pSkill->m_params.pNbuf && !pSkill->m_params.pLnks )
        return 1;
    SSkillRecord* pRecord = g_GlobalDataManager.GetSkillData(dwSkillId);
    if ( !pRecord )
        return 1;
    if ( pSkill->m_params.pCbuf )
    {
        // A buff that asks before it is cancelled.
        g_pCGInterface->GetMessageBoxManager()->CreateMessageBox(g_pCGInterface, MSGBOX_CONFIRM_CANCEL_BUFF,
                                                                 dwSkillId, g_dwLocalPlayerGID, LWString(L""));
    }
    else if ( pRecord->dwID != SPECIAL_OPERATION_SKILL )
    {
        g_InterfaceNetSender.SendSilkMallItemCancel(dwSkillId, pSkill->m_params.pLnks ? state.dwToken : 0);
    }
    return 1;
}

// new slot 49 (0x8051A0)
void CIFMagicStateBoard::ShowStateTooltip()
{
    CIFHelperBubbleWindow* pBubble = g_pCGInterface->GetHelperBubble();
    if ( !pBubble )
        return;
    pBubble->m_pTextBox->SetExtentAlias(200, 1);
    CIFWnd* pHovered = BuildHoveredStateTooltip(pBubble);
    if ( !pHovered )
        return;
    pBubble->SetVisible(1);
    pBubble->m_pTargetWnd = pHovered;
    pBubble->ResizeToText();
    RECT rc;
    pHovered->GetRect(&rc);   // 0x8051F8: anchor to the hovered icon, not the whole board
    pBubble->PositionNear(&rc, m_dwTooltipAnchor);
    pBubble->RequestTailReorder();
}

// 0x800A10
CIFWnd* CIFMagicStateBoard::BuildHoveredStateTooltip(CIFHelperBubbleWindow* pBubble)
{
    SMagicState* pState = FindHoveredState(m_listTimed);
    if ( !pState )
        pState = FindHoveredState(m_listLower);
    if ( !pState )
        return NULL;

    STooltipWriter tip(pBubble);
    pBubble->ResetBubble();
    const __int64 llRemaining = pState->llDuration - pState->llElapsed;
    switch ( pState->byKind )
    {
    case SMagicState::KIND_SKILL:
    {
        CSkillData* pSkill = g_GlobalDataManager.FindSkillDataOnDemand(pState->dwId);
        SSkillTooltipInfo info;
        pSkill->BuildSkillTooltip(TOOLTIP_PARTS_ALL, &info, 1);
        SSkillRecord* pRecord = pSkill->GetRecord();
        if ( pState->dwId == SPECIAL_OPERATION_SKILL )
        {
            tip.Format(L"%s", Text(pRecord->strUISkillName));
            tip.Title();
            tip.Separator();
            tip.AddLine(*g_TextStringManager.GetText(pRecord->strUISkillToolTip));
        }
        else
        {
            if ( IsNoLevelSkill(pRecord->strUISkillName) )
                tip.Format(L"%s", Text(pRecord->strUISkillName));
            else
                tip.Format(L"%s %s %d", Text(pRecord->strUISkillName), Text(L"UIIT_STT_LEVEL_LV"),
                           pRecord->byBasicLevel);
            tip.Title();
            if ( pState->pSlot->m_bAdmittance )
            {
                tip.Format(L"(%s)", Text(L"UIIT_TOOLTIP_OPERATION_STOP"));
                tip.Line(COLOR_OPERATION_STOP);
            }
            tip.Separator();
            LWString strDescription(*g_TextStringManager.GetText(pRecord->strUISkillToolTipDesc));
            if ( !strDescription.empty() )
            {
                strDescription.append(L"\n", 1);
                tip.AddLine(strDescription);
            }
            tip.AddLine(info.strEffect);
        }

        if ( !pState->strName.empty() )
        {
            const LWString strTarget = MultiToLWString(pState->strName);
            tip.Format(L"%s : %s", Text(L"UIIT_STT_TARGETTING"), strTarget.c_str());
            tip.Line();
        }
        if ( pState->llDuration != NO_END )
        {
            if ( llRemaining >= ONE_HOUR_MS )
                tip.Format(L"%s: %d%s %d%s %d%s", Text(L"UIIT_STT_REMAIN_TIME"),
                           (int)(llRemaining / ONE_DAY_MS), Text(L"PARAM_DAY"),
                           (int)(llRemaining % ONE_DAY_MS / ONE_HOUR_MS), Text(L"PARAM_HOUR"),
                           (int)(llRemaining % ONE_DAY_MS % ONE_HOUR_MS / ONE_MINUTE_MS), Text(L"PARAM_MINUTE"));
            else if ( llRemaining < ONE_MINUTE_MS )
                tip.Format(L"%s %d%s", Text(L"UIIT_STT_REMAIN_TIME"), (int)(llRemaining / 1000),
                           Text(L"PARAM_SECOND"));
            else    // the extra PARAM_REMAIN argument has no place in the format
                tip.Format(L"%s %d%s %d%s", Text(L"UIIT_STT_REMAIN_TIME"), (int)(llRemaining / ONE_MINUTE_MS),
                           Text(L"PARAM_MINUTE"), (int)(llRemaining % ONE_MINUTE_MS / 1000),
                           Text(L"PARAM_SECOND"), Text(L"PARAM_REMAIN"));
            tip.Line();
        }
        if ( pRecord->strUISkillName == L"SN_SKILL_MALL_PRE_APRU_GLOBAL_4W"
          && g_Game.m_settings.dwLanguage == LANGUAGE_PREFERRED_ACCESS )
        {
            tip.AddLine(*g_TextStringManager.GetText(L"UIIT_STT_PREMIUM_PREFERRED_GAME_ACCESS "));
        }
        break;
    }

    case 4:     // an item timer
    {
        tip.Format(L"%s", Text(g_GlobalDataManager.GetItemData(pState->dwId)->strNameStrID));
        tip.Title();
        tip.Separator();
        if ( pState->llDuration == NO_END )
            break;
        const int nDays    = (int)(llRemaining / ONE_DAY_MS);
        const int nHours   = (int)(llRemaining % ONE_DAY_MS / ONE_HOUR_MS);
        const int nMinutes = (int)(llRemaining % ONE_DAY_MS % ONE_HOUR_MS / ONE_MINUTE_MS);
        if ( pState->llDuration / 1000 <= ONE_MINUTE_MS )
            tip.Format(L"%s: %d%s", Text(L"PARAM_DURA"), (int)(pState->llDuration / ONE_MINUTE_MS),
                       Text(L"PARAM_MINUTE"));
        else
            tip.Format(L"%s: %d%s", Text(L"PARAM_DURA"), (int)(pState->llDuration / ONE_HOUR_MS),
                       Text(L"PARAM_HOUR"));
        tip.Line();
        tip.Separator();
        if ( llRemaining < ONE_MINUTE_MS )
            tip.Format(L"%s: %d%s", Text(L"PARAM_REMAINED_PERIOD"), (int)(llRemaining / 1000),
                       Text(L"PARAM_SECOND"));
        else
            tip.Format(L"%s: %d%s %d%s %d%s", Text(L"PARAM_REMAINED_PERIOD"), nDays, Text(L"PARAM_DAY"),
                       nHours, Text(L"PARAM_HOUR"), nMinutes, Text(L"PARAM_MINUTE"));
        tip.Line();
        break;
    }

    case SMagicState::KIND_PREMIUM_ITEM:
    {
        tip.Format(L"%s", Text(g_GlobalDataManager.GetItemData(pState->dwId)->strNameStrID));
        tip.Title();
        tip.Separator();
        if ( pState->llDuration != NO_END )
        {
            tip.Format(L"%s: %d%s", Text(L"PARAM_REMAINED_PERIOD"), (int)(llRemaining / ONE_DAY_MS),
                       Text(L"PARAM_DAY"));
            tip.Line();
            tip.Format(L"(%d%s %d%s %d%s)", (int)(llRemaining / ONE_DAY_MS), Text(L"PARAM_DAY"),
                       (int)(llRemaining % ONE_DAY_MS / ONE_HOUR_MS), Text(L"PARAM_HOUR"),
                       (int)(llRemaining % ONE_DAY_MS % ONE_HOUR_MS / ONE_MINUTE_MS), Text(L"PARAM_MINUTE"));
            tip.Line();
        }
        if ( pState->llSecondTotal == NO_END )
            break;
        // The two pausable timers: the one carried over from the previous day and today's.
        const DWORD dwTotal = pState->dwSecondTimer + pState->dwFirstTimer;
        if ( dwTotal < ONE_MINUTE_MS )
        {
            tip.Format(L"%s: %d%s", Text(L"PARAM_REMAINED_TIME"), (int)(dwTotal / 1000), Text(L"PARAM_SECOND"));
            tip.Line();
            // The previous day's seconds are always shown as 0.
            tip.Format(L"(%s %d%s + %s %d%s)", Text(L"PARAM_PREVIOUS_DAY"), 0, Text(L"PARAM_SECOND"),
                       Text(L"PARAM_TODAY"), (int)(pState->dwFirstTimer / 1000), Text(L"PARAM_SECOND"));
        }
        else
        {
            tip.Format(L"%s: %d%s", Text(L"PARAM_REMAINED_TIME"), (int)(dwTotal / ONE_MINUTE_MS),
                       Text(L"PARAM_MINUTE"));
            tip.Line();
            tip.Format(L"(%s %d%s + %s %d%s)", Text(L"PARAM_PREVIOUS_DAY"),
                       (int)(pState->dwSecondTimer / ONE_MINUTE_MS), Text(L"PARAM_MINUTE"), Text(L"PARAM_TODAY"),
                       (int)(pState->dwFirstTimer / ONE_MINUTE_MS), Text(L"PARAM_MINUTE"));
        }
        tip.Line();
        break;
    }

    case SMagicState::KIND_COMPOSITE:
    case 13:
    {
        tip.Format(L"%s", Text(g_GlobalDataManager.GetItemData(pState->dwId)->strNameStrID));
        tip.Title();
        tip.Separator();
        if ( llRemaining < ONE_MINUTE_MS )
            tip.Format(L"%s: %d%s", Text(L"UIIT_STT_REMAIN_TIME"), (int)(llRemaining / 1000),
                       Text(L"PARAM_SECOND"));
        else
            tip.Format(L"%s: %d%s %d%s %d%s", Text(L"UIIT_STT_REMAIN_TIME"), (int)(llRemaining / ONE_DAY_MS),
                       Text(L"PARAM_DAY"), (int)(llRemaining % ONE_DAY_MS / ONE_HOUR_MS), Text(L"PARAM_HOUR"),
                       (int)(llRemaining % ONE_DAY_MS % ONE_HOUR_MS / ONE_MINUTE_MS), Text(L"PARAM_MINUTE"));
        tip.Line();
        // The uses left of the skill states this item grants ("name: count unit").
        for ( SkillStateMap::iterator it = m_mapSkillStates.begin(); it != m_mapSkillStates.end(); ++it )
        {
            const SMagicSkillState* pSkillState = it->second;
            if ( pSkillState->dwValue != pState->dwId )
                continue;
            tip.Format(L"%s: ", Text(g_GlobalDataManager.GetItemData(pSkillState->dwKey)->strNameStrID));
            LWString strUses(tip.m_szBuffer);
            tip.Format(L"%d%s", pSkillState->byCount, Text(L"UIIT_STT_UNIT"));
            strUses.append(tip.m_szBuffer);
            tip.AddLine(strUses);
        }
        break;
    }

    case 6:     // the speciality (trade) time
    case 10:    // an item with a short timer
    {
        const __int64 llMinutes = llRemaining / 1000 / 60;
        const int     nSeconds  = (int)(llRemaining / 1000 % 60);
        const wchar_t* pszLabel = Text(L"UIIT_STT_ICON_SPECIALITY_TIME");
        if ( pState->byKind == 10 )
        {
            tip.Format(L"%s", Text(g_GlobalDataManager.GetItemData(pState->dwId)->strNameStrID));
            tip.Title();
            tip.Separator();
            pszLabel = Text(L"UIIT_STT_REMAIN_TIME");
        }
        if ( llRemaining <= ONE_MINUTE_MS )
            tip.Format(L"%s: %d%s", pszLabel, nSeconds, Text(L"PARAM_SECOND"));
        else
            tip.Format(L"%s: %d%s %d%s", pszLabel, (int)llMinutes, Text(L"PARAM_MINUTE"), nSeconds,
                       Text(L"PARAM_SECOND"));
        if ( pState->byKind == 6 )
            tip.Title();
        else
            tip.Line();
        break;
    }

    case 11:    // a safe trade in progress
        tip.TitleString(*g_TextStringManager.GetText(L"UIIT_STT_SAFETRADE_PROGRESS"));
        break;

    case 9:     // the Vietnam fatigue system
    {
        const int nHours   = (int)(llRemaining / ONE_HOUR_MS);
        const int nMinutes = (int)(llRemaining % ONE_HOUR_MS / ONE_MINUTE_MS);
        LWString strText;   // stays empty for another id
        if ( pState->dwId == 0 )
            strText.assign(*g_TextStringManager.GetText(L"UIIT_MSG_VIETNAM_MRSYSTEM_TOOLTIP_100"));
        else if ( pState->dwId == 1 )
            strText.assign(*g_TextStringManager.GetText(L"UIIT_MSG_VIETNAM_MRSYSTEM_TOOLTIP_50"));
        else if ( pState->dwId == 2 )
            strText.assign(*g_TextStringManager.GetText(L"UIIT_MSG_VIETNAM_MRSYSTEM_TOOLTIP_0"));
        tip.TitleString(strText);
        if ( pState->dwId != 2 )
        {
            tip.Separator();
            tip.Format(L"%s: %d%s %d%s", Text(L"UIIT_STT_REMAIN_TIME"), nHours, Text(L"PARAM_HOUR"), nMinutes,
                       Text(L"PARAM_MINUTE"));
            tip.Line();
        }
        break;
    }

    case SMagicState::KIND_TC_BUFF:
    case 8:     // the training camp buffs: saved (7) / reserved (8)
    {
        const int nHours   = (int)(llRemaining / ONE_HOUR_MS);
        const int nMinutes = (int)(llRemaining % ONE_HOUR_MS / ONE_MINUTE_MS);
        tip.Format(L"%s", Text(pState->byKind == SMagicState::KIND_TC_BUFF ? L"UIIT_CTL_TC_SAVE_BUFF"
                                                                            : L"UIIT_CTL_TC_RESERVE_BUFF"));
        tip.Title();
        tip.Separator();
        tip.Format(L"%s: %d%s %d%s", Text(L"UIIT_STT_REMAIN_TIME"), nHours, Text(L"PARAM_HOUR"), nMinutes,
                   Text(L"PARAM_MINUTE"));
        tip.Line();
        if ( pState->byKind == 8 )
        {
            STrainingCampMember* pMember = g_charDependentData.FindTrainingCampMemberByKey(pState->dwId);
            if ( !pMember )
                break;
            if ( !(pMember->strName == g_charDependentData.GetTrainingCamp()->strName) )
            {
                tip.Format(L"%s: %s", Text(L"UIIT_STT_LETTER_SENDER"), pMember->strName.c_str());
                tip.Line();
            }
            STrainingCampValue* pValue = g_charDependentData.FindTrainingCampValue(pState->dwId);
            if ( pValue->dwKey != pState->dwId )
                break;
            tip.Format(L"%s: %d %s", Text(L"UIIT_CTL_TC_RESERVE_BUFF_POINT"), pValue->dwValue,
                       Text(L"UIIT_STT_SILKMALL_P_POINT"));
        }
        else
        {
            tip.Format(L"%s: %d %s", Text(L"UIIT_CTL_TC_SAVE_BUFF_POINT"), g_charDependentData.m_dw300,
                       Text(L"UIIT_STT_SILKMALL_P_POINT"));
        }
        tip.Line();
        break;
    }

    case SMagicState::KIND_ABNORMAL:
    {
        // "PARAM_<state>" (the name) with the grade, the description and the curse text.
        LWString strKey(L"PARAM_");
        const LWString strName(MultiToLWString(GetAbnormalStateInfo(pState->dwId, 1)).c_str());
        if ( !strName.empty() )
        {
            wchar_t szGrade[128];
            memset(szGrade, 0, sizeof(szGrade));
            if ( pState->byAbnormalLevel )
                swprintf_s(szGrade, 128, L" %d %s", pState->byAbnormalLevel, Text(L"UIIT_STT_GRADE"));
            strKey.append(strName);
            strKey.assign(*g_TextStringManager.GetText(strKey));
            strKey.append(szGrade);
            pBubble->SetTipText(strKey, 0, COLOR_WHITE, 1);
            if ( const char* pszDescription = GetAbnormalStateInfo(pState->dwId, 2) )
            {
                const LWString strDescription = MultiToLWString(pszDescription);
                swprintf_s(szGrade, 128, L"%s %s", Text(strDescription), Text(L"UIIT_STT_MACROPOTION_ABNORMAL"));
                tip.AddLine(LWString(szGrade));
            }
            strKey.assign(L"DE_UIIT_MSG_STATE_SKILL_CURSING_");
            strKey.append(strName);
            tip.Separator();
            tip.AddLine(*g_TextStringManager.GetText(strKey));
        }
        if ( pState->wAbnormalValue > 0 )
        {
            tip.Separator();
            tip.Format(L"%s %d", Text(L"PARAM_POWER"), pState->wAbnormalValue);
            tip.Line();
        }
        if ( pState->llDuration != NO_END )
        {
            if ( pState->llDuration < ONE_MINUTE_MS )
                tip.Format(L"%s %d%s", Text(L"UIIT_STT_REMAIN_TIME"), (int)(llRemaining / 1000),
                           Text(L"PARAM_SECOND"));
            else    // the extra PARAM_REMAIN argument has no place in the format
                tip.Format(L"%s %d%s %d%s", Text(L"UIIT_STT_REMAIN_TIME"), (int)(llRemaining / ONE_MINUTE_MS),
                           Text(L"PARAM_MINUTE"), (int)(llRemaining % ONE_MINUTE_MS / 1000),
                           Text(L"PARAM_SECOND"), Text(L"PARAM_REMAIN"));
            tip.Line();
        }
        break;
    }

    case 12:    // a server event mission
    {
        const SOwnedTimerData* pData = static_cast<const SOwnedTimerData*>(g_pCGInterface->FindOwnedData(pState->dwId));
        tip.Format(L"SN_SERVER_EVENT_MISSION_%d", pData->dwMissionId);
        const LWString strMissionKey(tip.m_szBuffer);
        tip.Format(L"%s\n", Text(strMissionKey));
        tip.Title();
        if ( pData->dwRewardType == 1 )
        {
            LWString strRewards(L"");
            if ( pData->byJobExpPercent )
            {
                tip.Format(L"%s %d%%", Text(L"UIIT_STT_JOBEXP"), pData->byJobExpPercent);
                strRewards.append(LWString(tip.m_szBuffer).c_str());
            }
            if ( pData->bySkillExpPercent )
            {
                tip.Format(pData->byJobExpPercent ? L"\n%s %d%%" : L"%s %d%%", Text(L"PARAM_SEXP"),
                           pData->bySkillExpPercent);
                strRewards.append(LWString(tip.m_szBuffer).c_str());
            }
            tip.AddLine(strRewards);
        }
        if ( pState->llDuration != NO_END )
        {
            if ( pState->llDuration < ONE_MINUTE_MS )
                tip.Format(L"\n%s %d%s", Text(L"UIIT_STT_REMAIN_TIME"), (int)(llRemaining / 1000),
                           Text(L"PARAM_SECOND"));
            else    // the extra PARAM_REMAIN argument has no place in the format
                tip.Format(L"\n%s %d%s %d%s", Text(L"UIIT_STT_REMAIN_TIME"), (int)(llRemaining / ONE_MINUTE_MS),
                           Text(L"PARAM_MINUTE"), (int)(llRemaining % ONE_MINUTE_MS / 1000),
                           Text(L"PARAM_SECOND"), Text(L"PARAM_REMAIN"));
            tip.Line();
        }
        break;
    }

    case SMagicState::KIND_TIMED_EVENT:
    {
        SGroupWorldConfig* pConfig = g_GlobalDataManager.FindRecordAt2132(pState->dwId);
        tip.Format(L"%s", Text(pConfig->strSubject));
        tip.Title();
        tip.Separator();
        tip.Format(L"%s", Text(pConfig->strExplanation));
        tip.Line();
        tip.Separator();
        tip.Format(L"%s: %d%s %d%s %d%s", Text(L"UIIT_STT_REMAIN_TIME"), (int)(llRemaining / ONE_HOUR_MS),
                   Text(L"PARAM_HOUR"), (int)(llRemaining % ONE_HOUR_MS / ONE_MINUTE_MS), Text(L"PARAM_MINUTE"),
                   (int)(llRemaining / 1000 % 60), Text(L"PARAM_SECOND"));
        tip.Line();
        break;
    }

    default:
        break;
    }
    return pState->pSlot;
}

// 0x7FDA20
bool CIFMagicStateBoard::CanDisplaySkill(DWORD /*dwSkillId*/)
{
    const DWORD* pDura = m_pSkillData->m_params.pDura;
    return !pDura || *pDura;
}

// 0x7FFC10
void CIFMagicStateBoard::LayoutStateIcons()
{
    POINT ptOrigin;
    GetPosition(&ptOrigin);
    int nTimed = 0;
    for ( StateList::iterator it = m_listTimed.begin(); it != m_listTimed.end(); ++it, ++nTimed )
    {
        const SMagicState state = *it;   // the original lays out a copy
        CIFStateSlot* pSlot = state.pSlot;
        pSlot->MoveTo(ptOrigin.x + CELL_WIDTH * (nTimed % COLUMN_COUNT),
                      ptOrigin.y + CELL_HEIGHT * (nTimed / COLUMN_COUNT));
        pSlot->SetIcon(GetStateIconPath(state.byKind, state.dwId, state.bPaused));
        pSlot->m_pGauge->SetVisible(state.llDuration != NO_END ? 1 : 0);
        if ( pSlot->m_pSecondGauge )
            pSlot->m_pSecondGauge->SetVisible(state.llSecondTotal != NO_END ? 1 : 0);
    }
    const int nTimedRows = RowCount(nTimed);
    int nLower = 0;
    for ( StateList::iterator it = m_listLower.begin(); it != m_listLower.end(); ++it, ++nLower )
    {
        const SMagicState state = *it;
        CIFStateSlot* pSlot = state.pSlot;
        pSlot->MoveTo(ptOrigin.x + CELL_WIDTH * (nLower % COLUMN_COUNT),
                      CELL_HEIGHT * (nTimedRows + nLower / COLUMN_COUNT) + ptOrigin.y + 2);
        pSlot->SetIcon(GetStateIconPath(state.byKind, state.dwId, 1));
        pSlot->m_pGauge->SetVisible(state.llDuration != NO_END ? 1 : 0);
        if ( pSlot->m_pSecondGauge )
            pSlot->m_pSecondGauge->SetVisible(1);
    }
    SetExtentAlias(BOARD_WIDTH, CELL_HEIGHT * (RowCount(nLower) + nTimedRows));
}

// 0x800030
bool CIFMagicStateBoard::HasState(BYTE byKind, DWORD dwId)
{
    for ( StateList::iterator it = m_listTimed.begin(); it != m_listTimed.end(); ++it )
    {
        if ( it->byKind == byKind && it->dwId == dwId )
            return true;
    }
    return false;
}

// 0x800100
void CIFMagicStateBoard::SetSkillAdmittanceState(DWORD dwSkillId, BYTE bAdmittance)
{
    for ( StateList::iterator it = m_listTimed.begin(); it != m_listTimed.end(); ++it )
    {
        if ( it->byKind == SMagicState::KIND_SKILL && it->dwId == dwSkillId )
            it->pSlot->SetAdmittanceState(bAdmittance);
    }
}

// 0x800160
void CIFMagicStateBoard::RefreshAdmittanceStates()
{
    SMagicState* pLastActive = NULL;
    for ( StateList::iterator it = m_listTimed.begin(); it != m_listTimed.end(); ++it )
    {
        if ( it->byKind != SMagicState::KIND_SKILL )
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

// 0x800210
SMagicState* CIFMagicStateBoard::FindAbnormalState(DWORD dwStateBit)
{
    for ( StateList::iterator it = m_listLower.begin(); it != m_listLower.end(); ++it )
    {
        if ( it->byKind == SMagicState::KIND_ABNORMAL && it->dwId == dwStateBit )
            return &*it;
    }
    return NULL;
}

// 0x800380
SMagicState* CIFMagicStateBoard::FindSkillState(DWORD dwSkillId, DWORD dwToken)
{
    for ( StateList::iterator it = m_listTimed.begin(); it != m_listTimed.end(); ++it )
    {
        if ( it->byKind == SMagicState::KIND_SKILL && it->dwId == dwSkillId && it->dwToken == dwToken )
            return &*it;
    }
    for ( StateList::iterator it = m_listLower.begin(); it != m_listLower.end(); ++it )
    {
        if ( it->byKind == SMagicState::KIND_SKILL && it->dwId == dwSkillId && it->dwToken == dwToken )
            return &*it;
    }
    return NULL;
}

// 0x803C10
int CIFMagicStateBoard::FindAvailableSlotId()
{
    int nLast = 0;
    bool bAny = false;
    for ( StateList::iterator it = m_listTimed.begin(); it != m_listTimed.end(); ++it )
    {
        const int nId = it->pSlot->GetControlId();
        if ( (unsigned int)(nId - nLast) > 1 )
            return nLast + 1;
        nLast = nId;
        bAny = true;
    }
    for ( StateList::iterator it = m_listLower.begin(); it != m_listLower.end(); ++it )
    {
        const int nId = it->pSlot->GetControlId();
        if ( (unsigned int)(nId - nLast) > 1 )
            return nLast + 1;
        nLast = nId;
        bAny = true;
    }
    return bAny ? nLast + 1 : 0;
}

// 0x803CD0
void CIFMagicStateBoard::CreateStateSlot(SMagicState* pState, BYTE bOwn)
{
    BYTE bSecondGauge = 0;
    BYTE bFramed = 0;
    BYTE bSkill = 0;
    if ( pState->byKind == SMagicState::KIND_PREMIUM_ITEM )
    {
        bSecondGauge = 1;
    }
    else if ( pState->byKind == SMagicState::KIND_SKILL )
    {
        bSkill = 1;
        bFramed = g_GlobalDataManager.FindSkillDataOnDemand(pState->dwId)->m_params.pLnks != NULL;
    }
    if ( pState->pSlot )
        CGWnd::ScheduleWindowDelete(pState->pSlot);
    const int nSlotId = FindAvailableSlotId();
    RECT rcSlot = { 0, 0, ICON_SIZE, ICON_SIZE };
    pState->pSlot = static_cast<CIFStateSlot*>(
        CGWnd::CreateWnd(this, &g_CIFStateSlotRuntimeClass, &rcSlot, nSlotId, 0));
    pState->pSlot->SetIconSize(ICON_SIZE, ICON_SIZE);
    pState->pSlot->AddStyle(CIFWnd::STYLE_TOOLTIP);
    pState->pSlot->CreateSlotContents(1, bSecondGauge, bFramed, bOwn, bSkill);
}

// 0x803E00
void CIFMagicStateBoard::RefreshItemStateData()
{
    for ( ItemStateMap::iterator it = m_mapItemStates.begin(); it != m_mapItemStates.end(); ++it )
        g_InterfaceNetSender.SendItemStateRequest(it->second->dwKind, it->second->dwRefItemId);
}

// 0x803E70
void CIFMagicStateBoard::SetPremiumStateFlag(BYTE byCategory, DWORD dwId, DWORD dwFlag)
{
    for ( StateList::iterator it = m_listTimed.begin(); it != m_listTimed.end(); ++it )
    {
        if ( it->byPremiumCategory == byCategory && it->dwId == dwId )
            it->dwPremiumFlag = dwFlag;
    }
}

// 0x8048C0
void CIFMagicStateBoard::AddSkillState(DWORD dwSkillId, DWORD dwToken, BYTE bOwn, DWORD dwStartTime, DWORD dwNow,
                                       LString strName, BYTE bNoSlot)
{
    SMagicState state;
    state.byKind = SMagicState::KIND_SKILL;
    state.dwId = dwSkillId;
    state.dwStartTime = dwStartTime;
    state.dwToken = dwToken;
    state.strName = strName;
    state.llElapsed = 0;
    m_pSkillData = NULL;
    m_pSkillData = g_GlobalDataManager.FindSkillDataOnDemand(dwSkillId);
    if ( !CanDisplaySkill(dwSkillId) )
        return;
    CSkillData* pSkill = m_pSkillData;
    state.bTimed = 1;
    if ( !bOwn && pSkill->m_params.pBbuf )
        state.bTimed = 0;   // a server debuff: the lower list
    if ( !pSkill->m_params.pDura || pSkill->m_params.apEfr[2] )
    {
        state.llDuration = NO_END;
    }
    else if ( *pSkill->m_params.pDura )
    {
        // The duration counts from dwStartTime; the elapsed part is what is left of it at dwNow.
        state.llDuration = (DWORD)(*pSkill->m_params.pDura + dwStartTime);
        if ( dwNow )
            state.llElapsed = state.llDuration - (__int64)dwNow;
    }
    StateList& list = state.bTimed ? m_listTimed : m_listLower;
    if ( !bNoSlot )
    {
        CreateStateSlot(&state, bOwn);
        list.push_back(state);
    }
    LayoutStateIcons();
}

// 0x804AB0
void CIFMagicStateBoard::UpdateSkillStateTime(DWORD dwSkillId, DWORD dwToken, DWORD dwNow)
{
    SMagicState* pState = FindSkillState(dwSkillId, dwToken);
    if ( !pState )
        return;
    m_pSkillData = g_GlobalDataManager.FindSkillDataOnDemand(pState->dwId);
    if ( !CanDisplaySkill(pState->dwId) )
        return;
    const DWORD* pDura = m_pSkillData->m_params.pDura;
    if ( pDura && !m_pSkillData->m_params.apEfr[2] && *pDura && dwNow )
        pState->llElapsed = (DWORD)(*pDura + pState->dwStartTime - dwNow);
}

// 0x804B30
void CIFMagicStateBoard::RemoveSkillState(DWORD dwSkillId, DWORD dwToken)
{
    for ( StateList::iterator it = m_listTimed.begin(); it != m_listTimed.end(); ++it )
    {
        if ( it->byKind == SMagicState::KIND_SKILL && it->dwId == dwSkillId && it->dwToken == dwToken )
        {
            // The icon plays its disappear effect; UpdateChildrenAndOrder removes it afterwards.
            it->pSlot->SetEffectTexture(LString(s_szBuffEffect), CIFStateSlot::EFFECT_MODE_DISAPPEAR);
            it->pSlot->StartDisappearEffect();
            Vector3 vPos;
            vPos.x = g_pLocalPlayer->m_vWorldPos.x;
            vPos.y = g_pLocalPlayer->m_vWorldPos.y;
            vPos.z = g_pLocalPlayer->m_vWorldPos.z;
            g_pSoundBody->PlayOneShotSound(LString(s_szDisappearSound), &vPos, 1.0f);   // slot 12
            it->dwToken = 0;
            break;
        }
    }
    for ( StateList::iterator it = m_listLower.begin(); it != m_listLower.end(); ++it )
    {
        if ( it->byKind == SMagicState::KIND_SKILL && it->dwId == dwSkillId && it->dwToken == dwToken )
        {
            ReleaseStateSlot(&*it);
            m_listLower.erase(it);
            LayoutStateIcons();
            return;
        }
    }
}

// 0x804CF0
void CIFMagicStateBoard::UpdateState(const SMagicState* pState, BYTE bAdd)
{
    StateList& list = pState->bTimed ? m_listTimed : m_listLower;
    if ( bAdd )
    {
        for ( StateList::iterator it = list.begin(); it != list.end(); ++it )
        {
            if ( it->bTimed == pState->bTimed && it->byKind == pState->byKind && it->dwId == pState->dwId
                 && it->dwToken == pState->dwToken )
            {
                it->llElapsed = pState->llElapsed;
                it->dwFirstTimer = pState->dwFirstTimer;
                it->dwSecondTimer = pState->dwSecondTimer;
                it->bPaused = pState->bPaused;
                it->dwPremiumFlag = pState->dwPremiumFlag;
                return;
            }
        }
        SMagicState newState = *pState;
        CreateStateSlot(&newState, 0);
        list.push_back(newState);
        return;
    }
    for ( StateList::iterator it = list.begin(); it != list.end(); ++it )
    {
        if ( it->bTimed == pState->bTimed && it->byKind == pState->byKind && it->dwId == pState->dwId
             && it->dwToken == pState->dwToken )
        {
            ReleaseStateSlot(&*it);
            list.erase(it);
            return;
        }
    }
}

// 0x804E20
void CIFMagicStateBoard::ClearMagicStates(BYTE bKeepTimed)
{
    if ( !bKeepTimed )
    {
        ClearStateList(m_listTimed);
        ClearStateList(m_listLower);
        return;
    }
    for ( StateList::iterator it = m_listTimed.begin(); it != m_listTimed.end(); )
    {
        if ( it->byKind == SMagicState::KIND_SKILL )
        {
            CSkillData* pSkill = g_GlobalDataManager.FindSkillDataOnDemand(it->dwId);
            if ( !pSkill->m_params.pCbuf && !pSkill->m_params.pNbuf
                 && pSkill->GetRecord()->dwID != SPECIAL_OPERATION_SKILL )
            {
                ReleaseStateSlot(&*it);
                it = m_listTimed.erase(it);
                continue;
            }
        }
        ++it;
    }
    ClearStateList(m_listLower);
}

// 0x805A40
void CIFMagicStateBoard::UpdateSpecialState(BYTE byKind, DWORD dwId, BYTE bAdd, DWORD dwRemaining, DWORD dwParam,
                                            BYTE bPaused, BYTE byCategory)
{
    SMagicState state;
    state.byKind = byKind;
    state.dwId = dwId;
    m_pSkillData = NULL;
    switch ( byKind )
    {
    case SMagicState::KIND_PREMIUM_ITEM:
    {
        // Param1: the duration (s), Param3: the total of the two timers; dwParam: their seconds left.
        SItemRecord* pItem = g_GlobalDataManager.GetItemData(dwId);
        state.bTimed = 1;
        state.llDuration = 1000LL * (int)pItem->adwParamType[0];
        state.llElapsed = state.llDuration - 1000LL * dwRemaining;
        state.llSecondTotal = (int)pItem->adwParamType[2];
        state.dwFirstTimer = 1000 * LOWORD(dwParam);
        state.dwSecondTimer = 1000 * HIWORD(dwParam);
        state.bPaused = bPaused;
        state.byPremiumCategory = byCategory;
        break;
    }
    case 4:
    case 5:
    {
        CItemData* pData = g_GlobalDataManager.FindItemDataOnDemand(dwId);
        state.bTimed = 1;
        state.llElapsed = 0;
        if ( dwRemaining )
        {
            // Kind 4: Param2, kind 5: Param1 (seconds).
            const int nSeconds = (int)pData->GetRecord()->adwParamType[byKind == 4 ? 1 : 0];
            state.llDuration = (__int64)nSeconds * 1000;
            state.llElapsed = state.llDuration - 1000LL * dwRemaining;
        }
        break;
    }
    case 6:
        state.bTimed = 1;
        state.llElapsed = 0;
        if ( dwRemaining )
        {
            state.llDuration = TEN_MINUTES_MS;
            state.llElapsed = (__int64)(1000 * (600 - (unsigned __int64)dwRemaining));
        }
        break;
    case 7:
        state.bTimed = 1;
        state.llDuration = ONE_DAY_MS;
        state.llElapsed = ONE_DAY_MS - (__int64)dwRemaining;
        break;
    case 8:
        state.bTimed = 1;
        if ( dwRemaining )
        {
            state.llDuration = ONE_DAY_MS;
            state.llElapsed = ONE_DAY_MS - (__int64)dwRemaining;
        }
        else
        {
            state.llDuration = NO_END;
            state.llElapsed = NO_END;
        }
        break;
    case 9:     // the Vietnam fatigue condition: the hours of its thresholds
        state.bTimed = 1;
        state.llElapsed = 0;
        if ( dwRemaining )
        {
            if ( dwId == 0 )
            {
                state.llDuration = (__int64)CGInterface::GetFatigueThresholds()[0] * ONE_HOUR_MS;
                state.llElapsed = state.llDuration - 1000LL * dwRemaining;
            }
            else if ( dwId == 1 )
            {
                state.llDuration = ((__int64)CGInterface::GetFatigueThresholds()[1] - (__int64)CGInterface::GetFatigueThresholds()[0]) * ONE_HOUR_MS;
                state.llElapsed = state.llDuration - 1000LL * dwRemaining;
            }
        }
        else if ( dwId == 2 )
        {
            state.llDuration = NO_END;
            state.llElapsed = NO_END;
        }
        break;
    case 10:
    case 13:
        state.bTimed = 1;
        if ( !dwRemaining )
        {
            state.llDuration = NO_END;
            state.llElapsed = NO_END;
            break;
        }
        state.llDuration = 0;
        if ( SItemRecord* pItem = g_GlobalDataManager.GetItemData(dwId) )
            state.llDuration = 1000LL * (int)pItem->adwParamType[0];
        state.llElapsed = state.llDuration - 1000LL * dwRemaining;
        break;
    case 11:
        state.bTimed = 1;
        state.llDuration = NO_END;
        state.llElapsed = NO_END;
        break;
    case 12:
    {
        state.bTimed = 1;
        state.llElapsed = 0;
        const SOwnedTimerData* pData = static_cast<const SOwnedTimerData*>(g_pCGInterface->FindOwnedData(dwId));
        if ( !pData )
            return;
        if ( pData->dwRemainingSeconds )
        {
            state.llDuration = 1000LL * pData->dwDurationSeconds;
            state.llElapsed = state.llDuration - 1000LL * pData->dwRemainingSeconds;
        }
        break;
    }
    case SMagicState::KIND_TIMED_EVENT:
        state.bTimed = 1;
        state.llDuration = (DWORD)(1000 * dwParam);
        state.llElapsed = (__int64)(DWORD)(1000 * dwParam) - (__int64)(DWORD)(1000 * dwRemaining);
        break;
    default:
        break;
    }
    UpdateState(&state, bAdd);
}

// 0x805EA0
void CIFMagicStateBoard::UpdateAbnormalState(DWORD dwStateBit, BYTE bAdd, const SAbnormalState* pState)
{
    SMagicState state;
    state.dwId = dwStateBit;
    state.byKind = SMagicState::KIND_ABNORMAL;
    m_pSkillData = NULL;
    SMagicState* pExisting = FindAbnormalState(dwStateBit);
    if ( bAdd && pExisting )
    {
        pExisting->wAbnormalValue = pState->wValue02;
        pExisting->byAbnormalLevel = pState->byLevel;
        pExisting->llDuration = dwStateBit == STATE_TIME_BOMB ? NO_END : (__int64)pState->dwValue08;
        pExisting->llElapsed = pState->dwValue0C;
        return;
    }
    if ( bAdd )
    {
        state.wAbnormalValue = pState->wValue02;
        state.byAbnormalLevel = pState->byLevel;
        state.llDuration = pState->dwValue08;
        state.llElapsed = pState->dwValue0C;
    }
    state.bTimed = 0;
    UpdateState(&state, bAdd);
}

// 0x805230
void CIFMagicStateBoard::AddSkillStateMapping(DWORD dwValue, DWORD dwKey, BYTE byCount)
{
    SMagicSkillState* pState = new SMagicSkillState;
    pState->dwValue = dwValue;
    pState->dwKey = dwKey;
    pState->byCount = byCount;
    // A key that is already there keeps its old value (the new one leaks).
    m_mapSkillStates.insert(SkillStateMap::value_type(dwKey, pState));
}

// 0x805290
void CIFMagicStateBoard::AddItemStateMapping(DWORD dwKind, DWORD dwRefItemId)
{
    SMagicItemState* pState = new SMagicItemState;
    pState->dwKind = dwKind;
    pState->dwRefItemId = dwRefItemId;
    m_mapItemStates.insert(ItemStateMap::value_type(dwRefItemId, pState));
}

// 0x8052F0
void CIFMagicStateBoard::RemoveSkillStateMapping(DWORD dwKey)
{
    SkillStateMap::iterator it = m_mapSkillStates.find(dwKey);
    if ( it == m_mapSkillStates.end() )
        return;
    free(it->second);   // operator new maps to malloc in this build
    m_mapSkillStates.erase(it);
}

// 0x805360
void CIFMagicStateBoard::RemoveItemStateMapping(DWORD dwRefItemId)
{
    ItemStateMap::iterator it = m_mapItemStates.find(dwRefItemId);
    if ( it == m_mapItemStates.end() )
        return;
    free(it->second);   // operator new maps to malloc in this build
    m_mapItemStates.erase(it);
}

// 0x805430
void CIFMagicStateBoard::DecrementSkillStateCount(DWORD dwKey)
{
    SkillStateMap::iterator it = m_mapSkillStates.find(dwKey);
    if ( it != m_mapSkillStates.end() )
        --it->second->byCount;
}

// 0x805480
void CIFMagicStateBoard::RefreshSkillStateCount(DWORD dwRefItemId, DWORD dwKeyItemId)
{
    CItemData* pItem = g_GlobalDataManager.FindItemDataOnDemand(dwRefItemId);
    CItemData* pKeyItem = g_GlobalDataManager.FindItemDataOnDemand(dwKeyItemId);
    if ( !pItem->GetExtra() )
        return;
    const LString strCode = WideToLString(pKeyItem->GetRecord()->strCodeName);
    const LString strName(strCode.c_str());
    sDataStream* pStream = pItem->GetExtra()->FindStream(BUFF_STATUS_CODE, strName);
    if ( !pStream )
        return;
    // Only a UsedObjectLimit (UIL / USL / UQL) carries the uses; another stream leaves the count.
    if ( pStream->m_dw04 != 'UIL1' && pStream->m_dw04 != 'USL1' && pStream->m_dw04 != 'UQL1' )
        return;
    UsedObjectLimit* pStatus = static_cast<UsedObjectLimit*>(pStream);
    SkillStateMap::iterator it = m_mapSkillStates.find(dwKeyItemId);
    if ( it != m_mapSkillStates.end() )
        it->second->byCount = (BYTE)pStatus->m_nValue2;
}

// 0x7FDA70
void CIFMagicStateBoard::ReleaseStateSlot(SMagicState* pState)
{
    if ( pState->pSlot )
        CGWnd::DestroyWnd(pState->pSlot);
}

// 0x803DB0
void CIFMagicStateBoard::ClearStateList(StateList& list)
{
    for ( StateList::iterator it = list.begin(); it != list.end(); ++it )
    {
        if ( it->pSlot )
            CGWnd::DestroyWnd(it->pSlot);
    }
    list.clear();
}

// 0x7FDAB0
const char* GetAbnormalStateInfo(DWORD dwStateBit, int nField)
{
    struct SAbnormalStateInfo
    {
        DWORD       dwBit;
        const char* pszIcon;
        const char* pszName;
        const char* pszGroup;
    };
    static const SAbnormalStateInfo s_aInfo[] =
    {
        { 0x00000001, "icon\\stateodd\\s_freeze_icon.ddj",        "FZ",        "PARAM_RESTRICTION" },
        { 0x00000002, "icon\\stateodd\\s_frostbite_icon.ddj",     "FB",        "PARAM_RESTRICTION" },
        { 0x00000004, "icon\\stateodd\\s_electricshock_icon.ddj", "ES",        "PARAM_WEAKLY" },
        { 0x00000008, "icon\\stateodd\\s_burn_icon.ddj",          "BU",        "PARAM_WEAKLY" },
        { 0x00000010, "icon\\stateodd\\s_poisoning_icon.ddj",     "PS",        "PARAM_WEAKLY" },
        { 0x00000020, "icon\\stateodd\\s_zombi_icon.ddj",         "ZB",        "PARAM_CURSING" },
        { 0x00000040, "icon\\stateodd\\s_sleep_icon.ddj",         "SLEEP",     "PARAM_RESTRICTION" },
        { 0x00000080, "icon\\stateodd\\s_root_icon.ddj",          "ROOT",      "PARAM_RESTRICTION" },
        { 0x00000100, "icon\\stateodd\\s_blunting_icon.ddj",      "SLOW",      "PARAM_RESTRICTION" },
        { 0x00000200, "icon\\stateodd\\s_fear_icon.ddj",          "FEAR",      "PARAM_CURSING" },
        { 0x00000400, "icon\\stateodd\\s_myopia_icon.ddj",        "MYOPIA",    "PARAM_CURSING" },
        { 0x00000800, "icon\\stateodd\\s_bleeding_icon.ddj",      "BLOOD",     "PARAM_WEAKLY" },
        { 0x00002000, "icon\\stateodd\\s_dark_icon.ddj",          "DN",        "PARAM_WEAKLY" },
        { 0x00004000, "icon\\stateodd\\s_stun_icon.ddj",          "STUN",      "PARAM_ETC" },
        { 0x00008000, "icon\\stateodd\\s_disease_icon.ddj",       "DISEASE",   "PARAM_CURSING" },
        { 0x00010000, "icon\\stateodd\\s_confusion_icon.ddj",     "CHAOS",     "PARAM_CURSING" },
        { 0x00020000, "icon\\stateodd\\s_decay_icon.ddj",         "CURSE_PD",  "PARAM_WEAKLY" },
        { 0x00040000, "icon\\stateodd\\s_weakness_icon.ddj",      "CURSE_MD",  "PARAM_WEAKLY" },
        { 0x00080000, "icon\\stateodd\\s_powerless_icon.ddj",     "CURSE_STR", "PARAM_WEAKLY" },
        { 0x00100000, "icon\\stateodd\\s_dissociation_icon.ddj",  "CURSE_INT", "PARAM_WEAKLY" },
        { 0x00200000, "icon\\stateodd\\s_panic_icon.ddj",         "CURSE_HP",  "PARAM_CURSING" },
        { 0x00400000, "icon\\stateodd\\s_combustion_icon.ddj",    "CURSIE_MP", "PARAM_CURSING" },
        { 0x01000000, "icon\\stateodd\\s_incubation_icon.ddj",    "TIME_BOMB", "PARAM_CURSING" },
    };
    for ( int i = 0; i < (int)(sizeof(s_aInfo) / sizeof(s_aInfo[0])); ++i )
    {
        if ( s_aInfo[i].dwBit != dwStateBit )
            continue;
        if ( nField == 0 )
            return s_aInfo[i].pszIcon;
        if ( nField == 1 )
            return s_aInfo[i].pszName;
        return nField == 2 ? s_aInfo[i].pszGroup : NULL;
    }
    // An unknown bit: the icon (field 0) and the others are NULL.
    return NULL;
}
