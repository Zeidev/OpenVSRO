#include "CNIFUnderMenuBar.h"
#include "ClientOptions.h"                      // CLIENT_HOTKEY_COUNT
#include "CIFCOSManager.h"
#include "CIFAction.h"
#include "CIFMainPopup.h"
#include "CIFEquipment.h"
#include "CIFSlotWithHelp.h"
#include "CNIFGauge.h"
#include "CNIFGuildWnd.h"
#include "CNIFMenuButton.h"
#include "CNIFStatic.h"
#include "CNInterfaceResource.h"                // g_NInterfaceResource
#include "CCOSDataMgr.h"
#include "CGame.h"                              // g_Game, BeginNetRequest / SendNetMessage
#include "CGInterface.h"                        // g_pCGInterface
#include "CIFInventory.h"
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "CICPlayer.h"                          // g_pLocalPlayer, g_dwLocalPlayerGID
#include "CMessageBoxManager.h"
#include "CSOItem.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "Data/CItemData.h"                     // SItemRecord
#include "Data/CSkillData.h"                    // SSkillRecord / CSkillData
#include "Data/LevelData.h"                     // SLevelRecord
#include "MsgStreamBuffer.h"
#include "SGWndRuntimeClass.h"
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "SPendingQuickSlot.h"
#include "CIFSlotWithHelpEx.h"                // g_CIFSlotWithHelpExRuntimeClass, the quick-bar slot hosts
#include "TypeID.h"
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "BSLib/PoolStl.h"                      // LDeque / LWString
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "CIFExtQuickSlot.h"
#include <new>                                  // placement new
#include <stdio.h>                              // swprintf_s
#include <stdlib.h>                             // free

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EE92D8: "CNIFUnderMenuBar", sizeof 0x4A8, base CNIFWnd (registered at 0xD69D50).
SGWndRuntimeClass g_CNIFUnderMenuBarRuntimeClass("CNIFUnderMenuBar", CNIFUnderMenuBar::CreateObject,
                                                 CNIFUnderMenuBar::DestroyObject, &g_CNIFWndRuntimeClass,
                                                 sizeof(CNIFUnderMenuBar), 0);

// 0xD98378: the CNIFUnderMenuBar message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFUnderMenuBar, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFUnderMenuBar::OnBindControls)   // 0x60DF30
    MSGMAP_ENTRY(0x1, 0x0, 4, 4, MSGSIG_V, CNIFUnderMenuBar::ToggleMenuVisible)                 // 0x60A700
    MSGMAP_ENTRY(0x1, 0x0, 19, 19, MSGSIG_V, CNIFUnderMenuBar::NextShortcutPage)                // 0x60A7E0
    MSGMAP_ENTRY(0x1, 0x0, 18, 18, MSGSIG_V, CNIFUnderMenuBar::PrevShortcutPage)                // 0x60A800
    MSGMAP_ENTRY(0x1, 0x0, 6, 6, MSGSIG_V, CNIFUnderMenuBar::OnMenuButtonClick)                 // 0x60CD10
    MSGMAP_ENTRY(0x1, 0x0, 7, 7, MSGSIG_V, CNIFUnderMenuBar::OnMenuButtonClick)                 // 0x60CD10
    MSGMAP_ENTRY(0x1, 0x0, 8, 8, MSGSIG_V, CNIFUnderMenuBar::OnMenuButtonClick)                 // 0x60CD10
    MSGMAP_ENTRY(0x1, 0x0, 9, 9, MSGSIG_V, CNIFUnderMenuBar::OnMenuButtonClick)                 // 0x60CD10
    MSGMAP_ENTRY(0x1, 0x0, 83, 83, MSGSIG_V, CNIFUnderMenuBar::OnMenuButtonClick)               // 0x60CD10
    MSGMAP_ENTRY(0x1, 0x0, 93, 93, MSGSIG_V, CNIFUnderMenuBar::OnMenuButtonClick)               // 0x60CD10
    MSGMAP_ENTRY(0x1, 0x0, 96, 96, MSGSIG_V, CNIFUnderMenuBar::OnMenuButtonClick)               // 0x60CD10
    MSGMAP_ENTRY(0x1, 0x0, 99, 99, MSGSIG_V, CNIFUnderMenuBar::OnMenuButtonClick)               // 0x60CD10
    MSGMAP_ENTRY(0x1, 0x0, 102, 102, MSGSIG_V, CNIFUnderMenuBar::OnMenuButtonClick)             // 0x60CD10
    MSGMAP_ENTRY(0x1, 0x0, 105, 105, MSGSIG_V, CNIFUnderMenuBar::OnMenuButtonClick)             // 0x60CD10
    MSGMAP_ENTRY(0x1, 0x0, 108, 108, MSGSIG_V, CNIFUnderMenuBar::OnMenuButtonClick)             // 0x60CD10
    MSGMAP_ENTRY(0x1, 0x0, 111, 111, MSGSIG_V, CNIFUnderMenuBar::OnMenuButtonClick)             // 0x60CD10
    MSGMAP_ENTRY(0x1, 0x0, 114, 114, MSGSIG_V, CNIFUnderMenuBar::OnMenuButtonClick)             // 0x60CD10
    MSGMAP_ENTRY(0x1, 0x0, 104, 104, MSGSIG_V, CNIFUnderMenuBar::OnMenuButtonClick)             // 0x60CD10
    MSGMAP_ENTRY(0x1, 0x0, 117, 117, MSGSIG_V, CNIFUnderMenuBar::OnMenuButtonClick)             // 0x60CD10
    MSGMAP_ENTRY(0x1, 0x0, 120, 120, MSGSIG_V, CNIFUnderMenuBar::OnMenuButtonClick)             // 0x60CD10
    MSGMAP_ENTRY(0x1, 0x0, 123, 123, MSGSIG_V, CNIFUnderMenuBar::OnMenuButtonClick)             // 0x60CD10
    MSGMAP_ENTRY(0x1, 0x0, 126, 126, MSGSIG_V, CNIFUnderMenuBar::OnMenuButtonClick)             // 0x60CD10
END_MSGMAP()

// 0x00EF1B68 / 0x00EF1B6C: the quick-bar list received before the bar was bound.
SPendingQuickSlot* g_pPendingQuickSlots = NULL;
int                g_nPendingQuickSlotCount = 0;

// --- unported callees ---
class CIFMainPopup;

namespace
{
    const char kUnderMenuBarSourceFile[] = "D:\\vss-od\\Silkroad\\Client\\client\\NIFUnderMenuBar.cpp";

    const WORD  kQuickSlotSaveOpcode = 0x7158;
    const int   kInterfaceModeWnd = 210;        // the window of menu button 104
    const DWORD kHotkeyCommandMenu = 1009;      // menu button 117: CGInterface::OnHotkeyCommand(100, 1009)
    const int   kSlotSize = 32;
    const int   kCreatedSlotIdBase = 999;       // slots 11 .. 50: control 999 + index
    const DWORD kActionSitStand = 1000;
    const DWORD kActionWalkRun = 1001;
    const DWORD kActionFreePvp = 1017;
    const DWORD kActionInvalid = 0x3ED;
    const int   kEquipSlotCount = 13;
    const int   kMagicSkillOptionCount = 3;

    // The menu buttons (m_apMenuButton order) and their control ids in the menu.
    enum
    {
        MENU_PARTY = 0, MENU_PARTY_MATCH, MENU_GUILD, MENU_TRAINING_CAMP, MENU_MENTOR, MENU_ACTION,
        MENU_COMMUNITY, MENU_QUEST, MENU_ENCHANT, MENU_MODE, MENU_COMMAND, MENU_STALL_NETWORK,
        MENU_AUTO_POTION, MENU_SYSTEM,
    };
    const int kMenuButtonId[CNIFUnderMenuBar::MENU_BUTTON_COUNT] =
    {
        83, 93, 96, 99, 102, 105, 108, 111, 114, 104, 117, 120, 123, 126
    };

