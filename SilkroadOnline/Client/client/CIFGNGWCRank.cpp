#include "CIFGNGWCRank.h"
#include "CIFGNGWCRankSlot.h"
#include "CIFButton.h"
#include "CIFMessageBox.h"
#include "CIFTimerWnd.h"                        // the arena timer (interface window GetArenaWnd)
#include "CGInterface.h"                        // g_pCGInterface: simple message boxes, system messages
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CIGIDObject.h"                        // CIGIDObject::GetGidByName
#include "CCharacterDependentData.h"            // g_charDependentData: the party, the rank list
#include "SPartyMember.h"
#include "SGuildPositionRecord.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "WStringFormat.h"                      // FormatWString (0x653A20)
#include "StringConvert.h"                      // WideToMulti / MultiToLWString
#include "CTextureCache.h"                      // AcquireCachedTextureByName (0x5008F0)
#include "CGFXMainFrame.h"                      // g_pMainFrame->m_szProgramDir
#include "CGame.h"                              // g_Game.m_settings
#include "IFDrawHelpers.h"                      // IFDraw::DrawQuadFan / IF_FVF, g_RStateMgr
#include "SGWndRuntimeClass.h"
#include "BSLib/BSDebug.h"                      // BS_ASSERT_DIALOG
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new
#include <stdarg.h>                             // va_list
#include <stdio.h>                              // sprintf_s / vsprintf_s
#include <stdlib.h>                             // _itoa_s
#include <string.h>                             // strlen
#include <time.h>                               // time / _localtime32_s
#include "CIFTargetWindow.h"                     // the target window (16)

// --- runtime-class record ---
// 0x00EE78D4 (registered at 0xD659E0): "CIFGNGWCRank", sizeof 0x3E0, base CIFWnd.
SGWndRuntimeClass g_CIFGNGWCRankRuntimeClass("CIFGNGWCRank", CIFGNGWCRank::CreateObject,
                                             CIFGNGWCRank::DestroyObject, &g_CIFWndRuntimeClass,
                                             sizeof(CIFGNGWCRank), 0);

// 0xD88F44: the CIFGNGWCRank message map (entries 0xEAF8E0: OnPartyCallRequest, OnMessageBoxResult),
//
BEGIN_MSGMAP(CIFGNGWCRank, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 15, 15, MSGSIG_V, CIFGNGWCRank::OnPartyCallRequest)                   // 0x55B150
    MSGMAP_ENTRY(0x8077, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFGNGWCRank::OnMessageBoxResult)    // 0x55A6B0
END_MSGMAP()

namespace
{
    const char* const    s_szLayout          = "resinfo\\ifgngwcrank.txt";
    const char* const    s_szSectionCreate   = "Create";
    const wchar_t* const s_szReturnTooltip   = L"UIIT_MSG_GNGWC_RANK_PARTYBUTTON_RETURN";
    const char* const    s_szDigitTexture    = "effect\\icon\\cool_time_%d.ddj";
    const wchar_t* const s_szPartyCall       = L"UIIT_STT_GNGWC_PARTY_CALL";
    const wchar_t* const s_szPartyMemberCall = L"UIIT_STT_GNGWC_PARTY_MEMBER_CALL";   // off_D89170
    const wchar_t* const s_szConfirmTitle    = L"UIIT_STT_CONFIRM_BOX";               // off_D89140
    const char* const    s_szMsgBoxTypeParam = "simple_msgbox_type";

    const int      MY_SLOT_FONT_OPTION   = (int)0xFFFFB400;   // the own row's text-board font option
    const BYTE     RETURN_MASK_SLOT      = 5;
    const DWORD    RETURN_BUTTON_STYLE   = 0x80;               // STYLE_TOOLTIP
    const BYTE     LIFE_STATE_DEAD       = 2;                  // SICharInfo::lifeState
    const BYTE     TIMER_STATE_FINISHED  = 2;                  // CIFTimerWnd::GetTimerState
    const DWORD    COUNTDOWN_TICK_MS     = 1000;
    const DWORD    MINUTE_SECONDS        = 60;
    const D3DCOLOR COUNTDOWN_SECONDS_COLOR = 0xFFFFFFFF;
    const D3DCOLOR COUNTDOWN_MINUTES_COLOR = 0xFFE1E600;

