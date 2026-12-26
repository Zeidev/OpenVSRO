#include "CNIFHostileGuild.h"
#include "CNIFHostileSlot.h"
#include "CNIFButton.h"
#include "CNIFScrollBar.h"
#include "CNIFGuildWar.h"                         // the community window's guild-war tab
#include "CIFMessageBox.h"                      // GetParam / SetParam, m_dwPayloadWndId
#include "CGInterface.h"                        // g_pCGInterface
#include "CCharacterDependentData.h"            // g_charDependentData
#include "SHostileGuildInfo.h"
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "SGWndRuntimeClass.h"
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EE87F0: "CNIFHostileGuild", sizeof 0x808, base CNIFFrame (registered at 0xD68180).
SGWndRuntimeClass g_CNIFHostileGuildRuntimeClass("CNIFHostileGuild", CNIFHostileGuild::CreateObject,
                                                 CNIFHostileGuild::DestroyObject, &g_CNIFFrameRuntimeClass,
                                                 sizeof(CNIFHostileGuild), 0);

// 0xD9361C: the CNIFHostileGuild message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFHostileGuild, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFHostileGuild::OnBindControls)         // 0x5BBDE0
    MSGMAP_ENTRY(0x1, 0x0, 56, 56, MSGSIG_V, CNIFHostileGuild::OnSortButtonClicked)                   // 0x5BE930
    MSGMAP_ENTRY(0x1, 0x0, 60, 60, MSGSIG_V, CNIFHostileGuild::OnSortButtonClicked)                   // 0x5BE930
    MSGMAP_ENTRY(0x1, 0x0, 52, 52, MSGSIG_V, CNIFHostileGuild::OnButtonClicked)                       // 0x5BD180
    MSGMAP_ENTRY(0x1, 0x0, 53, 53, MSGSIG_V, CNIFHostileGuild::OnButtonClicked)                       // 0x5BD180
    MSGMAP_ENTRY(0x8077, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFHostileGuild::OnSimpleMsgBoxResult)   // 0x5BBF80
END_MSGMAP()

// --- unported callees ---
class CIFMessageBox;

static const char s_szSourceFile[] = "D:\\vss-od\\Silkroad\\Client\\client\\NIFHostileGuild.cpp";

// 0x5BE260
CNIFHostileGuild::CNIFHostileGuild()   // : CNIFFrame() (0x473600)
    : m_by78C(0),
      m_dwSelectedWarId(0),
      m_bySortMode(SORT_UNSORTED),
      m_dwSimpleMsgBoxId(0),
      m_bEndWarLocked(0)
{
}

// 0x5BCE70: the containers free themselves; then ~CNIFFrame (0x473650).
CNIFHostileGuild::~CNIFHostileGuild()
{
}

// 0x5BE400
CNIFHostileGuild* CNIFHostileGuild::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFHostileGuild));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFHostileGuild();
}

// 0x5BBD80
void CNIFHostileGuild::DestroyObject(CNIFHostileGuild* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFHostileGuild();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5BCF50)
void* CNIFHostileGuild::GetClassMetadataAddress()
{
    return &g_CNIFHostileGuildRuntimeClass;
}

// slot 1 (0x5BCF70): the dword at record+0x0C (0xEE87FC).
INT_PTR CNIFHostileGuild::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFHostileGuildRuntimeClass.pParent;
}

// slot 3 (0x5BBDC0)
void* CNIFHostileGuild::GetSharedDispatchMetadata()
{
    return &g_CNIFHostileGuildMessageMap;
}

// slot 4 (0x5BBDD0)
int CNIFHostileGuild::ReturnMinusOneForArgument(void* /*arg*/)
{
    return -1;
}

// slot 23 (0x5BEB00)
int CNIFHostileGuild::SetVisible(unsigned char bVisible)
{
    if ( bVisible )
    {
        RebuildHostileGuildList();
        RefreshHostileGuildPanel(0);
    }
    return CNIFFrame::SetVisible(bVisible);
}

