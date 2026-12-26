#include "client/ClientNet.h"                 // winsock2.h before windows.h (CInterfaceNetSender.h)
#include "CIFGuildPositionGrant.h"
#include "CIFCheckBox.h"
#include "CCharacterDependentData.h"            // g_charDependentData: the guild
#include "SGuildInfo.h"
#include "CGlobalDataManager.h"                 // g_GlobalDataManager: the fortresses
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEB3A8 (registration call 0xD6EDB0): "CIFGuildPositionGrant", sizeof 0x7DC, base CIFMainFrame.
SGWndRuntimeClass g_CIFGuildPositionGrantRuntimeClass("CIFGuildPositionGrant", CIFGuildPositionGrant::CreateObject,
                                                      CIFGuildPositionGrant::DestroyObject, &g_CIFMainFrameRuntimeClass,
                                                      sizeof(CIFGuildPositionGrant), 0);

// 0xDB07D0: the CIFGuildPositionGrant message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFGuildPositionGrant, CIFMainFrame)
    MSGMAP_ENTRY(0x1, 0x0, 706, 706, MSGSIG_V, CIFGuildPositionGrant::OnPositionSelected)    // 0x70C070
    MSGMAP_ENTRY(0x1, 0x0, 707, 707, MSGSIG_V, CIFGuildPositionGrant::OnPositionSelected)    // 0x70C070
    MSGMAP_ENTRY(0x1, 0x0, 708, 708, MSGSIG_V, CIFGuildPositionGrant::OnPositionSelected)    // 0x70C070
    MSGMAP_ENTRY(0x1, 0x0, 709, 709, MSGSIG_V, CIFGuildPositionGrant::OnPositionSelected)    // 0x70C070
    MSGMAP_ENTRY(0x1, 0x0, 710, 710, MSGSIG_V, CIFGuildPositionGrant::OnPositionSelected)    // 0x70C070
    MSGMAP_ENTRY(0x1, 0x0, 711, 711, MSGSIG_V, CIFGuildPositionGrant::OnPositionSelected)    // 0x70C070
    MSGMAP_ENTRY(0x1, 0x0, 704, 704, MSGSIG_V, CIFGuildPositionGrant::SubmitPositionGrant)   // 0x70C190
    MSGMAP_ENTRY(0x1, 0x0, 705, 705, MSGSIG_V, CIFGuildPositionGrant::OnCancel)              // 0x70C1D0
END_MSGMAP()

namespace
{
    const char* const s_szLayout = "resinfo\\ifguildpositiongrant.txt";

    // The five positions in box order: the tooltip, the caption, the places a guild has.
    struct SPositionLine
    {
        const wchar_t* pszTooltipKey;
        const wchar_t* pszCaptionKey;
        int            nPlaces;
    };
    const SPositionLine s_aPositionLines[5] =
    {
        { L"UIIT_MSG_TP_FORT_GUILD_SUBCOMMANDER",  L"UIIT_STT_FORT_GUILD_SUBCOMMANDER",  4 },    // 0xD93448
        { L"UIIT_MSG_TP_FORT_GUILD_BATTLEMANAGER", L"UIIT_STT_FORT_GUILD_BATTLEMANAGER", 1 },    // 0xD93400
        { L"UIIT_MSG_TP_FORT_GUILD_PRODUCTMANAGER", L"UIIT_STT_FORT_GUILD_PRODUCTMANAGER", 1 },  // 0xD933B8
        { L"UIIT_MSG_TP_FORT_GUILD_TRAINERMANAGER", L"UIIT_STT_FORT_GUILD_TRAINERMANAGER", 1 },  // 0xD93370
        { L"UIIT_MSG_TP_FORT_GUILD_ENGINEER",      L"UIIT_STT_FORT_GUILD_ENGINEER",      10 },   // 0xD93334
    };
    // The position bit of each box (the last: no position).
    const int s_anPositions[CIFGuildPositionGrant::POSITION_COUNT] =
    {
        CIFGuildPositionGrant::POSITION_SUBCOMMANDER, CIFGuildPositionGrant::POSITION_BATTLE,
        CIFGuildPositionGrant::POSITION_PRODUCTION,   CIFGuildPositionGrant::POSITION_TRAINING,
        CIFGuildPositionGrant::POSITION_ENGINEER,     CIFGuildPositionGrant::POSITION_NONE,
    };

    const wchar_t* const s_szLineFormat = L"%s (%d)";     // 0xDB0A64
    const DWORD DISABLED_TEXT_COLOR     = 0xFFFF4A4A;
    const int   FIRST_MANAGER_LINE      = 1;              // the battle / production / training managers
    const int   MANAGER_LINES           = 3;              //   need a fortress

    // The free places of each position (CountGuildMembersWithRole 2 .. 32).
    int TakenPlaces(int nLine)
    {
        switch ( nLine )
        {
        case 0:  return g_charDependentData.CountGuildMembersWithRole2();
        case 1:  return g_charDependentData.CountGuildMembersWithRole4();
        case 2:  return g_charDependentData.CountGuildMembersWithRole8();
        case 3:  return g_charDependentData.CountGuildMembersWithRole16();
        default: return g_charDependentData.CountGuildMembersWithRole32();
        }
    }
}