    // The digit quads: 8 x 12 pixels, drawn right to left.
    const int   DIGIT_WIDTH        = 8;
    const float DIGIT_QUAD_WIDTH   = 8.0f;
    const float DIGIT_QUAD_HEIGHT  = 12.0f;
    const int   DIGIT_HALF_HEIGHT  = 6;
    const float TEXEL_OFFSET       = 0.5f;
    const float QUAD_DEPTH         = 1.0f;
    const float QUAD_RHW           = 0.1f;

    // Window 16 (the target window): the selected object's id (inline 0x698BD0).
    const int WND_TARGET = 16;

    // 0x55A530 (FormatString, CRT): sprintf into the 1024-byte line buffer, then WriteFile.
    void WriteLine(HANDLE hFile, char* pszBuffer, size_t nBufferSize, const char* pszFormat, ...)
    {
        va_list args;
        va_start(args, pszFormat);
        vsprintf_s(pszBuffer, nBufferSize, pszFormat, args);
        va_end(args);
        DWORD dwWritten;
        WriteFile(hFile, pszBuffer, (DWORD)strlen(pszBuffer), &dwWritten, NULL);
    }
}

// 0x55A0D0
CIFGNGWCRank::CIFGNGWCRank()   // : CIFWnd() (0x654520)
{
    // +0x36C..+0x374 are left as allocated (only the dead SetNotificationTiming writes them).
    m_pMsgBox = NULL;
    m_pReturnButton = NULL;
    m_dwSimpleMsgBoxId = 0;
    m_dwCountdownMs = 0;
    m_bCountdownActive = 0;
    m_bBattleTimerRunning = 0;
    m_dwReserved378 = 0;
}

// 0x55A130 (scalar deleting 0x55A690): nothing of its own, then ~CIFWnd (0x653720).
CIFGNGWCRank::~CIFGNGWCRank()
{
}

// 0x55A620
CIFGNGWCRank* CIFGNGWCRank::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFGNGWCRank));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFGNGWCRank();
}

// 0x55A060
void CIFGNGWCRank::DestroyObject(CIFGNGWCRank* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFGNGWCRank();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x55A120)
void* CIFGNGWCRank::GetClassMetadataAddress()
{
    return &g_CIFGNGWCRankRuntimeClass;
}

// slot 1 (0x55A610): the dword at record+0x0C (0xEE78E0).
INT_PTR CIFGNGWCRank::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFGNGWCRankRuntimeClass.pParent;
}

// slot 3 (0x55A0C0)
void* CIFGNGWCRank::GetSharedDispatchMetadata()
{
    return &g_CIFGNGWCRankMessageMap;
}

// 0x55A150
void CIFGNGWCRank::CloseMessageBox()
{
    if ( m_dwSimpleMsgBoxId )
    {
        BS_ASSERT_DIALOG(g_pCGInterface->GetSimpleMsgBox(m_dwSimpleMsgBoxId) == (CGWnd*)m_pMsgBox);   // line 295
        g_pCGInterface->CloseSimpleMsgBox(m_dwSimpleMsgBoxId);
        m_dwSimpleMsgBoxId = 0;
        m_pMsgBox = NULL;
    }
    else if ( m_pMsgBox )
    {
        CGWnd::ScheduleWindowDelete(m_pMsgBox);
        m_pMsgBox = NULL;
    }
}

// 0x55A1E0
void CIFGNGWCRank::SetReturnButtonEnabled(bool bEnabled)
{
    if ( g_pLocalPlayer && g_pLocalPlayer->lifeState == LIFE_STATE_DEAD )
        bEnabled = false;
    else if ( m_dwCountdownMs )
        bEnabled = false;
    m_pReturnButton->SetEnabled(bEnabled);
}

// 0x55A420
void CIFGNGWCRank::ClearHighlights()
{
    m_pMySlot->SetHighlighted(false);
    for ( int i = 0; i < SLOT_COUNT; ++i )
        m_apSlots[i]->SetHighlighted(false);
}

// 0x55A6B0 (message map)
int CIFGNGWCRank::OnMessageBoxResult(DWORD dwBoxId, DWORD /*dwAnswer*/)
{
    BS_ASSERT_DIALOG(dwBoxId == m_dwSimpleMsgBoxId);                                        // line 186
    BS_ASSERT_DIALOG(g_pCGInterface->GetSimpleMsgBox(dwBoxId) == (CGWnd*)m_pMsgBox);        // line 188
    CloseMessageBox();
    return 1;
}