    // The hotkey table entries (CGInterface's key bindings) the captions show.
    enum
    {
        HOTKEY_CHARACTER = 0, HOTKEY_INVENTORY = 1, HOTKEY_SKILL = 2, HOTKEY_ACTION = 3, HOTKEY_PARTY = 4,
        HOTKEY_QUEST = 5, HOTKEY_COMMUNITY = 6, HOTKEY_MACRO_POTION = 21, HOTKEY_PARTY_MATCH = 23,
        HOTKEY_ALCHEMY = 24, HOTKEY_TRAINING_CAMP = 30,
    };

    // 0x60D020 (index VirtualKeyToText): the caption of a virtual key; other keys are their character.
    struct SKeyName { DWORD dwVirtualKey; const wchar_t* pszName; };
    const SKeyName kKeyNames[] =
    {
        { 0, L" " }, { VK_BACK, L"\x2190" }, { VK_TAB, L"Tab" }, { VK_RETURN, L"Enter" },
        { VK_SHIFT, L"Shift" }, { VK_CONTROL, L"Ctrl" }, { VK_MENU, L"Alt" }, { VK_CAPITAL, L"C/L" },
        { VK_SPACE, L"Space" }, { VK_PRIOR, L"PgUp" }, { VK_NEXT, L"PgDn" }, { VK_END, L"End" },
        { VK_HOME, L"Home" }, { VK_LEFT, L"\x2190" }, { VK_UP, L"\x2191" }, { VK_RIGHT, L"\x2192" },
        { VK_DOWN, L"\x2193" }, { VK_INSERT, L"Ins" }, { VK_DELETE, L"Del" },
        { VK_F1, L"F1" }, { VK_F2, L"F2" }, { VK_F3, L"F3" }, { VK_F4, L"F4" }, { VK_F5, L"F5" },
        { VK_F6, L"F6" }, { VK_F7, L"F7" }, { VK_F8, L"F8" }, { VK_F9, L"F9" }, { VK_F10, L"F10" },
        { VK_F11, L"F11" }, { VK_F12, L"F12" },
        { 0xBA, L";" }, { 0xBB, L"=" }, { 0xBC, L"," }, { 0xBD, L"-" }, { 0xBE, L"." }, { 0xBF, L"/" },
        { 0xC0, L"`" }, { 0xDB, L"[" }, { 0xDC, L"\\" }, { 0xDD, L"]" }, { 0xDE, L"'" },
    };

    // The caption pszFormatKey (a text with one %s) filled with the key's text, into szOut.
    void FormatHotkeyCaption(wchar_t* szOut, size_t cchOut, const wchar_t* pszFormatKey, DWORD dwVirtualKey)
    {
        const LWString strKey = VirtualKeyToText(dwVirtualKey);
        swprintf_s(szOut, cchOut, g_TextStringManager.GetText(pszFormatKey)->c_str(), strKey.c_str());
    }

    CIFInventory* GetInventoryWnd()
    {
        return g_pCGInterface->GetMainPopup()->GetInventory();
    }

    CGWnd* GetEquipmentWnd()
    {
        return g_pCGInterface->GetMainPopup()->GetEquipment();
    }

    // The action slots of UpdateActionShortcutIcons: the event, the action, its icon and its text.
    struct SActionIcon
    {
        BYTE           byEvent;
        DWORD          dwActionId;
        const char*    pszIcon;
        const wchar_t* pszTextKey;
    };
    const SActionIcon kActionIcons[] =
    {
        { 0x00, kActionSitStand, "icon\\action\\icon_cha_sit.ddj",         L"UIIT_CTL_SIT" },
        { 0x02, kActionWalkRun,  "icon\\action\\icon_cha_run.ddj",         L"UIIT_CTL_RUN" },
        { 0x03, kActionWalkRun,  "icon\\action\\icon_cha_walk.ddj",        L"UIIT_CTL_WALK" },
        { 0x04, kActionSitStand, "icon\\action\\icon_cha_stand.ddj",       L"UIIT_CTL_STAND" },
        { 0x54, kActionFreePvp,  "icon\\action\\icon_cha_frpvp_on.ddj",    L"UIIT_STT_FRPVP_ON" },
        { 0x55, kActionFreePvp,  "icon\\action\\icon_cha_frpvp_off.ddj",   L"UIIT_STT_FRPVP_OFF" },
    };
}

// 0x60D020 (declared in CNIFUnderMenuBar.h; also used by CIFCOSCommand)
LWString VirtualKeyToText(DWORD dwVirtualKey)
{
    for ( size_t i = 0; i < sizeof(kKeyNames) / sizeof(kKeyNames[0]); ++i )
    {
        if ( kKeyNames[i].dwVirtualKey == dwVirtualKey )
            return LWString(kKeyNames[i].pszName);
    }
    const wchar_t szKey[2] = { (wchar_t)(BYTE)dwVirtualKey, 0 };
    return LWString(szKey);
}

// 0x60A5A0
CNIFUnderMenuBar::CNIFUnderMenuBar()   // : CNIFWnd() (0x46C3D0)
    : m_nPage(1)
    , m_bClearOnDragEnd(1)
{
    memset(m_apSlotHost, 0, sizeof(m_apSlotHost));
}

// 0x60A5F0: ~CNIFWnd (0x46C690).
CNIFUnderMenuBar::~CNIFUnderMenuBar()
{
}

// 0x60AED0
CNIFUnderMenuBar* CNIFUnderMenuBar::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFUnderMenuBar));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFUnderMenuBar();
}

// 0x60A530
void CNIFUnderMenuBar::DestroyObject(CNIFUnderMenuBar* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFUnderMenuBar();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x60A5E0)
void* CNIFUnderMenuBar::GetClassMetadataAddress()
{
    return &g_CNIFUnderMenuBarRuntimeClass;
}

// slot 1 (0x60AEC0): the dword at record+0x0C (0xEE92E4).
INT_PTR CNIFUnderMenuBar::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFUnderMenuBarRuntimeClass.pParent;
}

// slot 3 (0x60A590)
void* CNIFUnderMenuBar::GetSharedDispatchMetadata()
{
    return &g_CNIFUnderMenuBarMessageMap;
}

CIFSlotWithHelp* CNIFUnderMenuBar::GetSlot(int nIndex) const
{
    return static_cast<CIFSlotWithHelpEx*>(m_apSlotHost[nIndex])->m_pSlot;
}

// slot 11 (0x60AA60)
char CNIFUnderMenuBar::OnDestroy()
{
    if ( m_pScratchSlot )
    {
        // The original calls the scalar deleting destructor (slot 2) with flags 1.
        m_pScratchSlot->~CIFSlotWithHelp();
        MemCacheFree(m_pScratchSlot);
        m_pScratchSlot = NULL;
    }
    return 1;
}