// 0x70C010
CIFGuildPositionGrant::CIFGuildPositionGrant()   // : CIFMainFrame() (0x816F20)
{
    m_dwMemberId = 0;
    m_nPosition  = NO_POSITION_CHOSEN;
}

// 0x70C050 (scalar deleting 0x70C280)
CIFGuildPositionGrant::~CIFGuildPositionGrant()
{
    // ~CIFMainFrame (0x816F60) - implicit.
}

// 0x70C210
CIFGuildPositionGrant* CIFGuildPositionGrant::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFGuildPositionGrant));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFGuildPositionGrant();
}

// 0x70BFE0
void CIFGuildPositionGrant::DestroyObject(CIFGuildPositionGrant* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFGuildPositionGrant();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x70C040)
void* CIFGuildPositionGrant::GetClassMetadataAddress()
{
    return &g_CIFGuildPositionGrantRuntimeClass;
}

// slot 1 (0x70C200): the dword at record+0x0C (0xEEB3B4).
INT_PTR CIFGuildPositionGrant::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFGuildPositionGrantRuntimeClass.pParent;
}

// slot 3 (0x70C000)
void* CIFGuildPositionGrant::GetSharedDispatchMetadata()
{
    return &g_CIFGuildPositionGrantMessageMap;
}

// slot 43 (0x70C180)
char CIFGuildPositionGrant::CloseWindow()
{
    CGWnd::ScheduleWindowDelete(this);
    return 1;
}

// slot 10 (0x70C2A0)
char CIFGuildPositionGrant::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    for ( int i = 0; i < POSITION_COUNT; ++i )
    {
        m_apChecks[i] = static_cast<CIFCheckBox*>(m_resource.FindValueByKey(CONTROL_CHECK_FIRST + i, true));
        m_apChecks[i]->SetChecked(0);
    }

    // The guild holds a fortress.
    LWString strGuildName(g_charDependentData.GetGuild()->strName, 0, LWString::npos);
    const bool bHasFortress = g_GlobalDataManager.FindFortressIdByGuildName(LWString(strGuildName, 0, LWString::npos)) != 0;

    wchar_t szLine[128];
    LWString strTooltip;
    for ( int nLine = 0; nLine < 5; ++nLine )
    {
        const SPositionLine& line = s_aPositionLines[nLine];
        strTooltip.assign(*g_TextStringManager.GetText(line.pszTooltipKey), 0, LWString::npos);
        const int nTaken = TakenPlaces(nLine);
        swprintf_s(szLine, 128, s_szLineFormat, g_TextStringManager.GetText(line.pszCaptionKey)->c_str(),
                   line.nPlaces - nTaken);
        CIFWnd* pLabel = m_resource.FindValueByKey(CONTROL_LABEL_FIRST + nLine, true);
        pLabel->SetText(szLine);
        pLabel->SetTooltipText(&strTooltip);
        pLabel->AddStyle(STYLE_TOOLTIP);
    }
    swprintf_s(szLine, 128, L"%s", g_TextStringManager.GetText(L"UIIT_STT_FORT_GUILD_POSITION_NOT")->c_str());
    m_resource.FindValueByKey(CONTROL_NO_POSITION, true)->SetText(szLine);

    if ( !bHasFortress )
    {
        for ( int i = FIRST_MANAGER_LINE; i < FIRST_MANAGER_LINE + MANAGER_LINES; ++i )
            m_apChecks[i]->CGWnd::SetEnabled(0);
        for ( int i = FIRST_MANAGER_LINE; i < FIRST_MANAGER_LINE + MANAGER_LINES; ++i )
            m_resource.FindValueByKey(CONTROL_LABEL_FIRST + i, true)->m_fontTexture.SetAllColorSlots(DISABLED_TEXT_COLOR);
    }
    return 1;
}

// 0x70C070
void CIFGuildPositionGrant::OnPositionSelected()
{
    const int nSenderId = GetMessageSenderControlId();
    for ( int i = 0; i < POSITION_COUNT; ++i )
        m_apChecks[i]->SetChecked(0);
    const int nBox = nSenderId - CONTROL_CHECK_FIRST;
    if ( nBox < 0 || nBox >= POSITION_COUNT )
        return;
    m_nPosition = s_anPositions[nBox];
    m_apChecks[nBox]->SetChecked(1);
}

// 0x70C190
void CIFGuildPositionGrant::SubmitPositionGrant()
{
    if ( m_nPosition == NO_POSITION_CHOSEN || !m_dwMemberId )
        return;
    g_InterfaceNetSender.SendRequest70FF(m_dwMemberId, (BYTE)m_nPosition);
    CloseWindow();
}

// 0x70C1D0
void CIFGuildPositionGrant::OnCancel()
{
    CloseWindow();
}