// 0x55A720
void CIFGNGWCRank::HighlightCharacter(DWORD dwTargetId)
{
    bool bAnyHighlighted = false;
    if ( dwTargetId == g_pLocalPlayer->m_dwGID )
    {
        if ( m_pMySlot->GetCharacterData() )
        {
            m_pMySlot->SetHighlighted(true);
            bAnyHighlighted = true;
        }
    }
    else
    {
        m_pMySlot->SetHighlighted(false);
    }

    for ( int i = 0; i < SLOT_COUNT; ++i )
    {
        SGuildPositionRecord* pRecord = m_apSlots[i]->GetCharacterData();
        if ( !pRecord )
            continue;
        const DWORD dwGid = CIGIDObject::GetGidByName(pRecord->strName);
        if ( dwGid && dwTargetId == dwGid )
        {
            m_apSlots[i]->SetHighlighted(true);
            bAnyHighlighted = true;
        }
        else
        {
            m_apSlots[i]->SetHighlighted(false);
        }
    }

    if ( !bAnyHighlighted )
        ClearHighlights();
}

// slot 12 (0x55A840)
void CIFGNGWCRank::UpdateChildrenAndOrder()
{
    if ( !g_pLocalPlayer )
        return;

    CGWnd* pTargetWnd = g_pCGInterface->m_windows.FindValueByKey(WND_TARGET, true);   // inline 0x778140
    HighlightCharacter(static_cast<CIFTargetWindow*>(pTargetWnd)->m_dwTargetId);

    CIFTimerWnd* pArenaTimer = static_cast<CIFTimerWnd*>(g_pCGInterface->GetArenaWnd());   // inline 0x777A30
    if ( m_bBattleTimerRunning && pArenaTimer && pArenaTimer->GetTimerState() == TIMER_STATE_FINISHED )
    {
        KillTimer(TIMER_SAVE_SNAPSHOT);
        m_bBattleTimerRunning = 0;
    }
}

// 0x55AAE0
CIFMessageBox* CIFGNGWCRank::ShowPartyMessageBox(BYTE byType)
{
    LWString strText;
    if ( m_pMsgBox )
        CloseMessageBox();

    if ( byType == MSGBOX_PARTY_CALL )
    {
        FormatWString(&strText, g_TextStringManager.GetText(s_szPartyCall)->c_str());
        m_pMsgBox = g_pCGInterface->CreateSimpleMsgBox(this, strText, LWString(s_szConfirmTitle), 1, NULL);
        m_pMsgBox->SetTextBoxLayout(1, 1);
    }
    else if ( byType == MSGBOX_PARTY_MEMBER_CALL )
    {
        SPartyInfo* pParty = g_charDependentData.GetParty();   // inline 0x986F50
        if ( pParty )
        {
            SPartyMember* pLeader = g_charDependentData.FindPartyPlayerById(pParty->dwLeaderId);
            if ( pLeader )
            {
                FormatWString(&strText, g_TextStringManager.GetText(s_szPartyMemberCall)->c_str(),
                              pLeader->strName.c_str());
                m_pMsgBox = g_pCGInterface->CreateSimpleMsgBox(this, strText, LWString(s_szConfirmTitle), 1,
                                                               NULL);
                m_pMsgBox->SetTextBoxLayout(1, 1);
                AddTimer(TIMER_CLOSE_MSGBOX, m_dwMemberCallCloseMs);
            }
        }
    }

    if ( m_pMsgBox )
    {
        m_pMsgBox->SetParam(s_szMsgBoxTypeParam, byType);
        m_dwSimpleMsgBoxId = m_pMsgBox->m_dwPayloadWndId;
    }
    return m_pMsgBox;
}

// 0x55B150 (message map)
CIFMessageBox* CIFGNGWCRank::OnPartyCallRequest()
{
    return ShowPartyMessageBox(MSGBOX_PARTY_CALL);
}