// slot 12 (0x60B440)
void CNIFUnderMenuBar::UpdateChildrenAndOrder()
{
    if ( !g_pLocalPlayer )
        return;
    CNIFWnd::UpdateChildrenAndOrder();
    if ( !IsVisible() )
        return;

    // The experience: the percent with two decimals (below 99.99), the tens digit, and the rest in
    // ten bars (full bars, then the fraction of the last one).
    const CICPlayer* pPlayer = g_pLocalPlayer;
    float fPercent = (float)((double)(__int64)pPlayer->m_qwExpOffset * 100.0
                             / (double)g_GlobalDataManager.GetLevelData(pPlayer->m_byLevel)->nExp_C);
    if ( fPercent >= 99.99f )
        fPercent = 99.99f;
    const int nTens = (int)fPercent / 10;
    const float fRest = fPercent - (float)(10 * nTens) + 0.005f;
    m_pExpDecimalText->SetTextFormatted(L"%d%%", (int)(fRest * 10.0f));
    const int nFullBars = (int)fRest;
    for ( int i = 0; i < EXP_GAUGE_COUNT; ++i )
    {
        const float fFill = nFullBars > i ? 1.0f : 0.0f;
        m_apExpGauge[i]->m_fTarget = fFill;
        m_apExpGauge[i]->m_fCurrent = fFill;
    }
    const float fFraction = fRest - (float)nFullBars;
    m_apExpGauge[nFullBars]->m_fCurrent = fFraction;
    m_apExpGauge[nFullBars]->m_fTarget = fFraction;

    m_pLevelText->SetTextFormatted(L"%s. %d", g_TextStringManager.GetText(L"UIIT_STT_LEVEL_LV")->c_str(),
                                   pPlayer->m_byLevel);
    m_pExpPercentText->SetTextFormatted(L"%.2f %%", (double)fPercent);
    m_pExpTensText->SetTextFormatted(L"%d", nTens);
    m_pSkillExpGauge->m_fTarget = (float)((double)pPlayer->m_dwSkillExpOffset / 400.0);
    m_pSkillPointText->SetTextFormatted(L"%d", pPlayer->m_dwSkillPoints);
}

// slot 26 (0x60C1B0)
void CNIFUnderMenuBar::OnDragEnd(INT_PTR nParam)
{
    if ( !m_bClearOnDragEnd )
    {
        m_bClearOnDragEnd = 1;
        return;
    }
    CIFSlotWithHelp* pSlot = reinterpret_cast<CIFSlotWithHelp*>(nParam);
    if ( pSlot )
    {
        pSlot->ClearSlot();
        SendQuickSlotSave((BYTE)pSlot->m_nSourceIndex);
    }
    g_pCGInterface->GetUnderMenuBar();   // 0x777F10: the lookup, then an empty call on it
}

// slot 28 (0x60E950)
char CNIFUnderMenuBar::DefaultReject(CGWnd* pSource, INT_PTR nTarget, int /*nDepth*/)
{
    CIFSlotWithHelp* pFrom = static_cast<CIFSlotWithHelp*>(pSource);
    CIFSlotWithHelp* pTo = reinterpret_cast<CIFSlotWithHelp*>(nTarget);
    m_bClearOnDragEnd = 0;
    if ( !pTo || pFrom == pTo )
        return 1;
    m_bClearOnDragEnd = 1;

    switch ( pFrom->GetSlotKind() )
    {
    case CIFSlotWithHelp::SLOT_KIND_QUICKBAR:
        // Two quick-bar slots swap through the scratch slot.
        m_bClearOnDragEnd = 0;
        m_pScratchSlot->SetUnderbarSlotItem(pTo);
        pTo->SetUnderbarSlotItem(pFrom);
        pFrom->ClearSlot();
        CGWnd::SetDragWindow(NULL);
        pFrom->SetUnderbarSlotItem(m_pScratchSlot);
        pTo->ShowTooltip();
        g_pCGInterface->GetUnderMenuBar();   // 0x777F10
        SendQuickSlotSave((BYTE)pFrom->m_nSourceIndex);
        SendQuickSlotSave((BYTE)pTo->m_nSourceIndex);
        break;

    case CIFSlotWithHelp::SLOT_KIND_SKILL:
        // A skill of the skill window.
        pTo->SetSlotObject(NULL);
        pTo->SetPrimaryTextureName(pFrom->m_primaryTextureName, 0, 0);
        pTo->SetHelpTarget(pFrom->GetHelpTargetId());
        pTo->SetSlotWindowKind(pFrom->GetSlotWindowKind());
        pTo->SetSubKind(CIFSlotWithHelp::SLOT_KIND_SKILL);
        pTo->SetSourceSlot(pFrom->GetSourceIndex());
        SendQuickSlotSave((BYTE)pTo->m_nSourceIndex);
        break;

    case CIFSlotWithHelp::SLOT_KIND_COS_COMMAND:
    case CIFSlotWithHelp::SLOT_KIND_REUSE_ITEM:
    case CIFSlotWithHelp::SLOT_KIND_REUSE_ITEM_2:
    case CIFSlotWithHelp::SLOT_KIND_SKILL_2:
    case CIFSlotWithHelp::SLOT_KIND_ACTION:
    case CIFSlotWithHelp::SLOT_KIND_RENT_ITEM:
    {
        const DWORD dwKind = pFrom->GetSlotKind();
        if ( dwKind == CIFSlotWithHelp::SLOT_KIND_REUSE_ITEM || dwKind == CIFSlotWithHelp::SLOT_KIND_REUSE_ITEM_2
          || dwKind == CIFSlotWithHelp::SLOT_KIND_RENT_ITEM )
        {
            // An item: the slot shows it and keeps a copy of it.
            CSOItem item;
            item = *pFrom->GetSlotObject();
            item.SetQuantity(pFrom->GetSlotObject()->GetOverlapCount());
            item.SetRefItemId(pFrom->GetSlotObject()->GetRefItemId());
            pTo->SetSlotObject(pFrom->GetSlotObject());
            pTo->m_slotItem = item;
            pTo->m_slotItem.SetRefItemId(item.GetRefItemId());
            pTo->SetSourceSlot(pFrom->GetSourceIndex());
        }
        pTo->SetPrimaryTextureName(pFrom->m_primaryTextureName, 0, 0);
        {
            LWString strEmpty(L"");
            pTo->SetTooltipText(&strEmpty);
            if ( dwKind == CIFSlotWithHelp::SLOT_KIND_COS_COMMAND || dwKind == CIFSlotWithHelp::SLOT_KIND_ACTION )
            {
                pTo->SetSlotObject(NULL);
                pTo->SetTooltipText(&pFrom->m_wstrTooltip);   // 0x652DC0 (inline)
            }
            else if ( dwKind == CIFSlotWithHelp::SLOT_KIND_SKILL_2 )
            {
                pTo->SetSlotObject(NULL);
            }
            pTo->SetSubKind(pFrom->GetSlotKind());
            pTo->SetHelpTarget(pFrom->GetHelpTargetId());
            pTo->SetHelpKind(pFrom->GetHelpKind());
            pTo->ShowTooltip();
        }
        SendQuickSlotSave((BYTE)pTo->m_nSourceIndex);
        g_pCGInterface->GetUnderMenuBar();   // 0x777F10
        break;
    }
    }
    return 1;
}

