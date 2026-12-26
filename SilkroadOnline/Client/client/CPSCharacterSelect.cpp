#include "NavMesh_new/RegionManagerBody.h"   // (winsock2.h before windows.h, as the other window users)
#include "CPSCharacterSelect.h"
#include "CPSCharacterSelect_SCharacterInfo.h"
#include <new>                                  // placement new
#include <stdio.h>                              // swprintf_s / sprintf_s
#include <string.h>                             // strcpy_s / strcat_s / wcscpy_s
#include <d3d9.h>                               // D3DRS_* / D3DTSS_*
#include "BSLib/BSDebug.h"                      // BSDebugOutput
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "EngineCommon/EngineMath.h"            // Vector3 / Matrix44 (the idol caption positions)
#include "SGWndRuntimeClass.h"
#include "CIFWnd.h"
#include "CIFStatic.h"                          // the remaining-time text (52)
#include "CIFGauge.h"                           // the HP / MP / remaining-time / loading bars
#include "CIFEdit.h"                            // the new-name edit (925)
#include "CIFListCtrl.h"                        // the text boxes (row heights), the unity text (901)
#include "CIFScrollBar.h"
#include "CIFVerticalScroll.h"                  // the unity text's scroll bar (902)
#include "CCameraWorking.h"                     // m_pCamera
#include "CGFXMainFrame.h"                      // g_pMainFrame: its camera, the next process
#include "CGFXVideo3d.h"                        // g_pCamera: the projection
#include "CRStateMgr.h"                         // g_RStateMgr (0x01112428)
#include "CGlobalObj.h"                         // g_GlobalObj: the object renderer
#include "IObjRenderer.h"
#include "ICompoundObj.h"
#include "CCompoundObj.h"                       // SCompoundBounds
#include "Landscape/MapEngine/SWorld.h"         // g_World
#include "gfx/gfxmainframe/FrameTime.h"         // g_fElapsedTime / g_dwElapsedTime
#include "client/ClientNet.h"                   // g_pClientNet
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer
#include "CGame.h"                              // g_Game, SendNetMessage / BeginNetRequest, GetCurrentDisplayConfig
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CGEffSoundBody.h"                     // g_pSoundBody
#include "CControler.h"                         // g_szScreenShotTag
#include "client.h"                             // g_szServerName / g_szCharacterName
#include "StringConvert.h"                      // WideToLString
#include "CPSCharacterCreateEurope.h"           // g_CPSCharacterCreateEuropeRuntimeClass, FindWideSubstring
#include "CPSCharacterCreateChina.h"            // g_CPSCharacterCreateChinaRuntimeClass
#include "CCharacterDependentData.h"            // g_charDependentData (the party item mode)
#include "Data/RefShopLookups.h"                // g_GlobalDataManager: the object records

// 0x00EED914 (registered at 0xD74E30): "CPSCharacterSelect", sizeof 0x230, base CPSOuterInterface.
SGWndRuntimeClass g_CPSCharacterSelectRuntimeClass("CPSCharacterSelect", CPSCharacterSelect::CreateObject,
                                                   CPSCharacterSelect::DestroyObject,
                                                   &g_CPSOuterInterfaceRuntimeClass, sizeof(CPSCharacterSelect), 0);

// Runtime-class records (defined with the class registration).
extern SGWndRuntimeClass g_CPSQuitRuntimeClass;                    // 0x00EED894
extern SGWndRuntimeClass g_CPSMissionRuntimeClass;                 // 0x00EED874  the game
extern SGWndRuntimeClass g_CPSTitleRuntimeClass;                   // 0x00EEDBC4
// 0xDD76B8: the CPSCharacterSelect message map {base map 0xE08E2C (CObjChild's), entries 0xEC2E90}; the
// entry table is filled by the dynamic initializer 0xD74E60 and walked by CObjChild::DispatchMessageToHandlers
// 0xB92790 (entries listed in CPSCharacterSelect.h).
BEGIN_MSGMAP(CPSCharacterSelect, CObjChild)
    MSGMAP_ENTRY(0x102, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CPSCharacterSelect::OnChar)   // 0x854A80
    MSGMAP_ENTRY(0x1, 0x0, 17, 17, MSGSIG_V, CPSCharacterSelect::OnCancelCreation)              // 0x85DE20
    MSGMAP_ENTRY(0x1, 0x0, 16, 16, MSGSIG_V, CPSCharacterSelect::OnCancelEntry)                 // 0x85DE30
    MSGMAP_ENTRY(0x1, 0x0, 25, 25, MSGSIG_V, CPSCharacterSelect::OnRestoreClicked)              // 0x858B30
    MSGMAP_ENTRY(0x1, 0x0, 15, 15, MSGSIG_V, CPSCharacterSelect::OnDeleteClicked)               // 0x858B40
    MSGMAP_ENTRY(0x1, 0x0, 14, 14, MSGSIG_V, CPSCharacterSelect::OnStartClicked)                // 0x858BF0
    MSGMAP_ENTRY(0x1, 0x0, 13, 13, MSGSIG_V, CPSCharacterSelect::OnBackClicked)                 // 0x85DE40
    MSGMAP_ENTRY(0x1, 0x0, 12, 12, MSGSIG_V, CPSCharacterSelect::OnCreateCharacterClicked)      // 0x85DE50
    MSGMAP_ENTRY(0x1, 0x0, 42, 42, MSGSIG_V, CPSCharacterSelect::ConfirmDeleteOrRestore)        // 0x858C00
    MSGMAP_ENTRY(0x1, 0x0, 43, 43, MSGSIG_V, CPSCharacterSelect::OnCancelDeleteConfirm)         // 0x858E30
    MSGMAP_ENTRY(0x8064, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CPSCharacterSelect::OnFadeNotify)   // 0x8548B0
    MSGMAP_ENTRY(0x1, 0x0, 902, 902, MSGSIG_V, CPSCharacterSelect::OnUnityServerCloseClicked)   // 0x854A40
    MSGMAP_ENTRY(0x1, 0x0, 927, 927, MSGSIG_V, CPSCharacterSelect::OnConfirmRename)             // 0x859060
    MSGMAP_ENTRY(0x1, 0x0, 928, 928, MSGSIG_V, CPSCharacterSelect::CancelRename)                // 0x85E4F0
    MSGMAP_ENTRY(0x1, 0x0, 926, 926, MSGSIG_V, CPSCharacterSelect::RequestRenameValidation)     // 0x857B40
    MSGMAP_ENTRY(0x1, 0x0, 942, 942, MSGSIG_V, CPSCharacterSelect::HideNameDuplicate)           // 0x854A50
    MSGMAP_ENTRY(0x1, 0x0, 45, 45, MSGSIG_V, CPSCharacterSelect::PreviousPage)                  // 0x860310
    MSGMAP_ENTRY(0x1, 0x0, 46, 46, MSGSIG_V, CPSCharacterSelect::NextPage)                      // 0x860450
END_MSGMAP()

// 0x00EED9B8: the unity-server window is active (CPSTitle::LoadServerList found
// event\unity_server.txt).
int g_bUnityServer = 0;

// --- unported callees ---
#include "BSLib/Util/StringCheck.h"   // CStringCheck: the name / text filters
#include "TextUtil.h"                   // SanitizeQuotesAndSemicolon

// --- statics ---
BYTE CPSCharacterSelect::s_bySelectedCharacter = CPSCharacterSelect::NO_SELECTION;   // 0xEC2D60

#ifdef CLIENT_CHARSELECT_DOUBLE_CLICK
// Not in the original: a double click on a character starts the game, as the Start button. The
// first click chooses the character (the camera starts moving to it); the window class has
// CS_DBLCLKS, so the second click comes as WM_LBUTTONDBLCLK (Windows checks the double-click time
// and distance) and sends the join request at once, without waiting for the camera (not for a
// character being deleted or one that must be renamed first). The screen is disabled while the
// camera moves, so the double click comes from CGame::OnInputEvent, not DispatchInputTree.
namespace
{
    BYTE s_byFirstClickCharacter = CPSCharacterSelect::NO_SELECTION;   // chosen by the last click
}

// The focused character may start: not one being deleted, not one that must be renamed first.
static bool CanStartSelected(CPSCharacterSelect::SCharacterInfo* pInfo)
{
    return pInfo && !pInfo->m_entry.bDeleting && !pInfo->m_bMustRename && !pInfo->m_bGuildMustRename;
}
#endif
BYTE CPSCharacterSelect::s_bCameraPathActive   = 1;                                 // 0xEC2D61
int  CPSCharacterSelect::s_nHoveredRace        = -1;                                // 0xEC2D64
int  CPSCharacterSelect::s_nChosenRace         = -1;                                // 0xEC2D68

// 0xEC2D88 / 0xEC2DC8 (filled by the dynamic initializers 0xD74A80 / 0xD74B80): time, position,
// pitch / yaw / roll / distance.
CPSCharacterSelect::SCameraKey CPSCharacterSelect::s_aRowCameraKeys[2] =
{
    { 0.0f, D3DXVECTOR3(60.0f, -15.0f, 700.0f), { 0.1f, 3.0f, 0.0f, 30.0f } },
    { 5.0f, D3DXVECTOR3(60.0f, -15.0f, 660.0f), { 0.1f, 3.0f, 0.0f, 30.0f } },
};
CPSCharacterSelect::SCameraKey CPSCharacterSelect::s_aRaceCameraKeys[4] =
{
    {  0.0f, D3DXVECTOR3( 60.0f, -15.0f, 660.0f), {  0.1f,  3.0f,  0.0f, 30.0f } },
    {  5.0f, D3DXVECTOR3(100.0f,   0.0f, 625.0f), { -0.1f,  2.2f,  0.0f, 30.0f } },
    { 10.0f, D3DXVECTOR3(150.0f, -10.0f, 642.0f), { -0.01f, 1.8f,  0.0f, 30.0f } },
    { 15.0f, D3DXVECTOR3(165.2f, -33.9f, 640.3f), {  0.62f, 2.53f, 0.0f, 30.0f } },
};
// 0xEC2E48 / 0xEC2E58 (0xD74DB0 / 0xD74DF0; the yaws are static data).
CPSCharacterSelect::SSlotPlacement CPSCharacterSelect::s_slotFirst = { D3DXVECTOR3(95.0f, -27.6f, 654.0f), 3.2f };
CPSCharacterSelect::SSlotPlacement CPSCharacterSelect::s_slotLast  = { D3DXVECTOR3(29.0f, -27.6f, 644.0f), 3.35f };
// 0xEED8F4 / 0xEED904 (atexit 0xD74D90 / 0xD74DA0).
LVector<CPSCharacterSelect::SSlotPlacement>::Type CPSCharacterSelect::s_vecSlotPlacements;
LVector<D3DXVECTOR3>::Type                        CPSCharacterSelect::s_vecLabelPositions;
// 0xDD76A8
const int CPSCharacterSelect::s_aRenameMarkerIds[CPSCharacterSelect::CHARACTERS_PER_PAGE] = { 47, 48, 49, 51 };

namespace
{
    const char* const kSourceFile = "D:\\vss-od\\Silkroad\\Client\\client\\PSCharacterSelect.cpp";

