#include "CIFSystemMessage.h"
#include "CIFChatOptionBoard.h"
#include "CIFTextBox.h"
#include "CIFVerticalScroll.h"
#include "CGame.h"                              // g_Game (the game options), GetCurrentDisplayConfig
#include "SDisplayConfig.h"
#include "SGameOptions.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "CGInterface.h"                        // g_pCGInterface (notifications, channel lines, message box)
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "Data/SObjectDefinition.h"             // byCountry
#include "CGlobalDataManager.h"                 // g_GlobalDataManager (fortress war)
#include <algorithm>                            // std::lower_bound
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC268 (registered at 0xD71E20): "CIFSystemMessage", sizeof 0x38C, base CIFWnd.
SGWndRuntimeClass g_CIFSystemMessageRuntimeClass("CIFSystemMessage", CIFSystemMessage::CreateObject,
                                                 CIFSystemMessage::DestroyObject, &g_CIFWndRuntimeClass,
                                                 sizeof(CIFSystemMessage), 0);

// 0xDBDA78: the CIFSystemMessage message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFSystemMessage, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 15, 15, MSGSIG_V, CIFSystemMessage::OnSizeButton)     // 0x7B89C0
    MSGMAP_ENTRY(0x1, 0x0, 13, 13, MSGSIG_V, CIFSystemMessage::OnFilterButton)   // 0x7B8680
END_MSGMAP()

namespace
{
    const char* const s_szLayout      = "resinfo\\ifsystemmessage.txt";

    const int   kRightMargin          = 357;    // the window's left edge from the screen's right edge
    const int   kTopMargin            = 375;    // its top at the full height, from the screen's bottom
    const int   kBottomMargin         = 90;     // its bottom from the screen's bottom
    const int   kScrollShorter        = 57;     // the bar is shorter than the text by this
    const int   kFrame6Taller         = 25;
    const int   kRowHeight            = 14;
    const int   kScrollTrackLength    = 195;
    const int   kScrollToEnd          = 999;
    const int   kOptionHideControls   = 7;      // SGameOptions::abOption00[7]: the controls start hidden
}

// 0x7B8450
CIFSystemMessage::CIFSystemMessage()   // : CIFWnd() (0x654520)
    : m_bControlsVisible(0)
    , m_nSizeStep(2)
    , m_nVisibleLines(6)
    , m_pFilterButton(NULL)
    , m_pSizeButton(NULL)
    , m_pFilterBoard(NULL)
    , m_pTextBox(NULL)
    , m_pScroll(NULL)
{
    m_bConsumeMouse = 0;
}

// 0x7B84C0 (scalar deleting 0x7B8780)
CIFSystemMessage::~CIFSystemMessage()
{
    // ~CIFWnd (0x653720) - implicit.
}

// 0x7B8710
CIFSystemMessage* CIFSystemMessage::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFSystemMessage));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFSystemMessage();
}

// 0x7B8420
void CIFSystemMessage::DestroyObject(CIFSystemMessage* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFSystemMessage();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7B84B0)
void* CIFSystemMessage::GetClassMetadataAddress()
{
    return &g_CIFSystemMessageRuntimeClass;
}

// slot 1 (0x7B8700): the dword at record+0x0C (0xEEC274).
INT_PTR CIFSystemMessage::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFSystemMessageRuntimeClass.pParent;
}

// slot 3 (0x7B8440)
void* CIFSystemMessage::GetSharedDispatchMetadata()
{
    return &g_CIFSystemMessageMessageMap;
}

// slot 10 (0x7BC150)
char CIFSystemMessage::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pFilterButton = m_resource.FindValueByKey(CONTROL_FILTER_BUTTON, true);
    m_pSizeButton = m_resource.FindValueByKey(CONTROL_SIZE_BUTTON, true);
    m_pFilterBoard = static_cast<CIFChatOptionBoard*>(m_resource.FindValueByKey(CONTROL_FILTER_BOARD, true));
    m_pScroll = static_cast<CIFVerticalScroll*>(m_resource.FindValueByKey(CONTROL_SCROLL, true));
    m_pTextBox = static_cast<CIFTextBox*>(m_resource.FindValueByKey(CONTROL_TEXT_BOX, true));

    // The text box: its owner, 14-pixel rows, 100 lines kept, the lines of the height shown at the
    // bottom, wrapped lines indented, bars the text wide; linked to the bar.
    m_pTextBox->m_dw1EC = (DWORD_PTR)this;
    m_pTextBox->SetRowHeight(kRowHeight);
    m_pTextBox->m_nMaxItems = MAX_LINES;
    m_pTextBox->m_nMaxVisibleRows = LINES_PER_STEP * m_nSizeStep;
    m_pTextBox->m_bBottomAlign = 1;
    m_pTextBox->SetIndentWrappedLines(1);
    m_pTextBox->SetTextWidthRect(1);
    m_pTextBox->OnScrollPos(0);
    m_pTextBox->SetScrollBar(m_pScroll);
    m_pScroll->Initialize(kScrollTrackLength, 0, 0, 1);
    m_pScroll->ScrollBy(kScrollToEnd);

    // The buttons' tooltips.
    LWString strTooltip;
    strTooltip = *g_TextStringManager.GetText(L"UIIT_STT_MESSAGE_FILTERING");
    m_pFilterButton->SetTooltipText(&strTooltip);
    m_pFilterButton->AddStyle(STYLE_TOOLTIP);
    strTooltip = *g_TextStringManager.GetText(L"UIIT_STT_TOGGLE_CHATING_WINDOW_SETING");
    m_pSizeButton->SetTooltipText(&strTooltip);
    m_pSizeButton->AddStyle(STYLE_TOOLTIP);

    Layout();
    SetControlsVisible(g_Game.m_gameOptions.abOption00[kOptionHideControls] == 0);
    return 1;
}

// slot 36 (0x7B86B0)
int CIFSystemMessage::OnMouseWheel(int /*nKeys*/, int nDelta, int /*x*/, int /*y*/)
{
    // The original tests the low word of the delta.
    const short nWheel = (short)nDelta;
    if ( nWheel > 0 )
        m_pScroll->ScrollBackward(0);
    else if ( nWheel < 0 )
        m_pScroll->ScrollBy(0);
    return 1;
}

// 0x7B89C0
void CIFSystemMessage::OnSizeButton()
{
    if ( ++m_nSizeStep > MAX_SIZE_STEP )
        m_nSizeStep = 1;
    Layout();
}

// 0x7B8680
void CIFSystemMessage::OnFilterButton()
{
    m_pFilterBoard->SetVisible(m_pFilterBoard->IsVisible() == 0);
}

// 0x7B84E0
void CIFSystemMessage::SetControlsVisible(BYTE bShow)
{
    m_resource.FindValueByKey(CONTROL_FRAME_5, true)->SetVisible(bShow);
    m_resource.FindValueByKey(CONTROL_FRAME_6, true)->SetVisible(bShow);
    m_resource.FindValueByKey(CONTROL_FRAME_7, true)->SetVisible(bShow);
    m_pFilterButton->SetVisible(bShow);
    m_pSizeButton->SetVisible(bShow);
    if ( m_nSizeStep != 1 )
        m_pScroll->SetVisible(bShow);
    if ( m_pFilterBoard->IsVisible() )
        m_pFilterBoard->SetVisible(bShow);
    m_bControlsVisible = bShow;
}

// 0x7B85A0
bool CIFSystemMessage::HitTest(int x, int y)
{
    if ( HitTestPoint(x, y) )
        return true;
    return m_pFilterBoard->IsVisible() && m_pFilterBoard->HitTestPoint(x, y);
}

// 0x7B85F0
bool CIFSystemMessage::IsMessageTypeEnabled(int nType)
{
    switch ( nType )
    {
    case CHANNEL_ALWAYS_0:
    case CHANNEL_NOTICE:
        return true;
    case 1:
    case 2:
    case 3:
    case 4:
        return m_pFilterBoard->IsFilterChecked(nType - 1) != 0;
    case 5:
    case CHANNEL_ALSO_FILTER_5:
        return m_pFilterBoard->IsFilterChecked(4) != 0;
    default:
        return false;
    }
}

// 0x7B87A0
void CIFSystemMessage::Layout()
{
    const SDisplayConfig* pDisplay = GetCurrentDisplayConfig();
    const int x = pDisplay->nScreenWidth - kRightMargin;
    const int nFullTop = pDisplay->nScreenHeight - kTopMargin;
    const int nBottom = pDisplay->nScreenHeight - kBottomMargin;
    const int y = nFullTop + PIXELS_PER_STEP * (MAX_SIZE_STEP - m_nSizeStep);
    m_nVisibleLines = LINES_PER_STEP * m_nSizeStep;
    MoveTo(x, y);
    SIZE size;
    GetSize(&size);
    SetExtentAlias(size.cx, nBottom - y);

    // The bar: shorter than the text, scrolled to the end; hidden at the 1-step height.
    const int nTextHeight = PIXELS_PER_STEP * m_nSizeStep;
    RECT rc;                                            // {x, y, cx, cy}
    m_pScroll->GetRect(&rc);
    m_pScroll->SetTrackLength((short)(nTextHeight - kScrollShorter));
    m_pScroll->SetExtentAlias(rc.right, nTextHeight - kScrollShorter);
    m_pScroll->ScrollBy(kScrollToEnd);
    if ( m_bControlsVisible )
        m_pScroll->SetVisible(m_nSizeStep != 1);

    // The text box shows the lines of the height.
    m_pTextBox->GetRect(&rc);
    m_pTextBox->SetExtentAlias(rc.right, nTextHeight);
    m_pTextBox->m_nMaxVisibleRows = m_nVisibleLines;

    // The frame pieces: 6 grows with the text, 7 goes under it, the size button to 7's bottom.
    CIFWnd* pFrame6 = m_resource.FindValueByKey(CONTROL_FRAME_6, true);
    CIFWnd* pFrame7 = m_resource.FindValueByKey(CONTROL_FRAME_7, true);
    pFrame6->GetRect(&rc);
    pFrame6->SetExtentAlias(rc.right, nTextHeight + kFrame6Taller);
    pFrame6->GetRect(&rc);
    POINT pt;
    pFrame7->GetPosition(&pt);
    pFrame7->MoveTo(pt.x, rc.top + rc.bottom);
    pFrame7->GetRect(&rc);
    m_pSizeButton->GetPosition(&pt);
    m_pSizeButton->GetSize(&size);
    m_pSizeButton->MoveTo(pt.x, rc.top + rc.bottom - size.cy);
}

// 0x7B89E0
void CIFSystemMessage::AppendFilteredMessage(int nAlpha, DWORD dwColor, const wchar_t* pszText, int nType,
                                             int nMaskValue)
{
    if ( !*pszText || nAlpha != FULL_ALPHA )
        return;
    if ( nType >= 1 && nType <= 5 && !m_pFilterBoard->IsFilterChecked(nType - 1) )
        return;
    const LWString strText(pszText);
    if ( m_pTextBox )
        m_pTextBox->AddTextW(strText, 0, dwColor, dwColor, dwColor, 0, nMaskValue);
}

// --- the (type, text id) dispatch 0x7B8B40 ---

namespace
{
    // The text table index of a few pairs that pick or format their text at run time.
    const wchar_t* const s_szInventoryFull          = L"UIIT_MSG_STRGERR_INVENTORY_FULL";
    const wchar_t* const s_szCantMixArmor           = L"UIIT_MSG_STRGERR_CANT_MIX_EXCLUSIVE_ARMOR_TYPE";
    const wchar_t* const s_szCantMixArmorEU         = L"UIIT_MSG_STRGERR_EU_CANT_MIX_EXCLUSIVE_ARMOR_TYPE";
    const wchar_t* const s_szRunOutAmmo             = L"UIIT_SKILL_USE_FAIL_RUNOUT_AMMO";
    const wchar_t* const s_szRunOutAmmoEU           = L"UIIT_SKILL_USE_FAIL_RUNOUT_AMMO_VOLT";
    const wchar_t* const s_szPkProhibited           = L"UIIT_MSG_SKILL_USE_FAIL_PK_PROHIBITED_IN_THIS_SERVER";
    const wchar_t* const s_szYourLevelTooLowToPk    = L"UIIT_MSG_SKILL_USE_FAIL_YOUR_LEVEL_TOO_LOW_TO_PK";
    const wchar_t* const s_szTargetLevelTooLowToPk  = L"UIIT_MSG_SKILL_USE_FAIL_TARGET_LEVEL_TOO_LOW_TO_PK";
    const wchar_t* const s_szCantAttackFortress     = L"UIIT_MSG_SKILL_USE_FAIL_CANT_ATTACK_FORTRESS";
    const wchar_t* const s_szCantAttackTemporarily  = L"UIIT_MSG_SKILL_USE_FAIL_CANT_ATTACK_TEMPORARILY";
    const wchar_t* const s_szWareNetworkFail        = L"UIIT_MSG_WARENETWORK_ERROR_FAIL";
    const wchar_t* const s_szTooFarFromTradeCart    = L"UIIT_MSG_COSERR_TOO_FAR_FROM_TRADECART";
    const wchar_t* const s_szGuildWarSuggestion1    = L"UIIT_MSG_GUILDWAR_SUGGESTIONS_01";
    const wchar_t* const s_szGuildWarSuggestion2    = L"UIIT_MSG_GUILDWAR_SUGGESTIONS_02";
    const wchar_t* const s_szEventGuideTitle        = L"UIIT_STT_EVENTGUIDE";
    const wchar_t* const s_szGuildWarCompensation   = L"UIIT_MSG_GUILDWARERR_LIMIT_COMPENSATION";

    const int     kTradeCartRange           = 100;          // the distance in UIIT_MSG_COSERR_TOO_FAR_FROM_TRADECART
    const __int64 kGuildWarCompensationMax  = 500000000;    // the gold in UIIT_MSG_GUILDWARERR_LIMIT_COMPENSATION
    const int     kGoldGroupDigits          = 3;
    const int     kTextBufferLength         = 256;

    // The local character's race (SObjectDefinition::byCountry): 0 Chinese, 1 European.
    enum
    {
        COUNTRY_CHINA   = 0,
        COUNTRY_EUROPE  = 1,
    };

    // The key of the local character's race: pszChina / pszEurope; the empty text for any other race
    // (the original leaves its key string empty then).
    const wchar_t* SelectCountryKey(const wchar_t* pszChina, const wchar_t* pszEurope)
    {
        const BYTE byCountry = g_pLocalPlayer->GetEffectiveReferenceData()->byCountry;
        if ( byCountry == COUNTRY_CHINA )
            return pszChina;
        if ( byCountry == COUNTRY_EUROPE )
            return pszEurope;
        return L"";
    }