// 0x60DF30
int CNIFUnderMenuBar::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    static_cast<CNIFWnd*>(FindChildById(CONTROL_EXP_CAPTION))
        ->SetText(g_TextStringManager.GetText(L"UIO_CHARINFO_STT_EXP")->c_str());
    m_pSkillExpGauge = static_cast<CNIFGauge*>(FindChildById(CONTROL_SKILL_EXP_GAUGE));
    m_pSkillPointText = static_cast<CNIFStatic*>(FindChildById(CONTROL_SKILL_POINT));
    m_pExpTensText = static_cast<CNIFStatic*>(FindChildById(CONTROL_EXP_TENS));
    m_pExpPercentText = static_cast<CNIFStatic*>(FindChildById(CONTROL_EXP_PERCENT));
    for ( int i = 0; i < EXP_GAUGE_COUNT; ++i )
        m_apExpGauge[i] = static_cast<CNIFGauge*>(FindChildById(CONTROL_EXP_GAUGE_FIRST + i));
    m_pExpDecimalText = static_cast<CNIFStatic*>(FindChildById(CONTROL_EXP_DECIMAL));
    m_pLevelText = static_cast<CNIFStatic*>(FindChildById(CONTROL_LEVEL));
    m_pMenu = static_cast<CNIFWnd*>(FindChildById(CONTROL_MENU));
    m_pMenu->SetVisible(0);
    m_pPageLabel = static_cast<CNIFStatic*>(FindChildById(CONTROL_PAGE_LABEL));

    // Slot 0, then the ten slots of the layout (1 .. 10, hidden until their page is shown).
    m_apSlotHost[0] = static_cast<CNIFWnd*>(FindChildById(CONTROL_SLOT0));
    GetSlot(0)->m_nSourceIndex = 0;   // 0x6667D0 (inline)
    GetSlot(0)->SetSlotKind(CIFSlotWithHelp::SLOT_KIND_QUICKBAR);
    for ( int nIndex = 1; nIndex <= SLOTS_PER_PAGE; ++nIndex )
    {
        m_apSlotHost[nIndex] = static_cast<CNIFWnd*>(FindChildById(CONTROL_SLOT1 + nIndex - 1));
        GetSlot(nIndex)->m_nSourceIndex = nIndex;
        GetSlot(nIndex)->SetSlotKind(CIFSlotWithHelp::SLOT_KIND_QUICKBAR);
        m_apSlotHost[nIndex]->SetVisible(0);
    }
    // Slots 11 .. 50 are created over slots 1 .. 10 of the layout.
    int nLayoutSlot = 1;
    for ( int nIndex = SLOTS_PER_PAGE + 1; nIndex < QUICKSLOT_COUNT - 1 + 1; ++nIndex )
    {
        RECT rcSlot = { 0, 0, kSlotSize, kSlotSize };
        POINT pt;
        m_apSlotHost[nLayoutSlot]->GetPosition(&pt);
        CNIFWnd* pHost = static_cast<CNIFWnd*>(CGWnd::CreateWnd(this, &g_CIFSlotWithHelpExRuntimeClass, &rcSlot,
                                                                kCreatedSlotIdBase + nIndex, 0));
        m_apSlotHost[nIndex] = pHost;
        pHost->MoveTo(pt.x, pt.y);
        GetSlot(nIndex)->m_nSourceIndex = nIndex;
        GetSlot(nIndex)->SetSlotKind(CIFSlotWithHelp::SLOT_KIND_QUICKBAR);
        pHost->SetVisible(0);
        pHost->RequestHeadReorder();
        if ( ++nLayoutSlot == SLOTS_PER_PAGE + 1 )
            nLayoutSlot = 1;
    }

    // The scratch slot of DefaultReject's swap.
    // The block is sizeof(CIFSlotWithHelp) (the original allocates 0x6C0 bytes for the 0x6C8-byte
    // CIFSlotWithHelp).
    void* pBlock = MemCacheAlloc(sizeof(CIFSlotWithHelp));
    m_pScratchSlot = pBlock ? new (pBlock) CIFSlotWithHelp() : NULL;
    m_pScratchSlot->OnCreate(0);
    m_pScratchSlot->SetSlotKind(CIFSlotWithHelp::SLOT_KIND_QUICKBAR);

    m_pActivationEffect = static_cast<CNIFWnd*>(FindChildById(CONTROL_ACTIVATION));
    m_pActivationEffect->SetVisible(0);
    m_pActivationEffect->RequestHeadReorder();

    for ( int i = 0; i < MENU_BUTTON_COUNT; ++i )
        m_apMenuButton[i] = static_cast<CNIFMenuButton*>(m_pMenu->FindChildById(kMenuButtonId[i]));
    m_apMenuButton[MENU_STALL_NETWORK]->SetVisible(0);

    m_pModeIcon = static_cast<CNIFWnd*>(FindChildById(CONTROL_MODE_ICON));
    m_pModeIcon->SetVisible(1);
    static_cast<CNIFWnd*>(FindChildById(CONTROL_MENU))->m_bConsumeMouse = 0;
    static_cast<CNIFWnd*>(FindChildById(CONTROL_HIDDEN_16))->SetVisible(0);

    SetShortcutPage(0);
    InitializeButtonTooltips();
    UpdateHotkeyLabels();
    ResizeMenuToFitText();
    return 0;
}

// 0x60A610
int CNIFUnderMenuBar::SetMenuVisible(unsigned char bVisible)
{
    return m_pMenu->SetVisible(bVisible);
}

// 0x60A620
void CNIFUnderMenuBar::InitializeButtonTooltips()
{
    static const int kToggleId[4] =
    {
        CONTROL_TOGGLE_CHARACTER, CONTROL_TOGGLE_INVENTORY, CONTROL_TOGGLE_SKILL, CONTROL_TOGGLE_MALL
    };
    static const wchar_t* const kToggleText[4] =
    {
        L"UIIT_STT_TOGGLE_CHARACTER", L"UIIT_STT_TOGGLE_INVENTORY", L"UIIT_STT_TOGGLE_SKILL",
        L"UIIT_STT_SILKMALL_SHORT_KEY"
    };
    for ( int i = 0; i < 4; ++i )
        static_cast<CNIFWnd*>(FindChildById(kToggleId[i]))->SetStyle(CNIFWnd::STYLE_TOOLTIP);
    for ( int i = 0; i < 4; ++i )
        static_cast<CNIFWnd*>(FindChildById(kToggleId[i]))->SetTooltipText(g_TextStringManager.GetText(kToggleText[i]));
}

// 0x60A700
void CNIFUnderMenuBar::ToggleMenuVisible()
{
    RequestTailReorder();
    m_pMenu->SetVisible(m_pMenu->IsVisible() ? 0 : 1);
}

// 0x60A730
void CNIFUnderMenuBar::SetShortcutPage(int nPage)
{
    if ( nPage < 0 )
        m_nPage = PAGE_COUNT - 1;
    else if ( nPage > PAGE_COUNT - 1 )
        m_nPage = 0;
    else
        m_nPage = nPage;
    m_pPageLabel->SetTextFormatted(L"F%d", m_nPage + 1);
    // (Slots 1 .. 41 are hidden; slots 42 .. 50 are never shown.)
    for ( int nIndex = 1; nIndex <= 41; ++nIndex )
        m_apSlotHost[nIndex]->SetVisible(0);
    const int nFirst = SLOTS_PER_PAGE * m_nPage + 1;
    for ( int nIndex = nFirst; nIndex < nFirst + SLOTS_PER_PAGE; ++nIndex )
        m_apSlotHost[nIndex]->SetVisible(1);
}

// 0x60A7E0
void CNIFUnderMenuBar::NextShortcutPage()
{
    ++m_nPage;
    SetShortcutPage(m_nPage);
}

// 0x60A800
void CNIFUnderMenuBar::PrevShortcutPage()
{
    --m_nPage;
    SetShortcutPage(m_nPage);
}

// 0x60A820
void CNIFUnderMenuBar::ShowShortcutActivation(int nPageSlot)
{
    POINT pt;
    m_apSlotHost[nPageSlot + 1]->GetPosition(&pt);
    pt.x -= 4;
    pt.y -= 3;
    m_pActivationEffect->SetVisible(1);
    m_pActivationEffect->MoveToAlias(pt.x, pt.y);
    m_pActivationEffect->ConfigureFade(255, 0, 4.0f, 0.0f, 0);
}

// 0x60A900
void CNIFUnderMenuBar::SetShortcutState(int nContext)
{
    for ( int i = 0; i < QUICKSLOT_COUNT; ++i )
    {
        if ( m_apSlotHost[i] )
            GetSlot(i)->SetTooltipContext(nContext);
    }
}

// 0x60A940
void CNIFUnderMenuBar::RefreshShortcutsForSkill(int nInventorySlot)
{
    CSOItem* pItem = GetInventoryWnd()->GetItemAt(nInventorySlot);
    if ( !pItem->IsValid() )
        return;
    for ( int i = 0; i < QUICKSLOT_COUNT; ++i )
    {
        CIFSlotWithHelp* pSlot = GetSlot(i);
        if ( pSlot->GetSubKind() == CIFSlotWithHelp::SLOT_KIND_REUSE_ITEM && pSlot->GetSourceSlot() == nInventorySlot )
            pSlot->ApplySlotState(pItem->GetState());
    }
}