    // Controls of resinfo\pscharacterselect.txt.
    enum
    {
        CONTROL_FRAME_TOP           = 1,
        CONTROL_FRAME_BOTTOM        = 2,
        CONTROL_ROW_CAPTION         = 3,
        CONTROL_RACE_CAPTION        = 4,
        CONTROL_CHINA_CAPTION       = 9,
        CONTROL_HIDDEN_10           = 10,
        CONTROL_EUROPE_CAPTION      = 11,
        CONTROL_CREATE_BUTTON       = 12,
        CONTROL_BACK_BUTTON         = 13,
        CONTROL_START_BUTTON        = 14,
        CONTROL_DELETE_BUTTON       = 15,
        CONTROL_CANCEL_BUTTON       = 16,
        CONTROL_RACE_CANCEL_BUTTON  = 17,
        CONTROL_INFO_WINDOW         = 18,
        CONTROL_DIM                 = 19,
        CONTROL_CONFIRM_WINDOW      = 20,
        CONTROL_BLACK_FADE          = 21,
        CONTROL_CHINA_LOADING       = 22,
        CONTROL_LOADING_FRAME       = 23,
        CONTROL_LOADING_GAUGE       = 24,
        CONTROL_RESTORE_BUTTON      = 25,
        CONTROL_REMAIN_WINDOW       = 26,
        CONTROL_LOADING_TEXT        = 27,
        CONTROL_EUROPE_LOADING      = 28,
        CONTROL_INFO_NAME           = 31,
        CONTROL_INFO_HP             = 32,
        CONTROL_INFO_MP             = 33,
        CONTROL_INFO_EXP            = 34,
        CONTROL_INFO_STAT_POINTS    = 35,
        CONTROL_INFO_LEVEL          = 36,
        CONTROL_INFO_NAME2          = 41,
        CONTROL_CONFIRM_BUTTON      = 42,
        CONTROL_CONFIRM_TEXT        = 44,
        CONTROL_PREV_PAGE           = 45,
        CONTROL_NEXT_PAGE           = 46,
        CONTROL_MARKER_SIZE         = 47,   // the first rename marker; its size centres them all
        CONTROL_PAGE_TEXT           = 50,
        CONTROL_REMAIN_TEXT         = 52,
        CONTROL_REMAIN_GAUGE        = 53,
        CONTROL_INFO_TEXT_1         = 200,
        CONTROL_INFO_TEXT_2         = 201,
        CONTROL_LOG                 = 500,
        CONTROL_UNITY_BUTTON        = 501,
        CONTROL_UNITY_WINDOW        = 900,
        CONTROL_UNITY_TEXT          = 901,
        CONTROL_UNITY_SCROLL        = 902,
        CONTROL_UNITY_SCROLLBAR     = 904,
        CONTROL_RENAME_WINDOW       = 920,
        CONTROL_RENAME_TITLE        = 921,
        CONTROL_RENAME_OLD_LABEL    = 922,
        CONTROL_RENAME_NEW_LABEL    = 923,
        CONTROL_RENAME_OLD_NAME     = 924,
        CONTROL_RENAME_EDIT         = 925,
        CONTROL_RENAME_EXPLANATION  = 929,
        CONTROL_NAME_IN_USE_WINDOW  = 940,
        CONTROL_NAME_IN_USE_TEXT    = 941,
    };

    // Client -> agent server requests.
    enum
    {
        OPCODE_JOIN             = 0x7001,
        OPCODE_CHARACTER        = 0x7007,
        OPCODE_RENAME           = 0x7450,
        OPCODE_JOIN_ACK         = 0xB001,
        OPCODE_CHARACTER_ACK    = 0xB007,
        OPCODE_RENAME_ACK       = 0xB450,
        OPCODE_NOTICE           = 0xFFC,
    };
    // 0x7007 / 0xB007 actions.
    enum
    {
        CHARACTER_LIST          = 2,
        CHARACTER_DELETE        = 3,
        CHARACTER_CHECK_NAME    = 4,
        CHARACTER_RESTORE       = 5,
        CHARACTER_RELOAD        = 6,
    };
    // 0x7450 / 0xB450 actions.
    enum
    {
        RENAME_CHARACTER_NAME   = 1,
        RENAME_GUILD_NAME       = 2,
        RENAME_CHECK_GUILD_NAME = 3,
    };
    const WORD ERROR_NAME_DISAPPROVED = 0x410;

    const int   ANIM_IDLE           = 0;
    const int   ANIM_DELETE_START   = 13;
    const int   ANIM_DELETE_WAITING = 14;
    const int   ANIM_RESTORE        = 15;
    const BYTE  ALPHA_VISIBLE       = 0xFF;
    const BYTE  ALPHA_DELETING      = 0xCC;
    const float kFadeSeconds        = 0.5f;
    const float kSlowFadeSeconds    = 5.0f;
    const DWORD kBlackOverlay       = 0xFF000000;
    const WORD  kSelectRegionId     = 0x6951;
    const DWORD kDeleteWaitMinutes  = 10080;   // seven days

    const wchar_t* GetUiText(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    // The time a label / model fade takes: half a second for the full range.
    float FadeTime(int nRange)
    {
        return (float)((double)nRange * 0.5 / 255.0);
    }
}

// 0x860820
CPSCharacterSelect::CPSCharacterSelect()   // : CPSOuterInterface(), CAnimationCallback(); the lists and models
{
    m_bRaceClicked = 0;
    m_pLizardAnimation = NULL;
    ClearCharacterLists();
    m_bySelectAction = SELECT_NONE;
    s_bySelectedCharacter = NO_SELECTION;
}

// 0x860950
CPSCharacterSelect* CPSCharacterSelect::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CPSCharacterSelect));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CPSCharacterSelect();
}

// 0x854770
void CPSCharacterSelect::DestroyObject(CPSCharacterSelect* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CPSCharacterSelect();
        MemCacheFree(pObject);
    }
}

// slot 2 real destructor body (0x8606C0): the box and the idols, the sort map, the two lists, then
// ~CPSOuterInterface (all member destructors).
CPSCharacterSelect::~CPSCharacterSelect()
{
}

// slot 0 (0x860800)
void* CPSCharacterSelect::GetClassMetadataAddress()
{
    return &g_CPSCharacterSelectRuntimeClass;
}

// slot 1 (0x860810): the dword at record+0x0C (0x00EED920).
INT_PTR CPSCharacterSelect::GetClassMetadataValue()
{
    return (INT_PTR)g_CPSCharacterSelectRuntimeClass.pParent;
}

// slot 3 (0x854850)
void* CPSCharacterSelect::GetSharedDispatchMetadata()
{
    return &g_CPSCharacterSelectMessageMap;
}

// CAnimationCallback slot 0 (0x8548A0)
int CPSCharacterSelect::OnAnimationEvent(int /*nParam1*/, INT_PTR /*nParam2*/, int /*nParam3*/)
{
    return 0;
}

CIFWnd* CPSCharacterSelect::FindControl(int nControlId)
{
    return m_resource.FindValueByKey(nControlId, true);
}

// 0x854860
void CPSCharacterSelect::FadeControl(CIFWnd* pWnd, BYTE byAlpha, float fSeconds, BYTE byMode)
{
    pWnd->SetFadeMode(pWnd->m_currentAlpha, byAlpha, fSeconds, 0.0f, byMode);
}

void CPSCharacterSelect::ApplyCameraToMainFrame()
{
    SGFXCamera& camera = g_pMainFrame->m_Camera;
    camera.vLookAt.x = m_pCamera->pos[0];
    camera.vLookAt.y = m_pCamera->pos[1];
    camera.vLookAt.z = m_pCamera->pos[2];
    camera.fPitch    = m_pCamera->trackValue[0];
    camera.fYaw      = m_pCamera->trackValue[1];
    camera.fRoll     = m_pCamera->trackValue[2];
    camera.fDistance = m_pCamera->trackValue[3];
}

CPSCharacterSelect::SCharacterInfo* CPSCharacterSelect::GetSelectedCharacter()
{
    return m_vecSorted.at(s_bySelectedCharacter);
}

int CPSCharacterSelect::GetPageCharacterCount() const
{
    if ( !m_byCharacterCount )
        return 0;
    if ( m_byPage + 1 >= m_byPageCount )
        return (m_byCharacterCount - 1) % CHARACTERS_PER_PAGE + 1;
    return CHARACTERS_PER_PAGE;
}

void CPSCharacterSelect::PlaceRenameMarkers(int nCount)
{
    SIZE sizeMarker;
    FindControl(CONTROL_MARKER_SIZE)->GetSize(&sizeMarker);
    for ( int i = 0; i < nCount; ++i )
    {
        UINT nIndex = i + CHARACTERS_PER_PAGE * m_byPage;
        CIFWnd* pMarker = FindControl(s_aRenameMarkerIds[i]);
        const D3DXVECTOR3& vLabel = s_vecLabelPositions.at(nIndex);
        pMarker->MoveTo((int)vLabel.x - (sizeMarker.cx >> 1), (int)vLabel.y + 30);
    }
}

// 0x8560E0
void CPSCharacterSelect::RequestCharacterList()
{
    if ( BeginNetRequest(OPCODE_CHARACTER, FALSE) )
    {
        CMsgStreamBuffer msg(OPCODE_CHARACTER);
        BYTE byAction = CHARACTER_LIST;
        msg << byAction;
        SendNetMessage(&msg);
    }
    AdjustInputLockCount(1);
}

// 0x856530
void CPSCharacterSelect::SetRenameDialogVisible(BYTE bShow, LWString strName)
{
    if ( !bShow )
    {
        FadeControl(FindControl(CONTROL_RENAME_WINDOW), 0, kFadeSeconds, 1);
        FindControl(CONTROL_DIM)->SetFadeMode(128, 0, kFadeSeconds, 0.0f, 1);
        g_pSoundBody->PlayUiSound(L"snd_window_close");
        AdjustInputLockCount(0);
        return;
    }

    CIFWnd* pOldLabel    = FindControl(CONTROL_RENAME_OLD_LABEL);
    CIFWnd* pNewLabel    = FindControl(CONTROL_RENAME_NEW_LABEL);
    CIFWnd* pTitle       = FindControl(CONTROL_RENAME_TITLE);
    CIFWnd* pExplanation = FindControl(CONTROL_RENAME_EXPLANATION);
    FindControl(CONTROL_RENAME_EDIT)->SetText(L"");
    static_cast<CIFEdit*>(FindControl(CONTROL_RENAME_EDIT))->SetMaxLength(12);
    static_cast<CIFListCtrl*>(pExplanation)->SetRowHeight(15);
    if ( m_nRenameReason == RENAME_CHARACTER )
    {
        pTitle->SetText(GetUiText(L"UIIT_PAG_UNITY_SERVER_ID_CHANGE"));
        pExplanation->SetText(GetUiText(L"UIIT_STT_UNITY_SERVER_ID_CHANGE_EXPLANATION"));
        pOldLabel->SetText(GetUiText(L"UIIT_STT_UNITY_SERVER_EXISTING_ID"));
        pNewLabel->SetText(GetUiText(L"UIIT_STT_UNITY_SERVER_CHANGE_ID"));
    }
    else if ( m_nRenameReason == RENAME_GUILD )
    {
        pTitle->SetText(GetUiText(L"UIIT_PAG_UNITY_SERVER_GUILD_NAME_CHANGE"));
        pExplanation->SetText(GetUiText(L"UIIT_STT_UNITY_SERVER_GUILD_NAME_CHANGE_EXPLANATION"));
        pOldLabel->SetText(GetUiText(L"UIIT_STT_UNITY_SERVER_EXISTING_GUILD_NAME"));
        pNewLabel->SetText(GetUiText(L"UIIT_STT_UNITY_SERVER_CHANGE_GUILD_NAME"));
    }
    FadeControl(FindControl(CONTROL_RENAME_WINDOW), 255, kFadeSeconds, 1);
    FindControl(CONTROL_RENAME_OLD_NAME)->SetText(strName.c_str());
    if ( m_nState != STATE_FOCUSED )
    {
        FindControl(CONTROL_DIM)->SetFadeMode(0, 128, kFadeSeconds, 0.0f, 1);
        g_pSoundBody->PlayUiSound(L"snd_window_open");
    }
    AdjustInputLockCount(0);
}

// 0x856DA0
bool CPSCharacterSelect::ValidateNewCharacterName()
{
    CStringCheck* pFilter = g_Game.m_pStringCheck;   // 0x4F9C90 (inline)
    LWString strName(FindControl(CONTROL_RENAME_EDIT)->GetText());
    LString strNameA = WideToLString(strName);
    int nLength = (int)strNameA.size();
    if ( (UINT)(nLength - 2) > 10 )
    {
        m_nState = STATE_FOCUSED;
        ShowLocalizedMessageBox(L"UIO_MSG_ERROR_CHARACTER_NAME");
        return false;
    }
    if ( pFilter->IsAllowedName(strName) )
        return true;
    m_nState = STATE_FOCUSED;
    ShowLocalizedMessageBox(L"UIO_MSG_ERROR_CHARACTER_WRONGSTRING");
    return false;
}

