#include "NavMesh_new/RegionManagerBody.h"   // (winsock2.h before windows.h, as the other window users)
#include "CPSCharacterCreateEurope.h"
#include <new>                                  // placement new
#include <math.h>                               // fabs
#include <string.h>                             // wcslen / wcsncmp
#include "BSLib/BSDebug.h"                      // BSDebugOutput
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "SGWndRuntimeClass.h"
#include "CIFWnd.h"
#include "CIFStatic.h"                          // the black fade / dim overlays
#include "CIFButton.h"                          // the gender / zoom buttons, the slider buttons
#include "CIFEdit.h"                            // the name edit (41)
#include "CIFListCtrl.h"                        // the row heights
#include "CIFTextBox.h"                         // the explanation (62)
#include "CIFSliderCtrl.h"
#include "CIFCharacterWnd.h"                    // the preview (6)
#include "CPSCharacterSelect.h"                 // g_CPSCharacterSelectRuntimeClass
#include "CGFXMainFrame.h"                      // g_pMainFrame: its camera, the next process
#include "CControler.h"                         // g_pControler: the mouse position
#include "Landscape/MapEngine/SWorld.h"         // g_World
#include "gfx/gfxmainframe/FrameTime.h"         // g_fElapsedTime / g_dwFrameTime
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer
#include "CGame.h"                              // g_Game, SendNetMessage / BeginNetRequest, GetCurrentDisplayConfig
#include "SDisplayConfig.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CGEffSoundBody.h"                     // g_pSoundBody
#include "StringConvert.h"                      // WideToLString
#include "SCharacterCreateRequest.h"

// 0x00EED8D4 (registered at 0xD74860): "CPSCharacterCreateEurope", sizeof 0x35C, base CPSOuterInterface.
SGWndRuntimeClass g_CPSCharacterCreateEuropeRuntimeClass("CPSCharacterCreateEurope",
                                                         CPSCharacterCreateEurope::CreateObject,
                                                         CPSCharacterCreateEurope::DestroyObject,
                                                         &g_CPSOuterInterfaceRuntimeClass,
                                                         sizeof(CPSCharacterCreateEurope), 0);

// 0xDD6048: the CPSCharacterCreateEurope message map {base map 0xE08E2C, entries 0xEC2A90}; the
// handlers are filled by the dynamic initializer 0xD74890 and walked by CObjChild::DispatchMessageToHandlers
// 0xB92790 (entries listed in CPSCharacterCreateEurope.h).
BEGIN_MSGMAP(CPSCharacterCreateEurope, CObjChild)
    MSGMAP_ENTRY(0x1, 0x0, 11, 11, MSGSIG_V, CPSCharacterCreateEurope::OnBackClicked)                     // 0x850DE0
    MSGMAP_ENTRY(0x1, 0x0, 10, 10, MSGSIG_V, CPSCharacterCreateEurope::OnCreateClicked)                   // 0x8527E0
    MSGMAP_ENTRY(0x1, 0x0, 44, 44, MSGSIG_V, CPSCharacterCreateEurope::OnFemaleClicked)                   // 0x852FF0
    MSGMAP_ENTRY(0x1, 0x0, 43, 43, MSGSIG_V, CPSCharacterCreateEurope::OnMaleClicked)                     // 0x8530E0
    MSGMAP_ENTRY(0x1, 0x0, 42, 42, MSGSIG_V, CPSCharacterCreateEurope::RequestNameValidation)             // 0x852830
    MSGMAP_ENTRY(0x1, 0x0, 33, 33, MSGSIG_V, CPSCharacterCreateEurope::OnCreateDialogCancel)              // 0x850A10
    MSGMAP_ENTRY(0x1, 0x0, 32, 32, MSGSIG_V, CPSCharacterCreateEurope::OnCreateDialogOk)                  // 0x850AA0
    MSGMAP_ENTRY(0x1, 0x0, 21, 21, MSGSIG_V, CPSCharacterCreateEurope::RotateLeft)                        // 0x850B30
    MSGMAP_ENTRY(0x1, 0x0, 22, 22, MSGSIG_V, CPSCharacterCreateEurope::RotateRight)                       // 0x850B50
    MSGMAP_ENTRY(0x1, 0x0, 23, 23, MSGSIG_V, CPSCharacterCreateEurope::ToggleZoom)                        // 0x853850
    MSGMAP_ENTRY(0x8064, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CPSCharacterCreateEurope::OnFadeNotify)       // 0x8520A0
    MSGMAP_ENTRY(0x2, 0x806B, 45, 45, MSGSIG_V_MESSAGE_HWND, CPSCharacterCreateEurope::OnModelChanged)    // 0x851A50
    MSGMAP_ENTRY(0x2, 0x806B, 46, 46, MSGSIG_V_MESSAGE_HWND, CPSCharacterCreateEurope::OnHeightChanged)   // 0x850BC0
    MSGMAP_ENTRY(0x2, 0x806B, 47, 47, MSGSIG_V_MESSAGE_HWND, CPSCharacterCreateEurope::OnVolumeChanged)   // 0x850BF0
    MSGMAP_ENTRY(0x2, 0x806B, 49, 49, MSGSIG_V_MESSAGE_HWND, CPSCharacterCreateEurope::OnWeaponChanged)   // 0x853400
    MSGMAP_ENTRY(0x2, 0x806B, 48, 48, MSGSIG_V_MESSAGE_HWND, CPSCharacterCreateEurope::OnArmorChanged)    // 0x8531E0
END_MSGMAP()

// --- unported callees ---
#include "BSLib/Util/StringCheck.h"   // CStringCheck: the name / text filters

namespace
{
    // Controls of resinfo\pscharactercreate_europe.txt.
    enum
    {
        CONTROL_FRAME_TOP           = 1,
        CONTROL_FRAME_BOTTOM        = 2,
        CONTROL_PANEL_3             = 3,    // shown after the fade-in
        CONTROL_PANEL_5             = 5,    // shown after the fade-in
        CONTROL_PREVIEW             = 6,    // CIFCharacterWnd
        CONTROL_CUSTOM_PANEL        = 7,    // "Custom": the sliders
        CONTROL_ROTATE_PANEL        = 8,    // "Rotate"
        CONTROL_EXPLAIN_PANEL       = 9,    // "Explain"
        CONTROL_CREATE_BUTTON       = 10,
        CONTROL_BACK_BUTTON         = 11,
        CONTROL_DIM                 = 12,
        CONTROL_CREATE_DIALOG       = 13,   // "WCreate"
        CONTROL_BLACK_FADE          = 14,
        CONTROL_ZOOM_BUTTON         = 23,
        CONTROL_DIALOG_NAME         = 31,
        CONTROL_NAME_EDIT           = 41,
        CONTROL_MALE_BUTTON         = 43,
        CONTROL_FEMALE_BUTTON       = 44,
        CONTROL_SLIDER_MODEL        = 45,
        CONTROL_SLIDER_HEIGHT       = 46,
        CONTROL_SLIDER_VOLUME       = 47,
        CONTROL_SLIDER_ARMOR        = 48,
        CONTROL_SLIDER_WEAPON       = 49,
        CONTROL_DESCRIPTION_TITLE   = 61,
        CONTROL_DESCRIPTION_TEXT    = 62,
        CONTROL_SLIDER_DECREMENT    = 71,   // the children of the "Slider" layout
        CONTROL_SLIDER_INCREMENT    = 72,
        CONTROL_SLIDER_THUMB        = 73,
        CONTROL_LOG                 = 500,
    };