// 0x60A9D0
void CNIFUnderMenuBar::RefreshMatchingSkillShortcuts(DWORD dwCommandId)
{
    for ( int i = 0; i < QUICKSLOT_COUNT; ++i )
    {
        CIFSlotWithHelp* pSlot = GetSlot(i);
        if ( pSlot->GetSubKind() == CIFSlotWithHelp::SLOT_KIND_COS_COMMAND && pSlot->GetHelpTargetId() == dwCommandId )
            pSlot->RefreshSlotIconFromPlayer();
    }
}

// 0x60AA20
void CNIFUnderMenuBar::RefreshSkillShortcuts()
{
    for ( int i = 0; i < QUICKSLOT_COUNT; ++i )
    {
        CIFSlotWithHelp* pSlot = GetSlot(i);
        if ( pSlot->GetSubKind() == CIFSlotWithHelp::SLOT_KIND_COS_COMMAND )
            pSlot->RefreshSlotIconFromPlayer();
    }
}

// 0x60AA90
int CNIFUnderMenuBar::SetQuickSlotData(BYTE byIndex, BYTE bySubKind, DWORD dwData)
{
    if ( byIndex >= QUICKSLOT_COUNT )
        return 0;
    CIFSlotWithHelp* pSlot = GetSlot(byIndex);
    pSlot->SetSubKind(bySubKind);
    switch ( bySubKind )
    {
    case 0:
        break;
    case CIFSlotWithHelp::SLOT_KIND_SKILL:
    case CIFSlotWithHelp::SLOT_KIND_SKILL_2:
        if ( g_GlobalDataManager.GetSkillData(dwData) )
            pSlot->SetKindAndTarget(bySubKind, dwData);
        break;
    case CIFSlotWithHelp::SLOT_KIND_COS_COMMAND:
    case CIFSlotWithHelp::SLOT_KIND_REUSE_ITEM:
    case CIFSlotWithHelp::SLOT_KIND_REUSE_ITEM_2:
    case CIFSlotWithHelp::SLOT_KIND_RENT_ITEM:
        pSlot->SetKindAndTarget(bySubKind, dwData);
        break;
    case CIFSlotWithHelp::SLOT_KIND_ACTION:
    {
        // The high byte is the help kind, the rest the action.
        const DWORD dwActionId = dwData & 0xFFFFFF;
        if ( dwActionId != kActionInvalid )
        {
            pSlot->SetHelpKind(dwData >> 24);
            pSlot->SetKindAndTarget(bySubKind, dwActionId);
        }
        break;
    }
    default:
        return 0;
    }
    SetShortcutPage(m_nPage);
    return 1;
}

// 0x60AFE0
void CNIFUnderMenuBar::ResizeMenuToFitText()
{
    unsigned int nOverflow = 0;
    for ( int i = 0; i < MENU_BUTTON_COUNT; ++i )
    {
        if ( nOverflow < (unsigned int)m_apMenuButton[i]->GetCaptionOverflow() )
            nOverflow = m_apMenuButton[i]->GetCaptionOverflow();
    }
    if ( nOverflow )
    {
        const int nExtra = nOverflow + 10;
        SIZE size;
        m_pMenu->GetSize(&size);
        m_pMenu->SetExtentAlias(size.cx + nExtra, size.cy);
        CNIFWnd* pFrame = static_cast<CNIFWnd*>(m_pMenu->FindChildById(CONTROL_MENU_FRAME));
        pFrame->GetSize(&size);
        pFrame->SetExtentAlias(size.cx + nExtra, size.cy);
        for ( int i = 0; i < MENU_BUTTON_COUNT; ++i )
        {
            m_apMenuButton[i]->GetSize(&size);
            m_apMenuButton[i]->SetExtentAlias(size.cx + nExtra, size.cy);
        }
        // Parts 79 and 98 take part 70's new size.
        CNIFWnd* pPart70 = static_cast<CNIFWnd*>(m_pMenu->FindChildById(CONTROL_MENU_PART70));
        pPart70->GetSize(&size);
        pPart70->SetExtentAlias(size.cx + nExtra, size.cy);
        static_cast<CNIFWnd*>(m_pMenu->FindChildById(CONTROL_MENU_PART79))->SetExtentAlias(size.cx + nExtra, size.cy);
        static_cast<CNIFWnd*>(m_pMenu->FindChildById(CONTROL_MENU_PART98))->SetExtentAlias(size.cx + nExtra, size.cy);
    }
    // The menu's right edge on the bar's.
    RECT rcBar;
    GetRect(&rcBar);   // {x, y, cx, cy}
    POINT ptMenu;
    m_pMenu->GetPosition(&ptMenu);
    SIZE sizeMenu;
    m_pMenu->GetSize(&sizeMenu);
    m_pMenu->MoveTo(rcBar.left + rcBar.right - sizeMenu.cx, ptMenu.y);
}

// 0x60B1D0
bool CNIFUnderMenuBar::CanUseItemShortcut(int nIndex)
{
    CIFInventory* pInventory = GetInventoryWnd();
    CIFSlotWithHelp* pSlot = GetSlot(nIndex);
    if ( pSlot->m_primaryTextureName.empty() || pSlot->GetSubKind() != CIFSlotWithHelp::SLOT_KIND_REUSE_ITEM
      || !pSlot->GetSlotObject() )
        return false;
    CSOItem* pItem = pInventory->GetItemAt(pSlot->GetSourceSlot());
    return STypeID(pItem->GetRefObjData()->wTypeBits).IsTypeId_3_3_1or2();
}

// 0x60B260
void CNIFUnderMenuBar::ApplyPendingQuickSlots()
{
    for ( int i = 0; i < QUICKSLOT_COUNT; ++i )
    {
        if ( GetSlot(i) )
            GetSlot(i)->ClearSlot();
    }
    if ( !g_pPendingQuickSlots || !g_nPendingQuickSlotCount )
        return;
    for ( int i = 0; i < g_nPendingQuickSlotCount; ++i )
    {
        const SPendingQuickSlot& entry = g_pPendingQuickSlots[i];
        SetQuickSlotData(entry.byIndex, entry.bySubKind, entry.dwData);
    }
    if ( g_pPendingQuickSlots )
    {
        free(g_pPendingQuickSlots);
        g_pPendingQuickSlots = NULL;
    }
    g_nPendingQuickSlotCount = 0;
    if ( g_pCGInterface->GetExtQuickSlotWnd() )
        static_cast<CIFExtQuickSlot*>(g_pCGInterface->GetExtQuickSlotWnd())->ApplyOptions();
}