// slot 36 (0x5BDE90): only the low word of nDelta is tested.
int CNIFHostileGuild::OnMouseWheel(int /*nKeys*/, int nDelta, int /*x*/, int /*y*/)
{
    const short nWheel = (short)nDelta;
    if ( nWheel > 0 )
        m_pScrollBar->ScrollBackward(0);
    else if ( nWheel < 0 )
        m_pScrollBar->ScrollForward(0);
    RefreshVisibleGuilds();
    SelectGuild(m_dwSelectedWarId);
    return 1;
}

// 0x5BBDE0
int CNIFHostileGuild::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_bConsumeMouse = TRUE;
    m_pLabel161   = static_cast<CNIFWnd*>(FindChildById(CONTROL_LABEL_161));
    m_pGuildName  = static_cast<CNIFWnd*>(FindChildById(CONTROL_GUILD_NAME));
    m_pLabel148   = static_cast<CNIFWnd*>(FindChildById(CONTROL_LABEL_148));
    m_pLabel160   = static_cast<CNIFWnd*>(FindChildById(CONTROL_LABEL_160));
    m_pSortByName = static_cast<CNIFWnd*>(FindChildById(CONTROL_SORT_BY_NAME));
    m_pSortByWar  = static_cast<CNIFWnd*>(FindChildById(CONTROL_SORT_BY_WAR));
    m_pSortByName->m_font.AddMaskSlot(CNGFontTexture::SLOT_ALL, CNGFontTexture::STYLE_SHADOW);
    m_pSortByWar->m_font.AddMaskSlot(CNGFontTexture::SLOT_ALL, CNGFontTexture::STYLE_SHADOW);
    m_pDeclareWar = static_cast<CNIFButton*>(FindChildById(CONTROL_DECLARE_WAR));
    m_pEndWar     = static_cast<CNIFButton*>(FindChildById(CONTROL_END_WAR));
    m_pDeclareWar->m_font.AddMaskSlot(CNGFontTexture::SLOT_ALL, CNGFontTexture::STYLE_SHADOW);
    m_pEndWar->m_font.AddMaskSlot(CNGFontTexture::SLOT_ALL, CNGFontTexture::STYLE_SHADOW);
    m_pScrollBar  = static_cast<CNIFScrollBar*>(FindChildById(CONTROL_SCROLL_BAR));
    m_pScrollBar->SetPos(0);
    return 0;
}

// 0x5BE930
void CNIFHostileGuild::OnSortButtonClicked()
{
    const int nControlId = CGWnd::GetMessageSenderControlId();
    if ( nControlId == CONTROL_SORT_BY_NAME )
        SortGuilds(SORT_BY_NAME);
    else if ( nControlId == CONTROL_SORT_BY_WAR )
        SortGuilds(SORT_BY_WAR);
}

// 0x5BD180
void CNIFHostileGuild::OnButtonClicked()
{
    const int nControlId = CGWnd::GetMessageSenderControlId();
    if ( nControlId == CONTROL_DECLARE_WAR )
        g_pCGInterface->ToggleRequestGuildWarWnd(1, 1);
    else if ( nControlId == CONTROL_END_WAR && m_dwSelectedWarId )
        ShowEndWarConfirmMsgBox(m_dwSelectedWarId);
}

// 0x5BBF80
int CNIFHostileGuild::OnSimpleMsgBoxResult(DWORD wParam, int nResult)
{
    CIFMessageBox* pBox = static_cast<CIFMessageBox*>(g_pCGInterface->GetSimpleMsgBox((BYTE)wParam));
    if ( m_dwSimpleMsgBoxId != wParam && !BSAssertDialog(404, s_szSourceFile, "m_dwSimpleMsgBoxID == wParam") )
        __debugbreak();
    if ( pBox->GetParam("type") == MSGBOX_KIND_END_WAR && nResult == 1 )
        g_InterfaceNetSender.SendEndGuildWar((DWORD)pBox->GetParam("guildwar_id"));
    DestroyMsgBox();
    return 1;
}

// 0x5BCA80
void CNIFHostileGuild::UpdateActionButtons()
{
    m_pDeclareWar->SetEnabled(false);
    m_pEndWar->SetEnabled(false);
    if ( !g_charDependentData.IsGuildByte04Set() )
        return;
    if ( !g_charDependentData.IsGuildMaster(g_pLocalPlayer->GetCharName()) )
        return;
    m_pDeclareWar->SetEnabled(true);
    if ( g_charDependentData.HasHostileGuilds() && !m_bEndWarLocked )
        m_pEndWar->SetEnabled(true);
}