    // Client -> agent server request / answer (the character screens').
    enum
    {
        OPCODE_CHARACTER            = 0x7007,
        OPCODE_CHARACTER_ACK        = 0xB007,
        OPCODE_NOTICE               = 0xFFC,
        CHARACTER_CREATE            = 1,
        CHARACTER_CHECK_NAME        = 4,
        RESULT_SUCCESS              = 1,
    };

    // What a weapon type (TypeID4) allows on the armor slider (0x85350C): the armor slider's range.
    enum
    {
        ARMOR_RANGE_NONE            = 0,    // no weapon: 0..0
        ARMOR_RANGE_TWO             = 1,    // 0..2
        ARMOR_RANGE_ONE             = 2,    // 0..1
        ARMOR_RANGE_KEEP            = 3,    // unchanged
    };
    const BYTE s_abArmorRangeByWeaponType[16] =
    {
        ARMOR_RANGE_NONE, ARMOR_RANGE_KEEP, ARMOR_RANGE_KEEP, ARMOR_RANGE_KEEP, ARMOR_RANGE_KEEP,
        ARMOR_RANGE_KEEP, ARMOR_RANGE_KEEP, ARMOR_RANGE_TWO, ARMOR_RANGE_TWO, ARMOR_RANGE_TWO,
        ARMOR_RANGE_ONE, ARMOR_RANGE_ONE, ARMOR_RANGE_ONE, ARMOR_RANGE_ONE, ARMOR_RANGE_ONE,
        ARMOR_RANGE_TWO,
    };

    const WORD  kRegionId           = 0x694F;
    const float kFadeSeconds        = 0.5f;
    const DWORD kBlackOverlay       = 0xFF000000;
    const BYTE  ALPHA_DIMMED        = 100;
    const BYTE  ALPHA_VISIBLE       = 255;
    const BYTE  ALPHA_DIM           = 128;
    const float kRotateStep         = 50.0f;    // degrees per second per click
    const float kRotateStopSpeed    = 30.0f;

    // The title / explanation text keys of a choice.
    struct SDescriptionText
    {
        const wchar_t* pszTitle;
        const wchar_t* pszExplanation;
    };

