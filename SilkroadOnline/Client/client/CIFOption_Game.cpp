#include "CIFOption_Game.h"
#include "CIFOption.h"                          // g_CIFOptionRuntimeClass (the parent window)
#include "CIFGameOptionSlot.h"
#include "CIFScrollManager.h"
#include "CIFQuickPartyWnd.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CGame.h"                              // g_Game: the game options
#include "CGFXMainFrame.h"                      // g_pMainFrame
#include "CGFXVideo3d.h"                        // g_pCamera
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdlib.h>                             // free, _countof
#include <new>                                  // placement new, operator new

// --- runtime-class record ---
// 0x00EEB098 (registered at 0xD6E000): "CIFOption_Game", sizeof 0x7C0, base CIFFrame.
SGWndRuntimeClass g_CIFOption_GameRuntimeClass("CIFOption_Game", CIFOption_Game::CreateObject,
                                               CIFOption_Game::DestroyObject, &g_CIFFrameRuntimeClass,
                                               sizeof(CIFOption_Game), 0);

// 0xDABB24: the CIFOption_Game message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFOption_Game, CIFWnd)
    MSGMAP_ENTRY(0x101, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CIFOption_Game::OnKeyUp)   // 0x6F04E0
END_MSGMAP()


namespace
{
    const char* const s_szLayout        = "resinfo\\ifoption_game.txt";
    const char* const s_szSectionCreate = "Create";
    const char* const s_szRowFrame      = "interface\\option\\opt_key02.ddj";

    const int   KEY_ESCAPE              = 27;
    const RECT  kRowRect                = { 0, 0, 156, 28 };
    const int   LIST_MARGIN_X           = 5;
    const int   LIST_MARGIN_Y           = 6;
    const int   LIST_ROW_HEIGHT         = 30;
    const int   LIST_COLUMNS            = 2;
    const int   LIST_COLUMN_WIDTH       = 155;
    const int   LIST_VISIBLE_ROWS       = 6;
    const int   SCROLL_INSERT_APPEND    = 1;

    // The rows' texts, in the order OnCreate labels them (bViewList: the row is m_ppViewSlots[nRow],
    // else m_ppGameSlots[nRow]; the option id is the row). The first eleven take the text of the
    // empty key as the label, the rest the empty string.
    struct SRowLabel
    {
        bool            bViewList;
        int             nRow;
        const wchar_t*  pszText;
    };
    const SRowLabel s_aRowLabels[] =
    {
        { true,  CIFOption_Game::VIEW_OWN_NAME,          L"UIIT_STT_ONESELF_SIGN" },
        { true,  CIFOption_Game::VIEW_PLAYER_NAMES,      L"UIIT_STT_OTHER_CHAR_SIGN" },
        { true,  CIFOption_Game::VIEW_MONSTER_NAMES,     L"UIIT_STT_MONSTER_SIGN" },
        { true,  CIFOption_Game::VIEW_NPC_NAMES,         L"UIIT_STT_NPC_SIGN" },
        { true,  CIFOption_Game::VIEW_GUILD_NAMES,       L"UIIT_STT_GUILDVIEW_SIGN" },
        { true,  CIFOption_Game::VIEW_BEGINNER_MARK,     L"UIIT_STT_FIRSTSTEP_MARK_SIGN" },
        { true,  CIFOption_Game::VIEW_SIEGE_ICONS,       L"UIIT_STT_FORT_USERMARK_NAME_SIGN" },
        { false, CIFOption_Game::GAME_GUIDE,             L"UIIT_STT_GUIDEVIEW_SIGN" },
        { false, CIFOption_Game::GAME_PARTY_INVITE,      L"UIIT_STT_INVITE_PARTY_SIGN" },
        { false, CIFOption_Game::GAME_EXCHANGE_REQUEST,  L"UIIT_STT_REQUEST_EXCHANGE_SIGN" },
        { false, CIFOption_Game::GAME_WHISPER,           L"UIIT_STT_GET_WHISPER_SIGN" },
        { false, CIFOption_Game::GAME_SYSTEM_MESSAGES,   L"UIIT_MSG_SYSTEM_WND_HIDEMSG" },
        { false, CIFOption_Game::GAME_QUICK_PARTY_BUFFS, L"UIIT_MSG_QUICK_PARTY_CHARACTER_BUFF" },
        { false, CIFOption_Game::GAME_WINDOW_MODE,       L"UIIT_STT_WINDOWMODE_CHANGE" },
        { false, CIFOption_Game::GAME_INTRO_BLIND,       L"UIIT_STT_INTRO_USER_MOSTER_BLIND" },
        { false, CIFOption_Game::GAME_HIDE_PICK_PETS,    L"UIIT_STT_BLIND_SILK_COS" },
        { false, CIFOption_Game::GAME_CAUTION_HP,        L"UIIT_STT_CAUTION_HP" },
        { false, CIFOption_Game::GAME_CAUTION_MP,        L"UIIT_STT_CAUTION_MP" },
        { false, CIFOption_Game::GAME_CAUTION_SOUND,     L"UIIT_STT_CAUTION_SOUND" },
        { true,  CIFOption_Game::VIEW_OWN_BARS,          L"UIIT_STT_QUICKSTATE_OWNER" },
        { true,  CIFOption_Game::VIEW_COS_BARS,          L"UIIT_STT_QUICKSTATE_COS" },
        { true,  CIFOption_Game::VIEW_PARTY_BARS,        L"UIIT_STT_QUICKSTATE_PARTY" },
        { true,  CIFOption_Game::VIEW_TARGET_BARS,       L"UIIT_STT_QUICKSTATE_MONSTER" },
        { false, CIFOption_Game::GAME_QUICK_PARTY_GUIDE, L"UIIT_STT_QUICKPARTY_OPEN_GUIDE" },
    };
    const int LABELS_WITH_TEXT_OF_EMPTY_KEY = 11;

