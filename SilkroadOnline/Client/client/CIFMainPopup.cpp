#include "CIFMainPopup.h"
#include "CIFAction.h"
#include "CIFInventory.h"
#include "CIFEquipment.h"
#include "CIFParty.h"
#include "CIFSkill.h"
#include "CIFApprenticeShip.h"
#include "CIFButton.h"                          // AddButtonFlags
#include "CGame.h"                              // GetCurrentDisplayConfig
#include "SDisplayConfig.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEA6DC (registered at 0xD6C360): "CIFMainPopup", sizeof 0x800, base CIFMainFrame.
SGWndRuntimeClass g_CIFMainPopupRuntimeClass("CIFMainPopup", CIFMainPopup::CreateObject,
                                             CIFMainPopup::DestroyObject, &g_CIFMainFrameRuntimeClass,
                                             sizeof(CIFMainPopup), 0);

// 0xDA65FC: the CIFMainPopup message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFMainPopup, CIFMainFrame)
    MSGMAP_ENTRY(0x1, 0x0, 10, 10, MSGSIG_V, CIFMainPopup::OnPlayerInfoTab)       // 0x6A24F0
    MSGMAP_ENTRY(0x1, 0x0, 11, 11, MSGSIG_V, CIFMainPopup::OnInventoryTab)        // 0x6A2500
    MSGMAP_ENTRY(0x1, 0x0, 12, 12, MSGSIG_V, CIFMainPopup::OnSkillTab)            // 0x6A2510
    MSGMAP_ENTRY(0x1, 0x0, 13, 13, MSGSIG_V, CIFMainPopup::OnActionTab)           // 0x6A2520
    MSGMAP_ENTRY(0x1, 0x0, 14, 14, MSGSIG_V, CIFMainPopup::OnPartyTab)            // 0x6A2530
    MSGMAP_ENTRY(0x1, 0x0, 15, 15, MSGSIG_V, CIFMainPopup::OnQuestTab)            // 0x6A2540
    MSGMAP_ENTRY(0x1, 0x0, 16, 16, MSGSIG_V, CIFMainPopup::OnApprenticeShipTab)   // 0x6A2550
END_MSGMAP()

// --- unported callees ---

namespace
{
    const char* const s_szLayout     = "resinfo\\ifmainpopup.txt";
    const char* const s_szSourceFile = "D:\\vss-od\\Silkroad\\Client\\client\\IFMainPopup.cpp";

    const DWORD STYLE_TOOLTIP_HOVER = 0x80;
    const int   BUTTON_FLAG_TAB     = 0x08;

    // The panel getters assert that the layout created the panel (CP949: "the <panel> set in the
    // main popup is wrong").
    void AssertPanel(const void* pPanel, int nLine, const char* pszText)
    {
        if ( !pPanel && !BSAssertDialog(nLine, s_szSourceFile, pszText) )
            __debugbreak();
    }

    // The tooltip of a tab button.
    void SetTabTooltip(CIFWnd* pTab, LWString& strTooltip, const wchar_t* pszKey)
    {
        strTooltip.assign(*g_TextStringManager.GetText(pszKey), 0, LWString::npos);
        pTab->SetTooltipText(&strTooltip);
        pTab->AddStyle(STYLE_TOOLTIP_HOVER);
    }
}

// 0x6A1BC0
CIFMainPopup::CIFMainPopup()   // : CIFMainFrame() (0x816F20)
    : m_pInventory(NULL),
      m_pEquipment(NULL),
      m_pSkillWnd(NULL),
      m_pActionWnd(NULL),
      m_pPartyWnd(NULL),
      m_pPlayerInfoWnd(NULL),
      m_pQuestWnd(NULL),
      m_pApprenticeShipWnd(NULL),
      m_nShownPanel(SHOWN_PLAYER_INFO)
{
    // The tab buttons and the separator are set by OnCreate.
}

// 0x6A1C30 (scalar deleting 0x6A1F50, CTextBoard thunk 0x6A1EC0): ~CIFMainFrame (0x816F60).
CIFMainPopup::~CIFMainPopup()
{
}

// 0x6A1EE0
CIFMainPopup* CIFMainPopup::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFMainPopup));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFMainPopup();
}

// 0x6A1B90
void CIFMainPopup::DestroyObject(CIFMainPopup* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFMainPopup();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6A1C20)
void* CIFMainPopup::GetClassMetadataAddress()
{
    return &g_CIFMainPopupRuntimeClass;
}

// slot 1 (0x6A1ED0): the dword at record+0x0C (0xEEA6E8).
INT_PTR CIFMainPopup::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFMainPopupRuntimeClass.pParent;
}