    // The models (CCustomInfoManager index 1..13) of each gender.
    const SDescriptionText s_aFemaleModels[] =
    {
        { L"UIO_NEWCHAR_EU_FEMALE_NOBLE",     L"UIO_NEWCHAR_EU_FEMALE_NOBLE_EXPLANATION" },
        { L"UIO_NEWCHAR_EU_FEMALE_WITCH",     L"UIO_NEWCHAR_EU_FEMALE_WITCH_EXPLANATION" },
        { L"UIO_NEWCHAR_EU_FEMALE_SUMMONER",  L"UIO_NEWCHAR_EU_FEMALE_SUMMONER_EXPLANATION" },
        { L"UIO_NEWCHAR_EU_FEMALE_MERCHANT",  L"UIO_NEWCHAR_EU_FEMALE_MERCHANT_EXPLANATION" },
        { L"UIO_NEWCHAR_EU_FEMALE_ORACLE",    L"UIO_NEWCHAR_EU_FEMALE_ORACLE_EXPLANATION" },
        { L"UIO_NEWCHAR_EU_FEMALE_CRUSADER",  L"UIO_NEWCHAR_EU_FEMALE_CRUSADER_EXPLANATION" },
        { L"UIO_NEWCHAR_EU_FEMALE_AMAZONESS", L"UIO_NEWCHAR_EU_FEMALE_AMAZONESS_EXPLANATION" },
        { L"UIO_NEWCHAR_EU_FEMALE_KNIGHT",    L"UIO_NEWCHAR_EU_FEMALE_KNIGHT_EXPLANATION" },
        { L"UIO_NEWCHAR_EU_FEMALE_ADVENTURER", L"UIO_NEWCHAR_EU_FEMALE_ADVENTURER_EXPLANATION" },
        { L"UIO_NEWCHAR_EU_FEMALE_GLADIATOR", L"UIO_NEWCHAR_EU_FEMALE_GLADIATOR_EXPLANATION" },
        { L"UIO_NEWCHAR_EU_FEMALE_ANGEL",     L"UIO_NEWCHAR_EU_FEMALE_ANGEL_EXPLANATION" },
        { L"UIO_NEWCHAR_EU_FEMALE_SUCCUBUS",  L"UIO_NEWCHAR_EU_FEMALE_SUCCUBUS_EXPLANATION" },
        { L"UIO_NEWCHAR_EU_FEMALE_DEVIL",     L"UIO_NEWCHAR_EU_FEMALE_DEVIL_EXPLANATION" },
    };
    const SDescriptionText s_aMaleModels[] =
    {
        { L"UIO_NEWCHAR_EU_MAN_NOBLE",        L"UIO_NEWCHAR_EU_MAN_NOBLE_EXPLANATION" },
        { L"UIO_NEWCHAR_EU_MAN_EXORCIST",     L"UIO_NEWCHAR_EU_MAN_EXORCIST_EXPLANATION" },
        { L"UIO_NEWCHAR_EU_MAN_NECROMANCER",  L"UIO_NEWCHAR_EU_MAN_NECROMANCER_EXPLANATION" },
        { L"UIO_NEWCHAR_EU_MAN_MERCHANT",     L"UIO_NEWCHAR_EU_MAN_MERCHANT_EXPLANATION" },
        { L"UIO_NEWCHAR_EU_MAN_PRIEST",       L"UIO_NEWCHAR_EU_MAN_PRIEST_EXPLANATION" },
        { L"UIO_NEWCHAR_EU_MAN_KNIGHT",       L"UIO_NEWCHAR_EU_MAN_KNIGHT_EXPLANATION" },
        { L"UIO_NEWCHAR_EU_MAN_WARRIOR",      L"UIO_NEWCHAR_EU_MAN_WARRIOR_EXPLANATION" },
        { L"UIO_NEWCHAR_EU_MAN_GLADIATOR",    L"UIO_NEWCHAR_EU_MAN_GLADIATOR_EXPLANATION" },
        { L"UIO_NEWCHAR_EU_MAN_BARBARIAN",    L"UIO_NEWCHAR_EU_MAN_BARBARIAN_EXPLANATION" },
        { L"UIO_NEWCHAR_EU_MAN_ADVENTURER",   L"UIO_NEWCHAR_EU_MAN_ADVENTURER_EXPLANATION" },
        { L"UIO_NEWCHAR_EU_MAN_ANGEL",        L"UIO_NEWCHAR_EU_MAN_ANGEL_EXPLANATION" },
        { L"UIO_NEWCHAR_EU_MAN_DEVIL",        L"UIO_NEWCHAR_EU_MAN_DEVIL_EXPLANATION" },
        { L"UIO_NEWCHAR_EU_MAN_WEREWOLF",     L"UIO_NEWCHAR_EU_MAN_WEREWOLF_EXPLANATION" },
    };
    const int MODEL_COUNT = sizeof(s_aMaleModels) / sizeof(s_aMaleModels[0]);
    const SDescriptionText s_height = { L"UIO_NEWCHAR_STT_HEIGHT", L"UIO_NEWCHAR_EXPLANATION_HEIGHT" };
    const SDescriptionText s_volume = { L"UIO_NEWCHAR_STT_VOLUME", L"UIO_NEWCHAR_EXPLANATION_VOLUME" };
    // The weapons (index 0 = none chosen); the titles of 1..9 are the text keys 0xDD6658 .. 0xDD6240.
    const SDescriptionText s_aWeapons[] =
    {
        { L"UIO_NEWCHAR_STT_WEAPON",          L"UIO_NEWCHAR_EXPLANATION_ARMY_SELECT" },
        { L"UIO_NEWCHAR_STT_EU_DAGGER",       L"UIO_NEWCHAR_EXPLANATION_DAGGER" },
        { L"UIO_NEWCHAR_STT_EU_ONEHANDSWORD", L"UIO_NEWCHAR_EXPLANATION_ONEHANDSWORD" },
        { L"UIO_NEWCHAR_STT_EU_TWOHANDSWORD", L"UIO_NEWCHAR_EXPLANATION_TWOHANDSWORD" },
        { L"UIO_NEWCHAR_STT_EU_DUELAXE",      L"UIO_NEWCHAR_EXPLANATION_DUELAXE" },
        { L"UIO_NEWCHAR_STT_EU_CROSSBOW",     L"UIO_NEWCHAR_EXPLANATION_CROSSBOW" },
        { L"UIO_NEWCHAR_STT_EU_DARKSTAFF",    L"UIO_NEWCHAR_EXPLANATION_DARKSTAFF" },
        { L"UIO_NEWCHAR_STT_EU_TWOHANDSTAFF", L"UIO_NEWCHAR_EXPLANATION_TWOHANDSTAFF" },
        { L"UIO_NEWCHAR_STT_EU_HARP",         L"UIO_NEWCHAR_EXPLANATION_HARP" },
        { L"UIO_NEWCHAR_STT_EU_ONEHANDSTAFF", L"UIO_NEWCHAR_EXPLANATION_ONEHANDSTAFF" },
    };
    // The armors (index 0 = none chosen); the titles of 1..3 are the text keys 0xDD61B0 / 0xDD6120 /
    // 0xDD60A0.
    const SDescriptionText s_aArmors[] =
    {
        { L"UIO_NEWCHAR_STT_PROTECTOR",       L"UIO_NEWCHAR_EXPLANATION_ARMOR_SELECT" },
        { L"UIO_NEWCHAR_STT_EU_HEAVY_ARMOR",  L"UIO_NEWCHAR_EXPLANATION_EU_HEAVY_ARMOR" },
        { L"UIO_NEWCHAR_STT_EU_LIGHT_ARMOR",  L"UIO_NEWCHAR_EXPLANATION_EU_LIGHT_ARMOR" },
        { L"UIO_NEWCHAR_STT_EU_ROBE",         L"UIO_NEWCHAR_EXPLANATION_EU_ROBE" },
    };

    // The preview camera at rest and zoomed in: the focus point and pitch / yaw / roll / distance.
    const D3DXVECTOR3 kPreviewFocus(0.5f, 9.8f, 0.0f);
    const D3DXVECTOR4 kPreviewTrack(0.2f, 0.0f, 0.0f, 28.5f);
    const D3DXVECTOR4 kZoomedTrack(0.2f, 0.0f, 0.0f, 11.0f);

    // The three clothes parts (body, legs, foot) take the same choice (inline in the original).
    void SelectClothes(CCustomInfoManager& customInfo, int nIndex)
    {
        customInfo.SelectItem(CCustomInfoManager::PART_BODY, nIndex);
        customInfo.SelectItem(CCustomInfoManager::PART_LEGS, nIndex);
        customInfo.SelectItem(CCustomInfoManager::PART_FOOT, nIndex);
    }
}

// 0x853900
CPSCharacterCreateEurope::CPSCharacterCreateEurope()   // : CPSOuterInterface(), the sliders, the choices, the camera
{
    m_nWeaponIndex = 0;
}

// 0x854700
CPSCharacterCreateEurope* CPSCharacterCreateEurope::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CPSCharacterCreateEurope));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CPSCharacterCreateEurope();
}

// 0x8509A0
void CPSCharacterCreateEurope::DestroyObject(CPSCharacterCreateEurope* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CPSCharacterCreateEurope();
        MemCacheFree(pObject);
    }
}

// slot 2 real destructor body (0x851FA0): the preview camera, the choices, the slider list, then
// ~CPSOuterInterface (all member destructors).
CPSCharacterCreateEurope::~CPSCharacterCreateEurope()
{
}

// slot 0 (0x852060)
void* CPSCharacterCreateEurope::GetClassMetadataAddress()
{
    return &g_CPSCharacterCreateEuropeRuntimeClass;
}

// slot 1 (0x852070): the dword at record+0x0C (0x00EED8E0).
INT_PTR CPSCharacterCreateEurope::GetClassMetadataValue()
{
    return (INT_PTR)g_CPSCharacterCreateEuropeRuntimeClass.pParent;
}