    // A list nCount rows of the switch rows, two columns.
    void SetupList(CIFScrollManager* pList)
    {
        pList->ConfigureMargins(LIST_MARGIN_X, LIST_MARGIN_Y);
        pList->SetRowHeight(LIST_ROW_HEIGHT);
        pList->SetColumnCount(LIST_COLUMNS);
        pList->SetColumnWidth(LIST_COLUMN_WIDTH);
        pList->SetAlwaysShowScrollBar(1);
        pList->SetVisibleItemCount(LIST_VISIBLE_ROWS);
    }
}

// 0x6EFD60
CIFOption_Game::CIFOption_Game()   // : CIFFrame() (0x8151E0)
    : m_ppViewSlots(NULL)
    , m_ppGameSlots(NULL)
{
    // m_pViewList / m_pGameList are set by OnCreate.
}

// 0x6EFDA0 (scalar deleting 0x6F05C0, CTextBoard thunk 0x6F0530): the row arrays are freed (the rows
// are child windows); then ~CIFFrame (0x815210).
CIFOption_Game::~CIFOption_Game()
{
    // operator new maps to malloc in this CRT; the original frees the arrays with free.
    if ( m_ppViewSlots )
    {
        free(m_ppViewSlots);
        m_ppViewSlots = NULL;
    }
    if ( m_ppGameSlots )
    {
        free(m_ppGameSlots);
        m_ppGameSlots = NULL;
    }
}

// 0x6F0550
CIFOption_Game* CIFOption_Game::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFOption_Game));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFOption_Game();
}

// 0x6EFD30
void CIFOption_Game::DestroyObject(CIFOption_Game* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFOption_Game();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6EFD90)
void* CIFOption_Game::GetClassMetadataAddress()
{
    return &g_CIFOption_GameRuntimeClass;
}

// slot 1 (0x6F0540): the dword at record+0x0C (0xEEB0A4).
INT_PTR CIFOption_Game::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFOption_GameRuntimeClass.pParent;
}

// slot 3 (0x6EFD50)
void* CIFOption_Game::GetSharedDispatchMetadata()
{
    return &g_CIFOption_GameMessageMap;
}