// slot 10 (0x55AF10)
char CIFGNGWCRank::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString(s_szSectionCreate), this);
    for ( int i = 0; i < SLOT_COUNT; ++i )
    {
        m_apSlots[i] = static_cast<CIFGNGWCRankSlot*>(m_resource.FindValueByKey(CONTROL_FIRST_SLOT + i, true));
        m_apSlots[i]->SetVisible(1);
    }
    m_pMySlot = static_cast<CIFGNGWCRankSlot*>(m_resource.FindValueByKey(CONTROL_MY_SLOT, true));
    m_pMySlot->SetFontOption(MY_SLOT_FONT_OPTION);

    LWString strTooltip = *g_TextStringManager.GetText(s_szReturnTooltip);
    m_pReturnButton = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_RETURN_BUTTON, true));
    m_pReturnButton->FontTexture().AddMaskSlot(RETURN_MASK_SLOT, 1);
    m_pReturnButton->SetTooltipText(&strTooltip);
    m_pReturnButton->AddStyle(RETURN_BUTTON_STYLE);
    m_pReturnButton->SetEnabled(false);

    char szPath[256];
    for ( int i = 0; i < DIGIT_TEXTURE_COUNT; ++i )
    {
        sprintf_s(szPath, sizeof(szPath), s_szDigitTexture, i);
        m_apDigitTextures[i] = AcquireCachedTextureByName(LString(szPath));
    }
    return 1;
}

// 0x55B640
void CIFGNGWCRank::RenderNumber(int nValue, D3DCOLOR dwColor, RECT rcArea)
{
    char szDigits[20];
    _itoa_s(nValue, szDigits, sizeof(szDigits), 10);
    size_t nDigit = strlen(szDigits);

    // rcArea is {x, y, cx, cy}: the digits are centred, the last one drawn first.
    int nX = rcArea.left + rcArea.right / 2 + DIGIT_WIDTH / 2 * (int)nDigit - DIGIT_WIDTH;
    const float fTop    = (float)(rcArea.bottom / 2 + rcArea.top - DIGIT_HALF_HEIGHT);
    const float fY0     = fTop - TEXEL_OFFSET;
    const float fY1     = fTop + DIGIT_QUAD_HEIGHT;

    while ( nDigit )
    {
        const int nDigitValue = szDigits[--nDigit] - '0';
        const float fX  = (float)nX;
        const float fX0 = fX - TEXEL_OFFSET;
        const float fX1 = fX + DIGIT_QUAD_WIDTH;
        const SIFVertex aQuad[4] =
        {
            { fX0, fY0, QUAD_DEPTH, QUAD_RHW, 0.0f, 0.0f },
            { fX1, fY0, QUAD_DEPTH, QUAD_RHW, 1.0f, 0.0f },
            { fX1, fY1, QUAD_DEPTH, QUAD_RHW, 1.0f, 1.0f },
            { fX0, fY1, QUAD_DEPTH, QUAD_RHW, 0.0f, 1.0f },
        };

        g_RStateMgr.SetFVF(IFDraw::IF_FVF);
        g_RStateMgr.SetTexture(0, m_apDigitTextures[nDigitValue]);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_TFACTOR);
        g_RStateMgr.SetRenderState(D3DRS_TEXTUREFACTOR, dwColor);
        IFDraw::DrawQuadFan(aQuad);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);

        nX -= DIGIT_WIDTH;
    }
}

// slot 15 (0x55B980)
int CIFGNGWCRank::OnPhaseLast()
{
    if ( !m_bCountdownActive )
        return 0;

    RECT rcClient;
    GetClientAreaRect(&rcClient);
    DWORD dwValue = m_dwCountdownMs / COUNTDOWN_TICK_MS;
    D3DCOLOR dwColor = COUNTDOWN_SECONDS_COLOR;
    if ( dwValue > MINUTE_SECONDS )
    {
        // Over a minute the minutes are shown, in yellow.
        dwValue /= MINUTE_SECONDS;
        dwColor = COUNTDOWN_MINUTES_COLOR;
    }
    RenderNumber((int)dwValue, dwColor, rcClient);
    return 0;
}