// 0x857B40 (command 926)
void CPSCharacterSelect::RequestRenameValidation()
{
    if ( FindControl(CONTROL_NAME_IN_USE_WINDOW)->IsVisible() == 1 )
        return;
    CStringCheck* pFilter = g_Game.m_pStringCheck;   // 0x4F9C90 (inline)
    LWString strName(FindControl(CONTROL_RENAME_EDIT)->GetText());
    LString strNameA = WideToLString(strName);
    if ( m_nRenameReason == RENAME_CHARACTER )
    {
        if ( !ValidateNewCharacterName() )
            return;
        if ( BeginNetRequest(OPCODE_CHARACTER, FALSE) )
        {
            CMsgStreamBuffer msg(OPCODE_CHARACTER);
            BYTE byAction = CHARACTER_CHECK_NAME;
            msg << byAction;
            msg.WriteString(strNameA.c_str());
            SendNetMessage(&msg);
        }
    }
    else if ( m_nRenameReason == RENAME_GUILD )
    {
        if ( !pFilter->IsAllowedName(strName) )
        {
            m_nState = STATE_FOCUSED;
            ShowLocalizedMessageBox(L"UIIT_MSG_GUILD_NOT_CREATE");
            return;
        }
        if ( BeginNetRequest(OPCODE_RENAME, FALSE) )
        {
            CMsgStreamBuffer msg(OPCODE_RENAME);
            BYTE byAction = RENAME_CHECK_GUILD_NAME;
            msg << byAction;
            msg.WriteString(strNameA.c_str());
            SendNetMessage(&msg);
        }
    }
}

// 0x858E50
void CPSCharacterSelect::UpdatePageControls()
{
    if ( m_nState != STATE_LAYOUT && m_nState != STATE_SELECT && m_nState != STATE_UNFOCUS
         && m_nState != STATE_INTRO && m_nState != STATE_RACE_CANCEL )
        return;

    FadeControl(FindControl(CONTROL_PREV_PAGE), m_byPage ? 255 : 0, kFadeSeconds, 1);
    FadeControl(FindControl(CONTROL_NEXT_PAGE), m_byPage + 1 >= m_byPageCount ? 0 : 255, kFadeSeconds, 1);
    if ( m_byCharacterCount > CHARACTERS_PER_PAGE )
    {
        wchar_t szText[128];
        swprintf_s(szText, 128, L"[ %d / %d ]", m_byPage + 1, m_byPageCount);
        CIFWnd* pPageText = FindControl(CONTROL_PAGE_TEXT);
        pPageText->SetText(szText);
        FadeControl(pPageText, 255, kFadeSeconds, 1);
    }
    for ( int i = 0; i < CHARACTERS_PER_PAGE; ++i )
    {
        int nIndex = i + CHARACTERS_PER_PAGE * m_byPage;
        if ( nIndex >= m_byCharacterCount )
            continue;
        SCharacterInfo* pInfo = m_vecSorted[nIndex];
        CIFWnd* pMarker = FindControl(s_aRenameMarkerIds[i]);
        bool bMustRename = FindWideSubstring(pInfo->m_entry.strName.c_str(), L"@") != -1;
        FadeControl(pMarker, bMustRename ? 255 : 0, kFadeSeconds, 1);
    }
}

// 0x85AFF0
void CPSCharacterSelect::ProjectLabelPositions(CGFXVideo3d* pCamera)
{
    s_vecLabelPositions.clear();
    for ( UINT i = 0; i < s_vecSlotPlacements.size(); ++i )
    {
        D3DXVECTOR3 vPosition = s_vecSlotPlacements[i].vPosition;
        D3DXVECTOR3 vScreen;
        pCamera->ProjectVertices(false, &vScreen, NULL, &vPosition, 1);
        // Every label after the first one stands on the first one's row.
        if ( !s_vecLabelPositions.empty() )
            vScreen.y = s_vecLabelPositions[0].y;
        s_vecLabelPositions.push_back(vScreen);
    }
}

// 0x85A8C0
int CPSCharacterSelect::DispatchEnabledPhases()
{
    if ( m_nState == STATE_CREATING )
        return 0;

    g_World.Draw(0);
    g_RStateMgr.SetRenderState(D3DRS_LIGHTING, 1);
    g_RStateMgr.SetRenderState(D3DRS_FOGENABLE, 1);
    g_RStateMgr.SetRenderState(D3DRS_ZENABLE, 1);

    IObjRenderer* pRenderer = g_GlobalObj.GetRenderer();
    int nOnPage = GetPageCharacterCount();
    UINT nIndex = CHARACTERS_PER_PAGE * m_byPage;
    for ( int i = 0; i < nOnPage; ++i, ++nIndex )
    {
        SCharacterInfo* pInfo = m_vecSorted[nIndex];
        if ( !pInfo->m_modelAlpha.GetCurrent() )
            continue;
        pRenderer->QueueRenderItem(pInfo->m_pAnim, NULL);
        if ( !pInfo->m_labelAlpha.GetCurrent() )
            continue;
        // The name label stands over the head.
        D3DXVECTOR3 vHead = s_vecSlotPlacements[nIndex].vPosition;
        float fHeight = pInfo->m_pAnim->GetResourceInfoFlags() ? 19.0f : 20.0f;
        vHead.y = (float)(pInfo->GetBodyScale() * fHeight + vHead.y);
        D3DXVECTOR3 vScreen;
        g_pCamera->ProjectVertices(false, &vScreen, NULL, &vHead, 1);
        pInfo->m_nameLabel.RenderBackground(&vScreen, pInfo->m_labelAlpha.GetCurrent());
    }

    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
    pRenderer->ResetAlphaTestState();
    pRenderer->RenderQueue();
    pRenderer->ResetQueue();
    for ( int i = 0; i < RACE_COUNT; ++i )
        pRenderer->QueueRenderItem(m_aIdols[i].m_pAnim, NULL);
    pRenderer->QueueRenderItem(m_box.m_pAnim, NULL);
    if ( m_bLizardPlaying >= 1 )
        pRenderer->QueueRenderItem(m_aIdols[RACE_COUNT].m_pAnim, NULL);
    pRenderer->ResetAlphaTestState();
    pRenderer->RenderQueue();
    pRenderer->ResetQueue();
    return 0;
}

// slot 11 (0x85B100)
char CPSCharacterSelect::OnDestroy()
{
    for ( int i = 0; i < m_byCharacterCount; ++i )
    {
        if ( m_vecSorted[i] )
            delete m_vecSorted[i];
    }
    m_vecSorted.clear();
    s_vecSlotPlacements.clear();
    s_vecLabelPositions.clear();
    return 1;
}

// 0x85B1F0
void CPSCharacterSelect::ResetSelectionView()
{
    FadeControl(FindControl(CONTROL_ROW_CAPTION), 255, kFadeSeconds, 0);
    FindControl(CONTROL_RACE_CAPTION)->SetVisible(0);
    m_apRaceWnd[0]->SetVisible(0);
    m_apRaceWnd[1]->SetVisible(0);
    CIFWnd* pCreate = FindControl(CONTROL_CREATE_BUTTON);
    FadeControl(pCreate, 255, kFadeSeconds, 0);
    POINT ptCreate;
    pCreate->GetPosition(&ptCreate);
    pCreate->MoveToAlias(ptCreate.x, ptCreate.y);
    CIFWnd* pBack = FindControl(CONTROL_BACK_BUTTON);
    FadeControl(pBack, 255, kFadeSeconds, 0);
    POINT ptBack;
    pBack->GetPosition(&ptBack);
    pBack->MoveToAlias(ptBack.x, ptBack.y);
    FindControl(CONTROL_RACE_CANCEL_BUTTON)->SetVisible(0);

    m_pCamera->Reset();
    for ( int i = 0; i < 2; ++i )
        m_pCamera->AddKey((float)i + (float)i, s_aRowCameraKeys[i].vPosition, s_aRowCameraKeys[i].afTrack);
    ApplyCameraToMainFrame();
    m_pCamera->duration = 2.0f;
    m_nState = STATE_INTRO;
    AdjustInputLockCount(1);
}

// 0x85B400
void CPSCharacterSelect::ClearCharacterLists()
{
    s_vecSlotPlacements.clear();
    s_vecLabelPositions.clear();
    m_byCharacterCount = 0;
    m_byPageCount = 0;
    m_byPage = 0;
    for ( UINT i = 0; i < m_vecCharacters.size(); ++i )
    {
        if ( m_vecCharacters[i] )
            delete m_vecCharacters[i];
    }
    m_vecSorted.clear();
    m_vecCharacters.clear();
}

// 0x85B560
void CPSCharacterSelect::LeaveToTitle()
{
    FindControl(CONTROL_BLACK_FADE)->SetFadeMode(0, 255, kFadeSeconds, 0.0f, 1);
    m_pCamera->Reset();
    for ( int i = 1; i > -1; --i )
        m_pCamera->AddKey((float)i + (float)i, s_aRowCameraKeys[1 - i].vPosition, s_aRowCameraKeys[1 - i].afTrack);
    ApplyCameraToMainFrame();
    m_pCamera->duration = 2.0f;
    m_nState = STATE_LEAVE;
    AdjustInputLockCount(1);
}