// slot 3 (0x8509C0)
void* CPSCharacterCreateEurope::GetSharedDispatchMetadata()
{
    return &g_CPSCharacterCreateEuropeMessageMap;
}

// slot 11 (0x8509D0)
char CPSCharacterCreateEurope::OnDestroy()
{
    return 1;
}

// slot 13 (0x8509E0)
int CPSCharacterCreateEurope::DispatchEnabledPhases()
{
    return g_World.Draw(0);
}

// slot 17 (0x850A00)
char CPSCharacterCreateEurope::DispatchInputTree(MSG* /*pMsg*/)
{
    return 0;
}

// slot 38 (0x850DA0)
int CPSCharacterCreateEurope::OnRun()
{
    D3DXVECTOR3 vRegionCentre(920.0f, 0.0f, 920.0f);
    return g_World.PrepareRegionArea(kRegionId, &vRegionCentre);
}

CIFWnd* CPSCharacterCreateEurope::FindControl(int nControlId)
{
    return m_resource.FindValueByKey(nControlId, true);
}

// The checked access (the STL at() instantiation 0x8529F0).
CIFSliderCtrl* CPSCharacterCreateEurope::GetSlider(int nIndex)
{
    return m_vecSliders.at(nIndex).pSlider;
}

// 0x850A10 (command 33)
void CPSCharacterCreateEurope::OnCreateDialogCancel()
{
    FindControl(CONTROL_CREATE_DIALOG)->SetFadeMode(ALPHA_VISIBLE, 0, kFadeSeconds, 0.0f, 1);
    m_bCreateConfirmed = 0;
    m_nState = STATE_EDIT;
    FindControl(CONTROL_DIM)->SetFadeMode(ALPHA_DIM, 0, kFadeSeconds, 0.0f, 1);
    AdjustInputLockCount(1);
}

// 0x850AA0 (command 32)
void CPSCharacterCreateEurope::OnCreateDialogOk()
{
    FindControl(CONTROL_CREATE_DIALOG)->SetFadeMode(ALPHA_VISIBLE, 0, kFadeSeconds, 0.0f, 1);
    m_bCreateConfirmed = 1;
    m_nState = STATE_EDIT;
    FindControl(CONTROL_DIM)->SetFadeMode(ALPHA_DIM, 0, kFadeSeconds, 0.0f, 1);
    AdjustInputLockCount(1);
}

// 0x850B30 (command 21)
void CPSCharacterCreateEurope::RotateLeft()
{
    m_fYawSpeed = m_fYawSpeed - kRotateStep;
}

// 0x850B50 (command 22)
void CPSCharacterCreateEurope::RotateRight()
{
    m_fYawSpeed = m_fYawSpeed + kRotateStep;
}

// 0x850B70
void CPSCharacterCreateEurope::BeginLeave()
{
    FindControl(CONTROL_BLACK_FADE)->SetFadeMode(0, ALPHA_VISIBLE, kFadeSeconds, 0.0f, 1);
    m_nState = STATE_LEAVE;
    AdjustInputLockCount(1);
}

// 0x850BC0 (slider 46)
void CPSCharacterCreateEurope::OnHeightChanged(const SSliderNotify* pNotify, int /*nUnused*/)
{
    m_customInfo.SetAppearance((BYTE)((m_customInfo.m_byAppearance & 0xF0) | (pNotify->nPos & 0x0F)));
    m_bCameraTargetChanged = 1;
}

// 0x850BF0 (slider 47)
void CPSCharacterCreateEurope::OnVolumeChanged(const SSliderNotify* pNotify, int /*nUnused*/)
{
    m_customInfo.SetAppearance((BYTE)((pNotify->nPos << 4) | (m_customInfo.m_byAppearance & 0x0F)));
}

// 0x850DE0 (command 11)
void CPSCharacterCreateEurope::OnBackClicked()
{
    ChangeProcess(&g_CPSCharacterSelectRuntimeClass);
    static_cast<CPSOuterInterface*>(g_pMainFrame->m_pNextProcess)->m_nEntryMode = 10;
}

// 0x850F50
void CPSCharacterCreateEurope::UpdateDescription()
{
    CIFWnd* pTitle = FindControl(CONTROL_DESCRIPTION_TITLE);
    CIFTextBox* pText = static_cast<CIFTextBox*>(FindControl(CONTROL_DESCRIPTION_TEXT));
    if ( m_bKeepWeaponDescription )
        m_nDescriptionMode = DESCRIPTION_WEAPON;

    const SDescriptionText* pDescription = NULL;
    switch ( m_nDescriptionMode )
    {
    case DESCRIPTION_MODEL:
    {
        int nModel = m_customInfo.m_anSelectedIndex[CCustomInfoManager::PART_CHARACTER];
        if ( nModel < 1 || nModel > MODEL_COUNT )
            return;
        pDescription = m_customInfo.m_byGender ? &s_aMaleModels[nModel - 1] : &s_aFemaleModels[nModel - 1];
        break;
    }
    case DESCRIPTION_HEIGHT:
        pDescription = &s_height;
        break;
    case DESCRIPTION_VOLUME:
        pDescription = &s_volume;
        break;
    case DESCRIPTION_WEAPON:
    {
        int nWeapon = m_customInfo.m_anSelectedIndex[CCustomInfoManager::PART_WEAPON];
        if ( nWeapon < 0 || nWeapon >= (int)(sizeof(s_aWeapons) / sizeof(s_aWeapons[0])) )
            return;
        pDescription = &s_aWeapons[nWeapon];
        break;
    }
    case DESCRIPTION_ARMOR:
    {
        int nArmor = m_customInfo.m_anSelectedIndex[CCustomInfoManager::PART_BODY];
        if ( nArmor < 0 || nArmor >= (int)(sizeof(s_aArmors) / sizeof(s_aArmors[0])) )
            return;
        pDescription = &s_aArmors[nArmor];
        break;
    }
    default:
        return;
    }

    pTitle->SetText(g_TextStringManager.GetText(pDescription->pszTitle)->c_str());
    pText->SetTextColored(*g_TextStringManager.GetText(pDescription->pszExplanation), 0, 0xFFFFFFFF, 1);
}

// 0x851A50 (slider 45)
void CPSCharacterCreateEurope::OnModelChanged(const SSliderNotify* pNotify, int /*nUnused*/)
{
    m_customInfo.SelectItem(CCustomInfoManager::PART_CHARACTER, pNotify->nPos);
    m_nDescriptionMode = DESCRIPTION_MODEL;
    UpdateDescription();
}

