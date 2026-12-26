#include "CNIFAllianceGuild.h"
#include "CNIFAllianceSlot.h"
#include "CNIFStatic.h"
#include "CNIFButton.h"
#include "CNIFScrollBar.h"
#include "CIFMessageBox.h"                      // GetParam / SetParam, m_dwPayloadWndId
#include "CGInterface.h"                        // g_pCGInterface
#include "CCharacterDependentData.h"            // g_charDependentData, GetKindredIconPath
#include "SAllianceGuild.h"
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "Data/CCharacterData.h"                // CCharacterData::GetRecord (country)
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "SGWndRuntimeClass.h"
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EE8070: "CNIFAllianceGuild", sizeof 0x80C, base CNIFFrame (registered at 0xD66110).
SGWndRuntimeClass g_CNIFAllianceGuildRuntimeClass("CNIFAllianceGuild", CNIFAllianceGuild::CreateObject,
                                                  CNIFAllianceGuild::DestroyObject, &g_CNIFFrameRuntimeClass,
                                                  sizeof(CNIFAllianceGuild), 0);

// 0xD8C428: the CNIFAllianceGuild message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFAllianceGuild, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFAllianceGuild::OnBindControls)         // 0x57DD10
    MSGMAP_ENTRY(0x1, 0x0, 56, 56, MSGSIG_V, CNIFAllianceGuild::OnSortButtonClicked)                   // 0x580470
    MSGMAP_ENTRY(0x1, 0x0, 60, 60, MSGSIG_V, CNIFAllianceGuild::OnSortButtonClicked)                   // 0x580470
    MSGMAP_ENTRY(0x1, 0x0, 51, 51, MSGSIG_V, CNIFAllianceGuild::OnButtonClicked)                       // 0x57D060
    MSGMAP_ENTRY(0x1, 0x0, 52, 52, MSGSIG_V, CNIFAllianceGuild::OnButtonClicked)                       // 0x57D060
    MSGMAP_ENTRY(0x1, 0x0, 53, 53, MSGSIG_V, CNIFAllianceGuild::OnButtonClicked)                       // 0x57D060
    MSGMAP_ENTRY(0x8077, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFAllianceGuild::OnSimpleMsgBoxResult)   // 0x57AC10
END_MSGMAP()

namespace
{
    const char s_szSourceFile[] = "D:\\vss-od\\Silkroad\\Client\\client\\NIFAllianceGuild.cpp";

    const wchar_t* const kCountFormat = L"%d/%d";   // 0xD8C6F0

    // 0xD8C434: the member cap of an alliance guild by guild level (indexed by the level byte; the
    // original's entry 0 is the dword before the table).
    const int kMemberCapByLevel[] = { 0, 15, 20, 25, 35, 50 };

    // A level of 0 or above 5 has a cap of 0.
    int MemberCapOfLevel(BYTE byLevel)
    {
        if ( byLevel < sizeof(kMemberCapByLevel) / sizeof(kMemberCapByLevel[0]) )
            return kMemberCapByLevel[byLevel];
        return 0;
    }

    // The kindred icon of the character model dwRefObjId (empty when it has no record).
    LString KindredIconOf(DWORD dwRefObjId)
    {
        LString strIcon;
        CCharacterData* pCharacter = g_GlobalDataManager.FindCharacterDataOnDemand(dwRefObjId);
        if ( pCharacter )
            strIcon = GetKindredIconPath(pCharacter->GetRecord()->byCountry, 1);
        return strIcon;
    }
}

// 0x57F810
CNIFAllianceGuild::CNIFAllianceGuild()   // : CNIFFrame() (0x473600)
    : m_dwSelectedGuildId(0),
      m_bySortMode(SORT_UNSORTED),
      m_dwSimpleMsgBoxId(0)
{
}

// 0x57C340: the containers free themselves; then ~CNIFFrame (0x473650).
CNIFAllianceGuild::~CNIFAllianceGuild()
{
}

// 0x57FB10
CNIFAllianceGuild* CNIFAllianceGuild::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFAllianceGuild));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFAllianceGuild();
}

// 0x57AB60
void CNIFAllianceGuild::DestroyObject(CNIFAllianceGuild* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFAllianceGuild();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x57C420)
void* CNIFAllianceGuild::GetClassMetadataAddress()
{
    return &g_CNIFAllianceGuildRuntimeClass;
}

// slot 1 (0x57C440): the dword at record+0x0C (0xEE807C).
INT_PTR CNIFAllianceGuild::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFAllianceGuildRuntimeClass.pParent;
}