// slot 10 (0x6F0890)
char CIFOption_Game::OnCreate(int nParam)
{
    CIFFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString(s_szSectionCreate), this);
    m_pViewList = static_cast<CIFScrollManager*>(m_resource.FindValueByKey(CONTROL_VIEW_LIST, true));
    m_pGameList = static_cast<CIFScrollManager*>(m_resource.FindValueByKey(CONTROL_GAME_LIST, true));
    SetupList(m_pViewList);
    SetupList(m_pGameList);

    m_ppViewSlots = static_cast<CIFGameOptionSlot**>(::operator new(sizeof(CIFGameOptionSlot*) * VIEW_SLOT_COUNT));
    for ( int i = 0; i < VIEW_SLOT_COUNT; ++i )
    {
        m_ppViewSlots[i] = static_cast<CIFGameOptionSlot*>(CGWnd::CreateWnd(
            this, &g_CIFGameOptionSlotRuntimeClass, &kRowRect, CONTROL_SLOT_FIRST + i, 0));
        m_ppViewSlots[i]->SetPrimaryTextureName(LString(s_szRowFrame), 0, 0);
        m_pViewList->InsertItem(m_ppViewSlots[i], SCROLL_INSERT_APPEND, 0);
    }
    m_ppGameSlots = static_cast<CIFGameOptionSlot**>(::operator new(sizeof(CIFGameOptionSlot*) * GAME_SLOT_COUNT));
    for ( int i = 0; i < GAME_SLOT_COUNT; ++i )
    {
        m_ppGameSlots[i] = static_cast<CIFGameOptionSlot*>(CGWnd::CreateWnd(
            this, &g_CIFGameOptionSlotRuntimeClass, &kRowRect, CONTROL_SLOT_FIRST + i, 0));
        m_ppGameSlots[i]->SetPrimaryTextureName(LString(s_szRowFrame), 0, 0);
        m_pGameList->InsertItem(m_ppGameSlots[i], SCROLL_INSERT_APPEND, 0);
    }

    for ( int i = 0; i < _countof(s_aRowLabels); ++i )
    {
        const SRowLabel& label = s_aRowLabels[i];
        CIFGameOptionSlot* pSlot = label.bViewList ? m_ppViewSlots[label.nRow] : m_ppGameSlots[label.nRow];
        const LWString strLabel = (i < LABELS_WITH_TEXT_OF_EMPTY_KEY)
                                ? LWString(g_TextStringManager.GetText(L"")->c_str()) : LWString(L"");
        pSlot->SetLabels(strLabel, LWString(g_TextStringManager.GetText(label.pszText)->c_str()));
        pSlot->SetOptionId(label.nRow);
    }
    ResetDefaults();
    return 1;
}

// 0x6EFE00
void CIFOption_Game::UpdateDependentOptions()
{
    CIFGameOptionSlot* pSound = m_ppGameSlots[GAME_CAUTION_SOUND];
    if ( !m_ppGameSlots[GAME_CAUTION_HP]->IsChecked() && !m_ppGameSlots[GAME_CAUTION_MP]->IsChecked() )
        pSound->SetOptionEnabled(0);
    else if ( !pSound->IsOptionEnabled() )
        pSound->SetOptionEnabled(1);
}