    // Orders the table entries and (type, text id) pairs by MAKELONG(text id, type).
    struct STextEntryLess
    {
        static DWORD Pair(const CIFSystemMessage::STextEntry& entry) { return MAKELONG(entry.wTextId, entry.byType); }
        bool operator()(const CIFSystemMessage::STextEntry& entry, DWORD dwPair) const { return Pair(entry) < dwPair; }
        bool operator()(DWORD dwPair, const CIFSystemMessage::STextEntry& entry) const { return dwPair < Pair(entry); }
        bool operator()(const CIFSystemMessage::STextEntry& lhs, const CIFSystemMessage::STextEntry& rhs) const
        {
            return Pair(lhs) < Pair(rhs);
        }
    };
}

#include "TextUtil.h"   // FormatInt / FormatInt64Grouped / WStringLessNoCase

// 0x7B8B40
void CIFSystemMessage::DispatchSystemMessage(char cType, WORD wTextId, DWORD dwColor, int nType, int nMaskValue)
{
    // The pairs that pick their key at run time or show more than one text.
    switch ( cType )
    {
    case 1:
        if ( wTextId == 0x1807 )
        {
            // The notification only while the item mall window exists.
            const BYTE byActions = g_pCGInterface->GetNewItemMallWnd() ? (TEXT_NOTIFY | TEXT_CHANNEL_5)
                                                                       : TEXT_CHANNEL_5;
            ShowText(byActions, s_szInventoryFull, dwColor, nType, nMaskValue);
            return;
        }
        if ( wTextId == 0x1832 )
        {
            ShowText(TEXT_NOTIFY | TEXT_CHANNEL_5, SelectCountryKey(s_szCantMixArmor, s_szCantMixArmorEU),
                     dwColor, nType, nMaskValue);
            return;
        }
        break;

    case 4:
        if ( wTextId == 0x300E )
        {
            ShowText(TEXT_NOTIFY, SelectCountryKey(s_szRunOutAmmo, s_szRunOutAmmoEU), dwColor, nType, nMaskValue);
            return;
        }
        if ( wTextId == 0x3016 || wTextId == 0x3017 )
        {
            // A server that prohibits PK says so instead of the level reason.
            const wchar_t* pszKey = s_szPkProhibited;
            if ( !g_Game.m_settings.bTaggedServerLogin )
                pszKey = ( wTextId == 0x3016 ) ? s_szYourLevelTooLowToPk : s_szTargetLevelTooLowToPk;
            ShowText(TEXT_WINDOW, pszKey, dwColor, nType, nMaskValue);
            return;
        }
        if ( wTextId == 0x3020 )
        {
            const BYTE byFortress = g_pLocalPlayer->QuerySiegeFortress();
            const wchar_t* pszKey = g_GlobalDataManager.IsFortressWarActive(byFortress)
                                  ? s_szCantAttackFortress : s_szCantAttackTemporarily;
            ShowText(TEXT_NOTIFY | TEXT_WINDOW, pszKey, dwColor, nType, nMaskValue);
            return;
        }
        break;

    case 10:
        if ( wTextId >= 0x3C41 && wTextId <= 0x3C43 )
        {
            // An empty channel-1 line first (AppendFilteredMessage drops it), then the text.
            g_pCGInterface->ShowSystemMessageByType(1, g_TextStringManager.GetText(L"")->c_str());
            ShowText(TEXT_WINDOW, s_szWareNetworkFail, dwColor, nType, nMaskValue);
            return;
        }
        break;

    case 12:
        if ( wTextId == 0x4408 )
        {
            wchar_t szText[kTextBufferLength];
            swprintf_s(szText, kTextBufferLength, g_TextStringManager.GetText(s_szTooFarFromTradeCart)->c_str(),
                       kTradeCartRange);
            // The formatted text itself (the original looks it up as a text key and gets the empty
            // text, so only the channel-0 line shows).
            const LWString strText(szText);
            g_pCGInterface->ShowNotificationIfNonEmpty(&strText);
            g_pCGInterface->ShowSystemMessageByType(0, szText);
            return;
        }
        break;

    case 16:
        if ( wTextId == 0x4C43 )
        {
            // The guild war suggestion as a message box.
            wchar_t szText[kTextBufferLength];
            swprintf_s(szText, kTextBufferLength, L"%s\n%s",                                      // 0xD93900
                       g_TextStringManager.GetText(s_szGuildWarSuggestion1)->c_str(),
                       g_TextStringManager.GetText(s_szGuildWarSuggestion2)->c_str());
            g_pCGInterface->CreateSimpleMsgBox(g_pCGInterface, LWString(szText), LWString(s_szEventGuideTitle), 0, NULL);
            return;
        }
        if ( wTextId == 0x4C5E )
        {
            LWString strAmount;
            FormatInt64Grouped(&strAmount, kGuildWarCompensationMax, kGoldGroupDigits, NULL);
            wchar_t szText[kTextBufferLength];
            swprintf_s(szText, kTextBufferLength, g_TextStringManager.GetText(s_szGuildWarCompensation)->c_str(),
                       strAmount.c_str());
            const LWString strText(szText);
            g_pCGInterface->ShowNotificationIfNonEmpty(&strText);
            g_pCGInterface->ShowSystemMessageByType(0, strText.c_str());
            return;
        }
        break;
    }

    if ( const STextEntry* pEntry = FindText(static_cast<BYTE>(cType), wTextId) )
        ShowText(pEntry->byActions, pEntry->pszKey, dwColor, nType, nMaskValue);
    else if ( !IsSilentType(cType) )
        ShowText(TEXT_WINDOW, L"", dwColor, nType, nMaskValue);
}

// (part of 0x7B8B40)
void CIFSystemMessage::ShowText(BYTE byActions, const wchar_t* pszKey, DWORD dwColor, int nType, int nMaskValue)
{
    const LWString* pText = g_TextStringManager.GetText(pszKey);
    if ( byActions & TEXT_NOTIFY )
        g_pCGInterface->ShowNotificationIfNonEmpty(pText);
    if ( byActions & TEXT_WINDOW )
        AppendFilteredMessage(FULL_ALPHA, dwColor, pText->c_str(), nType, nMaskValue);
    if ( byActions & TEXT_CHANNEL_4 )
        g_pCGInterface->ShowSystemMessageByType(4, pText->c_str());
    if ( byActions & TEXT_CHANNEL_5 )
        g_pCGInterface->ShowSystemMessageByType(5, pText->c_str());
}

// (part of 0x7B8B40)
const CIFSystemMessage::STextEntry* CIFSystemMessage::FindText(BYTE byType, WORD wTextId)
{
    const DWORD dwPair = MAKELONG(wTextId, byType);
    const STextEntry* pEnd = s_aTexts + s_nTexts;
    const STextEntry* pEntry = std::lower_bound(s_aTexts, pEnd, dwPair, STextEntryLess());
    if ( pEntry == pEnd || pEntry->byType != byType || pEntry->wTextId != wTextId )
        return NULL;
    return pEntry;
}

// (part of 0x7B8B40)
bool CIFSystemMessage::IsSilentType(char cType)
{
    switch ( cType )
    {
    case 1: case 2: case 4: case 5: case 7: case 8:
    case 10: case 11: case 12: case 13: case 14:
    case 16: case 17: case 18: case 19: case 20: case 21: case 22:
    case 24:
        return true;
    }
    return false;
}