// slot 6 (0x851A80)
int CPSCharacterCreateEurope::ReturnZeroForArgument(void* pMsgArg)
{
    CMsgStreamBuffer* pMsg = static_cast<CMsgStreamBuffer*>(pMsgArg);
    if ( pMsg->m_wMsgID == OPCODE_NOTICE )
    {
        HandleDisconnect(pMsg);
        return 1;
    }
    if ( pMsg->m_wMsgID == OPCODE_CHARACTER_ACK )
    {
        BYTE byAction = 0;
        BYTE byResult = 0;
        *pMsg >> byAction;
        *pMsg >> byResult;
        if ( byResult != RESULT_SUCCESS )
        {
            WORD wError = 0;
            *pMsg >> wError;
            HandleCharacterCreationError(wError);
        }
        else if ( byAction == CHARACTER_CREATE )
        {
            BeginLeave();
        }
        else if ( byAction == CHARACTER_CHECK_NAME )
        {
            ShowLocalizedMessageBox(L"UIO_MSG_ERROR_ADMISSON");   // the name is free
        }
        pMsg->m_nRead = pMsg->m_nWritten;
        AdjustInputLockCount(0);
        return 1;
    }

    if ( pMsg->m_wMsgID )
    {
        // 0xDD74F0 (CP949): "message PSCharacterCreateEurope received but does not handle".
        BSDebugOutput("PSCharacterCreateEurope \xbf\xa1\xbc\xad \xb4\xd9\xb8\xa5\xb8\xde\xbd\xc3\xc1\xf6 \xb9\xde\xc0\xbd MSG_ID = %X",
                      pMsg->m_wMsgID);
    }
    pMsg->m_nRead = pMsg->m_nWritten;
    return 0;
}

// 0x8520A0 (message 0x8064)
int CPSCharacterCreateEurope::OnFadeNotify(int /*wParam*/, int /*lParam*/)
{
    int nSender = GetMessageSenderControlId();
    if ( m_nState == STATE_LEAVE && nSender == CONTROL_BLACK_FADE )
    {
        ChangeProcess(&g_CPSCharacterSelectRuntimeClass);
        static_cast<CPSOuterInterface*>(g_pMainFrame->m_pNextProcess)->m_nEntryMode = 0;
        AdjustInputLockCount(0);
        return 1;
    }
    if ( m_nState == STATE_EDIT && nSender == CONTROL_BLACK_FADE )
    {
        FindControl(CONTROL_PANEL_3)->SetFadeMode(0, ALPHA_VISIBLE, kFadeSeconds, 0.0f, 1);
        FindControl(CONTROL_PANEL_5)->SetFadeMode(0, ALPHA_VISIBLE, kFadeSeconds, 0.0f, 1);
        AdjustInputLockCount(0);
        return 1;
    }
    if ( nSender == CONTROL_CREATE_DIALOG )
    {
        // The dialog is gone after OK: request the creation.
        if ( m_bCreateConfirmed && m_nState == STATE_EDIT && !FindControl(CONTROL_CREATE_DIALOG)->m_currentAlpha )
        {
            if ( BeginNetRequest(OPCODE_CHARACTER, FALSE) )
            {
                CMsgStreamBuffer msg(OPCODE_CHARACTER);
                BYTE byAction = CHARACTER_CREATE;
                msg << byAction;
                SCharacterCreateRequest request;
                request.strName = WideToLString(FindControl(CONTROL_NAME_EDIT)->GetText());
                request.dwCharacterRefId = m_customInfo.m_adwSelected[CCustomInfoManager::PART_CHARACTER];
                request.byAppearance = m_customInfo.m_byAppearance;
                request.adwItemRefIds[0] = m_customInfo.m_adwSelected[CCustomInfoManager::PART_BODY];
                request.adwItemRefIds[1] = m_customInfo.m_adwSelected[CCustomInfoManager::PART_LEGS];
                request.adwItemRefIds[2] = m_customInfo.m_adwSelected[CCustomInfoManager::PART_FOOT];
                request.adwItemRefIds[3] = m_customInfo.m_adwSelected[CCustomInfoManager::PART_WEAPON];
                request.Serialize(msg);
                SendNetMessage(&msg);
            }
            AdjustInputLockCount(1);
        }
        AdjustInputLockCount(0);
        return 1;
    }
    return 1;
}

// 0x852550
bool CPSCharacterCreateEurope::ValidateCharacterName()
{
    CStringCheck* pFilter = g_Game.m_pStringCheck;   // 0x4F9C90 (inline)
    LWString strName(FindControl(CONTROL_NAME_EDIT)->GetText());
    // The edit's multibyte copy: 2..12 bytes.
    if ( (UINT)(static_cast<CIFEdit*>(FindControl(CONTROL_NAME_EDIT))->m_strMultiByte.size() - 2) > 10 )
    {
        m_nState = STATE_EDIT;
        ShowLocalizedMessageBox(L"UIO_MSG_ERROR_CHARACTER_NAME_STRING");
        return false;
    }
    if ( pFilter->IsAllowedName(strName) )
        return true;
    m_nState = STATE_EDIT;
    ShowLocalizedMessageBox(L"UIO_MSG_ERROR_CHARACTER_WRONGSTRING");
    return false;
}

// 0x852690
void CPSCharacterCreateEurope::ShowCreateConfirmation()
{
    FindControl(CONTROL_CREATE_DIALOG)->SetFadeMode(0, ALPHA_VISIBLE, kFadeSeconds, 0.0f, 1);
    CIFWnd* pName = FindControl(CONTROL_DIALOG_NAME);
    LWString strName(FindControl(CONTROL_NAME_EDIT)->GetText());
    pName->SetText(strName.c_str());
    FindControl(CONTROL_DIM)->SetFadeMode(0, ALPHA_DIM, kFadeSeconds, 0.0f, 1);
    AdjustInputLockCount(1);
}

// 0x8527E0 (command 10)
void CPSCharacterCreateEurope::OnCreateClicked()
{
    if ( !m_customInfo.m_adwSelected[CCustomInfoManager::PART_BODY] )
    {
        ShowLocalizedMessageBox(L"UIO_MSG_ERROR_CHARACTER_SELECTARMOR");
        g_pSoundBody->PlayUiSound(L"snd_error");
        return;
    }
    if ( !m_customInfo.m_adwSelected[CCustomInfoManager::PART_WEAPON] )
    {
        ShowLocalizedMessageBox(L"UIO_MSG_ERROR_CHARACTER_SELECTWEAPON");
        g_pSoundBody->PlayUiSound(L"snd_error");
        return;
    }
    if ( ValidateCharacterName() )
        ShowCreateConfirmation();
}