// 0x6EFE60
void CIFOption_Game::LoadSettings()
{
    const SGameOptions& options = g_Game.m_gameOptions;   // 0x4F9D00 (inline)
    m_ppViewSlots[VIEW_OWN_NAME]->SetChecked(options.bShowOwnName ? 1 : 0);
    m_ppViewSlots[VIEW_PLAYER_NAMES]->SetChecked(options.bShowPlayerNames ? 1 : 0);
    m_ppViewSlots[VIEW_MONSTER_NAMES]->SetChecked(options.bShowMonsterNames ? 1 : 0);
    m_ppViewSlots[VIEW_NPC_NAMES]->SetChecked(options.bShowNpcNames ? 1 : 0);
    m_ppViewSlots[VIEW_GUILD_NAMES]->SetChecked(options.bShowGuildNames ? 1 : 0);
    m_ppViewSlots[VIEW_BEGINNER_MARK]->SetChecked(g_pLocalPlayer && g_pLocalPlayer->HasNameFlag());
    m_ppViewSlots[VIEW_BEGINNER_MARK]->SetOptionEnabled(SGameOptions::CanEnableBeginnerMark());
    m_ppViewSlots[VIEW_SIEGE_ICONS]->SetChecked(options.bShowSiegeIcons ? 1 : 0);
    m_ppGameSlots[GAME_HIDE_PICK_PETS]->SetChecked(options.bHidePickPets ? 1 : 0);
    m_ppGameSlots[GAME_CAUTION_HP]->SetChecked(options.byOption12 ? 1 : 0);
    m_ppGameSlots[GAME_CAUTION_MP]->SetChecked(options.byOption13 ? 1 : 0);
    m_ppGameSlots[GAME_CAUTION_SOUND]->SetChecked(options.byOption14 ? 1 : 0);
    m_ppViewSlots[VIEW_OWN_BARS]->SetChecked(options.bShowOwnBars ? 1 : 0);
    m_ppViewSlots[VIEW_COS_BARS]->SetChecked(options.bShowCosBars ? 1 : 0);
    m_ppViewSlots[VIEW_PARTY_BARS]->SetChecked(options.bShowPartyBars ? 1 : 0);
    m_ppViewSlots[VIEW_TARGET_BARS]->SetChecked(options.bShowTargetBars ? 1 : 0);
    m_ppGameSlots[GAME_QUICK_PARTY_GUIDE]->SetChecked(options.byOption19 ? 1 : 0);
    m_ppGameSlots[GAME_GUIDE]->SetChecked(options.abOption00[0] ? 1 : 0);
    m_ppGameSlots[GAME_PARTY_INVITE]->SetChecked(options.abOption00[1] ? 1 : 0);
    m_ppGameSlots[GAME_EXCHANGE_REQUEST]->SetChecked(options.abOption00[2] ? 1 : 0);
    m_ppGameSlots[GAME_WHISPER]->SetChecked(options.abOption00[4] ? 1 : 0);
    m_ppGameSlots[GAME_SYSTEM_MESSAGES]->SetChecked(options.abOption00[7] ? 1 : 0);
    m_ppGameSlots[GAME_QUICK_PARTY_BUFFS]->SetChecked(options.abOption00[8] ? 1 : 0);
    // The last two pass the stored bytes as they are.
    m_ppGameSlots[GAME_WINDOW_MODE]->SetChecked(options.bWindowed);
    m_ppGameSlots[GAME_INTRO_BLIND]->SetChecked(options.byOption0A);
}

// 0x6F0210
void CIFOption_Game::ApplySettings()
{
    SGameOptions& options = g_Game.m_gameOptions;   // 0x4F9D00 (inline)
    options.bShowOwnName      = m_ppViewSlots[VIEW_OWN_NAME]->IsChecked();
    options.bShowPlayerNames  = m_ppViewSlots[VIEW_PLAYER_NAMES]->IsChecked();
    options.bShowMonsterNames = m_ppViewSlots[VIEW_MONSTER_NAMES]->IsChecked();
    options.bShowNpcNames     = m_ppViewSlots[VIEW_NPC_NAMES]->IsChecked();
    options.bShowGuildNames   = m_ppViewSlots[VIEW_GUILD_NAMES]->IsChecked();
    options.abOption00[0] = m_ppGameSlots[GAME_GUIDE]->IsChecked();
    options.abOption00[1] = m_ppGameSlots[GAME_PARTY_INVITE]->IsChecked();
    options.abOption00[2] = m_ppGameSlots[GAME_EXCHANGE_REQUEST]->IsChecked();
    options.abOption00[4] = m_ppGameSlots[GAME_WHISPER]->IsChecked();
    options.abOption00[7] = m_ppGameSlots[GAME_SYSTEM_MESSAGES]->IsChecked();
    options.abOption00[8] = m_ppGameSlots[GAME_QUICK_PARTY_BUFFS]->IsChecked();
    options.SetBeginnerMark(m_ppViewSlots[VIEW_BEGINNER_MARK]->IsChecked());
    options.bShowSiegeIcons = m_ppViewSlots[VIEW_SIEGE_ICONS]->IsChecked();
    options.bHidePickPets   = m_ppGameSlots[GAME_HIDE_PICK_PETS]->IsChecked();
    options.byOption12      = m_ppGameSlots[GAME_CAUTION_HP]->IsChecked();
    options.byOption13      = m_ppGameSlots[GAME_CAUTION_MP]->IsChecked();
    options.byOption14      = m_ppGameSlots[GAME_CAUTION_SOUND]->IsChecked();
    options.bShowOwnBars    = m_ppViewSlots[VIEW_OWN_BARS]->IsChecked();
    options.bShowCosBars    = m_ppViewSlots[VIEW_COS_BARS]->IsChecked();
    options.bShowPartyBars  = m_ppViewSlots[VIEW_PARTY_BARS]->IsChecked();
    options.bShowTargetBars = m_ppViewSlots[VIEW_TARGET_BARS]->IsChecked();
    options.byOption19      = m_ppGameSlots[GAME_QUICK_PARTY_GUIDE]->IsChecked();
    if ( g_pCGInterface->GetQuickPartyWnd() )
        g_pCGInterface->GetQuickPartyWnd()->RefreshQuickPartySlots();

    options.bWindowed = m_ppGameSlots[GAME_WINDOW_MODE]->IsChecked();
    if ( (options.bWindowed == 1) != g_pCamera->m_bWindowed )
        g_pMainFrame->ReapplyDisplayOptions(0);
    options.byOption0A = m_ppGameSlots[GAME_INTRO_BLIND]->IsChecked();
}