// slot 3 (0x57ABA0)
void* CNIFAllianceGuild::GetSharedDispatchMetadata()
{
    return &g_CNIFAllianceGuildMessageMap;
}

// slot 4 (0x57ABB0)
int CNIFAllianceGuild::ReturnMinusOneForArgument(void* /*arg*/)
{
    return -1;
}

// slot 23 (0x580600)
int CNIFAllianceGuild::SetVisible(unsigned char bVisible)
{
    if ( bVisible )
    {
        RebuildGuildIdList();
        UpdateAllianceInfo(m_dwSelectedGuildId);
    }
    return CNIFFrame::SetVisible(bVisible);
}

// slot 36 (0x57E7D0): only the low word of nDelta is tested.
int CNIFAllianceGuild::OnMouseWheel(int /*nKeys*/, int nDelta, int /*x*/, int /*y*/)
{
    const short nWheel = (short)nDelta;
    if ( nWheel > 0 )
        m_pScrollBar->ScrollBackward(0);
    else if ( nWheel < 0 )
        m_pScrollBar->ScrollForward(0);
    RefreshVisibleGuilds();
    SelectGuild(m_dwSelectedGuildId);
    return 1;
}

// 0x57DD10
int CNIFAllianceGuild::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_bConsumeMouse = TRUE;
    m_pMasterName   = static_cast<CNIFWnd*>(FindChildById(CONTROL_MASTER_NAME));
    m_pMasterIcon   = static_cast<CNIFWnd*>(FindChildById(CONTROL_MASTER_ICON));
    m_pMasterLeader = static_cast<CNIFWnd*>(FindChildById(CONTROL_MASTER_LEADER));
    m_pMasterCount  = static_cast<CNIFStatic*>(FindChildById(CONTROL_MASTER_COUNT));
    m_pGuildName    = static_cast<CNIFWnd*>(FindChildById(CONTROL_GUILD_NAME));
    m_pGuildIcon    = static_cast<CNIFWnd*>(FindChildById(CONTROL_GUILD_ICON));
    m_pGuildLeader  = static_cast<CNIFWnd*>(FindChildById(CONTROL_GUILD_LEADER));
    m_pGuildCount   = static_cast<CNIFStatic*>(FindChildById(CONTROL_GUILD_COUNT));
    m_pSortByName   = static_cast<CNIFWnd*>(FindChildById(CONTROL_SORT_BY_NAME));
    m_pSortByLevel  = static_cast<CNIFWnd*>(FindChildById(CONTROL_SORT_BY_LEVEL));
    m_pSortByName->m_font.AddMaskSlot(CNGFontTexture::SLOT_ALL, CNGFontTexture::STYLE_SHADOW);
    m_pSortByLevel->m_font.AddMaskSlot(CNGFontTexture::SLOT_ALL, CNGFontTexture::STYLE_SHADOW);
    m_pInvite       = static_cast<CNIFButton*>(FindChildById(CONTROL_INVITE));
    m_pLeave        = static_cast<CNIFButton*>(FindChildById(CONTROL_LEAVE));
    m_pExpel        = static_cast<CNIFButton*>(FindChildById(CONTROL_EXPEL));
    m_pScrollBar    = static_cast<CNIFScrollBar*>(FindChildById(CONTROL_SCROLL_BAR));
    m_pScrollBar->SetPos(0);
    m_pInvite->m_font.AddMaskSlot(CNGFontTexture::SLOT_ALL, CNGFontTexture::STYLE_SHADOW);
    m_pLeave->m_font.AddMaskSlot(CNGFontTexture::SLOT_ALL, CNGFontTexture::STYLE_SHADOW);
    m_pExpel->m_font.AddMaskSlot(CNGFontTexture::SLOT_ALL, CNGFontTexture::STYLE_SHADOW);
    UpdateAllianceInfo(0);
    return 0;
}

// 0x580470
void CNIFAllianceGuild::OnSortButtonClicked()
{
    const int nControlId = CGWnd::GetMessageSenderControlId();
    if ( nControlId == CONTROL_SORT_BY_NAME )
        SortGuilds(SORT_BY_NAME);
    else if ( nControlId == CONTROL_SORT_BY_LEVEL )
        SortGuilds(SORT_BY_LEVEL);
}

// 0x57D060
void CNIFAllianceGuild::OnButtonClicked()
{
    const int nControlId = CGWnd::GetMessageSenderControlId();
    if ( nControlId == CONTROL_INVITE )
        g_InterfaceNetSender.SendAllianceInvite();
    else if ( nControlId == CONTROL_LEAVE )
        ShowQuestionMsgBox(MSGBOX_LEAVE);
    else if ( nControlId == CONTROL_EXPEL )
        ShowQuestionMsgBox(MSGBOX_EXPEL);
}