// 0x5BCB80: the details controls 156 / 153 / 159 and the four labels are shown with a war, the
// "no selection" text (135) without one.
void CNIFHostileGuild::RefreshHostileGuildPanel(DWORD dwWarId)
{
    if ( !dwWarId )
        dwWarId = m_dwSelectedWarId;
    SHostileGuildInfo* pHostile = g_charDependentData.FindHostileGuild(dwWarId);
    const bool bShow = g_charDependentData.HasHostileGuilds() && pHostile != NULL;

    static_cast<CNIFWnd*>(FindChildById(CONTROL_PANEL_156))->SetVisible(bShow);
    static_cast<CNIFWnd*>(FindChildById(CONTROL_PANEL_153))->SetVisible(bShow);
    static_cast<CNIFWnd*>(FindChildById(CONTROL_PANEL_159))->SetVisible(bShow);
    m_pLabel161->SetVisible(bShow);
    m_pGuildName->SetVisible(bShow);
    m_pLabel148->SetVisible(bShow);
    m_pLabel160->SetVisible(bShow);
    static_cast<CNIFWnd*>(FindChildById(CONTROL_NO_SELECTION))->SetVisible(!bShow);
    if ( bShow )
    {
        m_pGuildName->SetText(pHostile->strHostileGuildName.c_str());
        m_pLabel148->SetText(g_TextStringManager.GetText(L"UIIT_CTL_GUILD_DONOTKNOW")->c_str());
        m_pLabel160->SetText(g_TextStringManager.GetText(L"UIIT_CTL_GUILD_DONOTKNOW")->c_str());
    }
    UpdateActionButtons();
}

// 0x5BDD40
void CNIFHostileGuild::SelectGuild(DWORD dwWarId)
{
    if ( dwWarId == m_dwSelectedWarId )
        return;
    for ( size_t i = 0; i < m_vecSlots.size(); ++i )
        m_vecSlots.at(i)->UpdateSelection(dwWarId);
    m_dwSelectedWarId = dwWarId;
    RefreshHostileGuildPanel(dwWarId);
}

// 0x5BDDB0: past the end of the war list the remaining rows are cleared. The bound tested is
// m_vecWarIds' size, the id read is m_vecSortedWarIds' (the same length after SortGuilds).
void CNIFHostileGuild::RefreshVisibleGuilds()
{
    size_t nWar = (size_t)m_pScrollBar->m_nPos;
    for ( size_t nRow = 0; nRow < m_vecSlots.size(); ++nRow, ++nWar )
    {
        if ( nWar < m_vecWarIds.size() )
            m_vecSlots.at(nRow)->SetGuild(m_vecSortedWarIds.at(nWar));
        else
            m_vecSlots.at(nRow)->SetGuild(0);
    }
}

// 0x5BE4E0
void CNIFHostileGuild::RegisterGuildSlot(CNIFHostileSlot* pSlot)
{
    m_listSlots.push_front(pSlot);
    m_vecSlots.clear();
    for ( LList<CNIFHostileSlot*>::Type::iterator it = m_listSlots.begin(); it != m_listSlots.end(); ++it )
        m_vecSlots.push_back(*it);
}

// 0x5BE660: modes 1 and 2 keep the war order; another mode leaves the order and the mode as they are.
void CNIFHostileGuild::SortGuilds(BYTE bySortMode)
{
    m_vecSortedWarIds.clear();
    if ( bySortMode == SORT_BY_NAME )
    {
        LMultiMap<LWString, DWORD>::Type mapByName;
        for ( size_t i = 0; i < m_vecWarIds.size(); ++i )
        {
            SHostileGuildInfo* pHostile = g_charDependentData.FindHostileGuild(m_vecWarIds[i]);
            mapByName.insert(LMultiMap<LWString, DWORD>::Type::value_type(pHostile->strHostileGuildName,
                                                                          pHostile->dwGuildWarID));
        }
        for ( LMultiMap<LWString, DWORD>::Type::iterator it = mapByName.begin(); it != mapByName.end(); ++it )
            m_vecSortedWarIds.push_back(it->second);
    }
    else if ( bySortMode == SORT_BY_WAR || bySortMode == SORT_UNSORTED )
    {
        m_vecSortedWarIds = m_vecWarIds;
    }
    else
    {
        return;
    }
    m_bySortMode = bySortMode;
    RefreshVisibleGuilds();
}