// The original's switch as (type, text id, actions, key), sorted by type then text id.
const CIFSystemMessage::STextEntry CIFSystemMessage::s_aTexts[] =
{
    // type 0
    {  0, 0x0003, TEXT_WINDOW,                  L"UIIT_STT_ERR_COMMON_INVALID_TARGET" },
    {  0, 0x0004, TEXT_WINDOW,                  L"UIIT_STT_ERR_COMMON_TOO_FAR" },
    {  0, 0x0005, TEXT_WINDOW,                  L"UIIT_STT_ERR_COMMON_INVALID_OPERATION" },

    // type 1
    {  1, 0x0003, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_INVALID_TARGET" },
    {  1, 0x180B, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_STRGERR_CANT_BE_STORED" },
    {  1, 0x180E, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_EQUIPITEM" },
    {  1, 0x180F, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_STRGERR_NOT_ENOUGH_GOLD" },
    {  1, 0x1810, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_STRGERR_HIGHER_LEVEL_REQUIRED" },
    {  1, 0x1812, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_STRGERR_LOCKED_BY_OTHER_ONE" },
    {  1, 0x1814, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_ENABLEINPUT_FEWERTHAN_REMAIN" },
    {  1, 0x1815, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_ENABLEINPUT_FEWERTHAN_REMAIN" },
    {  1, 0x1816, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_STRGERR_GENDER_MISMATCH" },
    {  1, 0x1818, TEXT_CHANNEL_5,               L"UIIT_MSG_COLLECTION_WINDOW_RECORD_ERR" },
    {  1, 0x1819, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_CAN_NOT_BE_MERGED" },
    {  1, 0x181A, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_TARGET_ITEM_STOCK_FULL" },
    {  1, 0x181E, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_BUSY" },
    {  1, 0x181F, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_STRGERR_CANNOT_DEAL_NORMALCY" },
    {  1, 0x1820, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_STRGERR_CANNOT_DEAL_NORMALCY" },
    {  1, 0x1821, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_STRGERR_TRADE_BAY_FULL" },
    {  1, 0x1822, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_STRGERR_INVENTORY_FULL_DEAL_CANCEL" },
    {  1, 0x1823, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_DEAL_FAIL_NON_ITEM" },
    {  1, 0x1826, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_TIMEOUT" },
    {  1, 0x1827, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_CANNOT_FIND_TARGET" },
    {  1, 0x1828, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_TRADING_DENIED" },
    {  1, 0x1829, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_SPECIFY_POSITIVE_NUMBER_ONLY" },
    {  1, 0x182B, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_EXCHANGE_CANCEL" },
    {  1, 0x182C, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_TRADING_CANCELED_BY_USER" },
    {  1, 0x182F, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_STRGERR_COUNTRY_MISMATCH" },
    {  1, 0x1830, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_STRGERR_HIGHER_STRENGTH_REQUIRED" },
    {  1, 0x1831, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_STRGERR_HIGHER_INTELLECT_REQUIRED" },
    {  1, 0x1834, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_STORAGE_OPERATION_BLOCKED" },
    {  1, 0x1835, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_STRGERR_CANT_USEITEM_WHILE_INTERACT" },
    {  1, 0x1836, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_NOT_ENOUGH_OPPONENT_INV_SPACE" },
    {  1, 0x1837, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_STRGERR_CANT_EQUIP_RAZED_ITEM" },
    {  1, 0x1838, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_STRGERR_CANNOT_BE_DROPPED" },
    {  1, 0x1839, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_STRGERR_CANNOT_BE_PICKED" },
    {  1, 0x183A, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_STRGERR_CANNOT_BE_TRADED" },
    {  1, 0x183B, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_STRGERR_CANNOT_DEAL_AT_SHOP" },
    {  1, 0x183C, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_STT_RENT_EQ_ITEM_USED_ERORR" },
    {  1, 0x183D, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_STT_RENT_EXP_ITEM_USED_ERORR" },
    {  1, 0x183E, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_STRGERR_CANNOT_BE_USED" },
    {  1, 0x183F, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_STRGERR_CANT_SELL_EQUIPED_ITEM" },
    {  1, 0x1843, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_STRGERR_INVALID_TARGET_STORAGE" },
    {  1, 0x1845, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_DEALER_DONT_TREAT_THIS_ITEM" },
    {  1, 0x1846, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_STRGERR_CANT_SWAP_JOBITEM" },
    {  1, 0x1847, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_STRGERR_WAIT_FOR_JOBCHANGE_COMPLETE" },
    {  1, 0x1848, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_STRGERR_CANT_DETACH_JOBITEM_IN_BATTLESTATE" },
    {  1, 0x1849, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_STRGERR_YOU_CANT_ACTIVATE_CART" },
    {  1, 0x184A, TEXT_CHANNEL_5,               L"UIIT_MSG_NOT_ENOUGH_COIN" },
    {  1, 0x184D, TEXT_CHANNEL_5,               L"UIIT_MGS_ARENA_NOT_ENOUGH_COIN" },
    {  1, 0x184E, TEXT_CHANNEL_5,               L"UIIT_MSG_SPECIALTY_ERR_NOTTRADE" },
    {  1, 0x184F, TEXT_CHANNEL_5,               L"UIIT_MSG_PARTYMATCH_RECORD_ERROR_PARTYLEADER" },
    {  1, 0x1850, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_YOU_CANT_DEAL_SPECIALTY" },
    {  1, 0x1851, TEXT_CHANNEL_5,               L"UIIT_MGS_ERR_GOD_LEVEL" },
    {  1, 0x185A, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_CANT_HAVE_CART" },
    {  1, 0x185B, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_WAIT_FOR_REUSE_DELAY" },
    {  1, 0x185C, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_CANT_SUMMON_MULTIPLE_COSOBJ" },
    {  1, 0x185D, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_STRGERR_PREV_TELESCROLL_ALREADY_WORKING" },
    {  1, 0x185E, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_CANT_TELEPORT_WITH_CART" },
    {  1, 0x185F, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_STRGERR_REQUESTED_JOB_BLOCKED_BY_QUEST" },
    {  1, 0x1860, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_ONLY_TRADER_CAN_BUY_SPECIALTY" },
    {  1, 0x1861, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_STRGERR_DONT_HAVE_ANY_TRADECART_TO_PICK_SPECIALTY" },
    {  1, 0x1862, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_YOUR_CARAVAN_ISNT_OWNER_OF_THIS_SPECIALTY" },
    {  1, 0x1863, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_YOU_ARENT_BUYER_OF_THIS_SPECIALTY" },
    {  1, 0x1865, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_CANT_DEAL_SPECIALTY_SINCE_TOO_FAR_FROM_CART" },
    {  1, 0x1866, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_ALL_JOB_ACTIVATION_PROHIBITED" },
    {  1, 0x1867, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_CAN_ACTIVATE_ROBBER_ONLY" },
    {  1, 0x1868, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_DEALER_DONT_TREAT_STOLEN_ITEM" },
    {  1, 0x186A, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_ONLY_ROBBER_CAN_USE_THIS_ITEM" },
    {  1, 0x186B, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_CANT_OPERATE_REQUESTED_JOB_DURING_LOGOUT" },
    {  1, 0x186C, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_STRGERR_HIGHER_LEVEL_REQUIRED_TO_USE_THISITEM" },
    {  1, 0x186D, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_CANT_DROP_EQUIPED_ITEM_DIRECTLY" },
    {  1, 0x186E, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_CANT_PICK_ITEM_WHILE_TELEPORT_WORK" },
    {  1, 0x186F, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_ROBBER_CANT_PICK_HIS_ITEM" },
    {  1, 0x1870, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_STRGERR_WAIT_FOR_JOBITEM_DETACH_COMPLETE" },
    {  1, 0x1871, TEXT_NOTIFY,                  L"UIIT_MSG_CANNOT_BE_USED_ITEM_CART" },
    {  1, 0x1872, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_STRGERR_POSSESSION_LIMIT_EXCEEDED" },
    {  1, 0x1873, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_TO_USE_ITEM_TARGET_MUSTBE_SELECTED" },
    {  1, 0x1874, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_CANNOT_BE_PICKED_AT_QUEST_ACHIEVE_CONDITION" },
    {  1, 0x1875, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_STRGERR_MURDERER_CANT_USE_PORTAL_SCROLL" },
    {  1, 0x1876, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_STRGERR_MURDERER_CANT_SUMMON_VEHICLE" },
    {  1, 0x1877, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_STRGERR_CANT_DETACH_FREEBATTLEITEM_IN_BATTLESTATE" },
    {  1, 0x1878, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_COS_CAN_NOT_CREATE_BATTLE" },
    {  1, 0x1879, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_COS_CREATE_DUNGEON" },
    {  1, 0x187A, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_COSPETERR_CANT_USEITEM" },
    {  1, 0x1880, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_STRGERR_NOT_ENOUGH_SILK_TO_BUY_ITEM" },
    {  1, 0x1881, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_NOT_ENOUGH_SILK_TO_GIFT" },
    {  1, 0x1882, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_CANT_MUTATE_EQUIPED_ITEM" },
    {  1, 0x1883, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_CANT_MUTATE_SINCE_EQUIP_CLASS_TOO_HIGH" },
    {  1, 0x1884, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_INVALID_TRANSGENDER_TARGET" },
    {  1, 0x1885, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_CANT_FIND_LAST_TELEPOS" },
    {  1, 0x1886, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_CANT_FIND_LAST_DIEDPOS" },
    {  1, 0x1887, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_ONLY_THE_DEAD_CAN_USE_RESURRECT_SCROLL" },
    {  1, 0x1888, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_THERE_IS_NO_ITEM_TO_REPAIR" },
    {  1, 0x1889, TEXT_CHANNEL_5,               L"UIIT_SKILL_USE_FAIL_CHAR_DEAD" },
    {  1, 0x188A, TEXT_CHANNEL_5,               L"UIIT_STT_MAGIC_CUBE_INVENTORY_FULL" },
    {  1, 0x188E, TEXT_CHANNEL_5,               L"UIIT_STT_MAGIC_CUBE_STORE_SELL_ERROR" },
    {  1, 0x1892, TEXT_CHANNEL_5,               L"UIIT_MSG_CHAR_SKIN_ERR_ARMOR" },
    {  1, 0x1893, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_MAX_TRADING_LIMIT_EXCEEDED" },
    {  1, 0x1894, TEXT_CHANNEL_5,               L"UIIT_SKILL_USE_FAIL_OVERLAP" },
    {  1, 0x1895, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_ROBBER_CANT_SUMMON_CART_IN_TOWN" },
    {  1, 0x189D, TEXT_CHANNEL_5,               L"UIIT_MSG_CANT_STRIP_TIME_COS_RECALL" },
    {  1, 0x189E, TEXT_CHANNEL_5,               L"UIIT_MSG_JOBITEM_WEAR_ERR_NOJOB" },
    {  1, 0x189F, TEXT_CHANNEL_5,               L"UIIT_MSG_JOBITEM_WEAR_ERR_NOALIAS" },
    {  1, 0x18A0, TEXT_CHANNEL_5,               L"UIIT_MSG_JOBITEM_WEAR_ERR_PARTY" },
    {  1, 0x18A1, TEXT_CHANNEL_5,               L"UIIT_MSG_JOBITEM_WEAR_ERR_CHAO" },
    {  1, 0x18A2, TEXT_CHANNEL_5,               L"UIIT_MSG_JOBITEM_WEAR_ERR_NOPOSITION" },
    {  1, 0x18A3, TEXT_CHANNEL_5,               L"UIIT_MSG_JOBITEM_WEAR_ERR_WEARLIMIT" },
    {  1, 0x18A4, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_COS_STATE_IS_NOT_SUMMONABLE" },
    {  1, 0x18A5, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_COSPETERR_CANT_PETSUM_HIGHLEVEL" },
    {  1, 0x18A6, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_COSPETERR_CANT_PETRE_DEADPET" },
    {  1, 0x18A7, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_COSPETERR_CANT_PETRE_BATTLE" },
    {  1, 0x18A8, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_COS_CANT_SUMMON_OVER_MAX_COUNT" },
    {  1, 0x18A9, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_COS_CANT_SUMMON_DUPLICATE_PETTYPE" },
    {  1, 0x18AA, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_SILKMALL_SOLDOUT_ITEM" },
    {  1, 0x18AD, TEXT_CHANNEL_5,               L"UIIT_MGS_ERR_FRPVP_DURING_CHANGE" },
    {  1, 0x18AF, TEXT_CHANNEL_5,               L"UIIT_MSG_SPECIALTY_ERR_NOTSELL" },
    {  1, 0x18B0, TEXT_CHANNEL_5,               L"UIIT_MSG_SPECIALTY_ERR_QUEST_NOTCOMPLETE" },
    {  1, 0x18B1, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_COSPETERR_CANT_MOVETO_SUMITEM" },
    {  1, 0x18B2, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_COSPETERR_CANT_MOVETO_CHEST2" },
    {  1, 0x18B3, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_COSPETERR_HGPFULL_NODRINK" },
    {  1, 0x18B6, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_COSPETERR_CANT_TRADE" },
    {  1, 0x18B7, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_COSPETERR_CANT_SELL_ACTIVATED_COSITEM" },
    {  1, 0x18B8, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_CANNOT_BE_USED" },
    {  1, 0x18B9, TEXT_CHANNEL_5,               L"UIIT_MSG_COSPETERR_CANT_SUMMON_FREEBATTLE" },
    {  1, 0x18BB, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_GUILD_ITEM_RIGHT_LIMIT" },
    {  1, 0x18BC, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_GUILD_ITEM_RIGHT_LIMIT" },
    {  1, 0x18BD, TEXT_CHANNEL_5,               L"UIIT_MSG_UNION_NOT_ERROR" },
    {  1, 0x18BE, TEXT_CHANNEL_5,               L"UIIT_MSG_GUILD_SOLDIER_FREEPK_ERROR_SUMMON" },
    {  1, 0x18BF, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_WAIT_FOR_REUSE_DELAY" },
    {  1, 0x18C1, TEXT_CHANNEL_5,               L"UIIT_MSG_GUILD_RECALL_ERROR" },
    {  1, 0x18C2, TEXT_CHANNEL_5,               L"UIIT_MSG_GUILD_RECALL_ERROR" },
    {  1, 0x18C3, TEXT_CHANNEL_5,               L"UIIT_MSG_GUILDWARERR_NOT_WEAR_JOBITEM" },
    {  1, 0x18C4, TEXT_CHANNEL_5,               L"UIIT_MSG_GUILD_STORE_BUY_LIMIT" },
    {  1, 0x18C5, TEXT_CHANNEL_5,               L"UIIT_MSG_GUILD_LACK_GP" },
    {  1, 0x18C6, TEXT_CHANNEL_5,               L"UIIT_MSG_PREMIUM_USE_OVER" },
    {  1, 0x18C7, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_GUILD_RECALL_LIMIT" },
    {  1, 0x18C8, TEXT_CHANNEL_5,               L"UIIT_MSG_GUILD_SOLDIER_FREEPK_ERROR" },
    {  1, 0x18C9, TEXT_CHANNEL_5,               L"UIIT_MSG_GUILD_SOLDIER_SAME_SUMMON_LIMIT" },
    {  1, 0x18CA, TEXT_CHANNEL_5,               L"UIIT_MSG_JOBITEM_WEAR_ERR_RIDE" },
    {  1, 0x18CB, TEXT_CHANNEL_5,               L"UIIT_MSG_GUILD_SOLDIER_NOT_RIGHT" },
    {  1, 0x18CC, TEXT_CHANNEL_5,               L"UIIT_MSG_PREMIUM_NOT_USE" },
    {  1, 0x18CD, TEXT_CHANNEL_5,               L"UIIT_MSG_WARENETWORK_ERROR_TRIANGLE" },
    {  1, 0x18CF, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_MSG_SILKMALL_SOLDOUT_ITEM" },
    {  1, 0x18D1, TEXT_CHANNEL_5,               L"UIIT_MSG_SPECIALTY_ERR_TRADESHOP" },
    {  1, 0x18D2, TEXT_CHANNEL_5,               L"UIIT_MSG_GUILD_SOLDIER_RACE_DIFFERENT" },
    {  1, 0x18D3, TEXT_CHANNEL_5,               L"UIIT_MSG_ERROR_RE_BUY_OBJECT_CANT" },
    {  1, 0x18D4, TEXT_CHANNEL_5,               L"UIIT_MSG_TC_LACK_HONOR_POINT" },
    {  1, 0x18D6, TEXT_CHANNEL_5,               L"UIIT_MSG_FORT_NOT_USE_ITEM" },
    {  1, 0x18D7, TEXT_CHANNEL_5,               L"UIIT_MSG_FORT_NOT_USE_ITEM" },
    {  1, 0x18D8, TEXT_CHANNEL_5,               L"UIIT_MSG_FORT_NOT_USE_ITEM" },
    {  1, 0x18D9, TEXT_CHANNEL_5,               L"UIIT_MSG_FORT_NOT_USE_ITEM" },
    {  1, 0x18DA, TEXT_CHANNEL_5,               L"UIIT_MSG_STRGERR_PARTY_INVENTORY_FULL" },
    {  1, 0x18DB, TEXT_CHANNEL_5,               L"UIIT_MSG_GUILD_STORE_BUY_LIMIT" },
    {  1, 0x18E0, TEXT_CHANNEL_5,               L"UIIT_STT_FORT_ITEMUSE_ERROR_POSITION" },
    {  1, 0x18E1, TEXT_CHANNEL_5,               L"UIIT_STT_FORT_ITEMUSE_ERROR_FORTIN" },
    {  1, 0x18E2, TEXT_CHANNEL_5,               L"UIIT_STT_FORT_ITEMUSE_ERROR_FORTPERIOD" },
    {  1, 0x18E3, TEXT_CHANNEL_5,               L"UIIT_STT_FORT_ITEMUSE_ERROR_ONLY_ATTGUILD" },
    {  1, 0x18E4, TEXT_CHANNEL_5,               L"UIIT_STT_FORT_ITEMUSE_ERROR_ONLY_DEFENGUILD" },
    {  1, 0x18E5, TEXT_CHANNEL_5,               L"UIIT_MSG_FORT_POSITION_GRANT_FAIL_05" },
    {  1, 0x18E6, TEXT_CHANNEL_5,               L"UIIT_MSG_GUILDERR_PERMISSION_DENIED" },
    {  1, 0x18E7, TEXT_CHANNEL_5,               L"UIIT_MSG_GUILDERR_PERMISSION_DENIED" },
    {  1, 0x18E8, TEXT_CHANNEL_5,               L"UIIT_MSG_FORT_STRUCTURE_ACTION_ERROR_NOTBUILD" },
    {  1, 0x18E9, TEXT_CHANNEL_5,               L"UIIT_MSG_FORT_PORTALSTONE_FAIL_02" },
    {  1, 0x18EA, TEXT_CHANNEL_5,               L"UIIT_MSG_FORT_NOT_USE_ITEM" },
    {  1, 0x18EB, TEXT_CHANNEL_5,               L"UIIT_MSG_FORT_ITEMUSE_ERR_NOTPORTAL" },
    {  1, 0x18EC, TEXT_CHANNEL_5,               L"UIIT_SKILL_USE_FAIL_WRONGTARGET" },
    {  1, 0x18ED, TEXT_CHANNEL_5,               L"UIIT_SKILL_USE_FAIL_WRONGTARGET" },
    {  1, 0x18EE, TEXT_CHANNEL_5,               L"UIIT_MSG_FORT_SCROLL_FAIL" },
    {  1, 0x18EF, TEXT_CHANNEL_5,               L"UIIT_MSG_FORT_ITEMUSE_ERR_NUMLIMIT" },
    {  1, 0x18F1, TEXT_CHANNEL_5,               L"UIIT_MSG_FORT_STRUCTURE_ACTION_ERROR_ALREADY_BUILD" },
    {  1, 0x18F2, TEXT_CHANNEL_5,               L"UIIT_MSG_FORT_ETC_ERROR_WRONGACTION_FORTWAR" },
    {  1, 0x18F3, TEXT_CHANNEL_5,               L"UIIT_MSG_FORT_NOT_USE_ITEM" },
    {  1, 0x18F4, TEXT_CHANNEL_5,               L"UIIT_MSG_FORT_NOT_USE_ITEM" },
    {  1, 0x18F5, TEXT_CHANNEL_5,               L"UIIT_MSG_ITEM_USE_REVERSE_PORTAL_RETRUN_TO_INS" },
    {  1, 0x18F7, TEXT_CHANNEL_5,               L"UIIT_MSG_HWANITEM_CANNOT_USE" },
    {  1, 0x18F8, TEXT_CHANNEL_5,               L"UIIT_MSG_NASRUN_EXTENSION_ITEM_USE_AFTER_AWAKE" },
    {  1, 0x18F9, TEXT_CHANNEL_5,               L"UIIT_MSG_NASRUN_NOT_AWAKE_WEAR_ERROR" },
    {  1, 0x18FA, TEXT_NOTIFY | TEXT_CHANNEL_5, L"UIIT_CTL_NASRUN_NOT_TRADE" },
    {  1, 0x18FB, TEXT_CHANNEL_5,               L"UIIT_STT_GOLDTIME_PAUSE_ERROR" },
    {  1, 0x18FC, TEXT_CHANNEL_5,               L"UIIT_MSG_FRIEND_RETURN_SCROLL_RETURN_ME" },
    {  1, 0x18FD, TEXT_CHANNEL_5,               L"UIIT_MSG_INTERACTION_FAIL_OUT_OF_REQUIRED_LEVEL_FOR_TELEPORT" },
    {  1, 0x18FE, TEXT_CHANNEL_5,               L"UIIT_STT_STORAGE_EXPANSION_USE_ERORR" },
    {  1, 0x18FF, TEXT_CHANNEL_5,               L"UIIT_STT_FALSE_NAME_CHANGE" },

    // type 2
    {  2, 0x0002, TEXT_CHANNEL_4,               L"UIIT_MSG_PARTYERR_UNKNOWN_ERROR" },
    {  2, 0x0003, TEXT_CHANNEL_4,               L"UIIT_MSG_PARTYERR_INVALID_TARGET" },
    {  2, 0x0004, TEXT_CHANNEL_4,               L"UIIT_STT_ERR_COMMON_TOO_FAR" },
    {  2, 0x0005, TEXT_CHANNEL_4,               L"UIIT_MSG_PARTYERR_UNKNOWN_OPERATION" },
    {  2, 0x2C06, TEXT_CHANNEL_4,               L"UIIT_MSG_PARTYMATCH_ERROR_BUSY" },
    {  2, 0x2C07, TEXT_NOTIFY | TEXT_CHANNEL_4, L"UIIT_MSG_PARTYERR_OUT_OF_LEVEL" },
    {  2, 0x2C08, TEXT_CHANNEL_4,               L"UIIT_MSG_PARTYERR_ALREADY_FULL" },
    {  2, 0x2C0A, TEXT_CHANNEL_4,               L"UIIT_MSG_PARTYERR_TOO_LOW_CREATOR_LEVEL" },
    {  2, 0x2C0C, TEXT_CHANNEL_4,               L"UIIT_MSG_PARTYERR_CREATE_PARTY_REFUSED" },
    {  2, 0x2C0D, TEXT_CHANNEL_4,               L"UIIT_MSG_PARTYERR_CANT_FIND_PARTY" },
    {  2, 0x2C0E, TEXT_CHANNEL_4,               L"UIIT_MSG_PARTYERR_CANT_FIND_CREATER" },
    {  2, 0x2C0F, TEXT_CHANNEL_4,               L"UIIT_MSG_PARTYERR_INVALID_USER" },
    {  2, 0x2C10, TEXT_CHANNEL_4,               L"UIIT_MSG_PARTYERR_TIMEOUT" },
    {  2, 0x2C11, TEXT_CHANNEL_4,               L"UIIT_MSG_PARTYERR_CREATER_LEFT_PARTY" },
    {  2, 0x2C12, TEXT_CHANNEL_4,               L"UIIT_MSG_PARTYERR_EXISTING_MEMBER" },
    {  2, 0x2C13, TEXT_CHANNEL_4,               L"UIIT_MSG_PARTYERR_MEMBER_FULL_EXP_SHARED_PARTY" },
    {  2, 0x2C14, TEXT_CHANNEL_4,               L"UIIT_MSG_PARTYERR_MEMBER_FULL_NONEEXP_SHARED_PARTY" },
    {  2, 0x2C17, TEXT_CHANNEL_4,               L"UIIT_MSG_PARTYERR_JOIN_PARTY_REFUSED" },
    {  2, 0x2C18, TEXT_CHANNEL_4,               L"UIIT_MSG_PARTYERR_MEMBER_OF_ANOTHER_PARTY" },
    {  2, 0x2C1B, TEXT_CHANNEL_4,               L"UIIT_MSG_PARTYMATCH_RECORD_ERROR_AGAIN" },
    {  2, 0x2C1C, TEXT_CHANNEL_4,               L"UIIT_MSG_PARTYERR_CANT_FIND_PARTY" },
    {  2, 0x2C1D, TEXT_CHANNEL_4,               L"UIIT_MSG_PARTYMATCH_RECORD_ERROR_PARTYLEADER" },
    {  2, 0x2C1E, TEXT_CHANNEL_4,               L"UIIT_MSG_PARTYMATCH_JOIN_ERROR_LEVEL" },
    {  2, 0x2C1F, TEXT_CHANNEL_4,               L"UIIT_MSG_PARTYMATCH_JOIN_ERROR_DUPLE" },
    {  2, 0x2C23, TEXT_CHANNEL_4,               L"UIIT_MSG_PARTY_USER_MISSMATCH" },
    {  2, 0x2C24, TEXT_CHANNEL_4,               L"UIIT_MSG_PARTYMATCH_JOIN_ERROR_DUPLE" },
    {  2, 0x2C25, TEXT_CHANNEL_4,               L"UIIT_MSG_PARTYMATCH_RECORD_ERROR_INVITE" },
    {  2, 0x2C26, TEXT_CHANNEL_4,               L"UIIT_MSG_JOBITEM_WEAR_ERR_PARTYMATCH" },
    {  2, 0x2C28, TEXT_CHANNEL_4,               L"UIIT_MGS_ARENA_ERR_CANT_PARTY_WITH_OPPONENT_IN_BATTLE_ARENA" },
    {  2, 0x2C29, TEXT_CHANNEL_4,               L"UIIT_MGS_ARENA_ERR_FREGIST_PARTY_IN_BATTLE_ARENA" },

    // type 4
    {  4, 0x3003, TEXT_WINDOW,                  L"UIIT_SKILL_USE_FAIL_NOTLEARN" },
    {  4, 0x3004, TEXT_NOTIFY,                  L"UIIT_SKILL_USE_FAIL_NOTENOUGHMP" },
    {  4, 0x3005, TEXT_NONE,                    L"UIIT_SKILL_USE_FAIL_TIMEDELAY_COOL_TIME" },
    {  4, 0x3006, TEXT_WINDOW,                  L"UIIT_SKILL_USE_FAIL_WRONGTARGET" },
    {  4, 0x3007, TEXT_WINDOW,                  L"UIIT_SKILL_USE_FAIL_WRONGDISTANCE" },
    {  4, 0x3008, TEXT_NOTIFY,                  L"UIIT_SKILL_USE_FAIL_NOTENOUGHLEVEL" },
    {  4, 0x300C, TEXT_WINDOW,                  L"UIIT_SKILL_USE_FAIL_OVERLAP" },
    {  4, 0x300D, TEXT_NOTIFY,                  L"UIIT_SKILL_USE_FAIL_WRONGWEAPON" },
    {  4, 0x300F, TEXT_NOTIFY,                  L"UIIT_SKILL_USE_FAIL_BROKEN_WEAPON" },
    {  4, 0x3010, TEXT_NOTIFY,                  L"UIIT_SKILL_USE_FAIL_PATH_INTERRUPTED" },
    {  4, 0x3011, TEXT_WINDOW,                  L"UIIT_SKILL_USE_FAIL_NONESELECTETARGET" },
    {  4, 0x3012, TEXT_NOTIFY,                  L"UIIT_SKILL_USE_FAIL_RESURRECT" },
    {  4, 0x3013, TEXT_NOTIFY,                  L"UIIT_SKILL_USE_FAIL_NOTENOUGHHP" },
    {  4, 0x3014, TEXT_WINDOW,                  L"UIIT_MSG_SKILL_USE_FAIL_DAILY_PKLIMIT_EXCEEDED" },
    {  4, 0x3015, TEXT_WINDOW,                  L"UIIT_MSG_SKILL_USE_FAIL_TOTAL_PKLIMIT_EXCEEDED" },
    {  4, 0x3018, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_SKILL_USE_FAIL_ITS_NOT_A_BATTLE_FIELD" },
    {  4, 0x3019, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_SKILL_USE_FAIL_WAITFOR_JOB_ACTIVATE" },
    {  4, 0x3021, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_SKILL_USE_FAIL_CANT_USESKILL_IN_RIDESTATE" },
    {  4, 0x3022, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_SKILL_USE_FAIL_CANT_ATTACK_PARTY_MEMBER" },
    {  4, 0x3023, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_SKILL_USE_FAIL_CANT_ATTACK_PARTYMEMBERS_COS" },
    {  4, 0x3024, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_SKILL_USE_FAIL_CANT_ATTACK_CARAVAN_LEVEL1" },
    {  4, 0x3025, TEXT_WINDOW,                  L"UIIT_MSG_SKILL_USE_FAIL_PK_PROHIBITED_IN_THIS_SERVER" },
    {  4, 0x3028, TEXT_WINDOW,                  L"UIIT_STT_SKILLUSE_FAIL_CANT_BATTLE_STATE" },
    {  4, 0x3029, TEXT_WINDOW,                  L"UIIT_STT_SKILL_USE_FAIL_OVERLAP_COUNT" },
    {  4, 0x3030, TEXT_WINDOW,                  L"UIIT_STT_EU_BAN_TRANS_SKILL" },
    {  4, 0x3031, TEXT_WINDOW,                  L"UIIT_STT_EU_BAN_HAWN_TRANS" },
    {  4, 0x3032, TEXT_WINDOW,                  L"UIIT_STT_SKILL_USE_FAIL_MUSICAL_RANGE" },
    {  4, 0x3033, TEXT_WINDOW,                  L"UIIT_STT_SKILL_USE_FAIL_MONSTER_CLASS" },
    {  4, 0x3034, TEXT_WINDOW,                  L"UIIT_STT_SKILL_USE_DO_STEALTH" },
    {  4, 0x3035, TEXT_WINDOW,                  L"UIIT_STT_SKILL_USE_FAIL_TARGET_LV" },
    {  4, 0x3036, TEXT_WINDOW,                  L"UIIT_STT_SKILL_USE_FAIL_GROGGY" },
    {  4, 0x3037, TEXT_WINDOW,                  L"UIIT_MSG_QUEST_ERR_CANNOT_MAKE_TRAP" },
    {  4, 0x3038, TEXT_WINDOW,                  L"UIIT_MSG_QUEST_ERR_CANNOT_MAKE_TRAP_EXIST_MONSTER" },
    {  4, 0x3039, TEXT_WINDOW,                  L"UIIT_SKILL_USE_FAIL_DUPLICATE" },
    {  4, 0x303B, TEXT_WINDOW,                  L"UIIT_MSG_FORT_BATTLE_ERR_CANT_ATTACK_GUILD" },
    {  4, 0x303C, TEXT_WINDOW,                  L"UIIT_MSG_FORT_BATTLE_ERR_CANT_ATTACK_ALLYGUILD" },
    {  4, 0x303D, TEXT_WINDOW,                  L"UIIT_MSG_FORT_BATTLE_ERR_CAN_ATTACK_ONLYSIEGEWEAPON" },
    {  4, 0x303E, TEXT_WINDOW,                  L"UIIT_MSG_FORT_BATTLE_ERR_CAN_ATTACK_DEFGUILD" },
    {  4, 0x303F, TEXT_WINDOW,                  L"UIIT_MSG_FORT_BATTLE_ERR_CAN_ATTACK_ATTGUILD" },
    {  4, 0x3040, TEXT_WINDOW,                  L"UIIT_MSG_FORT_STRUCTURE_ACTION_ERROR_NOTDESTROYGUARD" },
    {  4, 0x3041, TEXT_WINDOW,                  L"UIIT_MSG_FORT_BATTLE_ERR_CAN_ONLYPERIODFORT" },
    {  4, 0x3042, TEXT_WINDOW,                  L"UIIT_SKILL_USE_FAIL_WRONGTARGET" },
    {  4, 0x3043, TEXT_WINDOW,                  L"UIIT_MSG_FORT_BATTLE_ERR_CAN_ONLYPERIODFORT" },
    {  4, 0x3044, TEXT_WINDOW,                  L"UIIT_MSG_FORT_STRUCTURE_ACTION_ERROR_06" },
    {  4, 0x3045, TEXT_WINDOW,                  L"UIIT_MSG_FORT_STRUCTURE_ACTION_ERROR_06" },
    {  4, 0x3046, TEXT_WINDOW,                  L"UIIT_MSG_FORT_STRUCTURE_ACTION_ERROR_DELAYTIME" },
    {  4, 0x3047, TEXT_WINDOW,                  L"UIIT_MSG_FORT_STRUCTURE_ACTION_ERROR_06" },
    {  4, 0x3048, TEXT_WINDOW,                  L"UIIT_MGS_ARENA_FLAG_OWNER_CANT_USE_SKILL" },

    // type 5
    {  5, 0x3403, TEXT_WINDOW,                  L"UIIT_STT_SKILL_LEARN_STR_INSUFFICIENCY" },
    {  5, 0x3404, TEXT_WINDOW,                  L"UIIT_STT_SKILL_LEARN_INT_INSUFFICIENCY" },
    {  5, 0x340A, TEXT_WINDOW,                  L"UIIT_STT_SKILL_POINT_INSUFFICIENCY" },

    // type 7
    {  7, 0x3802, TEXT_WINDOW,                  L"UIIT_STT_SKILL_POINT_INSUFFICIENCY_MASTERY" },
    {  7, 0x3804, TEXT_WINDOW,                  L"UIIT_STT_SKILL_LEARN_MASTERY_LIMIT" },
    {  7, 0x3805, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_STT_SKILL_LEARN_MASTERY_TOTAL_LIMIT" },

    // type 8
    {  8, 0x7801, TEXT_WINDOW,                  L"UIIT_MSG_WITHDRAW_SKILL_FAIL_NOT_LEARN" },
    {  8, 0x7802, TEXT_WINDOW,                  L"UIIT_MSG_WITHDRAW_SKILL_FAIL_INVALID_LEVEL" },
    {  8, 0x7803, TEXT_WINDOW,                  L"UIIT_MSG_WITHDRAW_SKILL_FAIL_UNKNOWN" },
    {  8, 0x7804, TEXT_WINDOW,                  L"UIIT_MSG_WITHDRAW_SKILL_FAIL_NOT_ENOUGH_GOLD" },
    {  8, 0x7805, TEXT_WINDOW,                  L"UIIT_MSG_WITHDRAW_SKILL_FAIL_NOT_ENOUGH_POTION" },
    {  8, 0x7806, TEXT_WINDOW,                  L"UIIT_MSG_WITHDRAW_SKILL_FAIL_DEPENDANCY_LIMIT" },

    // type 10
    { 10, 0x0003, TEXT_WINDOW,                  L"UIIT_STT_ERR_COMMON_INVALID_TARGET" },
    { 10, 0x0004, TEXT_WINDOW,                  L"UIIT_STT_ERR_COMMON_TOO_FAR" },
    { 10, 0x0005, TEXT_WINDOW,                  L"UIIT_STT_ERR_COMMON_INVALID_OPERATION" },
    { 10, 0x3C08, TEXT_WINDOW,                  L"UIIT_MSG_FLEAMARKET_ERR_INVALID_PRICE" },
    { 10, 0x3C0C, TEXT_WINDOW,                  L"UIIT_MSG_FLEAMARKET_ERR_NOTHING_TO_SELL" },
    { 10, 0x3C0E, TEXT_WINDOW,                  L"UIIT_MSG_FLEAMARKET_ERR_MARKET_CLOSED" },
    { 10, 0x3C11, TEXT_WINDOW,                  L"UIIT_MSG_FLEAMARKET_ERR_NOT_ENOUGH_GOLD" },
    { 10, 0x3C12, TEXT_WINDOW,                  L"UIIT_MSG_FLEAMARKET_ERR_INVENTORY_FULL" },
    { 10, 0x3C15, TEXT_WINDOW,                  L"UIIT_MSG_FLEAMARKET_ERR_HOST_LEFT" },
    { 10, 0x3C16, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_FLEAMARKET_ERR_IM_BUSY" },
    { 10, 0x3C17, TEXT_WINDOW,                  L"UIIT_MSG_FLEAMARKET_ERR_CLOSED_BY_HOST" },
    { 10, 0x3C18, TEXT_WINDOW,                  L"UIIT_MSG_FLEAMARKET_ERR_MARKET_FULL" },
    { 10, 0x3C2B, TEXT_WINDOW,                  L"UIIT_MSG_FLEAMARKET_ERR_INVALID_HOST_STATE" },
    { 10, 0x3C2C, TEXT_WINDOW,                  L"UIIT_MSG_FLEAMARKET_ERR_CUSTOMER_BANNED" },
    { 10, 0x3C34, TEXT_WINDOW,                  L"UIIT_MSG_FLEAMARKET_ERR_CANT_OPEN_MARKET_IN_RIDESTATE" },
    { 10, 0x3C38, TEXT_WINDOW,                  L"UIIT_MSG_FLEAMARKET_ERR_NOT_ALLOWED_FMARKETNAME" },
    { 10, 0x3C39, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_FLEAMARKET_ERR_CANT_OPEN_MARKET_MURDERER" },
    { 10, 0x3C3B, TEXT_WINDOW,                  L"UIIT_MSG_FREEMARKET_NOTUSE_JOB" },
    { 10, 0x3C44, TEXT_WINDOW,                  L"" },
    { 10, 0x3C45, TEXT_WINDOW,                  L"" },
    { 10, 0x3C46, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_WARENETWORK_SCAN_FAIL" },
    { 10, 0x3C47, TEXT_WINDOW,                  L"" },
    { 10, 0x3C48, TEXT_WINDOW,                  L"" },
    { 10, 0x3C49, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_WARENETWORK_USE_CITY" },
    { 10, 0x3C4A, TEXT_WINDOW,                  L"UIIT_MSG_WARENETWORK_USE_CITY" },
    { 10, 0x3C4C, TEXT_WINDOW,                  L"UIIT_STT_ERR_COMMON_INVALID_OPERATION" },
    { 10, 0x3C4F, TEXT_WINDOW,                  L"UIIT_MSG_WARENETWORK_BUY_ERROR" },
    { 10, 0x3C50, TEXT_WINDOW,                  L"UIIT_MSG_WARENETWORK_BUY_ERROR" },
    { 10, 0x3C51, TEXT_WINDOW,                  L"UIIT_MSG_WARENETWORK_BUY_ERROR" },
    { 10, 0x3C52, TEXT_WINDOW,                  L"UIIT_MSG_FLEAMARKET_ERR_NOT_ENOUGH_GOLD" },
    { 10, 0x3C53, TEXT_WINDOW,                  L"UIIT_MSG_FLEAMARKET_ERR_INVENTORY_FULL" },
    { 10, 0x3C55, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_CTL_NASRUN_NOT_TRADE" },

    // type 12
    { 12, 0x18A6, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_COSPETERR_CANT_PETRE_DEADPET" },
    { 12, 0x18B4, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_COSPETERR_CANT_PICKITEM1" },
    { 12, 0x18B5, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_COSPETERR_CANT_PICKITEM2" },
    { 12, 0x3022, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_SKILL_USE_FAIL_CANT_ATTACK_PARTY_MEMBER" },
    { 12, 0x4406, TEXT_WINDOW,                  L"UIIT_MSG_COSERR_YOU_DONT_HAVE_ACTIVE_COS_OBJ" },
    { 12, 0x4407, TEXT_WINDOW,                  L"UIIT_MSG_COSERR_YOU_CANT_CONTROL_THIS_OBJ" },
    { 12, 0x4409, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_COSERR_CANT_SELL_RIDING_COS" },
    { 12, 0x440A, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_COSERR_CANT_SELL_REQUESTED_COS" },
    { 12, 0x440B, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_COSERR_CANT_SELL_COS_HAVE_ITEMS" },
    { 12, 0x440D, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_COSPETERR_CANT_PETRE_BATTLE" },
    { 12, 0x440E, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_COSPETERR_PETNAME_NOTPUT" },
    { 12, 0x440F, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_COSPETERR_PETNAME_SUMENESS" },
    { 12, 0x4411, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_COSPETERR_CANT_DEACTIVATE_IN_DEADSTATE" },
    { 12, 0x4420, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MGS_ERR_FRPVP_DURING_CHANGE" },

    // type 13
    { 13, 0x0000, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_STT_ERR_COMMON_INVALID_TARGET" },
    { 13, 0x0004, TEXT_WINDOW,                  L"UIIT_MSG_INTERACTION_FAIL_TOO_FAR" },
    { 13, 0x1C06, TEXT_WINDOW,                  L"UIIT_MSG_INTERACTION_FAIL_I_DONT_HAVE_ANYTHING_FOR_YOU" },
    { 13, 0x1C07, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_INTERACTION_FAIL_NOT_ENOUGH_MONEY" },
    { 13, 0x1C0B, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_INTERACTION_FAIL_IM_BUSY" },
    { 13, 0x1C10, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_INTERACTION_FAIL_CANT_USE_TELEPORT_WITH_TRADECART" },
    { 13, 0x1C11, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_INTERACTION_FAIL_CANNOT_BE_REPAIRED" },
    { 13, 0x1C12, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_INTERACTION_FAIL_CANNOT_BE_REVIVED" },
    { 13, 0x1C13, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_INTERACTION_FAIL_TOO_FAR_FROM_TRADECART" },
    { 13, 0x1C14, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_INTERACTION_FAIL_TELESCROLL_ALREADY_WORKING" },
    { 13, 0x1C15, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_INTERACTION_FAIL_OUT_OF_REQUIRED_LEVEL_FOR_TELEPORT" },
    { 13, 0x1C16, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_INTERACTION_FAIL_MURDERER_CAN_USE_PORTAL_STRUCTURE" },
    { 13, 0x1C17, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_INTERACTION_FAIL__REQUESTED_JOB_BLOCKED_BY_QUEST" },
    { 13, 0x1C18, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_INTERACTION_FAIL_ONLY_ROBBER_CAN_TELEPORT_TO_THIEFDEN" },
    { 13, 0x1C1A, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_FORT_ENTRANCE_FORTRESS_FAIL_01" },
    { 13, 0x1C1B, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_FORT_PORTALSTONE_FAIL_04" },
    { 13, 0x1C1C, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_FORT_ENTRANCE_FORTRESS_FAIL_02" },
    { 13, 0x1C1D, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_FORT_NOT_POSSESS_FORTRESS_MEMBER" },
    { 13, 0x1C1E, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_FORT_ETC_ERR_CANT_ENTER_5MINBEFORE" },
    { 13, 0x1C20, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_NEWBIE_RETURN_LV20_OVER" },
    { 13, 0x1C21, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_NEWBIE_RETURN_ERROR" },
    { 13, 0x1C23, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_QUEST_ROC_CANNOT_ENTRANCE" },
    { 13, 0x1C24, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_QUEST_ROC_CANNOT_ENTRANCE" },
    { 13, 0x1C25, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_INTERACTION_FAIL_OUT_OF_REQUIRED_NUMBER_FOR_TELEPORT" },
    { 13, 0x1C26, TEXT_WINDOW,                  L"UIIT_MSG_EGYPT_MENU_ERROR_UNIONMEMBER" },
    { 13, 0x1C27, TEXT_WINDOW,                  L"UIIT_MSG_EGYPT_TOMB_ENTRANCE_CONDITION_ERROR_01" },
    { 13, 0x1C28, TEXT_WINDOW,                  L"UIIT_MSG_EGYPT_TOMB_ENTRANCE_CONDITION_ERROR_02" },
    { 13, 0x1C29, TEXT_WINDOW,                  L"UIIT_MSG_INSTANCEDUNGEON_ERROR_MSG_01" },
    { 13, 0x1C2A, TEXT_WINDOW,                  L"UIIT_MSG_EGYPT_TOMB_ENTRANCE_CONDITION_ERROR_05" },
    { 13, 0x1C2B, TEXT_WINDOW,                  L"UIIT_MSG_FLAGWAR_GAME_JOB_NOT_ENTER" },
    { 13, 0x1C2C, TEXT_WINDOW,                  L"UIIT_MSG_EGYPT_SHRINE_ENTRANCE_CONDITION_ERROR_01" },
    { 13, 0x1C2D, TEXT_WINDOW,                  L"UIIT_MSG_EGYPT_SHRINE_ENTRANCE_CONDITION_ERROR_04" },
    { 13, 0x1C2E, TEXT_WINDOW,                  L"UIIT_MSG_EGYPT_SHRINE_ENTRANCE_CONDITION_ERROR_03" },
    { 13, 0x1C2F, TEXT_WINDOW,                  L"UIIT_MSG_EGYPT_SHRINE_ENTRANCE_CONDITION_ERROR_02" },
    { 13, 0x1C30, TEXT_WINDOW,                  L"UIIT_MSG_INTERACTION_FAIL_CANT_USE_TELEPORT_WITH_RIDE" },
    { 13, 0x1C31, TEXT_WINDOW,                  L"UIIT_MSG_INSTANCEDUNGEON_ERROR_MSG_02" },
    { 13, 0x1C32, TEXT_WINDOW,                  L"UIIT_MGS_ERR_GOD_LIMIT_TIME" },
    { 13, 0x1C33, TEXT_WINDOW,                  L"UIIT_MGS_ERR_GOD_TELEPORT_HOLE_NOT_PARTY" },
    { 13, 0x1C34, TEXT_WINDOW,                  L"UIIT_MSG_PARTYMATCH_RECORD_ERROR_PARTYLEADER" },
    { 13, 0x1C35, TEXT_WINDOW,                  L"UIIT_MGS_ERR_GOD_INS_WORLD" },
    { 13, 0x1C36, TEXT_WINDOW,                  L"UIIT_MGS_ERR_GOD_DEADSTATE" },
    { 13, 0x1C37, TEXT_WINDOW,                  L"UIIT_MGS_ERR_GOD_TELEPORT_HOLE_NOT_TOWN" },
    { 13, 0x1C38, TEXT_WINDOW,                  L"UIIT_MGS_ERR_GOD_BATTLE_STATE" },
    { 13, 0x1C39, TEXT_WINDOW,                  L"UIIT_MGS_ERR_GOD_GUILD" },

    // type 14
    { 14, 0x0004, TEXT_WINDOW,                  L"UIIT_MSG_CMSERR_TOO_FAR" },
    { 14, 0x0006, TEXT_WINDOW,                  L"CMSERR_CANT_GETOFF_FROM_RUNNING_HORSE" },
    { 14, 0x0007, TEXT_WINDOW,                  L"UIIT_MSG_CMSERR_ITS_NOT_MY_COS_OBJ" },
    { 14, 0x0008, TEXT_WINDOW,                  L"UIIT_MSG_CMSERR_CANT_RIDE_ON_IT" },
    { 14, 0x000A, TEXT_WINDOW,                  L"UIIT_MSG_CMSERR_HUNTER_CANT_RIDE_CART" },
    { 14, 0x000B, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_COS_CAN_NOT_RIDE_BATTLE" },
    { 14, 0x000C, TEXT_WINDOW,                  L"UIIT_MSG_COSERR_CANT_RIDE" },

    // type 15
    { 15, 0x0801, TEXT_NOTIFY,                  L"UIIT_MSG_LOGOUT_ERR_CANT_LOGOUT_IN_BATTLE_STATE" },
    { 15, 0x0802, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_LOGOUT_ERR_CANT_LOGOUT_WHILE_TELEPORT_WORKING" },

    // type 16
    { 16, 0x4C06, TEXT_WINDOW,                  L"UIIT_MSG_GUILDERR_TARGET_BUSY" },
    { 16, 0x4C07, TEXT_WINDOW,                  L"UIIT_MSG_GUILDERR_IM_DEAD" },
    { 16, 0x4C0A, TEXT_WINDOW,                  L"UIIT_MSG_GUILDERR_TOO_LOW_CREATOR_LEVEL" },
    { 16, 0x4C0C, TEXT_WINDOW,                  L"UIIT_MSG_GUILDERR_NOT_ENOUGH_GOLD" },
    { 16, 0x4C12, TEXT_WINDOW,                  L"UIIT_MSG_GUILDERR_EXISTING_MEMBER" },
    { 16, 0x4C13, TEXT_WINDOW,                  L"UIIT_MSG_GUILDERR_MEMBER_FULL" },
    { 16, 0x4C16, TEXT_WINDOW,                  L"UIIT_MSG_GUILDERR_JOIN_GUILD_REFUSED" },
    { 16, 0x4C17, TEXT_WINDOW,                  L"UIIT_MSG_GUILDERR_MEMBER_OF_ANOTHER_GUILD" },
    { 16, 0x4C18, TEXT_WINDOW,                  L"UIIT_MSG_GUILDERR_INVALID_GUILDNAME_LEN" },
    { 16, 0x4C19, TEXT_WINDOW,                  L"UIIT_MSG_GUILDERR_NOT_ALLOWED_GUILDNAME" },
    { 16, 0x4C1A, TEXT_WINDOW,                  L"UIIT_MSG_GUILDERR_SAME_GUILDNAME_EXIST" },
    { 16, 0x4C1B, TEXT_WINDOW,                  L"UIIT_MSG_GUILDERR_CANT_CREATE_GUILD_IN_DB" },
    { 16, 0x4C1C, TEXT_WINDOW,                  L"UIIT_MSG_GUILDERR_CANT_ADD_MEMBER_IN_DB" },
    { 16, 0x4C1D, TEXT_WINDOW,                  L"UIIT_MSG_GUILDERR_CANT_FIND_MEMBER" },
    { 16, 0x4C1E, TEXT_WINDOW,                  L"UIIT_MSG_GUILDERR_PERMISSION_DENIED" },
    { 16, 0x4C1F, TEXT_WINDOW,                  L"UIIT_MSG_GUILD_EXPULSION_NOTEXP" },
    { 16, 0x4C21, TEXT_WINDOW,                  L"UIIT_MSG_ERROR_GUILD_LEVEL_UP_FULL" },
    { 16, 0x4C22, TEXT_WINDOW,                  L"UIIT_MSG_GUILDERR_INVALID_MASTER_COMMENT_TITLE" },
    { 16, 0x4C23, TEXT_WINDOW,                  L"UIIT_MSG_GUILDERR_INVALID_MASTER_COMMENT" },
    { 16, 0x4C24, TEXT_WINDOW,                  L"UIIT_MSG_GUILDERR_TARGET_PERMISSION_DENIED" },
    { 16, 0x4C25, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_GUILDERR_CANT_FIND_TARGET_GUILD" },
    { 16, 0x4C26, TEXT_WINDOW,                  L"UIIT_MSG_GUILDERR_CANT_ALLY_TO_OWN_GUILD" },
    { 16, 0x4C27, TEXT_WINDOW,                  L"UIIT_MSG_GUILDERR_ALREADY_ALLIED" },
    { 16, 0x4C28, TEXT_WINDOW,                  L"UIIT_MSG_GUILDERR_TARGET_GUILD_HAS_ALLIANCE_ALREADY" },
    { 16, 0x4C29, TEXT_WINDOW,                  L"UIIT_MSG_GUILDERR_ALLIANCE_FULL" },
    { 16, 0x4C2A, TEXT_WINDOW,                  L"UIIT_MSG_GUILDERR_TOO_LOW_CREATOR_ALLIANCE" },
    { 16, 0x4C2B, TEXT_WINDOW,                  L"UIIT_MSG_GUILDERR_TOO_LOW_JOINER_ALLIANCE" },
    { 16, 0x4C31, TEXT_WINDOW,                  L"UIIT_MSG_ERROR_GUILD_LEVEL_UP_GOLD_DEFICIT" },
    { 16, 0x4C32, TEXT_WINDOW,                  L"UIIT_MSG_ERROR_GUILD_LEVEL_UP_GP_DEFICIT" },
    { 16, 0x4C36, TEXT_WINDOW,                  L"UIIT_MSG_GUILD_EXPULSION_NOTEXP" },
    { 16, 0x4C38, TEXT_WINDOW,                  L"UIIT_MSG_MRELEASEERR_NOTSECEDE" },
    { 16, 0x4C39, TEXT_WINDOW,                  L"UIIT_MSG_MRELEASEERR_NOTREMOVE" },
    { 16, 0x4C3A, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_GUILDWARERR_ENEMYGUILD" },
    { 16, 0x4C3B, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_GUILDERR_TARGET_GUILD_MASTER_IS_NOT_IN_GAME" },
    { 16, 0x4C3C, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_GUILDWARERR_GUILD_CREATE_PENALTY" },
    { 16, 0x4C3D, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_GUILD_PENALTY" },
    { 16, 0x4C3E, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_GUILDWARERR_MAX_HOSTILE_GUILD" },
    { 16, 0x4C3F, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_GUILDWARERR_TARGET_MAX_HOSTILE_GUILD" },
    { 16, 0x4C41, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_GUILDWARERR_ALLYGUILD" },
    { 16, 0x4C42, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_QUESTION_GUILD_RESPECT_ALLY_NOTALLY" },
    { 16, 0x4C44, TEXT_WINDOW,                  L"UIIT_MSG_PARTYERR_UNKNOWN_ERROR" },
    { 16, 0x4C46, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_GUILD_ERROR_BREAK_WAR" },
    { 16, 0x4C48, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_GUILD_WAREHOUSE_INTERRUPT" },
    { 16, 0x4C4A, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_GUILD_WAREHOUSE_LIMIT" },
    { 16, 0x4C4B, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_GUILD_UNION_CHAT_FULL" },
    { 16, 0x4C4C, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_GUILD_WAREHOUSE_USE_ING" },
    { 16, 0x4C4D, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_GUILD_ERROR_NAME_GRANT_SPECIAL_LETTER" },
    { 16, 0x4C52, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_GUILDERR_PERMISSION_DENIED" },
    { 16, 0x4C53, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_GUILD_SOLDIER_ABILITY_OVER" },
    { 16, 0x4C54, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_GUILD_SOLDIER_ABILITY_SELECT_ERROR" },
    { 16, 0x4C55, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_GUILD_SOLDIER_LEAVE_MASTER_ERROR" },
    { 16, 0x4C56, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_CTL_GUILD_JOIN_JOB_ERROR" },
    { 16, 0x4C57, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_CTL_GUILD_CREATE_JOB_ERROR" },
    { 16, 0x4C58, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_FORT_POSITION_GRANT_FAIL_04" },
    { 16, 0x4C59, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_FORT_POSITION_GRANT_FAIL_03" },
    { 16, 0x4C5A, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_FORT_POSITION_GRANT_FAIL_02" },
    { 16, 0x4C5B, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_FORT_POSITION_GRANT_FAIL_05" },
    { 16, 0x4C5C, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_FORT_POSITION_GRANT_FAIL_06" },
    { 16, 0x4C5D, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_FORT_POSITION_GRANT_FAIL_01" },
    { 16, 0x4C60, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_STT_ERR_COMMON_TOO_FAR" },
    { 16, 0x4C70, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_FORT_STRUCTURE_ACTION_ERROR_06" },
    { 16, 0x4C71, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_FORT_STRUCTURE_ACTION_ERROR_06" },
    { 16, 0x4C72, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_FORT_STRUCTURE_ACTION_ERROR_06" },
    { 16, 0x4C73, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_FORT_STRUCTURE_ACTION_ERROR_06" },
    { 16, 0x4C74, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_FORT_STRUCTURE_ACTION_ERROR_06" },
    { 16, 0x4C75, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_FORT_STRUCTURE_ACTION_ERROR_06" },
    { 16, 0x4C76, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_FORT_STRUCTURE_ACTION_ERROR_06" },
    { 16, 0x4C77, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_FORT_STRUCTURE_ACTION_ERROR_06" },
    { 16, 0x4C78, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_FORT_STRUCTURE_ACTION_ERROR_06" },
    { 16, 0x4C7A, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MGS_ARENA_ERR_FREQUEST_WAR_IN_BATTLE_ARENA" },

    // type 17
    { 17, 0x0C01, TEXT_WINDOW,                  L"UIIT_MSG_JSERR_ROBBER_CANT_ENTER_TOWN_WITH_CART" },
    { 17, 0x0C03, TEXT_WINDOW,                  L"UIIT_MSG_JSERR_PREVIOUS_TELEPORT_WORKING" },
    { 17, 0x0C04, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_COS_CAN_NOT_ENTER_DUNGEON" },
    { 17, 0x0C08, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_SPECIALTY_ANNOUNCE_SELL_READY" },
    { 17, 0x0C09, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_SPECIALTY_ANNOUNCE_SELL_START" },
    { 17, 0x0C0A, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_SPECIALTY_ANNOUNCE_SELL_END" },

    // type 18
    { 18, 0x0064, TEXT_WINDOW,                  L"UIIT_MSG_ENCHANT_SLOT_MISMATCH_REINFORCE" },
    { 18, 0x5406, TEXT_WINDOW,                  L"UIIT_MSG_REINFORCERR_TARGET_EQUIP_NOT_LOADED" },
    { 18, 0x5407, TEXT_WINDOW,                  L"UIIT_MSG_REINFORCERR_RECIPE_NOT_LOADED" },
    { 18, 0x5408, TEXT_WINDOW,                  L"UIIT_MSG_REINFORCERR_ONLY_EQUIPITEM_CAN_BE_REINFORCED" },
    { 18, 0x5409, TEXT_WINDOW,                  L"UIIT_MSG_REINFORCERR_RECIPE_MISMATCH" },
    { 18, 0x540A, TEXT_WINDOW,                  L"UIIT_MSG_REINFORCERR_EQUIPCLASS_MISMATCH_PROB_UP" },
    { 18, 0x540B, TEXT_WINDOW,                  L"UIIT_MSG_REINFORCERR_EQUIPCLASS_MISMATCH_ATHANASIA" },
    { 18, 0x540C, TEXT_WINDOW,                  L"UIIT_MSG_REINFORCERR_EQUIPCLASS_MISMATCH_SOLID" },
    { 18, 0x540D, TEXT_WINDOW,                  L"UIIT_MSG_REINFORCERR_OPTLEVEL_MISMATCH_ATHANASIA" },
    { 18, 0x540E, TEXT_WINDOW,                  L"UIIT_MSG_REINFORCERR_OPTLEVEL_MISMATCH_SOLID" },
    { 18, 0x540F, TEXT_WINDOW,                  L"UIIT_MSG_REINFORCERR_TARGETEQUIP_CANT_BE_REINFORCED" },
    { 18, 0x5410, TEXT_WINDOW,                  L"UIIT_MSG_REINFORCERR_IS_NOT_REINFORCE_STUFF" },
    { 18, 0x5412, TEXT_WINDOW,                  L"UIIT_MSG_REINFORCERR_STUFF_CANT_BE_LOADED_MULTIPLE_TIME" },
    { 18, 0x5413, TEXT_WINDOW,                  L"UIIT_MSG_REINFORCERR_NO_ITEM_LOADED" },
    { 18, 0x5414, TEXT_WINDOW,                  L"UIIT_MSG_REINFORCERR_INVALID_ITEM_SLOT" },
    { 18, 0x5415, TEXT_WINDOW,                  L"UIIT_MSG_REINFORCERR_LOAD_EQUIP_FIRST" },
    { 18, 0x5416, TEXT_WINDOW,                  L"UIIT_MSG_REINFORCERR_CANNOT_OPEN_FLEAMARKET" },
    { 18, 0x5417, TEXT_WINDOW,                  L"UIIT_MSG_REINFORCERR_CANNOT_JOIN_FLEAMARKET" },
    { 18, 0x5418, TEXT_WINDOW,                  L"UIIT_MSG_REINFORCERR_CANNOT_USE_ALCHEMY_AT_FLEAMARKET" },
    { 18, 0x5419, TEXT_WINDOW,                  L"UIIT_MSG_REINFORCERR_CANNOT_TRADE" },
    { 18, 0x5420, TEXT_WINDOW,                  L"UIIT_MSG_STRGERR_ASTRAL" },
    { 18, 0x5421, TEXT_WINDOW,                  L"UIIT_MSG_ENCHANT_EQUIPCLASS_MISMATCH" },
    { 18, 0x5422, TEXT_WINDOW,                  L"UIIT_MSG_STRGERR_MAGICSTONE2_MAX" },
    { 18, 0x5423, TEXT_WINDOW,                  L"UIIT_MSG_ENCHANT_FAILED" },
    { 18, 0x5424, TEXT_WINDOW,                  L"UIIT_MSG_STRGERR_ASTRAL" },
    { 18, 0x5425, TEXT_WINDOW,                  L"UIIT_MSG_TC_ERROR_ENCHANT_HONOR_ITEM" },
    { 18, 0x5426, TEXT_WINDOW,                  L"UIIT_MSG_REINFORCERR_ALREADY_DONE" },
    { 18, 0x5427, TEXT_WINDOW,                  L"UIIT_MSG_REINFORCERR_RECIPE_MISMATCH" },

    // type 19
    { 19, 0x6408, TEXT_NOTIFY,                  L"UIIT_MSG_FRIENDERR_FULLLIST" },
    { 19, 0x6409, TEXT_NOTIFY,                  L"UIIT_MSG_FRIENDERR_ALREADYFRIEND" },
    { 19, 0x640A, TEXT_NOTIFY,                  L"UIIT_MSG_FRIEND_SYSCANCEL" },
    { 19, 0x640B, TEXT_NOTIFY,                  L"UIIT_MSG_FRIENDERR_REFUSAL" },
    { 19, 0x640D, TEXT_NOTIFY,                  L"UIIT_MSG_FRIENDERR_UNKNOWNUSER" },
    { 19, 0x640E, TEXT_NOTIFY,                  L"UIIT_MSG_FRIEND_SYSPROGRESS" },
    { 19, 0x640F, TEXT_NOTIFY,                  L"UIIT_MSG_FRIENDERR_TARGETLISTFULL" },

    // type 20
    { 20, 0x640D, TEXT_NOTIFY,                  L"UIIT_MSG_MLEAVEERR_USERNOTEXIST" },
    { 20, 0x6410, TEXT_NOTIFY,                  L"UIIT_MSG_LETTERERR_SENDERR" },
    { 20, 0x6414, TEXT_NOTIFY,                  L"UIIT_MSG_LETTERERR_FULLLETTERBOX" },
    { 20, 0x6415, TEXT_NOTIFY,                  L"" },
    { 20, 0x6416, TEXT_NOTIFY,                  L"" },

    // type 21
    { 21, 0x5008, TEXT_WINDOW,                  L"UIIT_MSG_MRELEASEERR_NOTVOTING" },

    // type 22
    { 22, 0x0064, TEXT_WINDOW,                  L"UIIT_MSG_STRGERR_MAGICSTONE_LUCK_MAX" },
    { 22, 0x0065, TEXT_WINDOW,                  L"UIIT_MSG_STRGERR_MAGICSTONE_ATHANASIA_MAX" },
    { 22, 0x0066, TEXT_WINDOW,                  L"UIIT_MSG_STRGERR_MAGICSTONE_SOLID_MAX" },
    { 22, 0x0067, TEXT_WINDOW,                  L"UIIT_MSG_ENCHANT_NOT_ENOUGH_ITEM" },
    { 22, 0x0068, TEXT_WINDOW,                  L"UIIT_MSG_ENCHANT_SLOT_MISMATCH_MAGICSTONE" },
    { 22, 0x5421, TEXT_WINDOW,                  L"UIIT_MSG_ENCHANT_EQUIPCLASS_MISMATCH" },

    // type 23
    { 23, 0x0002, TEXT_WINDOW,                  L"UIIT_MSG_ENCHANT_FAILED" },
    { 23, 0x0003, TEXT_WINDOW,                  L"UIIT_MSG_ENCHANT_FAILED" },
    { 23, 0x0004, TEXT_WINDOW,                  L"UIIT_MSG_ENCHANT_FAILED" },
    { 23, 0x0005, TEXT_WINDOW,                  L"UIIT_MSG_ENCHANT_FAILED" },
    { 23, 0x5806, TEXT_WINDOW,                  L"UIIT_MSG_ENCHANT_FAILED" },
    { 23, 0x5807, TEXT_WINDOW,                  L"UIIT_MSG_ENCHANT_NOT_ENOUGH_ITEM" },
    { 23, 0x5808, TEXT_WINDOW,                  L"UIIT_MSG_ALCHEMY_NOT_ENOUGH_INVENTORY" },
    { 23, 0x5809, TEXT_WINDOW,                  L"UIIT_MSG_ENCHANT_FAILED" },
    { 23, 0x5810, TEXT_WINDOW,                  L"UIIT_MSG_ENCHANT_FAILED" },
    { 23, 0x5811, TEXT_WINDOW,                  L"UIIT_STRGERR_CANNOT_BE_USED_TO_TARGET" },
    { 23, 0x5812, TEXT_WINDOW,                  L"UIIT_MSG_ENCHANT_FAILED" },
    { 23, 0x5813, TEXT_WINDOW,                  L"UIIT_MSG_ENCHANTERR_RONDO2_UNREPAIRABLE_ITEM" },
    { 23, 0x5814, TEXT_WINDOW,                  L"UIIT_MSG_ENCHANT_FAILED" },
    { 23, 0x5815, TEXT_WINDOW,                  L"UIIT_MSG_TC_ERROR_NOT_RONDO_HONOR_ITEM" },
    { 23, 0x5816, TEXT_WINDOW,                  L"UIIT_MSG_ENCHANT_SLOT_MISMATCH_REINFORCE" },
    { 23, 0x5817, TEXT_WINDOW,                  L"UIIT_STT_NASRUN_NOT_BREAK" },

    // type 24
    { 24, 0x0002, TEXT_WINDOW,                  L"" },
    { 24, 0x0003, TEXT_NONE,                    L"UIIT_STT_ERR_COMMON_INVALID_TARGET" },
    { 24, 0x0004, TEXT_NONE,                    L"UIIT_STT_ERR_COMMON_TOO_FAR" },
    { 24, 0x0005, TEXT_NONE,                    L"UIIT_STT_ERR_COMMON_INVALID_OPERATION" },
    { 24, 0x4807, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_INTERACTION_FAIL_NOT_ENOUGH_MONEY" },
    { 24, 0x4810, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_INTERACTION_FAIL_CANT_USE_TELEPORT_WITH_TRADECART" },
    { 24, 0x4817, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_MSG_INTERACTION_FAIL__REQUESTED_JOB_BLOCKED_BY_QUEST" },
    { 24, 0x4818, TEXT_NOTIFY | TEXT_WINDOW,    L"UIIT_INTERACTION_FAIL_ONLY_ROBBER_CAN_TELEPORT_TO_THIEFDEN" },
    { 24, 0x4819, TEXT_WINDOW,                  L"UIIT_MSG_JOBGUILD_JOIN_ERR_LEVEL" },
    { 24, 0x4820, TEXT_WINDOW,                  L"UIIT_MSG_JOBGUILD_JOIN_ERR_OVERLAP" },
    { 24, 0x4821, TEXT_WINDOW,                  L"UIIT_MSG_JOBITEM_WEAR_ERR_NOGUILD" },
    { 24, 0x4822, TEXT_WINDOW,                  L"UIIT_CTL_JOBGUILD_WITHD_ERR_WEARITEM" },
    { 24, 0x4823, TEXT_WINDOW,                  L"UIIT_MSG_ALIAS_CREATE_ERR_NOTRULE" },
    { 24, 0x4824, TEXT_WINDOW,                  L"UIIT_MSG_JOBGUILD_JOIN_ERR_EXPIRE" },
    { 24, 0x4825, TEXT_WINDOW,                  L"UIIT_MSG_ALIAS_CREATE_ERR_NAMEDULPLICATE" },
    { 24, 0x4826, TEXT_WINDOW,                  L"UIIT_MSG_ALIAS_CREATE_ERR_NAMEDULPLICATE" },
    { 24, 0x4829, TEXT_WINDOW,                  L"UIIT_MSG_JOBINFO_OLD_NOTEXIST" },
    { 24, 0x482B, TEXT_WINDOW,                  L"UIIT_MSG_PARTYMATCH_RECORD_ERROR_JOBWITHDRAW" },
    { 24, 0x482E, TEXT_WINDOW,                  L"UIIT_MSG_JOBGUILD_WITHD_ERR_QUEST" },

    // type 25
    { 25, 0x4001, TEXT_WINDOW,                  L"UIIT_SKILL_USE_FAIL_SEALED" },
    { 25, 0x4002, TEXT_WINDOW,                  L"UIIT_SKILL_USE_FAIL_SEALED" },
    { 25, 0x4003, TEXT_NONE,                    L"" },
    { 25, 0x4004, TEXT_NONE,                    L"" },
    { 25, 0x4005, TEXT_WINDOW,                  L"UIIT_MSG_COS_BAN_FOLLOW_COS" },

    // type 26
    { 26, 0x0001, TEXT_NONE,                    L"" },
    { 26, 0x0002, TEXT_NONE,                    L"" },
    { 26, 0x0003, TEXT_NONE,                    L"" },
    { 26, 0x0004, TEXT_NONE,                    L"" },
    { 26, 0x0005, TEXT_WINDOW,                  L"UIIT_STT_EU_BAN_TRANS_HAWN" },

    // type 29
    { 29, 0x0003, TEXT_WINDOW,                  L"UIIT_STT_ERR_COMMON_INVALID_TARGET" },
    { 29, 0x6807, TEXT_WINDOW,                  L"UIIT_MSG_TC_ERROR_DIE_PASSING" },
    { 29, 0x6809, TEXT_WINDOW,                  L"UIIT_MSG_TC_ERROR_OPEN_LEVEL" },
    { 29, 0x680A, TEXT_WINDOW,                  L"UIIT_MSG_TC_ERROR_OPEN_GOLD" },
    { 29, 0x680B, TEXT_WINDOW,                  L"UIIT_MSG_TC_ERROR_TRAININGCAMP_NOTHING" },
    { 29, 0x680F, TEXT_WINDOW,                  L"UIIT_MSG_TC_ERROR_TRAININGCAMP_ALREADY_ENTRY" },
    { 29, 0x6810, TEXT_WINDOW,                  L"UIIT_MSG_TC_ERROR_SECOND_GUARDIAN_COUNT_OVER" },
    { 29, 0x6811, TEXT_WINDOW,                  L"UIIT_MSG_TC_ERROR_INVITE_REJECTION" },
    { 29, 0x6812, TEXT_WINDOW,                  L"UIIT_MSG_TC_ERROR_OTHER_TRAININGCAMP_ENTRY" },
    { 29, 0x6813, TEXT_WINDOW,                  L"UIIT_MSG_TC_ERROR_ORDER_WORK" },
    { 29, 0x6814, TEXT_WINDOW,                  L"UIIT_MSG_TC_ERROR_ORDER_WORK" },
    { 29, 0x6815, TEXT_WINDOW,                  L"UIIT_MSG_TC_ERROR_ORDER_WORK" },
    { 29, 0x6816, TEXT_WINDOW,                  L"UIIT_MSG_TC_ERROR_ORDER_WORK" },
    { 29, 0x6817, TEXT_WINDOW,                  L"UIIT_MSG_GUILD_COMMON_NOTEXIST" },
    { 29, 0x681A, TEXT_WINDOW,                  L"UIIT_MSG_TC_ERROR_GRADUATION_LEVER" },
    { 29, 0x681C, TEXT_WINDOW,                  L"UIIT_MSG_TC_ERROR_NOT_OPEN_7D" },
    { 29, 0x681D, TEXT_WINDOW,                  L"UIIT_MSG_TC_ERROR_NOT_DISORGANIZATION_7D" },
    { 29, 0x681E, TEXT_WINDOW,                  L"UIIT_MSG_TC_ERROR_NOT_ENTRY_24T" },
    { 29, 0x681F, TEXT_WINDOW,                  L"UIIT_MSG_TC_ERROR_NOT_INVITE_24T" },
    { 29, 0x6820, TEXT_WINDOW,                  L"UIIT_MSG_TC_ERROR_NOT_BAN_24T" },
    { 29, 0x6821, TEXT_WINDOW,                  L"UIIT_MSG_TC_ERROR_NOT_OUT_24T" },
    { 29, 0x6822, TEXT_WINDOW,                  L"UIIT_MSG_TC_ERROR_POSIBLE_41L" },
    { 29, 0x6823, TEXT_WINDOW,                  L"UIIT_MSG_TC_ERROR_JOB_DRESS" },
    { 29, 0x6824, TEXT_WINDOW,                  L"UIIT_MSG_TC_ERROR_NOT_POSITION" },
    { 29, 0x6825, TEXT_WINDOW,                  L"UIIT_MSG_TC_ERROR_ALREADY_OPEN" },
    { 29, 0x6826, TEXT_WINDOW,                  L"UIIT_MSG_TC_ERROR_NOT_INFORMATION" },
    { 29, 0x6828, TEXT_WINDOW,                  L"UIIT_MSG_TC_ERROR_STUDENT_COUNT_OVER" },
    { 29, 0x6829, TEXT_WINDOW,                  L"UIIT_STT_TC_BAN_MACHING_ERROR" },
    { 29, 0x682A, TEXT_WINDOW,                  L"UIIT_MSG_TC_ERROR_INVITE_TYPE_DIFFERENT" },

    // type 30
    { 30, 0x0002, TEXT_WINDOW,                  L"UIIT_MSG_PARTYERR_UNKNOWN_ERROR" },
    { 30, 0x0003, TEXT_WINDOW,                  L"UIIT_MSG_STRGERR_INVALID_TARGET" },
    { 30, 0x0004, TEXT_WINDOW,                  L"UIIT_STT_ERR_COMMON_TOO_FAR" },
    { 30, 0x0005, TEXT_WINDOW,                  L"UIIT_MSG_PARTYERR_UNKNOWN_OPERATION" },
    { 30, 0x2806, TEXT_WINDOW,                  L"UIIT_MSG_FORT_POSITION_GRANT_FAIL_05" },
    { 30, 0x2807, TEXT_WINDOW,                  L"UIIT_MSG_FORT_ETC_ERROR_ONLYGUILDMASTER_ACTION" },
    { 30, 0x2808, TEXT_WINDOW,                  L"UIIT_MSG_FORT_MANAGER_TAX_ERROR_01" },
    { 30, 0x2809, TEXT_WINDOW,                  L"UIIT_MSG_FORT_MANAGER_EMPLOY_DUPLICATE" },
    { 30, 0x280A, TEXT_WINDOW,                  L"UIIT_MSG_FORT_SMITH_PRODUCT_ERROR_01" },
    { 30, 0x280B, TEXT_WINDOW,                  L"UIIT_MSG_FORT_ETC_ERROR_NOTJOINGUILD" },
    { 30, 0x280C, TEXT_WINDOW,                  L"UIIT_MSG_FORT_ETC_ERROR_TOOLESSGUILDLV" },
    { 30, 0x280D, TEXT_WINDOW,                  L"UIIT_MSG_FORT_ETC_ERROR_TOOLESSGUILDMB" },
    { 30, 0x280E, TEXT_WINDOW,                  L"UIIT_MSG_ERROR_GUILD_LEVEL_UP_GP_DEFICIT" },
    { 30, 0x280F, TEXT_WINDOW,                  L"UIIT_MSG_INTERACTION_FAIL_NOT_ENOUGH_MONEY" },
    { 30, 0x2810, TEXT_WINDOW,                  L"UIIT_MSG_FORT_OFFICIAL_FORTWAR_APPLY_ERROR_03" },
    { 30, 0x2811, TEXT_WINDOW,                  L"UIIT_MSG_FORT_ETC_ERROR_ALREADYPOSSESSFORT" },
    { 30, 0x2812, TEXT_WINDOW,                  L"UIIT_MSG_FORT_ETC_ERROR_WRONGALLIANCE" },
    { 30, 0x2813, TEXT_WINDOW,                  L"UIIT_MSG_FORT_OFFICIAL_FORTWAR_APPLY_ERROR_01" },
    { 30, 0x2814, TEXT_WINDOW,                  L"UIIT_MSG_FORT_OFFICIAL_FORTWAR_APPLY_ERROR_02" },
    { 30, 0x2815, TEXT_WINDOW,                  L"UIIT_MSG_FORT_MANAGER_TAX_ERROR_02" },
    { 30, 0x2816, TEXT_WINDOW,                  L"UIIT_MSG_FORT_SMITH_PRODUCT_ERROR_02" },
    { 30, 0x2817, TEXT_WINDOW,                  L"UIIT_MSG_GUILDERR_PERMISSION_DENIED" },
    { 30, 0x2818, TEXT_WINDOW,                  L"UIIT_MSG_FORT_ETC_ERROR_WRONGACTION_FORTWAR" },
    { 30, 0x2819, TEXT_WINDOW,                  L"UIIT_MSG_FORT_SMITH_PRODUCT_ERROR_03" },
    { 30, 0x281A, TEXT_WINDOW,                  L"UIIT_MSG_FORT_SMITH_PRODUCT_ERROR_04" },
    { 30, 0x281B, TEXT_WINDOW,                  L"UIIT_MSG_FORT_SMITH_PRODUCT_ERROR_05" },
    { 30, 0x281C, TEXT_WINDOW,                  L"UIIT_MSG_STRGERR_INVENTORY_FULL" },
    { 30, 0x281D, TEXT_WINDOW,                  L"UIIT_MSG_FORT_SMITH_PRODUCT_ERROR_06" },
    { 30, 0x281E, TEXT_WINDOW,                  L"UIIT_MSG_FORT_STRUCTURE_ACTION_ERROR_01" },
    { 30, 0x281F, TEXT_WINDOW,                  L"UIIT_MSG_FORT_STRUCTURE_ACTION_ERROR_01" },
    { 30, 0x2820, TEXT_WINDOW,                  L"UIIT_MSG_FORT_STRUCTURE_ACTION_ERROR_01" },
    { 30, 0x2821, TEXT_WINDOW,                  L"UIIT_MSG_FORT_STRUCTURE_ACTION_ERROR_01" },
    { 30, 0x2822, TEXT_WINDOW,                  L"UIIT_MSG_FORT_STRUCTURE_ACTION_ERROR_01" },
    { 30, 0x2823, TEXT_WINDOW,                  L"UIIT_MSG_FORT_STRUCTURE_ACTION_ERROR_01" },
    { 30, 0x2824, TEXT_WINDOW,                  L"UIIT_MSG_FORT_STRUCTURE_ACTION_ERROR_01" },
    { 30, 0x2825, TEXT_WINDOW,                  L"UIIT_MSG_FORT_STRUCTURE_ACTION_ERROR_01" },
    { 30, 0x2826, TEXT_WINDOW,                  L"UIIT_MSG_FORT_STRUCTURE_ACTION_ERROR_01" },
    { 30, 0x2827, TEXT_WINDOW,                  L"UIIT_MSG_FORT_STRUCTURE_ACTION_ERROR_02" },
    { 30, 0x2828, TEXT_WINDOW,                  L"UIIT_MSG_FORT_STRUCTURE_ACTION_ERROR_02" },
    { 30, 0x2829, TEXT_WINDOW,                  L"UIIT_MSG_FORT_STRUCTURE_ACTION_ERROR_03" },
    { 30, 0x282A, TEXT_WINDOW,                  L"UIIT_MSG_FORT_STRUCTURE_ACTION_ERROR_04" },
    { 30, 0x282B, TEXT_WINDOW,                  L"UIIT_MSG_FORT_STRUCTURE_ACTION_ERROR_05" },
    { 30, 0x282C, TEXT_WINDOW,                  L"UIIT_MSG_FORT_STRUCTURE_ACTION_ERROR_06" },
    { 30, 0x282D, TEXT_WINDOW,                  L"UIIT_MSG_FORT_STRUCTURE_ACTION_ERROR_06" },
    { 30, 0x282E, TEXT_WINDOW,                  L"UIIT_MSG_FORT_STRUCTURE_ACTION_ERROR_06" },
    { 30, 0x282F, TEXT_WINDOW,                  L"UIIT_MSG_FORT_STRUCTURE_ACTION_ERROR_06" },
    { 30, 0x2830, TEXT_WINDOW,                  L"UIIT_MSG_FORT_BATTLEAIDE_REPAIR_FAIL" },
    { 30, 0x2831, TEXT_WINDOW,                  L"UIIT_MSG_FORT_STRUCTURE_ACTION_ERROR_01" },
    { 30, 0x2832, TEXT_WINDOW,                  L"UIIT_MSG_FORT_STRUCTURE_ACTION_ERROR_01" },
    { 30, 0x2833, TEXT_WINDOW,                  L"UIIT_MSG_GUILDERR_PERMISSION_DENIED" },
    { 30, 0x2834, TEXT_WINDOW,                  L"UIIT_MSG_FORT_BATTLEAIDE_UPGRADE_FAIL2" },
    { 30, 0x2835, TEXT_WINDOW,                  L"UIIT_MSG_FORT_BATTLEAIDE_UPGRADE_FAIL" },
    { 30, 0x2836, TEXT_WINDOW,                  L"UIIT_MSG_FORT_BATTLEAIDE_UPGRADE_FAIL" },
    { 30, 0x2837, TEXT_WINDOW,                  L"UIIT_MSG_FORT_BATTLEAIDE_UPGRADE_FAIL3" },
    { 30, 0x2838, TEXT_WINDOW,                  L"UIIT_MSG_FORT_MANAGER_TAX_ERROR_03" },
    { 30, 0x2839, TEXT_WINDOW,                  L"UIIT_MSG_FORT_BATTLEAIDE_UPGRADE_FAIL4" },
    { 30, 0x283C, TEXT_WINDOW,                  L"UIIT_MSG_FORT_STRUCTURE_ACTION_ERROR_02" },
    { 30, 0x283F, TEXT_WINDOW,                  L"UIIT_MSG_FORTRESS_ERR_OVER_MAX_GUILD_INTRODUCTION_LEN" },
    { 30, 0x2840, TEXT_WINDOW,                  L"UIIT_MSG_FORTRESS_ERR_NOT_FOUND_BLESS_BUFF" },
    { 30, 0x2841, TEXT_WINDOW,                  L"UIIT_MSG_FORTRESS_ERR_CANT_ENGAGE_BLESS_BUFF" },
    { 30, 0x2842, TEXT_WINDOW,                  L"UIIT_MSG_FORTRESS_ERR_NOT_FOUND_DUNGEON" },
    { 30, 0x2843, TEXT_WINDOW,                  L"UIIT_MSG_FORTRESS_ERR_CANT_CREATE_DUNGEON_BY_MAX_COUNT" },
    { 30, 0x2844, TEXT_WINDOW,                  L"UIIT_MSG_FORTRESS_ERR_ALREADY_CREATED_DUNGEON" },
    { 30, 0x2845, TEXT_WINDOW,                  L"UIIT_MSG_FORTRESS_ERR_FAILED_CREATE_DUNGEON" },
    { 30, 0x2846, TEXT_WINDOW,                  L"UIIT_MSG_FORTRESS_ERR_FAILED_ENTRY_DUNGEON" },
    { 30, 0x2847, TEXT_WINDOW,                  L"UIIT_MSG_FORTRESS_ERR_NOT_CREATED_DUNGEON" },
    { 30, 0x2848, TEXT_WINDOW,                  L"UIIT_MSG_FORTRESS_ERR_IMPOSSIBLE_ENTRY_DUNGEON" },
    { 30, 0x2849, TEXT_WINDOW,                  L"UIIT_MSG_FORTRESS_ERR_IMPOSSIBLE_ENTRY_DUNGEON_BY_FULL" },
    { 30, 0x284A, TEXT_WINDOW,                  L"UIIT_SKILL_USE_FAIL_TIMEDELAY_COOL_TIME" },
    { 30, 0x284B, TEXT_WINDOW,                  L"UIIT_MSG_FORTRESS_ERR_NOT_CREATED_TIME_DUNGEON" },
    { 30, 0x284C, TEXT_WINDOW,                  L"UIIT_MSG_GUILD_INTRODUCE_ERR" },

    // type 31
    { 31, 0x0002, TEXT_WINDOW,                  L"UIIT_MSG_PARTYERR_UNKNOWN_ERROR" },
    { 31, 0x0003, TEXT_WINDOW,                  L"UIIT_MSG_PARTYERR_INVALID_TARGET" },
    { 31, 0x0004, TEXT_WINDOW,                  L"UIIT_STT_ERR_COMMON_TOO_FAR" },
    { 31, 0x0005, TEXT_WINDOW,                  L"UIIT_MSG_PARTYERR_UNKNOWN_OPERATION" },
    { 31, 0x7007, TEXT_WINDOW,                  L"UIIT_STT_OPEN_MARKET_ENTER_PAGE_ERROR" },
    { 31, 0x7008, TEXT_WINDOW,                  L"UIIT_STT_OPEN_MARKET_ENTER_ERROR" },
    { 31, 0x700A, TEXT_WINDOW,                  L"UIIT_STT_OPEN_MARKET_SELL_IMPOSSIBLE" },
    { 31, 0x700B, TEXT_WINDOW,                  L"UIIT_STT_OPEN_MARKET_SELL_IMPOSSIBLE" },
    { 31, 0x700D, TEXT_WINDOW,                  L"UIIT_MSG_GUILD_LACK_GOLD" },
    { 31, 0x700E, TEXT_WINDOW,                  L"UIIT_MSG_STRGERR_INVENTORY_FULL" },
    { 31, 0x7019, TEXT_WINDOW,                  L"UIIT_STT_OPEN_MARKET_BUYING_ERROR" },
    { 31, 0x701A, TEXT_WINDOW,                  L"UIIT_STT_OPEN_MARKET_BUYING_ERROR" },
    { 31, 0x701B, TEXT_WINDOW,                  L"UIIT_STT_OPEN_MARKET_FIND_ERROR" },
    { 31, 0x701C, TEXT_WINDOW,                  L"UIIT_STT_OPEN_MARKET_COST_OVER_ERROR" },
    { 31, 0x701D, TEXT_WINDOW,                  L"UIIT_STT_OPEN_MARKET_TEXT_ERROR" },
    { 31, 0x701E, TEXT_WINDOW,                  L"UIIT_STT_OPEN_MARKET_RECEIPTED_ITEM_ERROR" },
    { 31, 0x701F, TEXT_WINDOW,                  L"UIIT_STT_OPEN_MARKET_CANCEL_ITEM_ERROR" },
    { 31, 0x7020, TEXT_WINDOW,                  L"UIIT_STT_OPEN_MARKET_CANCEL_ITEM_ERROR" },
    { 31, 0x7021, TEXT_WINDOW,                  L"UIIT_STT_OPEN_MARKET_MIN_TEXT_ERROR" },
    { 31, 0x7022, TEXT_WINDOW,                  L"UIIT_STT_OPEN_MARKET_ENTERD_PET_ERROR" },
    { 31, 0x7C06, TEXT_WINDOW,                  L"UIIT_MSG_FORT_PORTALSTONE_FAIL_02" },
    { 31, 0x7C07, TEXT_WINDOW,                  L"UIIT_MSG_FORT_PORTALSTONE_FAIL_03" },
    { 31, 0x7C08, TEXT_WINDOW,                  L"UIIT_MSG_FORT_PORTALSTONE_FAIL_01" },
    { 31, 0x7C09, TEXT_WINDOW,                  L"UIIT_MSG_FORT_STRUCTURE_ACTION_ERROR_06" },

    // type 32
    { 32, 0x0006, TEXT_WINDOW,                  L"UIIT_MSG_AVATAR_MAGICOPTION_ADD_ERORR" },
    { 32, 0x0007, TEXT_WINDOW,                  L"UIIT_STT_AVATAR_MAGICOPTION_ADD_FAIL" },
    { 32, 0x0008, TEXT_WINDOW,                  L"UIIT_STT_AVATAR_MAGICOPTION_ONLY_AVATAR" },
    { 32, 0x000A, TEXT_WINDOW,                  L"UIIT_STT_AVATAR_MAGICOPTION_WRONG" },

    // type 33
    { 33, 0x6C08, TEXT_WINDOW,                  L"UIIT_STT_SOCKETERR_NOT_EXIST_RECIPE" },
    { 33, 0x6C09, TEXT_WINDOW,                  L"UIIT_STT_SOCKETERR_OVERFLOW_RESERVED_SOCKET_HOLE_COUNT" },
    { 33, 0x6C0A, TEXT_WINDOW,                  L"UIIT_STT_SOCKETERR_CANT_HOLE_PUNCHING_THIS_ITEM" },
    { 33, 0x6C0B, TEXT_WINDOW,                  L"UIIT_STT_SOCKETERR_THIS_HOLE_PUNCHED_ALREADY" },
    { 33, 0x6C0C, TEXT_WINDOW,                  L"UIIT_STT_SOCKETERR_SAME_SOCKET_STONE_IS_INSERTED" },
    { 33, 0x6C0D, TEXT_WINDOW,                  L"UIIT_STT_SOCKETERR_THERE_IS_NO_EMPTY_HOLE" },
    { 33, 0x6C0E, TEXT_WINDOW,                  L"UIIT_STT_SOCKETERR_THE_ITEM_ISNT_PARING_THIS_SOCKET_STONE" },
    { 33, 0x6C0F, TEXT_WINDOW,                  L"UIIT_STT_SOCKETERR_THIS_HOLE_USED_ALREADY" },
    { 33, 0x6C10, TEXT_WINDOW,                  L"UIIT_STT_SOCKETERR_ITEM_LEVEL_LESS_THAN_THIS_SOCKET_STONE" },
    { 33, 0x6C11, TEXT_WINDOW,                  L"UIIT_STT_SOCKETERR_THIS_HOLE_IS_EMPTY" },
    { 33, 0x6C12, TEXT_WINDOW,                  L"UIIT_STT_SOCKETERR_CANT_BE_LOADED_MULTIPLE_TIME" },
    { 33, 0x6C13, TEXT_WINDOW,                  L"UIIT_STT_SOCKETERR_ITS_NOT_SOCKET_STUFF" },

    // type 34
    { 34, 0x7007, TEXT_WINDOW,                  L"UIIT_STT_OPEN_MARKET_ENTER_PAGE_ERROR" },
    { 34, 0x7008, TEXT_WINDOW,                  L"UIIT_STT_OPEN_MARKET_ENTER_ERROR" },
    { 34, 0x700A, TEXT_WINDOW,                  L"UIIT_STT_OPEN_MARKET_SELL_IMPOSSIBLE" },
    { 34, 0x700B, TEXT_WINDOW,                  L"UIIT_STT_OPEN_MARKET_SELL_IMPOSSIBLE" },
    { 34, 0x700D, TEXT_WINDOW,                  L"UIIT_MSG_GUILD_LACK_GOLD" },
    { 34, 0x700E, TEXT_WINDOW,                  L"UIIT_MSG_STRGERR_INVENTORY_FULL" },
    { 34, 0x7019, TEXT_WINDOW,                  L"UIIT_STT_OPEN_MARKET_BUYING_ERROR" },
    { 34, 0x701A, TEXT_WINDOW,                  L"UIIT_STT_OPEN_MARKET_BUYING_ERROR" },
    { 34, 0x701B, TEXT_WINDOW,                  L"UIIT_STT_OPEN_MARKET_FIND_ERROR" },
    { 34, 0x701C, TEXT_WINDOW,                  L"UIIT_STT_OPEN_MARKET_COST_OVER_ERROR" },
    { 34, 0x701D, TEXT_WINDOW,                  L"UIIT_STT_OPEN_MARKET_TEXT_ERROR" },
    { 34, 0x701E, TEXT_WINDOW,                  L"UIIT_STT_OPEN_MARKET_RECEIPTED_ITEM_ERROR" },
    { 34, 0x701F, TEXT_WINDOW,                  L"UIIT_STT_OPEN_MARKET_CANCEL_ITEM_ERROR" },
    { 34, 0x7020, TEXT_WINDOW,                  L"UIIT_STT_OPEN_MARKET_CANCEL_ITEM_ERROR" },
    { 34, 0x7021, TEXT_WINDOW,                  L"UIIT_STT_OPEN_MARKET_MIN_TEXT_ERROR" },
    { 34, 0x7022, TEXT_WINDOW,                  L"UIIT_STT_OPEN_MARKET_ENTERD_PET_ERROR" },

    // type 35
    { 35, 0x1C0B, TEXT_WINDOW,                  L"UIIT_MSG_INTERACTION_FAIL_IM_BUSY" },
    { 35, 0x1C25, TEXT_WINDOW,                  L"UIIT_STT_PARTY_SUMMON_IMPOSSILBE_2" },
    { 35, 0x1C2B, TEXT_WINDOW,                  L"UIIT_STT_PARTY_SUMMON_IMPOSSILBE_4" },
    { 35, 0x1C2C, TEXT_WINDOW,                  L"UIIT_STT_PARTY_SUMMON_IMPOSSILBE_3" },
    { 35, 0x1C30, TEXT_WINDOW,                  L"UIIT_STT_PARTY_SUMMON_IMPOSSILBE_6" },
    { 35, 0x1C36, TEXT_WINDOW,                  L"UIIT_STT_PARTY_SUMMON_IMPOSSILBE_8" },
    { 35, 0x1C37, TEXT_WINDOW,                  L"UIIT_STT_PARTY_SUMMON_IMPOSSILBE_1" },
    { 35, 0x1C39, TEXT_WINDOW,                  L"UIIT_STT_PARTY_SUMMON_IMPOSSILBE_7" },
    { 35, 0x1C3A, TEXT_WINDOW,                  L"UIIT_STT_PARTY_SUMMON_WAIT_ERR" },
};
const size_t CIFSystemMessage::s_nTexts = sizeof(CIFSystemMessage::s_aTexts) / sizeof(CIFSystemMessage::s_aTexts[0]);