// 0x85B680
void CPSCharacterSelect::SetSelectedCharacter(BYTE bEnter)
{
    if ( bEnter )
    {
        FadeControl(FindControl(CONTROL_CREATE_BUTTON), 0, kFadeSeconds, 1);
        FadeControl(FindControl(CONTROL_BACK_BUTTON), 0, kFadeSeconds, 1);
        FadeControl(FindControl(CONTROL_PREV_PAGE), 0, kFadeSeconds, 1);
        FadeControl(FindControl(CONTROL_NEXT_PAGE), 0, kFadeSeconds, 1);
        for ( int i = 0; i < CHARACTERS_PER_PAGE; ++i )
            FadeControl(FindControl(s_aRenameMarkerIds[i]), 0, kFadeSeconds, 1);
        FadeControl(FindControl(CONTROL_PAGE_TEXT), 0, kFadeSeconds, 1);
        FadeControl(FindControl(CONTROL_CANCEL_BUTTON), 255, kFadeSeconds, 1);
        FadeControl(FindControl(CONTROL_INFO_WINDOW), 255, kFadeSeconds, 1);

        CIFWnd* pName = FindControl(CONTROL_INFO_NAME);
        LWString strName;
        strName.assign(GetSelectedCharacter()->m_entry.strName, 0, LWString::npos);
        pName->SetText(strName.c_str());
        FindControl(CONTROL_INFO_NAME2)->SetText(strName.c_str());

        CIFGauge* pHp = static_cast<CIFGauge*>(FindControl(CONTROL_INFO_HP));
        float fHp = GetSelectedCharacter()->m_fHpRatio;
        pHp->m_fCurrent = fHp;
        pHp->m_fTarget = fHp;
        CIFGauge* pMp = static_cast<CIFGauge*>(FindControl(CONTROL_INFO_MP));
        float fMp = GetSelectedCharacter()->m_fMpRatio;
        pMp->m_fCurrent = fMp;
        pMp->m_fTarget = fMp;

        wchar_t szText[256];
        CIFWnd* pExp = FindControl(CONTROL_INFO_EXP);
        swprintf_s(szText, 256, L"%.2f%%", (double)GetSelectedCharacter()->m_fExpPercent);
        pExp->SetText(szText);
        CIFWnd* pStatPoints = FindControl(CONTROL_INFO_STAT_POINTS);
        swprintf_s(szText, 256, L"%d", GetSelectedCharacter()->m_entry.wStatPoints);
        pStatPoints->SetText(szText);
        CIFWnd* pLevel = FindControl(CONTROL_INFO_LEVEL);
        swprintf_s(szText, 256, L"%d", GetSelectedCharacter()->m_entry.byLevel);
        pLevel->SetText(szText);

        // The crash dump names: "<server>:<character>".
        wcscpy_s(g_szCharacterName, 128, GetSelectedCharacter()->m_entry.strName.c_str());
        strcpy_s(g_szScreenShotTag, 128, WideToLString(g_szServerName).c_str());
        strcat_s(g_szScreenShotTag, 128, ":");
        strcat_s(g_szScreenShotTag, 128, WideToLString(g_szCharacterName).c_str());
    }
    else if ( GetSelectedCharacter()->m_entry.bDeleting )
    {
        FadeControl(FindControl(CONTROL_START_BUTTON), 0, kFadeSeconds, 1);
        FadeControl(FindControl(CONTROL_DELETE_BUTTON), 0, kFadeSeconds, 1);
    }
    else
    {
        FadeControl(FindControl(CONTROL_RESTORE_BUTTON), 0, kFadeSeconds, 1);
    }

    if ( GetSelectedCharacter()->m_entry.bDeleting )
    {
        FadeControl(FindControl(CONTROL_RESTORE_BUTTON), 255, kFadeSeconds, 1);
        FadeControl(FindControl(CONTROL_REMAIN_WINDOW), 255, kFadeSeconds, 1);
        m_dwShownMinutes = (DWORD)-1;
        ShowLocalizedMessageBox(L"UIO_STT_CHAR_DEL_WAITING");
    }
    else
    {
        FadeControl(FindControl(CONTROL_START_BUTTON), 255, kFadeSeconds, 1);
        FadeControl(FindControl(CONTROL_DELETE_BUTTON), 255, kFadeSeconds, 1);
        FadeControl(FindControl(CONTROL_REMAIN_WINDOW), 0, kFadeSeconds, 1);
    }

    // The camera: from where it is to the character.
    D3DXVECTOR3 vPosition(m_pCamera->pos[0], m_pCamera->pos[1], m_pCamera->pos[2]);
    float afTrack[4] = { m_pCamera->trackValue[0], m_pCamera->trackValue[1], m_pCamera->trackValue[2],
                         m_pCamera->trackValue[3] };
    m_pCamera->Reset();
    m_pCamera->AddKey(0.0f, vPosition, afTrack);
    float afTargetTrack[4];
    if ( m_bySelectAction == SELECT_LIST_REFRESHED )
    {
        const SGFXCamera& camera = g_pMainFrame->m_Camera;
        vPosition = camera.vLookAt;
        afTargetTrack[0] = camera.fPitch;
        afTargetTrack[1] = camera.fYaw;
        afTargetTrack[2] = camera.fRoll;
        afTargetTrack[3] = camera.fDistance;
    }
    else
    {
        const SSlotPlacement& slot = s_vecSlotPlacements.at(s_bySelectedCharacter);
        vPosition = slot.vPosition;
        afTargetTrack[0] = 0.0f;
        afTargetTrack[1] = 0.3925f - slot.fYaw;
        afTargetTrack[2] = 0.0f;
        afTargetTrack[3] = 8.0f;
        vPosition.x += 2.0f;
        vPosition.z += 2.0f;
    }
    // The height of the eye point follows the body (and whether it kneels waiting for deletion).
    SCharacterInfo* pInfo = GetSelectedCharacter();
    double dHeight;
    if ( pInfo->m_pAnim->GetResourceInfoFlags() )
    {
        if ( pInfo->m_entry.bDeleting )
            dHeight = pInfo->GetBodyScale() * 8.5 - 30.0;
        else
            dHeight = pInfo->GetBodyScale() * 15.0 - 28.779172897338867;
    }
    else
    {
        if ( pInfo->m_entry.bDeleting )
            dHeight = pInfo->GetBodyScale() * 9.0 - 29.0;
        else
            dHeight = pInfo->GetBodyScale() * 16.0 - 28.779172897338867;
    }
    vPosition.y = (float)dHeight;
    float fSeconds = (float)(2.0 / (double)(2 - bEnter));
    m_pCamera->AddKey(fSeconds, vPosition, afTargetTrack);
    m_pCamera->duration = fSeconds;
    m_nState = STATE_FOCUS;

    for ( int i = 0; i < m_byCharacterCount; ++i )
    {
        BlendVariable<BYTE>& label = m_vecSorted[i]->m_labelAlpha;
        label.SetTargetValue(0, FadeTime(label.GetCurrent()));
    }
    AdjustInputLockCount(1);
}

// 0x85C1D0 (index BeginCharacterSelection)
void CPSCharacterSelect::ReturnToRow()
{
    FadeControl(FindControl(CONTROL_CREATE_BUTTON), 255, kFadeSeconds, 1);
    FadeControl(FindControl(CONTROL_BACK_BUTTON), 255, kFadeSeconds, 1);
    FadeControl(FindControl(CONTROL_START_BUTTON), 0, kFadeSeconds, 1);
    FadeControl(FindControl(CONTROL_DELETE_BUTTON), 0, kFadeSeconds, 1);
    FadeControl(FindControl(CONTROL_RESTORE_BUTTON), 0, kFadeSeconds, 1);
    FadeControl(FindControl(CONTROL_CANCEL_BUTTON), 0, kFadeSeconds, 1);
    CIFWnd* pRemain = FindControl(CONTROL_REMAIN_WINDOW);
    FadeControl(pRemain, 0, kFadeSeconds, 1);
    pRemain->SetVisible(0);
    ShowLocalizedMessageBox(L"");
    FadeControl(FindControl(CONTROL_INFO_WINDOW), 0, kFadeSeconds, 1);
    if ( m_nState == STATE_DELETE_CONFIRM )
        ShowDeleteConfirm(0);

    D3DXVECTOR3 vPosition(m_pCamera->pos[0], m_pCamera->pos[1], m_pCamera->pos[2]);
    float afTrack[4] = { m_pCamera->trackValue[0], m_pCamera->trackValue[1], m_pCamera->trackValue[2],
                         m_pCamera->trackValue[3] };
    m_pCamera->Reset();
    // The original checks the slot and the chosen character here and asks its model's resource
    // flags and body scale without using the results.
    s_vecSlotPlacements.at(s_bySelectedCharacter);
    GetSelectedCharacter();
    m_pCamera->AddKey(0.0f, vPosition, afTrack);
    m_pCamera->AddKey(2.0f, s_aRowCameraKeys[1].vPosition, s_aRowCameraKeys[1].afTrack);
    m_pCamera->duration = 2.0f;
    m_nState = STATE_UNFOCUS;
    AdjustInputLockCount(1);
}

// 0x85C4A0 (index BeginCharacterCreation)
void CPSCharacterSelect::BeginRaceSelection()
{
    FadeControl(FindControl(CONTROL_ROW_CAPTION), 0, kSlowFadeSeconds, 1);
    FadeControl(FindControl(CONTROL_RACE_CAPTION), 255, kSlowFadeSeconds, 1);
    FadeControl(FindControl(CONTROL_CREATE_BUTTON), 0, kFadeSeconds, 1);
    FadeControl(FindControl(CONTROL_BACK_BUTTON), 0, kFadeSeconds, 1);
    FadeControl(FindControl(CONTROL_RACE_CANCEL_BUTTON), 255, kFadeSeconds, 1);
    FadeControl(FindControl(CONTROL_NEXT_PAGE), 0, kFadeSeconds, 1);
    FadeControl(FindControl(CONTROL_PREV_PAGE), 0, kFadeSeconds, 1);
    for ( int i = 0; i < CHARACTERS_PER_PAGE; ++i )
        FadeControl(FindControl(s_aRenameMarkerIds[i]), 0, kFadeSeconds, 1);

    s_nHoveredRace = 1;
    m_nState = STATE_RACE_CONFIRM;
    // The row path backwards, at once replaced by the path to the idols below.
    m_pCamera->Reset();
    for ( int i = 1; i > -1; --i )
        m_pCamera->AddKey((float)i + (float)i, s_aRowCameraKeys[1 - i].vPosition, s_aRowCameraKeys[1 - i].afTrack);
    ApplyCameraToMainFrame();
    m_pCamera->duration = 2.0f;
    FindControl(CONTROL_BLACK_FADE);   // looked up, not used

    m_pCamera->Reset();
    for ( int i = 0; i < 4; ++i )
        m_pCamera->AddKey((float)((double)i * 5.0 / 3.0), s_aRaceCameraKeys[i].vPosition, s_aRaceCameraKeys[i].afTrack);
    ApplyCameraToMainFrame();
    m_pCamera->duration = 5.0f;
    m_nState = STATE_RACE_INTRO;
    AdjustInputLockCount(1);
}

// 0x85C7E0 (index ReturnToCharacterSelection)
void CPSCharacterSelect::CancelRaceSelection()
{
    m_bRaceClicked = 0;
    FadeControl(FindControl(CONTROL_ROW_CAPTION), 255, kSlowFadeSeconds, 1);
    FadeControl(FindControl(CONTROL_RACE_CAPTION), 0, kSlowFadeSeconds, 1);
    FadeControl(FindControl(CONTROL_CREATE_BUTTON), 255, kFadeSeconds, 1);
    FadeControl(FindControl(CONTROL_BACK_BUTTON), 255, kFadeSeconds, 1);
    FadeControl(FindControl(CONTROL_RACE_CANCEL_BUTTON), 0, kFadeSeconds, 1);
    FadeControl(m_apRaceWnd[0], 0, kFadeSeconds, 1);
    FadeControl(m_apRaceWnd[1], 0, kFadeSeconds, 1);

    m_pCamera->Reset();
    for ( int i = 3; i > -1; --i )
        m_pCamera->AddKey((float)((double)i * 5.0 / 3.0), s_aRaceCameraKeys[3 - i].vPosition,
                          s_aRaceCameraKeys[3 - i].afTrack);
    ApplyCameraToMainFrame();
    m_pCamera->duration = 5.0f;
    m_nState = STATE_RACE_CANCEL;
    AdjustInputLockCount(1);
}

// 0x85CA10
void CPSCharacterSelect::ConfirmRaceSelection()
{
    m_bRaceClicked = 0;
    if ( (UINT)s_nHoveredRace >= RACE_COUNT )
    {
        ShowLocalizedMessageBox(L"UIO_MSG_ERROR_ REGION_SUPPORT");
        return;
    }
    s_nChosenRace = s_nHoveredRace;
    FindControl(CONTROL_BLACK_FADE)->SetFadeMode(0, 255, 1.0f, 0.0f, 1);
    FadeControl(m_apRaceWnd[0], 0, kFadeSeconds, 1);
    FadeControl(m_apRaceWnd[1], 0, kFadeSeconds, 1);

    const SCameraKey& lastKey = s_aRaceCameraKeys[3];
    float afTrack[4] = { lastKey.afTrack[0], lastKey.afTrack[1], lastKey.afTrack[2], 30.0f };
    D3DXVECTOR3 vIdol;
    if ( s_nChosenRace == 0 )
        vIdol = D3DXVECTOR3(168.5f, -34.9f, 639.1f);   // Europe
    else if ( s_nChosenRace == 1 )
        vIdol = D3DXVECTOR3(165.8f, -35.1f, 636.7f);   // China
    else
        return;
    m_pCamera->Reset();
    m_pCamera->AddKey(0.0f, lastKey.vPosition, lastKey.afTrack);
    m_pCamera->AddKey(1.0f, vIdol, afTrack);
    m_pCamera->duration = 1.0f;
    m_nState = STATE_RACE_CONFIRM;
    AdjustInputLockCount(1);
}