// slot 3 (0x6A1BB0)
void* CIFMainPopup::GetSharedDispatchMetadata()
{
    return &g_CIFMainPopupMessageMap;
}

// slot 10 (0x6A2560)
char CIFMainPopup::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);

    m_pInventory         = static_cast<CIFInventory*>(m_resource.FindValueByKey(PANEL_INVENTORY, true));
    m_pEquipment         = static_cast<CIFEquipment*>(m_resource.FindValueByKey(PANEL_EQUIPMENT, true));
    m_pSkillWnd          = m_resource.FindValueByKey(PANEL_SKILL, true);
    m_pActionWnd         = m_resource.FindValueByKey(PANEL_ACTION, true);
    m_pPartyWnd          = static_cast<CIFParty*>(m_resource.FindValueByKey(PANEL_PARTY, true));
    m_pPlayerInfoWnd     = m_resource.FindValueByKey(PANEL_PLAYER_INFO, true);
    m_pQuestWnd          = m_resource.FindValueByKey(PANEL_QUEST, true);
    m_pApprenticeShipWnd = static_cast<CIFApprenticeShip*>(m_resource.FindValueByKey(PANEL_APPRENTICESHIP, true));
    m_pInventoryTab      = m_resource.FindValueByKey(CONTROL_TAB_INVENTORY, true);
    m_pSkillTab          = m_resource.FindValueByKey(CONTROL_TAB_SKILL, true);
    m_pActionTab         = m_resource.FindValueByKey(CONTROL_TAB_ACTION, true);
    m_pPartyTab          = m_resource.FindValueByKey(CONTROL_TAB_PARTY, true);
    m_pPlayerInfoTab     = m_resource.FindValueByKey(CONTROL_TAB_PLAYER_INFO, true);
    m_pQuestTab          = m_resource.FindValueByKey(CONTROL_TAB_QUEST, true);
    m_pShortKeyTab       = m_resource.FindValueByKey(CONTROL_TAB_SHORTKEY, true);
    m_pSeparator         = m_resource.FindValueByKey(CONTROL_SEPARATOR, true);

    static_cast<CIFButton*>(m_pPlayerInfoTab)->AddButtonFlags(BUTTON_FLAG_TAB);
    static_cast<CIFButton*>(m_pInventoryTab)->AddButtonFlags(BUTTON_FLAG_TAB);
    static_cast<CIFButton*>(m_pSkillTab)->AddButtonFlags(BUTTON_FLAG_TAB);
    static_cast<CIFButton*>(m_pActionTab)->AddButtonFlags(BUTTON_FLAG_TAB);
    static_cast<CIFButton*>(m_pPartyTab)->AddButtonFlags(BUTTON_FLAG_TAB);
    static_cast<CIFButton*>(m_pQuestTab)->AddButtonFlags(BUTTON_FLAG_TAB);
    static_cast<CIFSkill*>(m_pSkillWnd)->SetWindowType(CIFSkill::SKILLWND_TYPE_MAIN);

    LWString strTooltip;
    SetTabTooltip(m_pInventoryTab, strTooltip, L"UIIT_STT_TOGGLE_INVENTORY");
    SetTabTooltip(m_pPlayerInfoTab, strTooltip, L"UIIT_STT_TOGGLE_CHARACTER");
    SetTabTooltip(m_pSkillTab, strTooltip, L"UIIT_STT_TOGGLE_SKILL");
    SetTabTooltip(m_pActionTab, strTooltip, L"UIIT_STT_TOGGLE_ACTION");
    SetTabTooltip(m_pPartyTab, strTooltip, L"UIIT_STT_TOGGLE_PARTY");
    SetTabTooltip(m_pQuestTab, strTooltip, L"UIIT_STT_TOGGLE_QUEST");
    SetTabTooltip(m_pShortKeyTab, strTooltip, L"UIIT_CTL_TC_SHORTKEY_L");

    m_pInventoryTab->SetVisible(0);
    m_pSkillTab->SetVisible(0);
    m_pActionTab->SetVisible(0);
    m_pPartyTab->SetVisible(0);
    m_pPlayerInfoTab->SetVisible(0);
    m_pQuestTab->SetVisible(0);
    m_pShortKeyTab->SetVisible(0);
    m_resource.FindValueByKey(CONTROL_4, true)->SetVisible(0);
    m_pInventory->RequestTailReorder();
    return 1;
}

// slot 12 (0x6A1C50)
void CIFMainPopup::UpdateChildrenAndOrder()
{
    CIFWnd::UpdateChildrenAndOrder();
}

// slot 13 (0x6A1C60)
int CIFMainPopup::DispatchEnabledPhases()
{
    return CIFFrame::DispatchEnabledPhases();
}