// 0x57AC10
int CNIFAllianceGuild::OnSimpleMsgBoxResult(DWORD wParam, int nResult)
{
    if ( m_dwSimpleMsgBoxId != wParam && !BSAssertDialog(560, s_szSourceFile, "m_dwSimpleMsgBoxID == wParam") )
        __debugbreak();
    CIFMessageBox* pBox = static_cast<CIFMessageBox*>(g_pCGInterface->GetSimpleMsgBox((BYTE)wParam));
    const int nKind = (int)pBox->GetParam("type");
    if ( nKind == MSGBOX_LEAVE )
    {
        if ( nResult == 1 )
            g_InterfaceNetSender.SendAllianceLeave();
    }
    else if ( nKind == MSGBOX_EXPEL && nResult == 1 )
    {
        g_InterfaceNetSender.SendAllianceExpel((DWORD)pBox->GetParam("ban_guild_id"));
    }
    g_pCGInterface->CloseSimpleMsgBox((BYTE)wParam);
    m_dwSimpleMsgBoxId = 0;
    return 1;
}

// 0x57BFC0
void CNIFAllianceGuild::UpdateActionButtons()
{
    m_pInvite->SetEnabled(false);
    m_pLeave->SetEnabled(false);
    m_pExpel->SetEnabled(false);
    if ( !g_charDependentData.IsGuildByte04Set() )
        return;
    if ( !g_charDependentData.IsGuildMaster(g_pLocalPlayer->GetCharName()) )
        return;
    m_pInvite->SetEnabled(true);
    if ( !g_charDependentData.HasAllianceGuilds() )
        return;
    SAllianceGuild* pMaster = g_charDependentData.FindAllianceMasterGuild();
    if ( !pMaster )
        return;
    if ( g_pLocalPlayer->GetCharName() == pMaster->strMasterName )
    {
        m_pLeave->SetEnabled(true);
        m_pExpel->SetEnabled(true);
    }
    else
    {
        m_pInvite->SetEnabled(false);
        m_pLeave->SetEnabled(true);
    }
}

// 0x57C6F0
void CNIFAllianceGuild::UpdateAllianceInfo(DWORD dwGuildId)
{
    if ( !dwGuildId )
        dwGuildId = m_dwSelectedGuildId;

    // The alliance master guild.
    const bool bAlliance = g_charDependentData.HasAllianceGuilds();
    static_cast<CNIFWnd*>(FindChildById(CONTROL_MASTER_PANEL_175))->SetVisible(bAlliance);
    static_cast<CNIFWnd*>(FindChildById(CONTROL_MASTER_PANEL_176))->SetVisible(bAlliance);
    static_cast<CNIFWnd*>(FindChildById(CONTROL_MASTER_PANEL_177))->SetVisible(bAlliance);
    static_cast<CNIFWnd*>(FindChildById(CONTROL_MASTER_PANEL_178))->SetVisible(bAlliance);
    m_pMasterName->SetVisible(bAlliance);
    m_pMasterIcon->SetVisible(bAlliance);
    m_pMasterLeader->SetVisible(bAlliance);
    m_pMasterCount->SetVisible(bAlliance);
    static_cast<CNIFWnd*>(FindChildById(CONTROL_NO_ALLIANCE))->SetVisible(!bAlliance);
    if ( bAlliance )
    {
        SAllianceGuild* pMaster = g_charDependentData.FindAllianceMasterGuild();
        if ( pMaster )
        {
            m_pMasterIcon->SetPrimaryTextureName(KindredIconOf(pMaster->dwMasterRefObjId), 0, 0);
            m_pMasterName->SetText(pMaster->strName.c_str());
            m_pMasterLeader->SetText(pMaster->strMasterName.c_str());
            m_pMasterCount->SetTextFormatted(kCountFormat,
                                             (int)g_charDependentData.GetGuild()->mapAllianceGuilds.size(),
                                             (int)MAX_ALLIANCE_GUILDS);
        }
    }

    UpdateActionButtons();

    // The selected guild.
    SAllianceGuild* pGuild = g_charDependentData.FindAllianceGuild(dwGuildId);
    const bool bShow = g_charDependentData.HasAllianceGuilds() && pGuild != NULL;
    static_cast<CNIFWnd*>(FindChildById(CONTROL_GUILD_PANEL_156))->SetVisible(bShow);
    static_cast<CNIFWnd*>(FindChildById(CONTROL_GUILD_PANEL_153))->SetVisible(bShow);
    static_cast<CNIFWnd*>(FindChildById(CONTROL_GUILD_PANEL_159))->SetVisible(bShow);
    static_cast<CNIFWnd*>(FindChildById(CONTROL_GUILD_PANEL_161))->SetVisible(bShow);
    m_pGuildIcon->SetVisible(bShow);
    m_pGuildName->SetVisible(bShow);
    m_pGuildLeader->SetVisible(bShow);
    m_pGuildCount->SetVisible(bShow);
    static_cast<CNIFWnd*>(FindChildById(CONTROL_NO_SELECTION))->SetVisible(!bShow);
    if ( bShow )
    {
        m_pGuildName->SetText(pGuild->strName.c_str());
        m_pGuildIcon->SetPrimaryTextureName(KindredIconOf(pGuild->dwMasterRefObjId), 0, 0);
        m_pGuildLeader->SetText(pGuild->strMasterName.c_str());
        m_pGuildCount->SetTextFormatted(kCountFormat, (int)pGuild->byMemberCount,
                                        MemberCapOfLevel(pGuild->byLevel));
    }
}