// 0x852830 (command 42)
void CPSCharacterCreateEurope::RequestNameValidation()
{
    if ( !ValidateCharacterName() )
        return;
    LWString strName(FindControl(CONTROL_NAME_EDIT)->GetText());
    LString strNameA = WideToLString(strName);
    if ( BeginNetRequest(OPCODE_CHARACTER, FALSE) )
    {
        CMsgStreamBuffer msg(OPCODE_CHARACTER);
        BYTE byAction = CHARACTER_CHECK_NAME;
        msg << byAction;
        msg.WriteString(strNameA.c_str());
        SendNetMessage(&msg);
    }
    AdjustInputLockCount(1);
}

// 0x852E00
void CPSCharacterCreateEurope::SetGender(BYTE byGender)
{
    m_customInfo.SetGender(byGender);
    m_vZoomTarget.x = 2.0f;
    m_vZoomTarget.y = byGender ? 15.0f : 14.0f;
    m_vZoomTarget.z = 0.0f;
    FindControl(CONTROL_CUSTOM_PANEL);   // looked up, not used

    const LVector<DWORD>::Type* aItems = m_customInfo.m_avecItems[m_customInfo.m_byGender];
    GetSlider(DESCRIPTION_MODEL)->SetRange(1, (int)aItems[CCustomInfoManager::PART_CHARACTER].size(), 1, TRUE);
    // The armor may stay empty except on a "#$T" (test) server.
    int nArmorCount = (int)aItems[CCustomInfoManager::PART_BODY].size();
    if ( !g_Game.m_settings.byLoginOption129 )
        GetSlider(DESCRIPTION_ARMOR)->SetRange(1, nArmorCount, 1, TRUE);
    else
        GetSlider(DESCRIPTION_ARMOR)->SetRange(0, nArmorCount, 1, TRUE);
    GetSlider(DESCRIPTION_WEAPON)->SetRange(0, (int)aItems[CCustomInfoManager::PART_WEAPON].size(), 1, TRUE);
}

// 0x852FF0 (command 44)
void CPSCharacterCreateEurope::OnFemaleClicked()
{
    CIFButton* pMale = static_cast<CIFButton*>(FindControl(CONTROL_MALE_BUTTON));
    pMale->SetPrimaryTextureName(LString("interface\\outer\\man_off.ddj"), 0, 0);
    pMale->SetPressedTexture(LString("interface\\outer\\man_off_press.ddj"));
    CIFButton* pFemale = static_cast<CIFButton*>(FindControl(CONTROL_FEMALE_BUTTON));
    pFemale->SetPrimaryTextureName(LString("interface\\outer\\woman_on.ddj"), 0, 0);
    pFemale->SetPressedTexture(LString("interface\\outer\\woman_on_press.ddj"));
    SetGender(0);
}

// 0x8530E0 (command 43)
void CPSCharacterCreateEurope::OnMaleClicked()
{
    CIFButton* pMale = static_cast<CIFButton*>(FindControl(CONTROL_MALE_BUTTON));
    pMale->SetPrimaryTextureName(LString("interface\\outer\\man_on.ddj"), 0, 0);
    pMale->SetPressedTexture(LString("interface\\outer\\man_on_press.ddj"));
    CIFButton* pFemale = static_cast<CIFButton*>(FindControl(CONTROL_FEMALE_BUTTON));
    pFemale->SetPrimaryTextureName(LString("interface\\outer\\woman_off.ddj"), 0, 0);
    pFemale->SetPressedTexture(LString("interface\\outer\\woman_off_press.ddj"));
    SetGender(1);
}

// 0x8531E0 (slider 48)
void CPSCharacterCreateEurope::OnArmorChanged(const SSliderNotify* pNotify, int /*nUnused*/)
{
    m_nDescriptionMode = DESCRIPTION_ARMOR;
    int nPos = pNotify->nPos;
    // The weapon's type decides which armors go with it.
    switch ( m_customInfo.GetItemType(CCustomInfoManager::PART_WEAPON, m_nWeaponIndex) )
    {
    case 0:     // no weapon: no armor
        GetSlider(DESCRIPTION_ARMOR)->SetAlpha(ALPHA_DIMMED);
        SelectClothes(m_customInfo, 0);
        break;
    case 7: case 8: case 9:
        GetSlider(DESCRIPTION_ARMOR)->SetAlpha(ALPHA_VISIBLE);
        SelectClothes(m_customInfo, nPos);
        break;
    case 10: case 11: case 14:
        GetSlider(DESCRIPTION_ARMOR)->SetAlpha(ALPHA_VISIBLE);
        if ( nPos == 0 )
            SelectClothes(m_customInfo, 0);
        else if ( nPos == 1 )
            SelectClothes(m_customInfo, 3);
        break;
    case 12: case 13:
        GetSlider(DESCRIPTION_ARMOR)->SetAlpha(ALPHA_VISIBLE);
        if ( nPos == 0 )
            SelectClothes(m_customInfo, 0);
        else if ( nPos == 1 )
            SelectClothes(m_customInfo, 2);
        break;
    case 15:
        GetSlider(DESCRIPTION_ARMOR)->SetAlpha(ALPHA_VISIBLE);
        if ( nPos == 1 )
            SelectClothes(m_customInfo, 2);
        else if ( nPos == 2 )
            SelectClothes(m_customInfo, 3);
        break;
    default:
        break;
    }
    if ( !nPos )
        SelectClothes(m_customInfo, 0);
    UpdateDescription();
    m_bKeepWeaponDescription = 0;
}

// 0x853400 (slider 49)
void CPSCharacterCreateEurope::OnWeaponChanged(const SSliderNotify* pNotify, int /*nUnused*/)
{
    m_customInfo.SelectItem(CCustomInfoManager::PART_WEAPON, pNotify->nPos);
    m_nDescriptionMode = DESCRIPTION_WEAPON;
    UINT nType = (UINT)m_customInfo.GetItemType(CCustomInfoManager::PART_WEAPON, pNotify->nPos);
    m_nWeaponIndex = pNotify->nPos;
    UpdateDescription();
    if ( nType < sizeof(s_abArmorRangeByWeaponType) )
    {
        int nArmorMax = -1;
        switch ( s_abArmorRangeByWeaponType[nType] )
        {
        case ARMOR_RANGE_NONE: nArmorMax = 0; break;
        case ARMOR_RANGE_TWO:  nArmorMax = 2; break;
        case ARMOR_RANGE_ONE:  nArmorMax = 1; break;
        default:               break;
        }
        if ( nArmorMax >= 0 )
        {
            // The armor slider's notification below must not take the description from the weapon.
            GetSlider(DESCRIPTION_ARMOR)->SetRange(0, nArmorMax, 1, TRUE);
            m_bKeepWeaponDescription = 1;
        }
    }
    GetSlider(DESCRIPTION_ARMOR)->SetPos(0, TRUE);
}