// slot 12 (0x85CE30)
void CPSCharacterSelect::UpdateChildrenAndOrder()
{
    CPSOuterInterface::UpdateChildrenAndOrder();
    FindControl(CONTROL_DIM);   // looked up, not used
    if ( s_bCameraPathActive )
        m_pCamera->Advance(g_fElapsedTime);
    ApplyCameraToMainFrame();
    g_World.UpdateWorld(&g_pMainFrame->m_Camera);

    // The deletion countdown of the chosen character, once a minute.
    if ( FindControl(CONTROL_REMAIN_WINDOW)->IsVisible() && m_dwShownMinutes != m_dwMinutes )
    {
        m_dwShownMinutes = m_dwMinutes;
        DWORD dwLeft = 1;
        if ( GetSelectedCharacter()->m_entry.dwDeleteMinutesLeft > m_dwMinutes )
            dwLeft = GetSelectedCharacter()->m_entry.dwDeleteMinutesLeft - m_dwMinutes;
        CIFStatic* pText = static_cast<CIFStatic*>(FindControl(CONTROL_REMAIN_TEXT));
        pText->SetTextFormatted(GetUiText(L"UIO_MSG_CHAR_DEL_TIME"), dwLeft / 60 / 24, dwLeft / 60 % 24,
                                dwLeft % 60);
        CIFGauge* pBar = static_cast<CIFGauge*>(FindControl(CONTROL_REMAIN_GAUGE));
        if ( pBar )
        {
            float fDone = (float)(1.0 - (double)GetSelectedCharacter()->m_entry.dwDeleteMinutesLeft
                                        / (double)kDeleteWaitMinutes);
            pBar->m_fCurrent = fDone;
            pBar->m_fTarget = fDone;
        }
    }
    float fTimer = m_fMinuteTimer + g_fElapsedTime;
    m_fMinuteTimer = fTimer;
    if ( fTimer >= 60.0f )
    {
        ++m_dwMinutes;
        m_fMinuteTimer = fTimer - 60.0f;
    }

    bool bCameraDone = m_pCamera->curTime == m_pCamera->duration;
    switch ( m_nState )
    {
    case STATE_INTRO:
        if ( bCameraDone )
        {
            SIZE sizeArrow;
            FindControl(CONTROL_PREV_PAGE)->GetSize(&sizeArrow);
            const SDisplayConfig* pConfig = GetCurrentDisplayConfig();
            FindControl(CONTROL_PAGE_TEXT)->MoveTo((pConfig->nScreenWidth - sizeArrow.cx) >> 1, sizeArrow.cy + 29);
            // Centred vertically (the original takes the screen width).
            int y = (GetCurrentDisplayConfig()->nScreenHeight - sizeArrow.cy) >> 1;
            FindControl(CONTROL_PREV_PAGE)->MoveTo(10, y);
            FindControl(CONTROL_NEXT_PAGE)->MoveTo(GetCurrentDisplayConfig()->nScreenWidth - sizeArrow.cx - 10, y);
            m_nState = STATE_LAYOUT;
        }
        break;

    case STATE_LAYOUT:
    case STATE_RELAYOUT:
    {
        // As Render counts (the original takes count & 3, 0 for a full last page).
        int nCount = GetPageCharacterCount();
        ProjectLabelPositions(g_pCamera);
        PlaceRenameMarkers(nCount);
        UpdatePageControls();
        AdjustInputLockCount(0);
        m_nState = STATE_SELECT;
        break;
    }

    case STATE_SELECT:
    {
        POINT ptCursor;
        GetCursorPos(&ptCursor);
        ScreenToClient(g_pMainFrame->GetHWnd(), &ptCursor);
        int aiCursor[2] = { ptCursor.x, ptCursor.y };
        int nHit = 0;
        for ( ; nHit < m_byCharacterCount; ++nHit )
        {
            int nFirst = CHARACTERS_PER_PAGE * m_byPage;
            if ( nHit < nFirst || nHit >= nFirst + CHARACTERS_PER_PAGE || !m_vecSorted.at(nHit)->m_bVisible )
                continue;
            if ( m_vecSorted.at(nHit)->ComputeAnimationMetricFromPosition(aiCursor) != -1.0 )
                break;
            if ( g_bUnityServer == 1 )
            {
                BlendVariable<BYTE>& label = m_vecSorted.at(nHit)->m_labelAlpha;
                label.SetTargetValue(255, FadeTime(255 - label.GetCurrent()));
            }
        }
        if ( s_bySelectedCharacter != nHit )
        {
            if ( !g_bUnityServer && s_bySelectedCharacter != NO_SELECTION )
            {
                BlendVariable<BYTE>& label = GetSelectedCharacter()->m_labelAlpha;
                label.SetTargetValue(0, FadeTime(label.GetCurrent()));
            }
            if ( nHit == m_byCharacterCount )
            {
                s_bySelectedCharacter = NO_SELECTION;
            }
            else
            {
                s_bySelectedCharacter = (BYTE)nHit;
                BlendVariable<BYTE>& label = m_vecSorted.at(nHit)->m_labelAlpha;
                label.SetTargetValue(255, FadeTime(255 - label.GetCurrent()));
            }
        }
        break;
    }

    case STATE_FOCUS:
        if ( !bCameraDone )
            break;
        if ( GetSelectedCharacter()->m_bMustRename )
        {
            m_nRenameReason = RENAME_CHARACTER;
            SetRenameDialogVisible(1, GetSelectedCharacter()->m_entry.strName);
        }
        else if ( GetSelectedCharacter()->m_bGuildMustRename )
        {
            m_nRenameReason = RENAME_GUILD;
            SetRenameDialogVisible(1, GetSelectedCharacter()->m_entry.strGuildName);
        }
        m_nState = STATE_FOCUSED;
        AdjustInputLockCount(0);
        break;

    case STATE_UNFOCUS:
        if ( bCameraDone )
        {
            UpdatePageControls();
            m_nState = STATE_RELAYOUT;
            AdjustInputLockCount(0);
        }
        break;

    case STATE_RACE_INTRO:
    {
        if ( !bCameraDone )
            break;
        // The captions over the two race idols: the centre of the model bounds, turned and placed with
        // the model.
        D3DXVECTOR3 avCaption[RACE_COUNT];
        for ( int i = 0; i < RACE_COUNT; ++i )
        {
            ICompoundObj* pModel = m_aIdols[i].m_pAnim;
            const SCompoundBounds* pBounds = static_cast<const SCompoundBounds*>(pModel->GetBounds());
            Vector3 vCenter = { (pBounds->min.x + pBounds->max.x) * 0.5f, (pBounds->min.y + pBounds->max.y) * 0.5f,
                                (pBounds->min.z + pBounds->max.z) * 0.5f };   // 0x854EB0
            Matrix44 matRotation;
            Matrix44_RotationY(&matRotation, pModel->GetYaw());
            Vector3 vTurned;
            Vector3::TransformCoord(&vTurned, &vCenter, &matRotation);
            float afPosition[3];
            const float* pPosition = pModel->GetPosition(afPosition);
            avCaption[i] = D3DXVECTOR3(pPosition[0] + vTurned.x, pPosition[1] + vTurned.y, pPosition[2] + vTurned.z);
        }
        D3DXVECTOR3 avScreen[RACE_COUNT];
        g_pCamera->ProjectVertices(false, avScreen, NULL, avCaption, RACE_COUNT);
        for ( int i = 0; i < RACE_COUNT; ++i )
        {
            SIZE sizeCaption;
            m_apRaceWnd[i]->GetSize(&sizeCaption);
            int x = (int)avScreen[i].x - (sizeCaption.cx >> 1);
            if ( x < 5 )
                x = 5;
            m_apRaceWnd[i]->MoveTo(x, (int)avScreen[i].y);
            m_apRaceWnd[i]->SetVisible(1);
        }
        m_bLizardPlaying = 1;
        m_pLizardAnimation = m_aIdols[RACE_COUNT].PlayDefaultAnimation(1, 0, 200, 0, 1.0f, 1.0f);
        m_nState = STATE_RACE_SELECT;
        AdjustInputLockCount(0);
        break;
    }

    case STATE_RACE_SELECT:
        if ( !m_bRaceClicked )
        {
            POINT ptCursor;
            GetCursorPos(&ptCursor);
            ScreenToClient(g_pMainFrame->GetHWnd(), &ptCursor);
            int aiCursor[2] = { ptCursor.x, ptCursor.y };
            s_nHoveredRace = -1;
            for ( int i = 0; i < RACE_COUNT; ++i )
            {
                int nAlpha;
                int nCurrent = m_apRaceWnd[i]->m_currentAlpha;
                if ( m_aIdols[i].ComputeAnimationMetricFromPosition(aiCursor) == -1.0 )
                {
                    nAlpha = (int)((double)nCurrent - g_fElapsedTime * 255.0 * 3.0);
                    if ( nAlpha < 0 )
                        nAlpha = 0;
                }
                else
                {
                    s_nHoveredRace = i;
                    nAlpha = (int)(g_fElapsedTime * 255.0 * 3.0 + (double)nCurrent);
                    if ( nAlpha > 255 )
                        nAlpha = 255;
                }
                m_apRaceWnd[i]->SetAlpha((BYTE)nAlpha);
            }
        }
        break;

    case STATE_RACE_CONFIRM:
    {
        if ( !bCameraDone || m_pProcessChild )
            break;
        SGWndRuntimeClass* pCreateClass;
        int nLoadingId;
        if ( s_nHoveredRace == 0 )
        {
            nLoadingId = CONTROL_EUROPE_LOADING;
            pCreateClass = &g_CPSCharacterCreateEuropeRuntimeClass;
        }
        else if ( s_nHoveredRace == 1 )
        {
            nLoadingId = CONTROL_CHINA_LOADING;
            pCreateClass = &g_CPSCharacterCreateChinaRuntimeClass;
        }
        else
        {
            return;
        }
        m_nState = STATE_CREATING;
        CIFWnd* pLoading = FindControl(nLoadingId);
        pLoading->SetVisible(1);
        CIFWnd* pFrame = FindControl(CONTROL_LOADING_FRAME);
        pFrame->SetVisible(1);
        CIFWnd* pText = FindControl(CONTROL_LOADING_TEXT);
        pText->SetVisible(1);
        CIFGauge* pGauge = static_cast<CIFGauge*>(FindControl(CONTROL_LOADING_GAUGE));
        pGauge->SetVisible(1);
        pGauge->m_fCurrent = 0.0f;
        pGauge->m_fTarget = 0.0f;
        ScaleInterfaceToViewport(pLoading, 1);
        ScaleInterfaceToViewport(pFrame, 0);
        ScaleInterfaceToViewport(pGauge, 0);
        ScaleInterfaceToViewport(pText, 0);
        g_pMainFrame->RequestFrameUpdate(0, FALSE);
        CreateChildProcess(pCreateClass, TRUE);
        g_pMainFrame->QueueNextProcess(m_pProcessChild);
        return;
    }

    case STATE_WAIT_RACE:
        if ( bCameraDone )
        {
            m_nState = STATE_RACE_SELECT;
            AdjustInputLockCount(0);
        }
        break;

    case STATE_RACE_CANCEL:
        if ( bCameraDone )
        {
            m_bLizardPlaying = 0;
            UpdatePageControls();
            m_nState = STATE_SELECT;
            AdjustInputLockCount(0);
        }
        break;

    case STATE_CREATING:
        if ( m_pProcessChild )
        {
            CIFGauge* pGauge = static_cast<CIFGauge*>(GetChildById(CONTROL_LOADING_GAUGE));
            if ( pGauge )
            {
                float fLoaded = (float)((double)(int)g_pMainFrame->m_dwFrameUpdateRequest / 1000.0);
                pGauge->m_fCurrent = fLoaded;
                pGauge->m_fTarget = fLoaded;
            }
        }
        break;

    case STATE_LEAVE:
        if ( bCameraDone )
        {
            ChangeProcess(&g_CPSTitleRuntimeClass);
            static_cast<CPSOuterInterface*>(g_pMainFrame->m_pNextProcess)->m_nEntryMode = 1;
            if ( !g_pClientNet->Reconnect() )
                ChangeProcess(&g_CPSQuitRuntimeClass);
        }
        break;

    default:
        break;
    }

    // The model and label fades.
    for ( int i = 0; i < m_byCharacterCount; ++i )
    {
        SCharacterInfo* pInfo = m_vecSorted[i];
        pInfo->m_modelAlpha.Update(g_fElapsedTime);
        pInfo->m_labelAlpha.Update(g_fElapsedTime);
        if ( pInfo->m_modelAlpha.GetCurrent() )
        {
            pInfo->m_pAnim->SetPackedOpacity(pInfo->m_modelAlpha.GetCurrent());   // slot 5
            pInfo->SetAnimationBlendTime(1, 0.0f);
        }
    }
    if ( m_bLizardPlaying >= 1 )
        m_aIdols[RACE_COUNT].SetAnimationBlendTime((int)g_dwElapsedTime, 1.0f);
}

// slot 5 (0x85DD90)
void CPSCharacterSelect::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId == TIMER_RACE_SELECTION )
    {
        KillTimer(TIMER_RACE_SELECTION);
        ConfirmRaceSelection();
    }
}