// 0x57CCE0
void CNIFAllianceGuild::OnAllianceGuildChanged(DWORD dwGuildId, int /*nUnused*/)
{
    if ( m_dwSelectedGuildId == dwGuildId )
        UpdateAllianceInfo(m_dwSelectedGuildId);
}

// 0x57CD00
void CNIFAllianceGuild::SetAllianceMaster(LWString strMasterName, DWORD dwMasterRefObjId)
{
    m_pMasterLeader->SetText(strMasterName.c_str());
    m_pMasterIcon->SetPrimaryTextureName(KindredIconOf(dwMasterRefObjId), 0, 0);
}

// 0x57CE70: "type" carries the kind; the expel box also carries the guild id.
void CNIFAllianceGuild::ShowQuestionMsgBox(BYTE byKind)
{
    if ( m_dwSimpleMsgBoxId )
        return;

    CIFMessageBox* pBox = NULL;
    if ( byKind == MSGBOX_LEAVE )
    {
        pBox = static_cast<CIFMessageBox*>(g_pCGInterface->CreateSimpleMsgBox(
            g_pCGInterface->GetCommunityTabWnd(),
            *g_TextStringManager.GetText(L"UIIT_MSG_GUILD_QUESTION_ALLY_EXIT"),
            LWString(L"UIIT_STT_GUILD_RESPECT_ALLY_EXIT"), 1, this));
    }
    else if ( byKind == MSGBOX_EXPEL && m_dwSelectedGuildId )
    {
        wchar_t szText[128];
        swprintf_s(szText, 128, g_TextStringManager.GetText(L"UIIT_MSG_QUESTION_GUILD_RESPECT_ALLY_EXPEL")->c_str(),
                   g_charDependentData.FindAllianceGuild(m_dwSelectedGuildId)->strName.c_str());
        pBox = static_cast<CIFMessageBox*>(g_pCGInterface->CreateSimpleMsgBox(
            g_pCGInterface->GetCommunityTabWnd(), LWString(szText),
            LWString(L"UIIT_STT_GUILD_RESPECT_ALLY_EXPULSION"), 1, this));
        pBox->SetParam("ban_guild_id", m_dwSelectedGuildId);
    }
    else
    {
        return;
    }
    pBox->SetParam("type", byKind);
    m_dwSimpleMsgBoxId = pBox->m_dwPayloadWndId;
}

// 0x57E680
void CNIFAllianceGuild::SelectGuild(DWORD dwGuildId)
{
    if ( dwGuildId == m_dwSelectedGuildId )
        return;
    for ( size_t i = 0; i < m_vecSlots.size(); ++i )
        m_vecSlots.at(i)->UpdateSelection(dwGuildId);
    m_dwSelectedGuildId = dwGuildId;
    UpdateAllianceInfo(dwGuildId);
}

// 0x57E6F0: past the end of the guild list the remaining rows are cleared. The bound tested is
// m_vecGuildIds' size, the id read is m_vecSortedGuildIds' (the same length after SortGuilds).
void CNIFAllianceGuild::RefreshVisibleGuilds()
{
    size_t nGuild = (size_t)m_pScrollBar->m_nPos;
    for ( size_t nRow = 0; nRow < m_vecSlots.size(); ++nRow, ++nGuild )
    {
        if ( nGuild < m_vecGuildIds.size() )
            m_vecSlots.at(nRow)->SetGuild(m_vecSortedGuildIds.at(nGuild));
        else
            m_vecSlots.at(nRow)->SetGuild(0);
    }
}