// 0x8537A0
void CPSCharacterCreateEurope::BlendCamera(float fSeconds, const D3DXVECTOR3* pPosition, const D3DXVECTOR4* pTrack)
{
    SGFXCamera& camera = m_pPreview->m_camera;
    D3DXVECTOR4 vCurrentTrack(camera.fPitch, camera.fYaw, camera.fRoll, camera.fDistance);
    if ( *pPosition != camera.vLookAt || *pTrack != vCurrentTrack )   // 0x84D130: D3DXVECTOR4 !=
    {
        m_previewCamera.Reset();
        m_previewCamera.AddKey(0.0f, (const float*)&camera.vLookAt, &camera.fPitch);
        m_previewCamera.AddKey(fSeconds, (const float*)pPosition, (const float*)pTrack);
        m_previewCamera.duration = fSeconds;
    }
}

// 0x853850 (command 23)
void CPSCharacterCreateEurope::ToggleZoom()
{
    m_previewCamera.Reset();
    CIFButton* pZoom = static_cast<CIFButton*>(FindControl(CONTROL_ZOOM_BUTTON));
    const char* pszTexture;
    if ( !m_bZoomedIn )
    {
        m_bZoomedIn = 1;
        pszTexture = "interface\\outer\\zoomout.ddj";
    }
    else
    {
        m_bZoomedIn = 0;
        pszTexture = "interface\\outer\\zoomin.ddj";
    }
    pZoom->SetPrimaryTextureName(LString(pszTexture), 0, 0);
    m_bCameraTargetChanged = 1;
}

// slot 10 (0x853990)
char CPSCharacterCreateEurope::OnCreate(int nParam)
{
    BSDebugOutput("CPSCharacterCreateEurope::OnCreate (%d)", nParam);

    // The five sliders: description mode = index, the control.
    static const int s_anSliderIds[SLIDER_COUNT] =
    {
        CONTROL_SLIDER_MODEL, CONTROL_SLIDER_HEIGHT, CONTROL_SLIDER_VOLUME, CONTROL_SLIDER_WEAPON,
        CONTROL_SLIDER_ARMOR,
    };
    SSliderSlot emptySlot = { 0, 0, NULL };
    m_vecSliders.resize(SLIDER_COUNT, emptySlot);
    for ( int i = 0; i < SLIDER_COUNT; ++i )
    {
        m_vecSliders.at(i).nDescriptionMode = i;
        m_vecSliders.at(i).pSlider = NULL;
        m_vecSliders.at(i).nControlId = s_anSliderIds[i];
    }
    m_nDescriptionMode = -1;
    m_bKeepWeaponDescription = 0;

    m_resource.SetResourceNameAndHash("resinfo\\pscharactercreate_europe.txt");
    m_resource.CreateControlsFromLayout(LString("CreateEurope"), this);
    m_resource.CreateControlsFromLayout(LString("Rotate"), FindControl(CONTROL_ROTATE_PANEL));
    m_resource.CreateControlsFromLayout(LString("Explain"), FindControl(CONTROL_EXPLAIN_PANEL));
    m_resource.CreateControlsFromLayout(LString("Custom"), FindControl(CONTROL_CUSTOM_PANEL));
    m_resource.CreateControlsFromLayout(LString("WCreate"), FindControl(CONTROL_CREATE_DIALOG));
    ScaleInterfaceToViewport(FindControl(CONTROL_FRAME_TOP), 0);
    ScaleInterfaceToViewport(FindControl(CONTROL_FRAME_BOTTOM), 0);
    ScaleInterfaceToViewport(FindControl(CONTROL_BLACK_FADE), 0);

    // The buttons under the bottom frame, the panels between the frames.
    RECT rcTop;
    FindControl(CONTROL_FRAME_TOP)->GetRect(&rcTop);       // {x, y, cx, cy}
    RECT rcBottom;
    FindControl(CONTROL_FRAME_BOTTOM)->GetRect(&rcBottom);
    int nTopFrameEnd = rcTop.bottom + rcTop.top;
    int yMiddle = nTopFrameEnd + ((rcBottom.top - nTopFrameEnd) >> 1);
    int xButtons = GetCurrentDisplayConfig()->nScreenWidth - 209;
    FindControl(CONTROL_CREATE_BUTTON)->MoveTo(xButtons, rcBottom.top + 27);
    FindControl(CONTROL_BACK_BUTTON)->MoveTo(xButtons + 104, rcBottom.top + 27);
    FindControl(CONTROL_CUSTOM_PANEL)->MoveTo(75, yMiddle - 155);
    FindControl(CONTROL_ROTATE_PANEL)->MoveTo(GetCurrentDisplayConfig()->nScreenWidth - 165, rcBottom.top - 69);
    POINT ptRotate;
    FindControl(CONTROL_ROTATE_PANEL)->GetPosition(&ptRotate);
    FindControl(CONTROL_EXPLAIN_PANEL)->MoveTo(ptRotate.x - 69, ptRotate.y - 270);
    SIZE sizeDialog;
    FindControl(CONTROL_CREATE_DIALOG)->GetSize(&sizeDialog);
    FindControl(CONTROL_CREATE_DIALOG)->MoveTo((GetCurrentDisplayConfig()->nScreenWidth - sizeDialog.cx) >> 1,
                                               (GetCurrentDisplayConfig()->nScreenHeight - sizeDialog.cy) >> 1);
    FindControl(CONTROL_LOG)->MoveTo(rcBottom.left + 26, rcBottom.top + 29);
    FindControl(CONTROL_LOG)->SetExtentAlias(GetCurrentDisplayConfig()->nScreenWidth - 26, 100);
    static_cast<CIFListCtrl*>(FindControl(CONTROL_LOG))->SetRowHeight(15);
    static_cast<CIFListCtrl*>(FindControl(CONTROL_DESCRIPTION_TEXT))->SetRowHeight(15);
    FindControl(CONTROL_PANEL_3)->SetVisible(0);
    FindControl(CONTROL_PANEL_5)->SetVisible(0);
    FindControl(CONTROL_CREATE_DIALOG)->SetVisible(0);
    CIFStatic* pDim = static_cast<CIFStatic*>(FindControl(CONTROL_DIM));
    pDim->SetOverlayColor(kBlackOverlay);
    pDim->SetVisible(0);
    static_cast<CIFStatic*>(FindControl(CONTROL_BLACK_FADE))->SetOverlayColor(kBlackOverlay);

    // The preview and its camera at rest.
    m_pPreview = static_cast<CIFCharacterWnd*>(FindControl(CONTROL_PREVIEW));
    m_pPreview->m_camera.vLookAt = kPreviewFocus;
    m_pPreview->m_camera.fPitch    = kPreviewTrack.x;
    m_pPreview->m_camera.fYaw      = kPreviewTrack.y;
    m_pPreview->m_camera.fRoll     = kPreviewTrack.z;
    m_pPreview->m_camera.fDistance = kPreviewTrack.w;
    static_cast<CIFEdit*>(FindControl(CONTROL_NAME_EDIT))->SetMaxLength(12);
    m_customInfo.m_pPreview = m_pPreview;

    // The sliders: the "Slider" layout under each, its buttons; the appearance sliders 0..4 at 2.
    for ( int i = 0; i < SLIDER_COUNT; ++i )
    {
        SSliderSlot& slot = m_vecSliders.at(i);
        slot.pSlider = static_cast<CIFSliderCtrl*>(FindControl(slot.nControlId));
        CIFSliderCtrl* pSlider = slot.pSlider;
        m_resource.CreateControlsFromLayout(LString("Slider"), pSlider);
        pSlider->BindSliderControls(static_cast<CIFButton*>(pSlider->GetChildById(CONTROL_SLIDER_DECREMENT)),
                                    static_cast<CIFButton*>(pSlider->GetChildById(CONTROL_SLIDER_INCREMENT)),
                                    static_cast<CIFButton*>(pSlider->GetChildById(CONTROL_SLIDER_THUMB)));
        pSlider->SetTrackLength(84);
        if ( i == DESCRIPTION_HEIGHT || i == DESCRIPTION_VOLUME )
        {
            pSlider->SetRange(0, 4, 1, TRUE);
            pSlider->SetPos(2, TRUE);
        }
    }

    g_World.SetCurrentRegion(kRegionId);
    m_fYaw = 0.0f;
    m_bZoomedIn = 0;
    m_fYawSpeed = 0.0f;
    m_bCameraTargetChanged = 0;
    m_nState = STATE_EDIT;
    g_pMainFrame->m_Camera.vLookAt = D3DXVECTOR3(335.0f, 140.0f, 1460.0f);
    m_pPreview->SetModelTransform(3.0f, 0.5f, 0.0f, 0.0f);
    m_pPreview->m_camera.fFovDegrees = 45.0f;
    m_bCreateConfirmed = 0;
    SetGender(1);
    FindControl(CONTROL_BLACK_FADE)->SetFadeMode(ALPHA_VISIBLE, 0, kFadeSeconds, 0.0f, 1);
    AdjustInputLockCount(1);
    return 1;
}