#ifdef CLIENT_CHARSELECT_DOUBLE_CLICK
// Not in the original: the second click of a double click on the character the first click chose.
void CPSCharacterSelect::OnLeftDoubleClick()
{
    if ( s_byFirstClickCharacter == NO_SELECTION || s_byFirstClickCharacter != s_bySelectedCharacter
         || (m_nState != STATE_FOCUS && m_nState != STATE_FOCUSED) )
        return;
    s_byFirstClickCharacter = NO_SELECTION;
    if ( CanStartSelected(GetSelectedCharacter()) )
        OnStartClicked();           // the camera may still be on its way
}
#endif

// slot 17 (0x85DDB0)
char CPSCharacterSelect::DispatchInputTree(MSG* pMsg)
{
    if ( pMsg->message == WM_CLOSE )
    {
        ChangeProcess(&g_CPSQuitRuntimeClass);
    }
    else if ( pMsg->message == WM_LBUTTONDOWN )
    {
#ifdef CLIENT_CHARSELECT_DOUBLE_CLICK
        s_byFirstClickCharacter = NO_SELECTION;
#endif
        if ( s_bySelectedCharacter != NO_SELECTION && m_nState == STATE_SELECT )
        {
            m_bySelectAction = SELECT_CLICKED;
            SetSelectedCharacter(1);
#ifdef CLIENT_CHARSELECT_DOUBLE_CLICK
            s_byFirstClickCharacter = s_bySelectedCharacter;     // not in the original: the first click
#endif
        }
        if ( s_nHoveredRace != -1 && m_nState == STATE_RACE_SELECT )
        {
            m_bRaceClicked = 1;
            ConfirmRaceSelection();
        }
    }
    return 0;
}

// 0x85DEF0
void CPSCharacterSelect::SortCharacters()
{
    m_mapSortKeys.clear();
    for ( LVector<SCharacterInfo*>::Type::iterator it = m_vecCharacters.begin(); it != m_vecCharacters.end(); ++it )
    {
        SCharacterInfo* pInfo = *it;
        char szKey[128];
        sprintf_s(szKey, 128, "%03d %020I64d", pInfo->m_entry.byLevel, pInfo->m_entry.nExp);
        m_mapSortKeys.insert(LMultiMap<LString, SCharacterInfo*>::Type::value_type(LString(szKey), pInfo));
    }
    m_vecSorted.clear();
    for ( LMultiMap<LString, SCharacterInfo*>::Type::reverse_iterator it = m_mapSortKeys.rbegin();
          it != m_mapSortKeys.rend(); ++it )
    {
        m_vecSorted.push_back(it->second);   // (a no-op debug print "%s Lev:%d" follows in the original)
    }

    for ( int i = 0; i < m_byCharacterCount; ++i )
    {
        SCharacterInfo* pInfo = m_vecSorted[i];
        const SSlotPlacement& slot = s_vecSlotPlacements[i];
        pInfo->SetModelPosition(&slot.vPosition);
        pInfo->SetModelYaw(slot.fYaw);
        pInfo->m_modelAlpha.SetTargetValue(pInfo->m_entry.bDeleting ? ALPHA_DELETING : ALPHA_VISIBLE, 1.0f);
        for ( int j = 0; j < CHARACTERS_PER_PAGE; ++j )
            FadeControl(FindControl(s_aRenameMarkerIds[j]), 0, kFadeSeconds, 1);
        if ( (m_nState == STATE_SELECT || m_nState == STATE_UNFOCUS || m_nState == STATE_INTRO)
             && FindWideSubstring(pInfo->m_entry.strName.c_str(), L"@") != -1 )
            FadeControl(FindControl(s_aRenameMarkerIds[i % CHARACTERS_PER_PAGE]), 255, kFadeSeconds, 1);
    }
}

// 0x85DE20 (command 17)
void CPSCharacterSelect::OnCancelCreation()
{
    m_bySelectAction = SELECT_NONE;
    CancelRaceSelection();
}

// 0x85DE30 (command 16)
void CPSCharacterSelect::OnCancelEntry()
{
    m_bySelectAction = SELECT_NONE;
    ReturnToRow();
}

// 0x85DE40 (command 13)
void CPSCharacterSelect::OnBackClicked()
{
    LeaveToTitle();
}

// 0x85DE50 (command 12)
void CPSCharacterSelect::OnCreateCharacterClicked()
{
    if ( m_byCharacterCount < MAX_CHARACTERS )
    {
        m_bySelectAction = SELECT_CREATE;
        BeginRaceSelection();
        return;
    }
    wchar_t szText[128];
    swprintf_s(szText, 128, GetUiText(L"UIO_MSG_ERROR_CHARACTER_OVER_3"), MAX_CHARACTERS);
    ShowMessage(szText);
}

// 0x85E4F0 (command 928)
void CPSCharacterSelect::CancelRename()
{
    if ( FindControl(CONTROL_NAME_IN_USE_WINDOW)->IsVisible() == 1 )
        return;
    ReturnToRow();
    SetRenameDialogVisible(0, LWString());
}

// 0x85E900
void CPSCharacterSelect::BuildSlotLayout(int nCount)
{
    s_vecSlotPlacements.clear();
    int nFullPages = nCount / CHARACTERS_PER_PAGE;
    int nPages = nFullPages + 1;
    for ( int nPage = 0; nPage < nPages; ++nPage )
    {
        SSlotPlacement slot = s_slotFirst;
        if ( nPage < nFullPages )
        {
            // Four characters between the two ends.
            float fStepX   = (s_slotLast.vPosition.x - s_slotFirst.vPosition.x) / 5.0f;
            float fStepY   = (s_slotLast.vPosition.y - s_slotFirst.vPosition.y) / 5.0f;
            float fStepZ   = (s_slotLast.vPosition.z - s_slotFirst.vPosition.z) / 5.0f;
            float fStepYaw = (s_slotLast.fYaw - s_slotFirst.fYaw) / 5.0f;
            for ( int i = 0; i < CHARACTERS_PER_PAGE; ++i )
            {
                slot.vPosition.x += fStepX;
                slot.vPosition.y += fStepY;
                slot.vPosition.z += fStepZ;
                slot.fYaw += fStepYaw;
                s_vecSlotPlacements.push_back(slot);
            }
        }
        else if ( nPage == nFullPages )
        {
            // The rest spread over the same distance (the height keeps the step of four).
            int nRest = nCount % CHARACTERS_PER_PAGE;
            float fParts = (float)(nRest + 1);
            float fStepX   = (s_slotLast.vPosition.x - s_slotFirst.vPosition.x) / fParts;
            float fStepY   = (s_slotLast.vPosition.y - s_slotFirst.vPosition.y) / 5.0f;
            float fStepZ   = (s_slotLast.vPosition.z - s_slotFirst.vPosition.z) / fParts;
            float fStepYaw = (s_slotLast.fYaw - s_slotFirst.fYaw) / fParts;
            for ( int i = 0; i < nRest; ++i )
            {
                slot.vPosition.x += fStepX;
                slot.vPosition.y += fStepY;
                slot.vPosition.z += fStepZ;
                slot.fYaw += fStepYaw;
                s_vecSlotPlacements.push_back(slot);
            }
        }
    }
}