// slot 23 (0x6A2390)
int CIFMainPopup::SetVisible(unsigned char bVisible)
{
    if ( !bVisible )
    {
        HideAllPanels();
        return CIFWnd::SetVisible(bVisible);
    }
    switch ( m_nShownPanel )
    {
    case SHOWN_PLAYER_INFO:    SetPanel(PANEL_PLAYER_INFO); break;
    case SHOWN_INVENTORY:      SetPanel(PANEL_INVENTORY); break;
    case SHOWN_SKILL:          SetPanel(PANEL_SKILL); break;
    case SHOWN_ACTION:         SetPanel(PANEL_ACTION); break;
    case SHOWN_PARTY:          SetPanel(PANEL_PARTY); break;
    case SHOWN_QUEST:          SetPanel(PANEL_QUEST); break;
    case SHOWN_APPRENTICESHIP: SetPanel(PANEL_APPRENTICESHIP); break;
    }
    return CIFWnd::SetVisible(bVisible);
}

// 0x6A24F0 .. 0x6A2550
void CIFMainPopup::OnPlayerInfoTab()     { SetPanel(PANEL_PLAYER_INFO); }
void CIFMainPopup::OnInventoryTab()      { SetPanel(PANEL_INVENTORY); }
void CIFMainPopup::OnSkillTab()          { SetPanel(PANEL_SKILL); }
void CIFMainPopup::OnActionTab()         { SetPanel(PANEL_ACTION); }
void CIFMainPopup::OnPartyTab()          { SetPanel(PANEL_PARTY); }
void CIFMainPopup::OnQuestTab()          { SetPanel(PANEL_QUEST); }
void CIFMainPopup::OnApprenticeShipTab() { SetPanel(PANEL_APPRENTICESHIP); }

// 0x6A1F70
void CIFMainPopup::SetPanel(int nPanel)
{
    HideAllPanels();
    RECT rcWindow;   // {x, y, cx, cy}
    GetRect(&rcWindow);
    const int nScreenWidth = GetCurrentDisplayConfig()->nScreenWidth;
    GetCurrentDisplayConfig();   // read again, unused

    // The panels on the right of the screen move to the right edge, the others to the left one.
    bool bRightSide = true;
    switch ( nPanel )
    {
    case PANEL_INVENTORY:
        m_nShownPanel = SHOWN_INVENTORY;
        SetText(g_TextStringManager.GetText(L"UIIT_STT_INVENTORY")->c_str());
        m_pInventory->SetVisible(1);
        m_pEquipment->SetVisible(1);
        m_pSeparator->SetVisible(1);
        m_pSeparator->MoveTo(rcWindow.left + 189, rcWindow.top + 68);
        m_pSeparator->SetExtentAlias(9, 292);
        break;
    case PANEL_PARTY:
        m_nShownPanel = SHOWN_PARTY;
        SetText(g_TextStringManager.GetText(L"UIIT_STT_PARTY")->c_str());
        m_pPartyWnd->SetVisible(1);
        m_pSeparator->SetVisible(0);
        break;
    case PANEL_SKILL:
        m_nShownPanel = SHOWN_SKILL;
        SetText(g_TextStringManager.GetText(L"UIIT_STT_SKILL")->c_str());
        m_pSkillWnd->SetVisible(1);
        m_pSeparator->SetVisible(0);
        break;
    case PANEL_ACTION:
        m_nShownPanel = SHOWN_ACTION;
        SetText(g_TextStringManager.GetText(L"UIIT_STT_ACTION")->c_str());
        m_pActionWnd->SetVisible(1);
        m_pSeparator->SetVisible(1);
        m_pSeparator->MoveTo(rcWindow.left + 40, rcWindow.top + 154);
        m_pSeparator->SetExtentAlias(308, 124);
        break;
    case PANEL_PLAYER_INFO:
        m_nShownPanel = SHOWN_PLAYER_INFO;
        SetText(g_TextStringManager.GetText(L"UIIT_STT_CHARACTER")->c_str());
        m_pPlayerInfoWnd->SetVisible(1);
        m_pSeparator->SetVisible(0);
        bRightSide = false;
        break;
    case PANEL_QUEST:
        m_nShownPanel = SHOWN_QUEST;
        SetText(g_TextStringManager.GetText(L"UIIT_STT_QUEST")->c_str());
        m_pQuestWnd->SetVisible(1);
        m_pSeparator->SetVisible(0);
        bRightSide = false;
        break;
    case PANEL_APPRENTICESHIP:
        m_nShownPanel = SHOWN_APPRENTICESHIP;
        SetText(g_TextStringManager.GetText(L"UIIT_CTL_TC_TRAININGCAMP")->c_str());
        m_pApprenticeShipWnd->SetVisible(1);
        m_pSeparator->SetVisible(1);
        m_pSeparator->SetVisible(0);
        bRightSide = false;
        break;
    default:
        RequestTailReorder();
        return;
    }

    POINT ptPos;
    GetPosition(&ptPos);
    if ( bRightSide )
    {
        SIZE size;
        GetSize(&size);
        MoveTo(nScreenWidth - size.cx - SCREEN_MARGIN, ptPos.y);
    }
    else
    {
        MoveTo(SCREEN_MARGIN, ptPos.y);
    }
    RequestTailReorder();
}