// 0x57FC70
void CNIFAllianceGuild::RegisterSlot(CNIFAllianceSlot* pSlot)
{
    m_listSlots.push_front(pSlot);
    m_vecSlots.clear();
    for ( LList<CNIFAllianceSlot*>::Type::iterator it = m_listSlots.begin(); it != m_listSlots.end(); ++it )
        m_vecSlots.push_back(*it);
}

// 0x57FFF0: SORT_BY_LEVEL walks the level multimap backwards (highest first, equal levels in reverse
// insertion order); another mode above SORT_UNSORTED leaves the order and the mode as they are (after
// clearing the shown list).
void CNIFAllianceGuild::SortGuilds(BYTE bySortMode)
{
    m_vecSortedGuildIds.clear();
    if ( bySortMode == SORT_BY_NAME )
    {
        LMultiMap<LWString, DWORD>::Type mapByName;
        for ( size_t i = 0; i < m_vecGuildIds.size(); ++i )
        {
            SAllianceGuild* pGuild = g_charDependentData.FindAllianceGuild(m_vecGuildIds[i]);
            mapByName.insert(LMultiMap<LWString, DWORD>::Type::value_type(pGuild->strName, pGuild->dwGuildId));
        }
        for ( LMultiMap<LWString, DWORD>::Type::iterator it = mapByName.begin(); it != mapByName.end(); ++it )
            m_vecSortedGuildIds.push_back(it->second);
    }
    else if ( bySortMode == SORT_BY_LEVEL )
    {
        LMultiMap<BYTE, DWORD>::Type mapByLevel;
        for ( size_t i = 0; i < m_vecGuildIds.size(); ++i )
        {
            SAllianceGuild* pGuild = g_charDependentData.FindAllianceGuild(m_vecGuildIds[i]);
            mapByLevel.insert(LMultiMap<BYTE, DWORD>::Type::value_type(pGuild->byLevel, pGuild->dwGuildId));
        }
        for ( LMultiMap<BYTE, DWORD>::Type::reverse_iterator it = mapByLevel.rbegin(); it != mapByLevel.rend(); ++it )
            m_vecSortedGuildIds.push_back(it->second);
    }
    else if ( bySortMode == SORT_UNSORTED )
    {
        m_vecSortedGuildIds = m_vecGuildIds;
    }
    else
    {
        return;
    }
    m_bySortMode = bySortMode;
    RefreshVisibleGuilds();
}

// 0x5804A0
void CNIFAllianceGuild::RebuildGuildIdList()
{
    SGuildInfo* pGuild = g_charDependentData.GetGuild();
    m_vecGuildIds.clear();
    for ( LMap<DWORD, SAllianceGuild*>::Type::iterator it = pGuild->mapAllianceGuilds.begin();
          it != pGuild->mapAllianceGuilds.end(); ++it )
        m_vecGuildIds.push_back(it->first);

    const int nOverflow = (int)m_vecGuildIds.size() - (int)m_vecSlots.size();
    m_pScrollBar->SetRange(0, nOverflow > 0 ? nOverflow : 0, 1);
    SortGuilds(m_bySortMode);
}

// 0x580630
void CNIFAllianceGuild::OnAllianceCleared()
{
    g_charDependentData.ClearAllianceData();
    RebuildGuildIdList();
    UpdateAllianceInfo(0);
}

// 0x580650: "UIIT_MSG_GUILD_ALLY_JOIN_RESULT" with the guild name, as a type-0 system message.
void CNIFAllianceGuild::OnAllianceGuildAdded(DWORD dwGuildId, BYTE byLevel, const LWString& strName,
                                             const LWString& strMasterName, DWORD dwMasterRefObjId,
                                             BYTE byMemberCount)
{
    g_charDependentData.AddAllianceGuild(dwGuildId, byLevel, strName, strMasterName, dwMasterRefObjId,
                                         byMemberCount);
    RebuildGuildIdList();
    UpdateAllianceInfo(0);

    wchar_t szText[256];
    swprintf_s(szText, 256, g_TextStringManager.GetText(L"UIIT_MSG_GUILD_ALLY_JOIN_RESULT")->c_str(),
               strName.c_str());
    g_pCGInterface->ShowSystemMessageByType(0, szText);
}

// 0x580720
void CNIFAllianceGuild::OnAllianceGuildRemoved(DWORD dwGuildId)
{
    g_charDependentData.RemoveAllianceGuild(dwGuildId);
    RebuildGuildIdList();
    UpdateAllianceInfo(0);
}