// 0x85EB10
char CPSCharacterSelect::OnCreate(int nParam)
{
    g_Game.ClearWorldObjects();
    BSDebugOutput("CPSCharacterSelect::OnCreate (%d)", nParam);
    ClearCharacterLists();
    g_nOuterScreenFlag = 1;   // setter 0x849C50

    m_resource.SetResourceNameAndHash("resinfo\\pscharacterselect.txt");
    m_resource.CreateControlsFromLayout(LString("Select"), this);
    m_resource.CreateControlsFromLayout(LString("Info"), FindControl(CONTROL_INFO_WINDOW));
    m_resource.CreateControlsFromLayout(LString("Warning"), FindControl(CONTROL_CONFIRM_WINDOW));
    m_resource.CreateControlsFromLayout(LString("Remain"), FindControl(CONTROL_REMAIN_WINDOW));
    m_resource.CreateControlsFromLayout(LString("China"), FindControl(CONTROL_CHINA_CAPTION));
    m_resource.CreateControlsFromLayout(LString("Europe"), FindControl(CONTROL_EUROPE_CAPTION));
    FindControl(CONTROL_UNITY_BUTTON)->SetVisible(0);
    if ( g_bUnityServer )
    {
        m_resource.CreateControlsFromLayout(LString("ServerUnity"), FindControl(CONTROL_UNITY_WINDOW));
        FindControl(CONTROL_UNITY_BUTTON)->SetVisible(1);
    }
    m_resource.CreateControlsFromLayout(LString("ChangeName"), FindControl(CONTROL_RENAME_WINDOW));
    m_resource.CreateControlsFromLayout(LString("NameDuplicate"), FindControl(CONTROL_NAME_IN_USE_WINDOW));
    ScaleInterfaceToViewport(FindControl(CONTROL_FRAME_TOP), 0);
    ScaleInterfaceToViewport(FindControl(CONTROL_FRAME_BOTTOM), 0);
    ScaleInterfaceToViewport(FindControl(CONTROL_ROW_CAPTION), 0);
    ScaleInterfaceToViewport(FindControl(CONTROL_RACE_CAPTION), 0);
    ScaleInterfaceToViewport(FindControl(CONTROL_BLACK_FADE), 0);

    // The buttons under the top frame, from the right edge.
    RECT rcTop;
    FindControl(CONTROL_FRAME_TOP)->GetRect(&rcTop);       // {x, y, cx, cy}
    RECT rcBottom;
    FindControl(CONTROL_FRAME_BOTTOM)->GetRect(&rcBottom);
    int nTopFrameEnd = rcTop.bottom + rcTop.top;
    int xButtons = GetCurrentDisplayConfig()->nScreenWidth - 209;
    int yButtons = rcBottom.top + 27;
    FindControl(CONTROL_CREATE_BUTTON)->MoveTo(xButtons, yButtons);
    FindControl(CONTROL_BACK_BUTTON)->MoveTo(xButtons + 104, yButtons);
    FindControl(CONTROL_START_BUTTON)->MoveTo(xButtons - 104, yButtons);
    FindControl(CONTROL_DELETE_BUTTON)->MoveTo(xButtons, yButtons);
    FindControl(CONTROL_RESTORE_BUTTON)->MoveTo(xButtons, yButtons);
    FindControl(CONTROL_CANCEL_BUTTON)->MoveTo(xButtons + 104, yButtons);
    FindControl(CONTROL_RACE_CANCEL_BUTTON)->MoveTo(xButtons + 104, yButtons);
    FindControl(CONTROL_INFO_WINDOW)->MoveTo(GetCurrentDisplayConfig()->nScreenWidth - 271, nTopFrameEnd + 41);
    SIZE sizeRemain;
    FindControl(CONTROL_REMAIN_WINDOW)->GetSize(&sizeRemain);
    FindControl(CONTROL_REMAIN_WINDOW)->MoveTo((GetCurrentDisplayConfig()->nScreenWidth - sizeRemain.cx) >> 1,
                                               rcBottom.top - 102);
    FindControl(CONTROL_LOG)->MoveTo(rcBottom.left + 26, rcBottom.top + 29);
    FindControl(CONTROL_LOG)->SetExtentAlias(GetCurrentDisplayConfig()->nScreenWidth - 26, 100);
    FindControl(CONTROL_UNITY_BUTTON)->MoveTo(GetCurrentDisplayConfig()->nScreenWidth - 701, 36);

    // The dialogs centred on the selected display configuration.
    const SDisplayConfig& config = g_Game.m_displaySettings.GetSelectedConfig();
    RECT rcDialog;
    m_bySelectAction = SELECT_NONE;
    FindControl(CONTROL_CONFIRM_WINDOW)->GetRect(&rcDialog);
    FindControl(CONTROL_CONFIRM_WINDOW)->MoveTo((config.nScreenWidth - rcDialog.right) / 2,
                                                (config.nScreenHeight - rcDialog.bottom) / 2);
    m_byPage = 0;
    FindControl(CONTROL_UNITY_WINDOW)->GetRect(&rcDialog);
    FindControl(CONTROL_UNITY_WINDOW)->MoveTo((config.nScreenWidth - rcDialog.right) / 2,
                                              (config.nScreenHeight - rcDialog.bottom) / 2);
    FindControl(CONTROL_UNITY_WINDOW)->SetVisible(0);
    FindControl(CONTROL_RENAME_WINDOW)->GetRect(&rcDialog);
    FindControl(CONTROL_RENAME_WINDOW)->MoveTo((config.nScreenWidth - rcDialog.right) / 2,
                                               (config.nScreenHeight - rcDialog.bottom) / 2);
    FindControl(CONTROL_RENAME_WINDOW)->SetVisible(0);
    FindControl(CONTROL_NAME_IN_USE_WINDOW)->MoveTo((config.nScreenWidth - rcDialog.right) / 2 + 50,
                                                    (config.nScreenHeight - rcDialog.bottom) / 2 - 50);
    FindControl(CONTROL_NAME_IN_USE_WINDOW)->SetVisible(0);
    FindControl(CONTROL_PREV_PAGE)->SetVisible(0);
    FindControl(CONTROL_NEXT_PAGE)->SetVisible(0);
    for ( int i = 0; i < CHARACTERS_PER_PAGE; ++i )
        FindControl(s_aRenameMarkerIds[i])->SetVisible(0);

    m_nRenameReason = 0;
    static_cast<CIFListCtrl*>(FindControl(CONTROL_LOG))->SetRowHeight(15);
    static_cast<CIFListCtrl*>(FindControl(CONTROL_INFO_TEXT_1))->SetRowHeight(16);
    static_cast<CIFListCtrl*>(FindControl(CONTROL_INFO_TEXT_2))->SetRowHeight(16);
    m_apRaceWnd[0] = FindControl(CONTROL_EUROPE_CAPTION);
    m_apRaceWnd[0]->SetAlpha(0);
    m_apRaceWnd[1] = FindControl(CONTROL_CHINA_CAPTION);
    m_apRaceWnd[1]->SetAlpha(0);
    FindControl(CONTROL_HIDDEN_10)->SetVisible(0);
    FindControl(CONTROL_START_BUTTON)->SetVisible(0);
    FindControl(CONTROL_DELETE_BUTTON)->SetVisible(0);
    FindControl(CONTROL_RESTORE_BUTTON)->SetVisible(0);
    FindControl(CONTROL_CANCEL_BUTTON)->SetVisible(0);
    FindControl(CONTROL_INFO_WINDOW)->SetVisible(0);
    FindControl(CONTROL_CONFIRM_WINDOW)->SetVisible(0);
    FindControl(CONTROL_REMAIN_WINDOW)->SetVisible(0);
    static_cast<CIFListCtrl*>(FindControl(CONTROL_CONFIRM_TEXT))->SetRowHeight(15);
    CIFStatic* pDim = static_cast<CIFStatic*>(FindControl(CONTROL_DIM));
    pDim->SetOverlayColor(kBlackOverlay);
    pDim->SetVisible(0);
    CIFStatic* pBlack = static_cast<CIFStatic*>(FindControl(CONTROL_BLACK_FADE));
    pBlack->SetOverlayColor(kBlackOverlay);
    pBlack->SetFadeMode(128, 0, kFadeSeconds, 0.0f, 1);
    FindControl(CONTROL_CHINA_LOADING)->SetVisible(0);
    FindControl(CONTROL_EUROPE_LOADING)->SetVisible(0);
    FindControl(CONTROL_LOADING_FRAME)->SetVisible(0);
    FindControl(CONTROL_LOADING_TEXT)->SetVisible(0);
    FindControl(CONTROL_LOADING_GAUGE)->SetVisible(0);

    // The world region behind the screen.
    g_GlobalObj.SetOption1B4(1);   // 0xBBDA70
    g_World.SetCurrentRegion(kSelectRegionId);
    D3DXVECTOR3 vRegionCentre(920.0f, 0.0f, 920.0f);
    g_World.PrepareRegionArea(kSelectRegionId, &vRegionCentre);

    // The box the characters stand on, the idols.
    LString strBox("res\\interface\\box.bsr");
    m_box.LoadAnimationByName(&strBox, 1);
    D3DXVECTOR3 vBox(155.0f, -20.0f, 652.0f);
    m_box.SetModelPosition(&vBox);
    m_box.SetModelYaw(3.0f);
    m_box.PlayDefaultAnimation(0, 0, 0, 0, 1.0f, 1.0f);
    static const char* const s_apszIdols[IDOL_COUNT] =
    {
        "res\\interface\\interface_idol_europe.bsr",
        "res\\interface\\interface_idol_china.bsr",
        "res\\interface\\interface_lizard.bsr",
    };
    const D3DXVECTOR3 avIdol[IDOL_COUNT] =
    {
        D3DXVECTOR3(157.0f, -20.0f, 654.4f),
        D3DXVECTOR3(156.2f, -20.0f, 651.6f),
        D3DXVECTOR3(155.6f, -20.0f, 651.6f),
    };
    const float afIdolYaw[IDOL_COUNT] = { 3.31f, 3.03f, 3.0f };
    for ( int i = 0; i < IDOL_COUNT; ++i )
    {
        LString strIdol(s_apszIdols[i]);
        m_aIdols[i].LoadAnimationByName(&strIdol, 1);
        m_aIdols[i].SetModelPosition(&avIdol[i]);
        m_aIdols[i].SetModelYaw(afIdolYaw[i]);
    }
    m_bLizardPlaying = 0;
    m_aIdols[RACE_COUNT].m_pAnim->SetAttachedCallback(static_cast<CAnimationCallback*>(this));
    m_aIdols[RACE_COUNT].PlayDefaultAnimation(0, 0, 0, 0, 1.0f, 1.0f);

    if ( m_nEntryMode == 0 || m_nEntryMode == 10 )
        ResetSelectionView();
    m_fMinuteTimer = 0.0f;
    m_dwMinutes = 0;
    m_bListReceived = 0;
    RequestCharacterList();
    if ( g_bUnityServer )
        ShowUnityServerWindow(1);
    AdjustInputLockCount(0);
    return 1;
}

// 0x85F840
void CPSCharacterSelect::ReadCharacterList(CMsgStreamBuffer* pMsg)
{
    ClearCharacterLists();
    *pMsg >> m_byCharacterCount;
    BuildSlotLayout(m_byCharacterCount);
    m_byPageCount = m_byCharacterCount ? (BYTE)((m_byCharacterCount - 1) / CHARACTERS_PER_PAGE + 1) : 0;
    m_vecCharacters.resize(m_byCharacterCount, NULL);
    for ( int i = 0; i < m_byCharacterCount; ++i )
    {
        SCharacterInfo* pInfo = new SCharacterInfo();   // CRT operator new (0x358)
        m_vecCharacters[i] = pInfo;
        pInfo->m_modelAlpha.Restart(0);
        pInfo->m_labelAlpha.Restart(0);
        pInfo->m_bVisible = 1;
        pInfo->m_entry.Deserialize(pMsg);
        pInfo->InitializeDisplay(i);
    }
    SortCharacters();

    if ( m_bListReceived && m_nState == STATE_DELETE_CONFIRM )
    {
        // The list after a delete / restore: the chosen character plays the change.
        SCharacterInfo* pInfo = GetSelectedCharacter();
        BYTE byAlpha;
        if ( m_bDeleteMode )
        {
            pInfo->PlayDefaultAnimation(ANIM_DELETE_WAITING, 0, 0, 0, 1.0f, 1.0f);
            pInfo->FindDefaultAnimation(0, 0);
            pInfo->PlayDefaultAnimation(ANIM_DELETE_START, 0, 100, 0, 1.0f, 1.0f);
            byAlpha = ALPHA_DELETING;
        }
        else
        {
            pInfo->PlayDefaultAnimation(ANIM_IDLE, 0, 0, 0, 1.0f, 1.0f);
            pInfo->FindDefaultAnimation(ANIM_DELETE_WAITING, 0);
            pInfo->PlayDefaultAnimation(ANIM_RESTORE, 0, 100, 0, 1.0f, 1.0f);
            byAlpha = ALPHA_VISIBLE;
        }
        pInfo->m_modelAlpha.SetTargetValue(byAlpha, 1.0f);
        ShowDeleteConfirm(0);
        SetSelectedCharacter(0);
    }
    else
    {
        m_bListReceived = 1;
    }
    m_dwMinutes = 0;
    m_fMinuteTimer = 0.0f;
}

// slot 6 (0x85FC60)
int CPSCharacterSelect::ReturnZeroForArgument(void* pMsgArg)
{
    CMsgStreamBuffer* pMsg = static_cast<CMsgStreamBuffer*>(pMsgArg);
    switch ( pMsg->m_wMsgID )
    {
    case OPCODE_RENAME_ACK:
    {
        BYTE byAction = 0;
        BYTE byResult = 0;
        *pMsg >> byAction;
        *pMsg >> byResult;
        if ( byAction == RENAME_CHARACTER_NAME || byAction == RENAME_GUILD_NAME )
        {
            if ( byResult != 1 )
            {
                WORD wError = 0;
                *pMsg >> wError;
                switch ( wError )
                {
                case 2: case 3: case 4: case 5:
                    // The result byte (not the error) is shown as the code.
                    ShowCodedError(L"UIIT_MSG_PARTYERR_UNKNOWN_ERROR", L'S', byResult);
                    break;
                case 6:
                    ShowLocalizedMessageBox(byAction == RENAME_CHARACTER_NAME ? L"UIO_MSG_ERROR_ID"
                                                                              : L"UIIT_MSG_GUILDERR_SAME_GUILDNAME_EXIST");
                    break;
                case 7: case 8:
                    ShowLocalizedMessageBox(byAction == RENAME_CHARACTER_NAME ? L"UIO_SMERR_NOT_ALLOWED_CHARNAME"
                                                                              : L"UIIT_MSG_GUILD_NOT_CREATE");
                    break;
                default:
                    break;
                }
                return 1;
            }
            SetRenameDialogVisible(0, LWString());
            ReturnToRow();
            m_bListReceived = 0;
            RequestCharacterList();
            return 1;
        }
        if ( byAction == RENAME_CHECK_GUILD_NAME )
        {
            LWString strName(FindControl(CONTROL_RENAME_EDIT)->GetText());
            FindControl(CONTROL_NAME_IN_USE_WINDOW)->SetVisible(1);
            wchar_t szText[1024];
            if ( byResult == 1 )
            {
                swprintf_s(szText, 1024, GetUiText(L"UIIT_STT_UNITY_SERVER_USE_GUILD_NAME"), strName.c_str());
            }
            else
            {
                WORD wError = 0;
                *pMsg >> wError;
                swprintf_s(szText, 1024, GetUiText(L"UIIT_STT_UNITY_SERVER_DISAPPROVAL_GUILD_NAME"), strName.c_str());
            }
            FindControl(CONTROL_NAME_IN_USE_TEXT)->SetText(szText);
        }
        return 1;
    }

    case OPCODE_CHARACTER_ACK:
    {
        BYTE byAction = 0;
        BYTE byResult = 0;
        *pMsg >> byAction;
        *pMsg >> byResult;
        LWString strName;
        if ( byResult == 1 )
        {
            switch ( byAction )
            {
            case CHARACTER_LIST:
                ReadCharacterList(pMsg);
                break;
            case CHARACTER_DELETE:
            case CHARACTER_RESTORE:
                AdjustInputLockCount(0);
                RequestCharacterList();
                m_bySelectAction = SELECT_LIST_REFRESHED;
                break;
            case CHARACTER_CHECK_NAME:
            {
                FindControl(CONTROL_NAME_IN_USE_WINDOW)->SetVisible(1);
                strName = FindControl(CONTROL_RENAME_EDIT)->GetText();
                wchar_t szText[1024];
                swprintf_s(szText, 1024, GetUiText(L"UIIT_STT_UNITY_SERVER_USE_ID"), strName.c_str());
                FindControl(CONTROL_NAME_IN_USE_TEXT)->SetText(szText);
                break;
            }
            case CHARACTER_RELOAD:
            {
                if ( m_nState == STATE_FOCUSED || m_nState == STATE_DELETE_CONFIRM )
                    ReturnToRow();
                LString strIgnored;
                *pMsg >> strIgnored;
                BYTE byTarget = 0;
                for ( int i = 0; i < m_byCharacterCount; ++i )
                    m_vecSorted.at(i)->m_modelAlpha.SetTarget(byTarget, 1.0f);
                m_bListReceived = 0;
                m_byPage = 0;
                s_bySelectedCharacter = NO_SELECTION;
                RequestCharacterList();
                break;
            }
            default:
                break;
            }
        }
        else
        {
            WORD wError = 0;
            *pMsg >> wError;
            if ( wError == ERROR_NAME_DISAPPROVED )
            {
                strName = FindControl(CONTROL_RENAME_EDIT)->GetText();
                FindControl(CONTROL_NAME_IN_USE_WINDOW)->SetVisible(1);
                wchar_t szText[1024];
                swprintf_s(szText, 1024, GetUiText(L"UIIT_STT_UNITY_SERVER_DISAPPROVAL_ID"), strName.c_str());
                FindControl(CONTROL_NAME_IN_USE_TEXT)->SetText(szText);
                return 1;   // (the input lock stays)
            }
            HandleCharacterCreationError(wError);
        }
        AdjustInputLockCount(0);
        return 1;
    }

    case OPCODE_NOTICE:
        HandleDisconnect(pMsg);
        return 1;

    case OPCODE_JOIN_ACK:
    {
        BYTE byResult = 0;
        *pMsg >> byResult;
        if ( byResult == 1 )
        {
            m_nState = STATE_JOINING;
            ChangeProcess(&g_CPSMissionRuntimeClass);
            return 0;
        }
        WORD wError = 0;
        *pMsg >> wError;
        HandleCharacterCreationError(wError);
        return 1;
    }

    default:
        break;
    }

    if ( pMsg->m_wMsgID )
    {
        // 0xDD8050 (CP949): "message PSCharacterSelect received but does not handle".
        BSDebugOutput("PSCharacterSelect \xbf\xa1\xbc\xad \xb4\xd9\xb8\xa5\xb8\xde\xbd\xc3\xc1\xf6 \xb9\xde\xc0\xbd MSG_ID = %X",
                      pMsg->m_wMsgID);
    }
    pMsg->m_nRead = pMsg->m_nWritten;
    return 0;
}