// 0x5BE960
void CNIFHostileGuild::RebuildHostileGuildList()
{
    SGuildInfo* pGuild = g_charDependentData.GetGuild();
    m_vecWarIds.clear();

    CNIFGuildWar* pWarWnd = static_cast<CNIFGuildWar*>(
        static_cast<CNIFWnd*>(g_pCGInterface->GetCommunityWnd())->FindChildById(CONTROL_COMMUNITY_WAR));
    pWarWnd->ClearPendingWars();
    for ( LMap<DWORD, SHostileGuildInfo*>::Type::iterator it = pGuild->mapHostileGuilds.begin();
          it != pGuild->mapHostileGuilds.end(); ++it )
    {
        const DWORD dwWarId = it->first;
        m_vecWarIds.push_back(dwWarId);
        pWarWnd = static_cast<CNIFGuildWar*>(
            static_cast<CNIFWnd*>(g_pCGInterface->GetCommunityWnd())->FindChildById(CONTROL_COMMUNITY_WAR));
        pWarWnd->AddPendingWar(dwWarId);
    }

    const int nOverflow = (int)m_vecWarIds.size() - (int)m_vecSlots.size();
    m_pScrollBar->SetRange(0, nOverflow > 0 ? nOverflow : 0, 1);
    SortGuilds(m_bySortMode);
}

// 0x5BCFE0: "<ENDWAR_01 with the guild name>\n<ENDWAR_02>" in an agreement box of kind 1; the box
// carries type 102 and the war id.
void CNIFHostileGuild::ShowEndWarConfirmMsgBox(DWORD dwWarId)
{
    if ( m_dwSimpleMsgBoxId )
        return;
    SHostileGuildInfo* pHostile = g_charDependentData.FindHostileGuild(dwWarId);
    if ( !pHostile )
        return;

    wchar_t szFirst[512];
    wchar_t szText[512];
    swprintf_s(szFirst, 512, g_TextStringManager.GetText(L"UIIT_MSG_GUILDWAR_SANCTION_ENDWAR_01")->c_str(),
               pHostile->strHostileGuildName.c_str());
    swprintf_s(szText, 512, L"%s\n%s", szFirst,
               g_TextStringManager.GetText(L"UIIT_MSG_GUILDWAR_SANCTION_ENDWAR_02")->c_str());

    // The box goes under the community tab window (0x7994F0).
    CIFMessageBox* pBox = g_pCGInterface->CreateSimpleMsgBox(g_pCGInterface->GetCommunityTabWnd(), LWString(szText),
                                                           LWString(L"UIIT_STT_AGREEMENT_BOX"), 1, this);
    if ( pBox )
    {
        pBox->SetParam("type", MSGBOX_KIND_END_WAR);
        pBox->SetParam("guildwar_id", dwWarId);
        m_dwSimpleMsgBoxId = pBox->m_dwPayloadWndId;
    }
}

// 0x5BBF10: the box id is passed as the kind (the original's argument).
void CNIFHostileGuild::DestroyMsgBox()
{
    if ( m_dwSimpleMsgBoxId )
    {
        g_pCGInterface->CloseSimpleMsgBox((BYTE)m_dwSimpleMsgBoxId);
        m_dwSimpleMsgBoxId = 0;
    }
}

// 0x5BBF40
CGWnd* CNIFHostileGuild::GetMsgBox()
{
    return g_pCGInterface->GetSimpleMsgBox(m_dwSimpleMsgBoxId);
}

// 0x5BBEF0
void CNIFHostileGuild::SetEndWarEnabled(BYTE bEnable)
{
    m_bEndWarLocked = !bEnable;
    m_pEndWar->SetEnabled(bEnable != 0);
}