// 0x60B850
void CNIFUnderMenuBar::UseShortcutSlot(int nIndex)
{
    CIFInventory* pInventory = GetInventoryWnd();
    CGWnd* pEquipment = GetEquipmentWnd();
    CIFSlotWithHelp* pSlot = GetSlot(nIndex);
    if ( pSlot->m_primaryTextureName.empty() )
        return;

    switch ( pSlot->GetSubKind() )
    {
    case CIFSlotWithHelp::SLOT_KIND_SKILL:
        // A skill of an equipment magic option: use it when an equipped item carries it.
        for ( int nEquip = 0; nEquip < kEquipSlotCount; ++nEquip )
        {
            CSOItem* pEquipItem = static_cast<CIFEquipment*>(pEquipment)->GetEquipSlotObject(nEquip);
            if ( !pEquipItem )
                continue;
            for ( int nOption = 0; nOption < kMagicSkillOptionCount; ++nOption )
            {
                CSOItem::SMagicOptionSlot* pOption = pEquipItem->GetMagicOptionSlot(nOption);
                if ( pOption && pOption->dwId > 0 && pOption->dwValue == pSlot->GetHelpTargetId() )
                    g_InterfaceNetSender.RequestActionOnTarget(pSlot->GetHelpTargetId(), 0);
            }
        }
        break;

    case CIFSlotWithHelp::SLOT_KIND_REUSE_ITEM:
    {
        if ( !pSlot->GetSlotObject() )
            break;
        CSOItem* pItem = pInventory->GetItemAt(pSlot->GetSourceSlot());
        if ( !pItem->IsValid() || !pItem->IsSameItem(&pSlot->m_slotItem) || CGWnd::s_pDragWindow )
            break;
        const STypeID type(pItem->GetRefObjData()->wTypeBits);
        if ( (type.IsExpendable() && !type.IsTypeId_3_3_4()) || type.IsCosItem() )
        {
            pInventory->GetSlotWnd(pSlot->GetSourceSlot())->ActivateInventoryItem();
        }
        else
        {
            // Equipment: dropped on the equipment window (unless a pending action blocks it).
            CIFSlotWithHelp* pInventorySlot = pInventory->GetSlotWnd(pSlot->GetSourceSlot());
            if ( g_pCGInterface->m_set4FC.empty() )
            {
                CGWnd::SetDragWindow(pInventorySlot);
                pEquipment->DefaultReject(pInventorySlot, 0, 0);
                CGWnd::SetDragWindow(NULL);
            }
        }
        break;
    }

    case CIFSlotWithHelp::SLOT_KIND_SKILL_2:
        // (not in the start-up mission)
        if ( !g_Game.m_settings.bForceWindowed )   // 0x4F9C50 (inline)
            g_InterfaceNetSender.RequestActionOnTarget(pSlot->GetHelpTargetId(), 1);
        break;

    case CIFSlotWithHelp::SLOT_KIND_ACTION:
        g_pCGInterface->OnHotkeyCommand(pSlot->GetHelpKind(), pSlot->GetHelpTargetId());
        break;

    case CIFSlotWithHelp::SLOT_KIND_COS_COMMAND:
        static_cast<CIFCOSManager*>(g_pCGInterface->GetCosManagerWnd())->RelayToActiveCOSControl((BYTE)pSlot->GetHelpTargetId(), 0xFF);
        break;
    }
}

// 0x60BB80
void CNIFUnderMenuBar::ActivateShortcut(int nIndex)
{
    bool bOnPage = false;
    if ( nIndex <= SLOTS_PER_PAGE )
    {
        if ( !nIndex )
        {
            UseShortcutSlot(0);
            return;
        }
        nIndex += SLOTS_PER_PAGE * m_nPage;
        bOnPage = true;
    }
    if ( nIndex && bOnPage )
        ShowShortcutActivation((nIndex - 1) % SLOTS_PER_PAGE);
    UseShortcutSlot(nIndex);
}

// 0x60BEA0
void CNIFUnderMenuBar::SendQuickSlotSave(BYTE byIndex)
{
    if ( byIndex >= QUICKSLOT_COUNT
      && !BSAssertDialog(866, kUnderMenuBarSourceFile, "byIndexSot < N_MAX_QUICKSLOT") )
        __debugbreak();
    CIFSlotWithHelp* pSlot = GetSlot(byIndex);
    const BYTE bySubKind = (BYTE)pSlot->GetSubKind();
    DWORD dwData = 0;
    switch ( bySubKind )
    {
    case 0:
        break;
    case CIFSlotWithHelp::SLOT_KIND_SKILL:
    case CIFSlotWithHelp::SLOT_KIND_COS_COMMAND:
    case CIFSlotWithHelp::SLOT_KIND_SKILL_2:
        dwData = pSlot->GetHelpTargetId();
        break;
    case CIFSlotWithHelp::SLOT_KIND_REUSE_ITEM:
        if ( pSlot->GetSourceSlot() >= 0 && pSlot->GetSourceSlot() < GetInventoryWnd()->GetItemListSize() )
            dwData = pSlot->GetSourceSlot();
        break;
    case CIFSlotWithHelp::SLOT_KIND_REUSE_ITEM_2:
        if ( pSlot->GetSourceSlot() >= 0 && pSlot->GetSourceSlot() < kEquipSlotCount )
            dwData = pSlot->GetSourceSlot();
        break;
    case CIFSlotWithHelp::SLOT_KIND_ACTION:
        dwData = ((DWORD)pSlot->GetHelpKind() << 24) | pSlot->GetHelpTargetId();
        break;
    case CIFSlotWithHelp::SLOT_KIND_RENT_ITEM:
        if ( pSlot->GetSourceSlot() >= 0 && pSlot->GetSourceSlot() < 5 )
            dwData = pSlot->GetSourceSlot();
        break;
    default:
        if ( !BSAssertDialog(916, kUnderMenuBarSourceFile, "QuickSlotData Save Error") )
            __debugbreak();
        return;
    }
    if ( !BeginNetRequest(kQuickSlotSaveOpcode, FALSE) )
        return;
    // {1, slot, kind, data}
    CMsgStreamBuffer msg(kQuickSlotSaveOpcode);
    const BYTE byOne = 1;
    msg.WriteBytes(&byOne, 1);
    msg.WriteBytes(&byIndex, 1);
    msg.WriteBytes(&bySubKind, 1);
    msg.WriteBytes(&dwData, 4);
    SendNetMessage(&msg);
}

// 0x60C230
void CNIFUnderMenuBar::UpdateSkillShortcuts(DWORD dwSkillId, char bLevelUp)
{
    SSkillRecord* pSkill = g_GlobalDataManager.GetSkillData(dwSkillId);
    if ( bLevelUp )
    {
        // The slots of the previous level take the new one.
        if ( pSkill->byBasicLevel != 1 )
        {
            CSkillData* pPrevious = g_GlobalDataManager.FindSkillInGroupByLevel(pSkill->dwGroupID,
                                                                               (BYTE)(pSkill->byBasicLevel - 1));
            const DWORD dwPreviousId = pPrevious->GetRecord()->dwID;
            for ( int i = 0; i < QUICKSLOT_COUNT; ++i )
            {
                CIFSlotWithHelp* pSlot = GetSlot(i);
                if ( pSlot->GetSubKind() == CIFSlotWithHelp::SLOT_KIND_SKILL_2 && pSlot->GetHelpTargetId() == dwPreviousId )
                {
                    pSlot->SetHelpTarget(dwSkillId);
                    pSlot->SetPrimaryTextureName(pSkill->strUIIconFile, 0, 0);
                    SendQuickSlotSave((BYTE)i);
                }
            }
        }
    }
    else
    {
        // The skill itself is cleared; another level of its line takes this one.
        for ( int i = 0; i < QUICKSLOT_COUNT; ++i )
        {
            CIFSlotWithHelp* pSlot = GetSlot(i);
            if ( pSlot->GetSubKind() != CIFSlotWithHelp::SLOT_KIND_SKILL_2
              && pSlot->GetSubKind() != CIFSlotWithHelp::SLOT_KIND_SKILL )
                continue;
            const SSkillRecord* pShown = g_GlobalDataManager.GetSkillData(pSlot->GetHelpTargetId());
            if ( pSkill->dwID == pShown->dwID )
            {
                pSlot->ClearSlot();
                SendQuickSlotSave((BYTE)i);
            }
            else if ( pSkill->dwGroupID == pShown->dwGroupID )
            {
                pSlot->SetHelpTarget(dwSkillId);
                pSlot->SetPrimaryTextureName(pSkill->strUIIconFile, 0, 0);
                SendQuickSlotSave((BYTE)i);
            }
        }
    }
    g_pCGInterface->GetUnderMenuBar();   // 0x777F10
}