// 0x860310 (command 45)
void CPSCharacterSelect::PreviousPage()
{
    if ( m_byPage )
        --m_byPage;
    int nCount = m_byPage + 1 >= m_byPageCount ? (m_byCharacterCount & 3) : CHARACTERS_PER_PAGE;
    PlaceRenameMarkers(nCount);
    SortCharacters();
    UpdatePageControls();
    AdjustInputLockCount(0);
}

// 0x860450 (command 46)
void CPSCharacterSelect::NextPage()
{
    ++m_byPage;
    if ( m_byPage > m_byPageCount - 1 )
        m_byPage = m_byPageCount - 1;
    int nCount = m_byPage + 1 >= m_byPageCount ? (m_byCharacterCount & 3) : CHARACTERS_PER_PAGE;
    PlaceRenameMarkers(nCount);
    SortCharacters();
    UpdatePageControls();
    AdjustInputLockCount(0);
}

// 0x8548D0
void CPSCharacterSelect::ShowUnityServerWindow(BYTE bShow)
{
    if ( bShow )
    {
        FadeControl(FindControl(CONTROL_UNITY_WINDOW), 255, kFadeSeconds, 1);
        FindControl(CONTROL_DIM)->SetFadeMode(0, 128, kFadeSeconds, 0.0f, 1);
        g_pSoundBody->PlayUiSound(L"snd_window_open");
        CIFListCtrl* pText = static_cast<CIFListCtrl*>(FindControl(CONTROL_UNITY_TEXT));
        CIFScrollBar* pScrollBar = static_cast<CIFScrollBar*>(FindControl(CONTROL_UNITY_SCROLLBAR));
        static_cast<CIFVerticalScroll*>(FindControl(CONTROL_UNITY_SCROLL))->Initialize(140, 0, 0, 0);
        pText->SetScrollBar(pScrollBar);
    }
    else
    {
        FadeControl(FindControl(CONTROL_UNITY_WINDOW), 0, kFadeSeconds, 1);
        FindControl(CONTROL_DIM)->SetFadeMode(128, 0, kFadeSeconds, 0.0f, 1);
        g_pSoundBody->PlayUiSound(L"snd_window_close");
        m_nState = STATE_SELECT;
    }
    AdjustInputLockCount(0);
}

// 0x854A40 (command 902)
void CPSCharacterSelect::OnUnityServerCloseClicked()
{
    ShowUnityServerWindow(0);
}

// 0x854A50 (command 942)
void CPSCharacterSelect::HideNameDuplicate()
{
    FindControl(CONTROL_NAME_IN_USE_WINDOW)->SetVisible(0);
}

// 0x8548B0 (message 0x8064)
int CPSCharacterSelect::OnFadeNotify(int /*wParam*/, int /*lParam*/)
{
    if ( GetMessageSenderControlId() == CONTROL_CONFIRM_WINDOW )
        AdjustInputLockCount(0);
    return 1;
}

// 0x858770
void CPSCharacterSelect::SendJoinRequest()
{
    UINT nSelected = s_bySelectedCharacter;
    LString strName = WideToLString(m_vecSorted.at(nSelected)->m_entry.strName);
    SObjectDefinition* pObject = g_GlobalDataManager.FindObjectRecordById(m_vecSorted.at(nSelected)->m_entry.dwRefObjId);
    if ( pObject )
    {
        // The party item mode follows the country (1 for the European, 0 for the Chinese races).
        if ( pObject->byCountry == 1 )
            g_charDependentData.GetParty()->dw00 = 1;
        else if ( pObject->byCountry == 0 )
            g_charDependentData.GetParty()->dw00 = 0;
    }
    if ( BeginNetRequest(OPCODE_JOIN, FALSE) )
    {
        CMsgStreamBuffer msg(OPCODE_JOIN);
        msg.WriteString(strName.c_str());
        SendNetMessage(&msg);
    }
    AdjustInputLockCount(1);
}

// 0x858BF0 (command 14)
void CPSCharacterSelect::OnStartClicked()
{
    SendJoinRequest();
}

// 0x858950
void CPSCharacterSelect::ShowDeleteConfirm(BYTE bShow)
{
    CIFWnd* pWindow = FindControl(CONTROL_CONFIRM_WINDOW);
    if ( !bShow )
    {
        FadeControl(pWindow, 0, kFadeSeconds, 1);
        FindControl(CONTROL_DIM)->SetFadeMode(128, 0, kFadeSeconds, 0.0f, 1);
        g_pSoundBody->PlayUiSound(L"snd_window_close");
        AdjustInputLockCount(1);
        return;
    }
    FadeControl(pWindow, 255, kFadeSeconds, 1);
    FindControl(CONTROL_DIM)->SetFadeMode(0, 128, kFadeSeconds, 0.0f, 1);
    g_pSoundBody->PlayUiSound(L"snd_window_open");
    CIFWnd* pText = FindControl(CONTROL_CONFIRM_TEXT);
    CIFWnd* pButton = FindControl(CONTROL_CONFIRM_BUTTON);
    if ( GetSelectedCharacter()->m_entry.bDeleting )
    {
        m_bDeleteMode = 0;
        pText->SetText(GetUiText(L"UIO_STT_CHAR_RECOVERY_CONFIRM"));
        pButton->SetText(GetUiText(L"UIO_STT_CHAR_RECOVERY"));
    }
    else
    {
        m_bDeleteMode = 1;
        pText->SetText(GetUiText(L"UIO_STT_CHAR_DEL_CONFIRM"));
        pButton->SetText(GetUiText(L"UIO_SELCHAR_CTL_DELETE"));
    }
    m_nState = STATE_DELETE_CONFIRM;
    AdjustInputLockCount(1);
}

// 0x858B30 (command 25)
void CPSCharacterSelect::OnRestoreClicked()
{
    ShowDeleteConfirm(1);
}

// 0x858B40 (command 15)
void CPSCharacterSelect::OnDeleteClicked()
{
    SCharacterInfo* pInfo = m_vecSorted[s_bySelectedCharacter];
    if ( pInfo->m_entry.byGuildMemberClass )
    {
        if ( pInfo->m_entry.byGuildMemberClass == 1 )
            ShowLocalizedMessageBox(L"UIO_MSG_CHAR_DEL_WANNING_CONFIRM_MEMBER");
        else if ( pInfo->m_entry.byGuildMemberClass == 2 )
            ShowLocalizedMessageBox(L"UIO_MSG_CHAR_DEL_WANNING_CONFIRM_MASTER");
    }
    else if ( pInfo->m_entry.byAcademyMemberClass )
    {
        if ( pInfo->m_entry.byAcademyMemberClass == 1 )
            ShowLocalizedMessageBox(L"UIO_MSG_CHAR_DEL_WANNING_CONFIRM_STUDENT");
        else if ( pInfo->m_entry.byAcademyMemberClass == 2 )
            ShowLocalizedMessageBox(L"UIO_MSG_CHAR_DEL_WANNING_CONFIRM_GUARDIAN");
    }
    else
    {
        ShowDeleteConfirm(1);
    }
}

// 0x858C00 (command 42)
void CPSCharacterSelect::ConfirmDeleteOrRestore()
{
    LString strName;
    WideToMulti(m_vecSorted[s_bySelectedCharacter]->m_entry.strName.c_str(), &strName);
    if ( m_bDeleteMode )
    {
        if ( BeginNetRequest(OPCODE_CHARACTER, FALSE) )
        {
            CMsgStreamBuffer msg(OPCODE_CHARACTER);
            BYTE byAction = CHARACTER_DELETE;
            msg << byAction;
            msg.WriteString(strName.c_str());
            SendNetMessage(&msg);
        }
    }
    else
    {
        if ( BeginNetRequest(OPCODE_CHARACTER, FALSE) )
        {
            CMsgStreamBuffer msg(OPCODE_CHARACTER);
            BYTE byAction = CHARACTER_RESTORE;
            msg << byAction;
            msg.WriteString(strName.c_str());
            SendNetMessage(&msg);
        }
        ShowLocalizedMessageBox(L"");
    }
    AdjustInputLockCount(1);
}

// 0x858E30 (command 43)
void CPSCharacterSelect::OnCancelDeleteConfirm()
{
    m_nState = STATE_FOCUSED;
    ShowDeleteConfirm(0);
}

// 0x859060 (command 927)
void CPSCharacterSelect::OnConfirmRename()
{
    if ( FindControl(CONTROL_NAME_IN_USE_WINDOW)->IsVisible() == 1 )
        return;
    LWString strNewName(FindControl(CONTROL_RENAME_EDIT)->GetText());
    if ( m_nRenameReason == RENAME_CHARACTER )
    {
        if ( !ValidateNewCharacterName() )
            return;
        if ( BeginNetRequest(OPCODE_RENAME, FALSE) )
        {
            CMsgStreamBuffer msg(OPCODE_RENAME);
            BYTE byAction = RENAME_CHARACTER_NAME;
            msg << byAction;
            msg << WideToLString(GetSelectedCharacter()->m_entry.strName);
            strNewName = SanitizeQuotesAndSemicolon(strNewName);
            msg << WideToLString(strNewName);
            SendNetMessage(&msg);
        }
    }
    else if ( m_nRenameReason == RENAME_GUILD )
    {
        CStringCheck* pFilter = g_Game.m_pStringCheck;   // 0x4F9C90 (inline)
        LWString strCheck(FindControl(CONTROL_RENAME_EDIT)->GetText());
        if ( !pFilter->IsAllowedName(strCheck) )
        {
            m_nState = STATE_FOCUSED;
            ShowLocalizedMessageBox(L"UIIT_MSG_GUILD_NOT_CREATE");
            return;
        }
        if ( BeginNetRequest(OPCODE_RENAME, FALSE) )
        {
            CMsgStreamBuffer msg(OPCODE_RENAME);
            BYTE byAction = RENAME_GUILD_NAME;
            msg << byAction;
            msg << WideToLString(GetSelectedCharacter()->m_entry.strName);
            strNewName = SanitizeQuotesAndSemicolon(strNewName);
            msg << WideToLString(strNewName);
            SendNetMessage(&msg);
        }
    }
}

// 0x854A80
int CPSCharacterSelect::OnChar(int /*nChar*/, int /*nRepeat*/, int /*nFlags*/)
{
    return 0;
}