// slot 12 (0x8542D0)
void CPSCharacterCreateEurope::UpdateChildrenAndOrder()
{
    CPSOuterInterface::UpdateChildrenAndOrder();

    // The description follows the hovered slider.
    LList<CGWndBase*>::Type listHit;
    FindControl(CONTROL_CUSTOM_PANEL)->FindWindowsAtPoint(g_pControler->m_nMouseX, g_pControler->m_nMouseY, &listHit);
    for ( int i = 0; i < SLIDER_COUNT; ++i )
    {
        for ( LList<CGWndBase*>::Type::iterator it = listHit.begin(); it != listHit.end(); ++it )
        {
            if ( *it == m_vecSliders.at(i).pSlider && m_nDescriptionMode != i )
            {
                m_nDescriptionMode = i;
                UpdateDescription();
                break;
            }
        }
    }

    // The world camera turns slowly with the frame time.
    SGFXCamera& worldCamera = g_pMainFrame->m_Camera;
    worldCamera.fPitch    = 0.0f;
    worldCamera.fYaw      = (float)((double)g_dwFrameTime / 30000.0 + 0.39095500111579895);
    worldCamera.fRoll     = 0.0f;
    worldCamera.fDistance = 0.1f;
    g_World.UpdateWorld(&worldCamera);

    // The preview camera along its path.
    if ( m_previewCamera.curTime != m_previewCamera.duration )
    {
        m_previewCamera.Advance(g_fElapsedTime);
        SGFXCamera& camera = m_pPreview->m_camera;
        camera.vLookAt.x  = m_previewCamera.pos[0];
        camera.vLookAt.y  = m_previewCamera.pos[1];
        camera.vLookAt.z  = m_previewCamera.pos[2];
        camera.fPitch     = m_previewCamera.trackValue[0];
        camera.fYaw       = m_previewCamera.trackValue[1];
        camera.fRoll      = m_previewCamera.trackValue[2];
        camera.fDistance  = m_previewCamera.trackValue[3];
    }
    if ( m_bCameraTargetChanged )
    {
        m_bCameraTargetChanged = 0;
        if ( !m_bZoomedIn )
        {
            BlendCamera(1.0f, &kPreviewFocus, &kPreviewTrack);
        }
        else
        {
            D3DXVECTOR3 vFocus(m_vZoomTarget.x, m_pPreview->m_scaleBlend.m_target * m_vZoomTarget.y, m_vZoomTarget.z);
            BlendCamera(1.0f, &vFocus, &kZoomedTrack);
        }
    }

    // The model turns, slowing down.
    float fStep = m_fYawSpeed * 0.5f * g_fElapsedTime;
    float fApplied = fStep;
    if ( fabs(m_fYawSpeed) < fabs(fStep) )
        fApplied = m_fYawSpeed;
    m_fYaw = (float)(0.5 * (g_fElapsedTime * (m_fYawSpeed + m_fYawSpeed - fApplied)) + m_fYaw);
    m_fYawSpeed = m_fYawSpeed - fApplied;
    if ( fabs(m_fYawSpeed) < kRotateStopSpeed )
        m_fYawSpeed = 0.0f;
    m_pPreview->SetModelYaw((float)(m_fYaw / 180.0 * 3.140000104904175));
}

// 0x854790
int FindWideSubstring(const wchar_t* psz, const wchar_t* pszFind)
{
    const size_t nFind = wcslen(pszFind);
    if ( !*psz )
        return -1;
    const wchar_t* pch = psz;
    while ( wcsncmp(pch, pszFind, nFind) )
    {
        pch = CharNextW(pch);
        if ( !*pch )
            return -1;
    }
    return (int)((const char*)pch - (const char*)psz);
}