// 0x60C430
void CNIFUnderMenuBar::RefreshItemShortcuts(int nInventorySlot, DWORD dwRefItemId, char bSearch)
{
    CIFInventory* pInventory = GetInventoryWnd();
    int nFound = -1;
    CSOItem* pFound = NULL;
    if ( !bSearch )
    {
        CSOItem* pItem = pInventory->GetItemAt(nInventorySlot);
        if ( pItem->IsValid() && pItem->GetRefItemId() == dwRefItemId && pItem->IsValid() )
        {
            nFound = nInventorySlot;
            pFound = pItem;
        }
    }
    else
    {
        for ( int nSlot = 0; nSlot < pInventory->GetItemListSize(); ++nSlot )
        {
            CSOItem* pItem = pInventory->GetItemAt(nSlot);
            if ( pItem->IsValid() && pItem->GetRefItemId() == dwRefItemId && pItem->IsValid() )
            {
                nFound = nSlot;
                pFound = pItem;
                break;
            }
        }
    }

    for ( int i = 0; i < QUICKSLOT_COUNT; ++i )
    {
        CIFSlotWithHelp* pSlot = GetSlot(i);
        if ( pSlot->GetSubKind() != CIFSlotWithHelp::SLOT_KIND_REUSE_ITEM || pSlot->GetSourceSlot() != nInventorySlot
          || !pSlot->GetSlotObject() )
            continue;
        if ( nFound == -1 )
        {
            pSlot->ClearSlot();
        }
        else
        {
            pSlot->SetSlotObject(pFound);
            pSlot->SetSourceSlot(nFound);
            pSlot->SetPrimaryTextureName(pFound->GetRefObjData()->strAssocFileIcon, 0, 0);
            pSlot->m_slotItem.SetRefItemId(pFound->GetRefItemId());
            g_pCGInterface->GetUnderMenuBar();   // 0x777F10
        }
        SendQuickSlotSave((BYTE)i);
    }
}

// 0x60C600
void CNIFUnderMenuBar::UpdateActionShortcutIcons(BYTE byEvent)
{
    const SActionIcon* pIcon = NULL;
    for ( size_t n = 0; n < sizeof(kActionIcons) / sizeof(kActionIcons[0]); ++n )
    {
        if ( kActionIcons[n].byEvent == byEvent )
            pIcon = &kActionIcons[n];
    }
    if ( !pIcon )
        return;
    for ( int i = 0; i < QUICKSLOT_COUNT; ++i )
    {
        CIFSlotWithHelp* pSlot = GetSlot(i);
        if ( pSlot->GetSubKind() == CIFSlotWithHelp::SLOT_KIND_ACTION && pSlot->GetHelpTargetId() == pIcon->dwActionId
          && pSlot->m_currentPrimaryTexture )
        {
            pSlot->SetPrimaryTextureName(LString(pIcon->pszIcon), 0, 0);
            pSlot->SetTooltipText(g_TextStringManager.GetText(pIcon->pszTextKey));
            pSlot->RefreshQuantityState();
        }
    }
}

// 0x60CAB0
void CNIFUnderMenuBar::RefreshShortcutTooltips()
{
    for ( int i = 0; i < QUICKSLOT_COUNT; ++i )
    {
        CIFSlotWithHelp* pSlot = GetSlot(i);
        if ( pSlot->GetSlotObject() && pSlot->GetSlotObject()->m_bHasReinforceParam )
            pSlot->RefreshQuantityState();
        if ( pSlot->GetSubKind() == CIFSlotWithHelp::SLOT_KIND_ACTION )
        {
            LWString strTooltip;
            strTooltip = *g_pCGInterface->GetMainPopup()->GetActionWnd()->GetActionTooltip(pSlot->GetHelpTargetId());
            pSlot->SetTooltipText(&strTooltip);
        }
    }
}

// 0x60CC00
void CNIFUnderMenuBar::UpdateModeTooltip(int nMode)
{
    LWString strTooltip(L"");
    if ( nMode == 0 )
        strTooltip = *g_TextStringManager.GetText(L"UIIT_MSG_VIETNAM_MRSYSTEM_TOOLTIP_100");
    else if ( nMode == 1 )
        strTooltip = *g_TextStringManager.GetText(L"UIIT_MSG_VIETNAM_MRSYSTEM_TOOLTIP_50");
    else if ( nMode == 2 )
        strTooltip = *g_TextStringManager.GetText(L"UIIT_MSG_VIETNAM_MRSYSTEM_TOOLTIP_0");
    static_cast<CNIFWnd*>(FindChildById(CONTROL_MODE_ICON))->SetTooltipText(&strTooltip);
    static_cast<CNIFWnd*>(FindChildById(CONTROL_MODE_ICON))->AddStyle(CNIFWnd::STYLE_TOOLTIP);
}

// 0x60CD10
void CNIFUnderMenuBar::OnMenuButtonClick()
{
    switch ( CGWnd::GetMessageSenderControlId() )
    {
    case CONTROL_TOGGLE_CHARACTER:  g_pCGInterface->ToggleQuestPanel();     break;   // 0x79ACE0
    case CONTROL_TOGGLE_INVENTORY:  g_pCGInterface->ToggleInventoryPanel(); break;
    case CONTROL_TOGGLE_SKILL:      g_pCGInterface->ToggleSkillPanel();     break;
    case CONTROL_TOGGLE_MALL:
        // The item mall asks first (message box 30) unless its window is open.
        if ( !g_pCGInterface->GetNewItemMallWnd()
          && !g_pCGInterface->GetMessageBoxManager()->HasMessageBox(30) )
            g_pCGInterface->GetMessageBoxManager()->CreateMessageBox(g_pCGInterface, 30, 0, g_dwLocalPlayerGID,
                                                                     LWString(L""));
        break;
    case 83:  g_pCGInterface->ToggleWindow72();              break;
    case 93:  g_pCGInterface->TogglePartyMatchWnd(1);        break;
    case 96:  static_cast<CNIFGuildWnd*>(g_NInterfaceResource.GetInterface(176))->ToggleGuildWindow();     break;
    case 99:  g_pCGInterface->ToggleWindow77();              break;
    case 102: g_pCGInterface->ToggleMentorMatchWnd(1);       break;
    case 104:
    {
        CNIFWnd* pWnd = g_NInterfaceResource.GetInterface(kInterfaceModeWnd);
        pWnd->SetVisible(1);
        g_NInterfaceResource.GetInterface(kInterfaceModeWnd)->RequestTailReorder();
        break;
    }
    case 105: g_pCGInterface->ToggleWindow74();              break;
    case 108: static_cast<CNIFGuildWnd*>(g_NInterfaceResource.GetInterface(176))->ToggleCommunityWindow(); break;
    case 111: g_pCGInterface->ToggleQuestListWindow();       break;
    case 114: g_pCGInterface->ToggleEnchantWnd(1);           break;
    case 117: g_pCGInterface->OnHotkeyCommand(100, kHotkeyCommandMenu); break;
    case 120: g_pCGInterface->ToggleStallNetworkWnd(1);      break;
    case 123: g_pCGInterface->ToggleAutoPotionWnd(1);        break;
    case 126:
        g_pCGInterface->FindWindow98()->SetVisible(1);
        g_pCGInterface->FindWindow98()->RequestTailReorder();
        break;
    }
    m_pMenu->SetVisible(0);
}