// 0x6A1C70
void CIFMainPopup::HideAllPanels()
{
    m_pInventory->SetVisible(0);
    m_pEquipment->SetVisible(0);
    m_pSkillWnd->SetVisible(0);
    m_pActionWnd->SetVisible(0);
    m_pPartyWnd->SetVisible(0);
    m_pPlayerInfoWnd->SetVisible(0);
    m_pQuestWnd->SetVisible(0);
    m_pApprenticeShipWnd->SetVisible(0);
}

// 0x6A1CF0
bool CIFMainPopup::IsPanelShown(int nControlId)
{
    return m_resource.FindValueByKey(nControlId, true)->IsVisible() != 0;
}

// 0x6A1D20
CIFInventory* CIFMainPopup::GetInventory()
{
    AssertPanel(m_pInventory, 282, "Mainpop\xbf\xa1 \xbc\xbc\xc6\xc3\xb5\xc8 Inventory\xb0\xa1 \xc0\xcc\xbb\xf3\xc7\xcf\xb4\xd9");
    return m_pInventory;
}

// 0x6A1D50
CIFEquipment* CIFMainPopup::GetEquipment()
{
    AssertPanel(m_pEquipment, 288, "Mainpop\xbf\xa1 \xbc\xbc\xc6\xc3\xb5\xc8 Equipment\xb0\xa1 \xc0\xcc\xbb\xf3\xc7\xcf\xb4\xd9");
    return m_pEquipment;
}

// 0x6A1D80: the CIFSkill panel.
CIFSkill* CIFMainPopup::GetSkillWnd()
{
    AssertPanel(m_pSkillWnd, 294, "Mainpop\xbf\xa1 \xbc\xbc\xc6\xc3\xb5\xc8 Skill\xc0\xcc \xc0\xcc\xbb\xf3\xc7\xcf\xb4\xd9");
    return static_cast<CIFSkill*>(m_pSkillWnd);
}

// 0x6A1DB0: the CIFAction panel.
CIFAction* CIFMainPopup::GetActionWnd()
{
    AssertPanel(m_pActionWnd, 300, "Mainpop\xbf\xa1 \xbc\xbc\xc6\xc3\xb5\xc8 Action\xc0\xcc \xc0\xcc\xbb\xf3\xc7\xcf\xb4\xd9");
    return static_cast<CIFAction*>(m_pActionWnd);
}

// 0x6A1DE0
CIFParty* CIFMainPopup::GetPartyWnd()
{
    AssertPanel(m_pPartyWnd, 306, "Mainpop\xbf\xa1 \xbc\xbc\xc6\xc3\xb5\xc8 Party\xb0\xa1 \xc0\xcc\xbb\xf3\xc7\xcf\xb4\xd9");
    return m_pPartyWnd;
}

// 0x6A1E10
CIFWnd* CIFMainPopup::GetPlayerInfoWnd()
{
    AssertPanel(m_pPlayerInfoWnd, 312, "Mainpop\xbf\xa1 \xbc\xbc\xc6\xc3\xb5\xc8 PlayerInfo\xb0\xa1 \xc0\xcc\xbb\xf3\xc7\xcf\xb4\xd9");
    return m_pPlayerInfoWnd;
}

// 0x6A1E40
CIFWnd* CIFMainPopup::GetQuestWnd()
{
    AssertPanel(m_pQuestWnd, 318, "Mainpop\xbf\xa1 \xbc\xbc\xc6\xc3\xb5\xc8 Quest\xb0\xa1 \xc0\xcc\xbb\xf3\xc7\xcf\xb4\xd9");
    return m_pQuestWnd;
}

// 0x6A1E70
CIFApprenticeShip* CIFMainPopup::GetApprenticeShipWnd()
{
    AssertPanel(m_pApprenticeShipWnd, 325, "Mainpop\xbf\xa1 \xbc\xbc\xc6\xc3\xb5\xc8 ApprenticeShip\xc0\xcc \xc0\xcc\xbb\xf3\xc7\xcf\xb4\xd9");
    return m_pApprenticeShipWnd;
}