// 0x6F05E0
void CIFOption_Game::ResetDefaults()
{
    for ( int i = VIEW_OWN_NAME; i <= VIEW_GUILD_NAMES; ++i )
        m_ppViewSlots[i]->SetChecked(1);
    const BYTE bBeginner = SGameOptions::CanEnableBeginnerMark();
    m_ppViewSlots[VIEW_BEGINNER_MARK]->SetChecked(bBeginner);
    m_ppViewSlots[VIEW_BEGINNER_MARK]->SetOptionEnabled(bBeginner);
    m_ppViewSlots[VIEW_SIEGE_ICONS]->SetChecked(1);
    m_ppViewSlots[VIEW_SIEGE_ICONS]->SetOptionEnabled(1);
    m_ppViewSlots[VIEW_SIEGE_ICONS]->SetPrimaryTextureName(LString(s_szRowFrame), 0, 0);

    for ( int i = GAME_GUIDE; i <= GAME_QUICK_PARTY_BUFFS; ++i )
        m_ppGameSlots[i]->SetChecked(1);
    m_ppGameSlots[GAME_WINDOW_MODE]->SetChecked(0);
    m_ppGameSlots[GAME_INTRO_BLIND]->SetChecked(1);
    m_ppGameSlots[GAME_HIDE_PICK_PETS]->SetChecked(0);
    m_ppGameSlots[GAME_HIDE_PICK_PETS]->SetOptionEnabled(1);
    for ( int i = GAME_CAUTION_HP; i <= GAME_CAUTION_SOUND; ++i )
    {
        m_ppGameSlots[i]->SetChecked(1);
        m_ppGameSlots[i]->SetOptionEnabled(1);
    }
    for ( int i = VIEW_OWN_BARS; i <= VIEW_TARGET_BARS; ++i )
    {
        m_ppViewSlots[i]->SetChecked(1);
        m_ppViewSlots[i]->SetOptionEnabled(1);
    }
    m_ppGameSlots[GAME_QUICK_PARTY_GUIDE]->SetChecked(1);
    m_ppGameSlots[GAME_QUICK_PARTY_GUIDE]->SetOptionEnabled(1);
}

// --- message-map handlers ---

// 0x6F04E0
int CIFOption_Game::OnKeyUp(int nKey, int /*nParam2*/, int /*nParam3*/)
{
    if ( nKey != KEY_ESCAPE )
        return 0;
    CGWnd* pParent = GetParent();
    if ( pParent->IsKindOf(&g_CIFOptionRuntimeClass) )
        static_cast<CIFWnd*>(GetParent())->CloseWindow();
    return 1;
}