// 0x55BA00
BOOL CIFGNGWCRank::SaveRankSnapshot()
{
    char szLine[1024];
    sprintf_s(szLine, sizeof(szLine), "%s\\Setting\\GNGWCRank.txt", g_pMainFrame->m_szProgramDir);
    HANDLE hFile = CreateFileA(szLine, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if ( hFile == INVALID_HANDLE_VALUE )
        return FALSE;

    __time32_t tNow;
    _time32(&tNow);
    struct tm tmNow;
    _localtime32_s(&tmNow, &tNow);
    WriteLine(hFile, szLine, sizeof(szLine), "- Write Data Time[ %d. %d. %d   %d : %d : %d ]\r\n",
              tmNow.tm_year + 1900, tmNow.tm_mon + 1, tmNow.tm_mday, tmNow.tm_hour, tmNow.tm_min, tmNow.tm_sec);

    DWORD dwRemainingMs = 0;
    if ( CIFTimerWnd* pArenaTimer = static_cast<CIFTimerWnd*>(g_pCGInterface->GetArenaWnd()) )   // inline 0x777A30
        pArenaTimer->GetRemainingTime(&dwRemainingMs);
    const DWORD dwHours   = dwRemainingMs / 3600000;
    const DWORD dwMinutes = dwRemainingMs % 3600000 / 60000;
    // The seconds of the minute (the original takes them modulo 60 hours, 216000000 ms).
    const DWORD dwSeconds = dwRemainingMs % 60000 / 1000;
    WriteLine(hFile, szLine, sizeof(szLine), "- Remain Battle Time [%d : %d : %d ]\r\n", dwHours, dwMinutes, dwSeconds);

    LString strName;
    if ( SGuildPositionRecord* pOwn = g_charDependentData.FindLocalGuildPosition() )
    {
        WideToMulti(pOwn->strName.c_str(), &strName);
        WriteLine(hFile, szLine, sizeof(szLine), "- Player Data [ Rank : %d ] [ Name : %s ] [ Score : %d ]\r\n",
                  pOwn->byRank, strName.c_str(), pOwn->dwValue);
    }

    LVector<SGuildPositionRecord*>::Type vecRanks = g_charDependentData.GetRankedPositions();
    WriteLine(hFile, szLine, sizeof(szLine), "- RankInfo\r\n");
    WriteLine(hFile, szLine, sizeof(szLine), "\t Rank \t Name ( Score )\r\n");
    LVector<SGuildPositionRecord*>::Type::iterator it = vecRanks.begin();
    while ( it != vecRanks.end() )
    {
        SGuildPositionRecord* pRecord = *it;
        // A NULL entry is skipped (the original does not advance the iterator: an endless loop).
        if ( !pRecord )
        {
            ++it;
            continue;
        }
        WideToMulti(pRecord->strName.c_str(), &strName);
        WriteLine(hFile, szLine, sizeof(szLine), "\t %d \t %s ( %d )\r\n",
                  pRecord->byRank, strName.c_str(), pRecord->dwValue);
        ++it;
    }
    CloseHandle(hFile);

    if ( g_Game.m_settings.bLodDebug )   // inline 0x4F9CA0: the settings' +0x12F debug flag
    {
        sprintf_s(szLine, sizeof(szLine), "- Remain Battle Time [%d : %d : %d ]\r\n", dwHours, dwMinutes, dwSeconds);
        strName = szLine;
        g_pCGInterface->ShowSystemMessageByType(0, L"[Debug] GNGWC Rank File Save");
        g_pCGInterface->ShowSystemMessageByType(0, MultiToLWString(strName.c_str()).c_str());
    }
    return TRUE;
}

// slot 5 (0x55C000)
void CIFGNGWCRank::OnTimer(DWORD dwTimerId)
{
    switch ( dwTimerId )
    {
    case TIMER_COUNTDOWN:
        OnPhaseLast();   // the original redraws the countdown through slot 15 on every tick
        if ( m_dwCountdownMs )
        {
            m_dwCountdownMs -= COUNTDOWN_TICK_MS;
        }
        else
        {
            m_bCountdownActive = 0;
            SetReturnButtonEnabled(g_charDependentData.IsLocalPartyLeader());
            KillTimer(TIMER_COUNTDOWN);
        }
        break;
    case TIMER_SAVE_SNAPSHOT:
        SaveRankSnapshot();
        break;
    case TIMER_CLOSE_MSGBOX:
        CloseMessageBox();
        KillTimer(TIMER_CLOSE_MSGBOX);
        break;
    }
}