// 0x60D5F0
void CNIFUnderMenuBar::UpdateHotkeyLabels()
{
    DWORD adwKey[CLIENT_HOTKEY_COUNT];
    memcpy(adwKey, g_pCGInterface->GetPrimaryKeyBindings(), sizeof(adwKey));
    wchar_t szText[128];

    struct SButtonCaption { int nButton; const wchar_t* pszFormatKey; int nHotkey; };
    static const SButtonCaption kCaptions[] =
    {
        { MENU_PARTY,         L"UIIT_STT_TOGGLE_CONTENTS_MENU_PARTY",        HOTKEY_PARTY },
        { MENU_PARTY_MATCH,   L"UIIT_STT_TOGGLE_CONTENTS_MENU_PARTYMATCH",   HOTKEY_PARTY_MATCH },
        { MENU_GUILD,         L"UIIT_STT_TOGGLE_CONTENTS_MENU_GUILD",        HOTKEY_COMMUNITY },
        { MENU_TRAINING_CAMP, L"UIIT_STT_TOGGLE_CONTENTS_MENU_TRAININGCAMP", HOTKEY_TRAINING_CAMP },
        { MENU_ACTION,        L"UIIT_STT_TOGGLE_CONTENTS_MENU_ACTION",       HOTKEY_ACTION },
        { MENU_COMMUNITY,     L"UIIT_STT_TOGGLE_CONTENTS_MENU_COMMUNITY",    HOTKEY_COMMUNITY },
        { MENU_QUEST,         L"UIIT_STT_TOGGLE_CONTENTS_MENU_QUEST",        HOTKEY_QUEST },
        { MENU_ENCHANT,       L"UIIT_STT_TOGGLE_CONTENTS_MENU_ENCHANT",      HOTKEY_ALCHEMY },
        { MENU_AUTO_POTION,   L"UIIT_STT_TOGGLE_CONTENTS_MENU_AUTOPOTION",   HOTKEY_MACRO_POTION },
    };
    for ( size_t i = 0; i < sizeof(kCaptions) / sizeof(kCaptions[0]); ++i )
    {
        FormatHotkeyCaption(szText, 128, kCaptions[i].pszFormatKey, adwKey[kCaptions[i].nHotkey]);
        m_apMenuButton[kCaptions[i].nButton]->SetText(szText);
    }

    // The toggle buttons' tooltips.
    struct SToggleTooltip { int nControl; const wchar_t* pszFormatKey; int nHotkey; };
    static const SToggleTooltip kTooltips[] =
    {
        { CONTROL_TOGGLE_CHARACTER, L"UIIT_STT_TOGGLE_CONTENTS_MENU_CHARACTER", HOTKEY_CHARACTER },
        { CONTROL_TOGGLE_INVENTORY, L"UIIT_STT_TOGGLE_CONTENTS_MENU_INVENTORY", HOTKEY_INVENTORY },
        { CONTROL_TOGGLE_SKILL,     L"UIIT_STT_TOGGLE_CONTENTS_MENU_SKILL",     HOTKEY_SKILL },
    };
    for ( size_t i = 0; i < sizeof(kTooltips) / sizeof(kTooltips[0]); ++i )
    {
        FormatHotkeyCaption(szText, 128, kTooltips[i].pszFormatKey, adwKey[kTooltips[i].nHotkey]);
        const LWString strTooltip(szText);
        static_cast<CNIFWnd*>(FindChildById(kTooltips[i].nControl))->SetTooltipText(&strTooltip);
    }
}

// 0x60E540
void CNIFUnderMenuBar::RemapShortcutReferences(BYTE byOldKind, BYTE byOldSlot, BYTE byNewKind, BYTE byNewSlot,
                                               char bUseNewSlot)
{
    CGWnd* pEquipment = GetEquipmentWnd();
    const BYTE byNewSlotArg = byNewSlot;
    // An avatar slot (kind 78) is looked up by its equipped slot.
    if ( byOldKind == CIFSlotWithHelp::SLOT_KIND_RENT_ITEM )
    {
        CIFSlotWithHelp* pEquipped = static_cast<CIFEquipment*>(pEquipment)->FindMatchingEquippedSlot(byOldSlot);
        if ( pEquipped )
            byOldSlot = (BYTE)pEquipped->GetSourceIndex();
    }

    // The slots on the new place, remembered before the old ones move there.
    LDeque<BYTE>::Type dqOnNewPlace;
    for ( int i = 0; i < QUICKSLOT_COUNT; ++i )
    {
        CIFSlotWithHelp* pSlot = GetSlot(i);
        if ( (BYTE)pSlot->GetSubKind() != byNewKind )
            continue;
        if ( byNewKind == CIFSlotWithHelp::SLOT_KIND_RENT_ITEM )
        {
            CIFSlotWithHelp* pEquipped = static_cast<CIFEquipment*>(pEquipment)->FindMatchingEquippedSlot(byNewSlotArg);
            if ( pEquipped )
                byNewSlot = (BYTE)pEquipped->GetSourceIndex();
        }
        if ( (BYTE)pSlot->GetSourceSlot() == byNewSlot )
            dqOnNewPlace.push_back((BYTE)i);
    }
    if ( byNewKind == CIFSlotWithHelp::SLOT_KIND_RENT_ITEM )
        byNewSlot = byNewSlotArg;

    // The slots on the old place move to the new one (or are cleared).
    for ( int i = 0; i < QUICKSLOT_COUNT; ++i )
    {
        CIFSlotWithHelp* pSlot = GetSlot(i);
        if ( (BYTE)pSlot->GetSubKind() != byOldKind || (BYTE)pSlot->GetSourceSlot() != byOldSlot )
            continue;
        if ( byNewKind )
        {
            pSlot->SetSubKind(byNewKind);
            pSlot->SetSourceSlot(byNewSlot);
            CIFSlotWithHelp* pSource;
            switch ( byNewKind )
            {
            case CIFSlotWithHelp::SLOT_KIND_REUSE_ITEM:
                pSource = GetInventoryWnd()->GetSlotWnd(byNewSlot);
                break;
            case CIFSlotWithHelp::SLOT_KIND_REUSE_ITEM_2:
                pSource = static_cast<CIFEquipment*>(GetEquipmentWnd())->GetEquipSlotWnd(byNewSlot);
                break;
            case CIFSlotWithHelp::SLOT_KIND_RENT_ITEM:
                pSource = static_cast<CIFEquipment*>(GetEquipmentWnd())->FindMatchingEquippedSlot(byNewSlot);
                break;
            default:
                continue;   // (not saved)
            }
            pSlot->CopyFromSlot(pSource);
        }
        else
        {
            pSlot->ClearSlot();
        }
        SendQuickSlotSave((BYTE)i);
    }

    // The slots that were on the new place take the old one.
    while ( !dqOnNewPlace.empty() )
    {
        const BYTE byIndex = dqOnNewPlace.front();
        dqOnNewPlace.pop_front();
        CIFSlotWithHelp* pSlot = GetSlot(byIndex);
        pSlot->SetSubKind(byOldKind);
        pSlot->SetSourceSlot(byOldSlot);
        const BYTE bySourceSlot = bUseNewSlot ? byNewSlot : byOldSlot;
        switch ( byOldKind )
        {
        case CIFSlotWithHelp::SLOT_KIND_REUSE_ITEM:
            pSlot->CopyFromSlot(GetInventoryWnd()->GetSlotWnd(bySourceSlot));
            SendQuickSlotSave(byIndex);
            break;
        case CIFSlotWithHelp::SLOT_KIND_REUSE_ITEM_2:
            pSlot->CopyFromSlot(static_cast<CIFEquipment*>(GetEquipmentWnd())->GetEquipSlotWnd(bySourceSlot));
            SendQuickSlotSave(byIndex);
            break;
        case CIFSlotWithHelp::SLOT_KIND_RENT_ITEM:
            pSlot->CopyFromSlot(static_cast<CIFEquipment*>(GetEquipmentWnd())->FindMatchingEquippedSlot(bySourceSlot));
            SendQuickSlotSave(byIndex);
            break;
        }
    }
}
