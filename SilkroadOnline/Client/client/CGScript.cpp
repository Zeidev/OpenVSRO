#include "Landscape/MapEngine/SWorld.h"          // g_World (accessor 0x9EDD60 inlined; first: winsock2.h)
#include "CIFMainPopup.h"
#include "CIFEquipment.h"
#include "NavMesh_new/RegionManagerBody.h"      // g_pRegionManager (IsLineWalkable)
#include "CGScript.h"
#include "ScriptText.h"                       // StripScriptComments
#include "CIDecoStopObj.h"                 // the S_EffectCreate / S_EffectRelease effect objects
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "gfx/gfxmainframe/FrameTime.h"         // g_dwElapsedTime / g_fElapsedTime / g_dwFrameTime
#include "CObjChild.h"                          // STimerEntry (the running timer)
#include "CGame.h"                              // GetCurrentDisplayConfig
#include "SDisplayConfig.h"
#include "CGFXMainFrame.h"                      // g_pMainFrame: the game camera
#include "CGInterface.h"                        // g_pCGInterface: the camera zoom
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CICUser.h"                            // g_CICUserRuntimeClass, GetEquipSlotFromTypeId
#include "CGlobalDataManager.h"                 // g_GlobalDataManager: the item data
#include "Data/CItemData.h"
#include "CCObjAnimation.h"                     // CIObject::m_pAnimation
#include "ICompoundObj.h"                       // the animation model
#include "SC_ObjectRelease.h"
#include "SC_ObjectMoveTo.h"
#include "SC_ObjectTurn.h"
#include "SC_ObjectMotionState.h"
#include "SC_ObjectOptionSet.h"
#include "SC_ObjectEquipSet.h"
#include "SC_AniToNameDel.h"
#include "SC_ObjectAniToIndex.h"
#include "SC_ObjectAniToName.h"
#include "CIFStatic.h"                          // the script text labels
#include "SC_StaticCreate.h"
#include "SC_StaticCreateEx.h"
#include "SC_StaticRelease.h"
#include "SC_TextBoxCreate.h"
#include "SC_TextBoxCreateEx.h"
#include "SC_TextBoxAdd.h"
#include "SC_TextBoxRelease.h"
#include "SC_TextBoxDel.h"
#include "SC_TextBoxDelAll.h"
#include "SC_TextBoxAniCreate.h"
#include "SC_TextBoxAniCreateEx.h"
#include "SC_TextBoxAniRelease.h"
#include "SC_TextBoxAniAdd.h"
#include "SC_TextBoxAniDelAll.h"
#include "SC_SetWorldTime.h"
#include "SC_SubTitle.h"
#include "SC_CameraSetState.h"
#include "SC_ViewSightRanger.h"
#include "SC_SoundPlay.h"
#include "SC_SetBGM.h"
#include "SC_CameraCreate.h"
#include "SC_CameraInsert.h"
#include "SC_CameraTeleport.h"
#include "SC_CameraShake.h"
#include "CCameraScenario.h"
#include "SC_Start.h"
#include "SC_End.h"
#include "SC_ChatPlayer.h"
#include "SC_ChatNotice.h"
#include "SC_ObjectCreate.h"
#include "SC_ObjectCreateIndex.h"
#include "SC_ObjectEquipSetIndex.h"
#include "SC_EffectCreate.h"
#include "SC_EffectRelease.h"
#include "SC_DecoEftAdd.h"
#include "SC_DecoEftClear.h"
#include "SC_Teleport.h"
#include "SC_Fade.h"
#include "SC_Lighting.h"
#include "SC_NonCharacterCreate.h"
#include "SC_DecoSkillTarget.h"
#include "SC_DecoSkillTargetFire.h"
#include "SC_Ride.h"
#include "sSLightingTime.h"
#include "Data/CCharacterData.h"
#include "CICScriptObj.h"                       // InitializeScriptCharacter
#include "CCObjCharacter.h"                     // m_pAnimationSetName / SetBodyShape / m_byBodyShape
#include "AnimationSetNames.h"                  // g_aAnimationSetNames (ANIMSET_CART)
#include "CSOItem.h"                            // the avatar items (SaveGameData)
#include "CGWorld.h"                            // g_pGWorld (S_Teleport)
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer (S_DecoSkillTarget)
#include "GlobalEffectManager.h"                // g_GlobalEffectManager (FindSkillEffectDef)
#include "SSkillEffectDef.h"
#include "NavMesh_new/RegionID.h"               // NavPlace (S_Teleport)
#include "CRStateMgr.h"                         // g_RStateMgr (0x01112428): the render-state cache
#include "CD3DApplication.h"                    // g_nBackBufferWidth / g_nBackBufferHeight
#include "SGFXCamera.h"
#include "CGEffSoundBody.h"                     // g_pSoundBody
#include "CCOSDataMgr.h"                        // the local player's COS list
#include "CICCos.h"                             // g_CICCosRuntimeClass
#include "CIObject.h"
#include "CEntityManager.h"                     // g_pEntityManager
#include "ICScriptObjManager.h"                 // g_ICScriptObjManager
#include "CGlobalObj.h"                         // g_GlobalObj: the resource manager
#include "IResourceMgr.h"
#include "CIFTextBox.h"                         // the script log window
#include "sIFStaticFade.h"
#include "CTextStringManager.h"                 // g_TextStringManager: the "*<key>" texts
#include "CCharacterDependentData.h"            // g_charDependentData: the party ("#party(")
#include "CIGIDObject.h"                       // CIGIDObject::GetGidObjectByName (ShowPartyMembers)
#include "StringConvert.h"                      // Utf8ToLWString
#include "GFXFileManager/FileManager.h"         // IFileManager
#include "gfx/gfxmainframe/StringLineReaderW.h" // CStringLineReaderW
#include "gfx/gfxmainframe/StringProcessW.h"    // CStringProcessW
#include "gfx/gfxmainframe/StringSeparatorsW.h" // STRING_SEPARATORS_W
#include "BSLib/BSDebug.h"                      // BSDebugOutput / BSAssertDialog
#include <stdio.h>                              // swprintf_s / vswprintf_s / sprintf_s
#include <stdlib.h>                             // _wtof / _wtol / _itow_s / rand
#include <string.h>                             // wcsncmp / wcsncpy_s / wcscpy_s / strcmp
#include <math.h>                               // fabs / sinf / cosf
#include "CIDecoSkill.h"
#include "CIFNotify.h"   // ShowNotification (0x7B3EB0)

// --- runtime-class record (built by the unported class-registration code) ---
SGWndRuntimeClass g_CGScriptRuntimeClass("CGScript",
                                         CGScript::CreateObject,
                                         CGScript::DestroyObject,
                                         &g_CGWndRuntimeClass,
                                         sizeof(CGScript), 0);

LSet<CGScript*>::Type CGScript::s_setInstances;                         // 0x00EE7648
LHashMap<LWString, UScriptFunction>::Type CGScript::s_hashScriptFunctions;   // 0x00EE7654
int CGScript::s_bEchoErrorsToChat = 0;                                  // 0x00EE7644

// 0x00EE785C: the text box every run command is echoed to ("Time : N, FunName: Name"); none by default.
CIFTextBox* g_pScriptLogTextBox = NULL;

// The message map of CGScript (0xD82F84).
BEGIN_MSGMAP(CGScript, CObjChild)
    MSGMAP_ENTRY(0x101, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CGScript::OnKeyUp)      // 0x503E40
    MSGMAP_ENTRY(0x80A, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CGScript::RepositionWindows)   // 0x51A900
END_MSGMAP()


namespace
{
    const DWORD TIMER_CAMERA_END   = 1;
    const DWORD TIMER_CAMERA_SHAKE = 2;
    const UINT  WORLD_OPTION_VIEW_RANGE = 8;   // SWorld::SetOption / IsOptionEnabled: the view range

    const DWORD STOP_EFFECT_NONE   = (DWORD)-1;
    const int   SCRIPT_STOP        = -1;    // PFN_SCRIPT_PROCESS results
    const int   SCRIPT_YIELD       = 2;

    // The script text.
    const int   kExpandBufferChars = 2048;          // ExpandExpressions / ExpandLoopBody line buffer
    const int   kLoopKeywordChars  = 7;             // "SS_LOOP"
    const wchar_t kLoopKeyword[]   = L"SS_LOOP";    // 0xD86C80
    const wchar_t kBlockBegin[]    = L"{";          // 0xD86C90
    const wchar_t kBlockEnd[]      = L"}";          // 0xD8581C
    const wchar_t kLoopValue[]     = L"#loop(";     // 0xD855D0 "#loop(<n>,<name>)": n + the value
    const int   kLoopValueChars    = 6;
    const wchar_t kRandValue[]     = L"#rand(";     // 0xD8394C "#rand(<min>,<max>)"
    const int   kRandValueChars    = 6;
    const wchar_t kPartyValue[]    = L"#party(";    // 0xD83930 "#party(<n>)": the name of party member n
    const int   kPartyValueChars   = 7;
    const wchar_t kProcessPrefix[] = L"Process_";   // 0xD85254
    const wchar_t kNotFound[]      = L" <= Not Find";
    // 0xD8390C: "the value is past the party member count, set by force" (Korean).
    const wchar_t kPartyIndexClamped[] =
        L"\uD30C\uD2F0\uC6D0\uC218\uB97C \uB118\uC5B4\uAC14\uC74C \uAC15\uC81C\uB85C \uC14B\uD305";
    // 0xD838F4: "not in party mode now" (Korean).
    const wchar_t kNotPartyMode[]  = L"\uD604\uC7AC\uD30C\uD2F0\uBAA8\uB4DC\uAC00 \uC544\uB2D8";
    // 0xD838C4: "SCR_Valist: cannot find ','" (Korean).
    const wchar_t kNoFormatArgument[] = L"SCR_Valist,  ,\uB97C \uCC3E\uC744\uC218 \uC5C6\uC74C";
    const DWORD kErrorColor        = 0xFFFF0000;
    const int   kRandTextChars     = 16;
    const int   kLoopValueTextChars = 22;
    const float kDesignWidth       = 800.0f;        // ScaleScreenCoordinates: the script's screen
    const float kDesignHeight      = 600.0f;
    const char  kScriptSourceFile[] = "D:\\vss-od\\Silkroad\\Client\\client\\GScript.cpp";

    // UpdateCameraTarget: the camera lift for the game camera's zoom.
    const float kLiftBase          = 14.2f;
    const float kLiftZoomRange     = 140.0f;
    const float kLiftZoomBase      = 150.0f;
    const float kRiderHeightScale  = 0.25f;
    const float kWalkerHeightDrop  = 3.8f;

}

// 0x52C960
CGScript::CGScript()
{
    s_setInstances.insert(this);
    RegisterScriptFunctions();
    m_pCameraTrack = NULL;
    m_dwFlags = 0;
    m_dwScriptTimeMs = 0;
    m_byBarSpeed = 0;
    m_nBarHeight = 0;
    m_nBarTargetHeight = 0;
    m_bObjectsHidden = 0;
    m_bCameraActive = 0;
    m_pCameraTarget = NULL;
    m_bGameStateSaved = 0;
    m_bCustomCamera = 0;
    m_nSavedViewRange = -1;
    m_dwNextObjectId = 0;
}

// 0x528D10 (scalar deleting 0x529560)
CGScript::~CGScript()
{
    s_setInstances.erase(this);
    ClearAll(0);
    if ( m_bGameStateSaved == 1 )
        RestoreGameState();
    if ( s_setInstances.empty() )
        SetUiModeActive(0);
    if ( m_nSavedViewRange != -1 )
        g_World.SetOption(WORLD_OPTION_VIEW_RANGE, m_nSavedViewRange);
    // The containers and CGWnd destruct implicitly.
}

// 0x52CFC0
CGScript* CGScript::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CGScript));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CGScript();
}

// 0x503AB0 (inline): the scalar deleting destructor with flags 1.
void CGScript::DestroyObject(CGScript* pObject)
{
    if ( pObject )
    {
        pObject->~CGScript();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5290B0)
void* CGScript::GetClassMetadataAddress()
{
    return &g_CGScriptRuntimeClass;
}

// slot 1 (0x5290C0): the record's +0x0C dword (0xEE7688).
INT_PTR CGScript::GetClassMetadataValue()
{
    return (INT_PTR)g_CGScriptRuntimeClass.pParent;
}

// slot 3 (0x503CC0)
void* CGScript::GetSharedDispatchMetadata()
{
    return &g_CGScriptMessageMap;
}

// slot 5 (0x506DB0)
void CGScript::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId == TIMER_CAMERA_END )
    {
        KillTimer(TIMER_CAMERA_END);
        KillTimer(TIMER_CAMERA_SHAKE);
        m_cameraShake.Reset();
    }
    else if ( dwTimerId == TIMER_CAMERA_SHAKE && m_cameraShake.bActive == 1 )
    {
        m_cameraShake.Update(g_dwFrameTime - CObjChild::s_pCurrentTimer->dwLastFireTime);
    }
}

// slot 10 (0x503CD0)
char CGScript::OnCreate(int /*nParam*/)
{
    m_nScreenWidth = GetCurrentDisplayConfig()->nScreenWidth;
    m_nScreenHeight = GetCurrentDisplayConfig()->nScreenHeight;
    return 1;
}

// slot 11 (0x503D00)
char CGScript::OnDestroy()
{
    return 1;
}

// slot 12 (0x51D6B0)
void CGScript::UpdateChildrenAndOrder()
{
    const DWORD dwPrevMs = m_dwScriptTimeMs;
    m_dwScriptTimeMs = dwPrevMs + g_dwElapsedTime;
    ExecuteCommands(dwPrevMs, m_dwScriptTimeMs);

    if ( !m_lstStaticFades.empty() )
    {
        LList<sIFStaticFade*>::Type::iterator it = m_lstStaticFades.begin();
        while ( it != m_lstStaticFades.end() )
        {
            sIFStaticFade* pFade = *it;
            if ( pFade->Update(g_dwElapsedTime) )
            {
                ++it;
                continue;
            }
            pFade->OnFinished();
            delete pFade;   // the original: ~sIFStaticFade, then free
            it = m_lstStaticFades.erase(it);
        }
    }

    m_letterbox.Update(g_dwElapsedTime);
    if ( m_bCameraActive != 1 )
        return;

    if ( m_dwFlags & FLAG_CAMERA_TRACK )
        UpdateCameraPath();
    else if ( !m_bCustomCamera )
        UpdateCameraTarget();
    if ( m_cameraShake.bActive )
    {
        m_vCameraLookAt.x += m_cameraShake.fOffsetX;
        m_vCameraLookAt.y += m_cameraShake.fOffsetY;
    }
    g_pCGInterface->SetCameraDistanceBoth(m_fCameraDistance);
    SGFXCamera& camera = g_pMainFrame->m_Camera;
    camera.vLookAt = m_vCameraLookAt;
    camera.fPitch = m_fCameraPitch;
    camera.fYaw = m_fCameraYaw;
    camera.fRoll = m_fCameraRoll;
    camera.fDistance = m_fCameraDistance;
}

// slot 13 (0x520560)
int CGScript::DispatchEnabledPhases()
{
    RenderLighting();
    RenderLetterbox();
    m_letterbox.Draw();
    return 0;
}

// slot 17 (0x503E30)
char CGScript::DispatchInputTree(MSG* /*pMsg*/)
{
    return 0;
}

// 0x51CD10
void CGScript::ClearAll(int bImmediate)
{
    for ( LList<DWORD>::Type::iterator it = m_lstScriptObjKeys.begin(); it != m_lstScriptObjKeys.end(); ++it )
        g_ICScriptObjManager.RemoveObjectByKey(*it, bImmediate);
    m_lstScriptObjKeys.clear();

    for ( LList<CScriptCommandBase*>::Type::iterator it = m_lstQueue.begin(); it != m_lstQueue.end(); ++it )
        delete *it;
    m_lstQueue.clear();

    for ( LMap<DWORD, DWORD>::Type::iterator it = m_mapStopEffects.begin(); it != m_mapStopEffects.end(); ++it )
    {
        if ( it->second == STOP_EFFECT_NONE )
            continue;
        CIDecoStopObj* pStopObj = static_cast<CIDecoStopObj*>(g_pEntityManager->FindEntity(it->second));
        if ( pStopObj )
        {
            IEasyFxEffect* pEffect = pStopObj->m_effect.pEffect;
            pEffect->SetLoop(0);
            pStopObj->FinishEffect();
        }
    }
    m_mapStopEffects.clear();

    for ( LHashMap<LString, SAnimation>::Type::iterator it = m_hashAnimations.begin();
          it != m_hashAnimations.end(); ++it )
        g_GlobalObj.GetResourceManager()->ReleasePrimitive(it->second.pPrimitive);
    m_hashAnimations.clear();

    if ( m_bObjectsHidden )
    {
        ShowPartyMembers(TRUE);
        m_bObjectsHidden = 0;
    }

    m_mapIFWnd.clear();   // the windows are child windows

    if ( !m_lstStaticFades.empty() )
    {
        for ( LList<sIFStaticFade*>::Type::iterator it = m_lstStaticFades.begin(); it != m_lstStaticFades.end(); ++it )
            delete *it;   // the original: ~sIFStaticFade, then free
        m_lstStaticFades.clear();
    }

    for ( LMap<DWORD, CICharactor*>::Type::iterator it = m_mapObject.begin(); it != m_mapObject.end(); ++it )
    {
        CICharactor* pObject = it->second;
        if ( g_pEntityManager->FindEntity(pObject->m_dwEntityId) )
            g_pEntityManager->DeferEntityRemoval(pObject);
    }
    m_mapObject.clear();

    for ( LMap<DWORD, DWORD>::Type::iterator it = m_mapScriptObjects.begin(); it != m_mapScriptObjects.end(); ++it )
        g_ICScriptObjManager.RemoveObjectByKey(it->second, 0);
    m_mapScriptObjects.clear();

    for ( LMap<DWORD, CCharacterData*>::Type::iterator it = m_mapCharacterData.begin();
          it != m_mapCharacterData.end(); ++it )
        delete it->second;
    m_mapCharacterData.clear();
}

// 0x5162A0
void CGScript::RestoreGameState()
{
    g_pLocalPlayer->m_dwRenderFlags &= ~CIObject::RENDER_HIDDEN;
    SetPlayerObjectsVisible(1);
    EndCinematicMode();
}

// 0x518770
void CGScript::ExecuteCommands(DWORD dwPrevMs, DWORD dwNowMs)
{
    if ( m_lstQueue.empty() || dwPrevMs >= dwNowMs )
        return;
    LList<CScriptCommandBase*>::Type::iterator it = m_lstQueue.begin();
    while ( it != m_lstQueue.end() )
    {
        CScriptCommandBase* pCommand = *it;
        if ( pCommand->m_dwTimeMs >= dwNowMs )
        {
            ++it;
            continue;
        }
        if ( g_pScriptLogTextBox )
            g_pScriptLogTextBox->AddTextW(FormatScriptCommand(pCommand), 0, (DWORD)-1, (DWORD)-1, (DWORD)-1, 0, 1);

        const int nResult = (this->*pCommand->m_pfnProcess)(pCommand);
        if ( nResult == SCRIPT_STOP )
        {
            CGWnd::ScheduleWindowDelete(this);   // inline 0x5041A0
        }
        else if ( nResult == SCRIPT_YIELD )
        {
            delete pCommand;
            m_lstQueue.erase(it);
            return;
        }
        delete pCommand;
        it = m_lstQueue.erase(it);
    }
}

// 0x503D30
void CGScript::UpdateCameraTarget()
{
    if ( !m_pCameraTarget )
        return;
    m_vCameraLookAt = m_pCameraTarget->m_vLocalPos;
    // the local player's height (inline 0x9C7730): a quarter while riding
    float fHeight;
    if ( g_pLocalPlayer->GetRideObject() )
        fHeight = g_pLocalPlayer->m_fModelHeight * kRiderHeightScale;
    else
        fHeight = g_pLocalPlayer->m_fModelHeight - kWalkerHeightDrop;
    const float fZoom = g_pCGInterface->m_fCameraZoom;
    const float fLift = (kLiftBase - fHeight) / kLiftZoomRange * (fZoom - kLiftZoomBase) + kLiftBase;
    m_vCameraLookAt.y += fLift;
    m_fCameraDistance = fZoom;
}

// 0x506BC0
void CGScript::UpdateCameraPath()
{
    WORD wRegionId;   // not used
    m_pCameraTrack->Evaluate(g_fElapsedTime, &wRegionId, &m_vCameraLookAt, &m_fCameraPitch);
}

// 0x503E50
void CGScript::ScaleScreenCoordinates(int x, int y, int* px, int* py)
{
    const float fScaleY = (float)y / kDesignHeight;
    const float fScreenY = fScaleY * (float)m_nScreenHeight;
    const float fScaleX = (float)x / kDesignWidth;
    const float fScreenX = fScaleX * (float)m_nScreenWidth;
    *px = (int)fScreenX;
    *py = (int)fScreenY;
}

// --- the script text ---

namespace
{
    // The separators of every script token: tab and blank.
    void InitScriptSeparators(STRING_SEPARATORS_W& separators)
    {
        separators.AddSeparator(L'\t').AddSeparator(L' ');
    }

    // A script error: echoed to the chat window when enabled, always to the script log.
    void ReportScriptError(CGScript* pScript, const wchar_t* pszText)
    {
        if ( CGScript::s_bEchoErrorsToChat == 1 )
            g_pCGInterface->PrintChat(1, pszText, kErrorColor, 1);
        pScript->DebugLog(L"%s", pszText);
    }
}

// 0x52D200
BOOL CGScript::ExecuteScriptFile(const LString& strPath, IFileManager* pFileManager)
{
    if ( strPath.empty() )
        return TRUE;
    if ( strPath[0] == '|' )
    {
        if ( !strcmp(strPath.c_str(), "|EUROP_INTRO") )
        {
            BSDebugOutput("Script : Europ Intro Create Start");
            SpawnEuropeIntroObjects();
            BSDebugOutput("Script : Europ Intro Create End");
        }
        if ( !strcmp(strPath.c_str(), "|CHINA_JANGAN") )
        {
            BSDebugOutput("Script : China Jangan Create Start");
            const DWORD dwStart = GetTickCount();
            SpawnChinaJanganObjects();
            const DWORD dwEnd = GetTickCount();
            BSDebugOutput("Script : China Jangan Create End");
            char szText[100];
            sprintf_s(szText, sizeof(szText), "Script : China Jangan Create Time -> %.3f\r\n",
                      (double)(dwEnd - dwStart) / 1000.0);
            OutputDebugStringA(szText);
            if ( g_Game.m_settings.bLodDebug && g_pCGInterface )
                g_pCGInterface->ShowSystemMessageByType(0, Utf8ToLWString(szText).c_str());
        }
        m_dwScriptTimeMs = 0;
        return TRUE;
    }
    BSDebugOutput("Script File : %s Start", strPath.c_str());
    if ( !LoadScript(strPath, pFileManager) )
        return FALSE;
    m_dwScriptTimeMs = 0;
    return TRUE;
}

// 0x52D030
BOOL CGScript::LoadScript(const LString& strPath, IFileManager* pFileManager)
{
    wchar_t* pszText = NULL;
    DWORD nChars = 0;
    if ( pFileManager )
    {
        if ( !LoadPackFile(&pszText, &nChars, strPath, pFileManager) )
        {
            DebugLog(L"%s", L"LoadAndRunScriptFile - LoadPackFile(FALSE)");
            return FALSE;
        }
    }
    else if ( !LoadUtf16TextFile(&pszText, &nChars, strPath) )
    {
        return FALSE;
    }

    if ( !StripScriptComments(pszText) )
    {
        DebugLog(L"%s", L"LoadAndRunScriptFile - Util_RemoveComment(FALSE)");
        delete[] pszText;
        return FALSE;
    }
    if ( !ParseScript(pszText, (int)nChars) )
    {
        DebugLog(L"%s", L"LoadAndRunScriptFile - CommandDataPushing(FALSE)");
        delete[] pszText;
        return FALSE;
    }
    delete[] pszText;
    m_hashObjectNames.clear();
    return TRUE;
}

// 0x507E40
BOOL CGScript::LoadPackFile(wchar_t** ppszText, DWORD* pnChars, const LString& strPath,
                            IFileManager* pFileManager)
{
    HANDLE hFile = pFileManager->Open(strPath.c_str(), GENERIC_READ, 0);
    if ( hFile == INVALID_HANDLE_VALUE )
    {
        if ( !BSAssertDialog(2234, kScriptSourceFile, "File Not Find. (LoadData) : \"%s\"", strPath.c_str()) )
            __debugbreak();
        return FALSE;
    }
    // UTF-16LE: the byte-order mark, then the text; the last character becomes the terminator. A
    // file of less than two bytes fails (the original writes the terminator before the buffer).
    const DWORD nChars = pFileManager->GetFileSize(hFile, NULL) >> 1;
    if ( !nChars )
    {
        pFileManager->Close(hFile);
        return FALSE;
    }
    wchar_t* pszText = new wchar_t[nChars];
    *ppszText = pszText;
    pszText[nChars - 1] = 0;
    DWORD dwByteOrderMark = 0;
    DWORD dwRead = 0;
    pFileManager->Read(hFile, &dwByteOrderMark, sizeof(wchar_t), &dwRead);
    pFileManager->Read(hFile, pszText, 2 * nChars - 2, &dwRead);
    pFileManager->Close(hFile);
    *pnChars = nChars;
    return TRUE;
}

// 0x52CDB0
BOOL CGScript::ParseScript(wchar_t* pszText, int nLength)
{
    CStringLineReaderW reader(TRUE, TRUE);
    reader.Attach(pszText, nLength);
    while ( CStringProcessW* pLine = reader.NextNonEmptyLine() )
    {
        // A line that fails as a statement is tried once more as a plain command.
        if ( !ParseStatement(&reader, pLine) && !ParseCommand(pLine) )
            return FALSE;
    }

    // Queue the parsed commands by time (a selection sort; equal times keep the script order).
    while ( !m_lstParsed.empty() )
    {
        LList<CScriptCommandBase*>::Type::iterator itFirst = m_lstParsed.begin();
        LList<CScriptCommandBase*>::Type::iterator it = itFirst;
        for ( ++it; it != m_lstParsed.end(); ++it )
        {
            if ( (*itFirst)->m_dwTimeMs > (*it)->m_dwTimeMs )
                itFirst = it;
        }
        m_lstQueue.push_back(*itFirst);
        m_lstParsed.erase(itFirst);
    }
    return TRUE;
}

// 0x52CD00
BOOL CGScript::ParseStatement(CStringLineReaderW* pReader, CStringProcessW* pLine)
{
    if ( wcsncmp(pLine->m_pszLine, kLoopKeyword, kLoopKeywordChars) )
        return ParseCommand(pLine);
    LVector<SScriptLoopVar>::Type vars;
    ParseLoopHeader(pLine, &vars);
    return ParseLoopBlock(pReader, &vars);
}

// 0x52CC00
BOOL CGScript::ParseLoopBlock(CStringLineReaderW* pReader, LVector<SScriptLoopVar>::Type* pVars)
{
    // The end of the text (no line) fails the block (the original reads through NULL).
    CStringProcessW* pLine = pReader->NextNonEmptyLine();
    if ( !pLine )
        return FALSE;
    const wchar_t* pszLine = pLine->m_pszLine;
    if ( !wcsncmp(pszLine, kBlockBegin, 1) )
    {
        LVector<LWString>::Type body;
        int nDepth = (int)pVars->size();
        ReadLoopBody(pReader, &body);
        return ExpandLoop(pVars, &nDepth, &body);
    }
    if ( !wcsncmp(pszLine, kLoopKeyword, kLoopKeywordChars) )
    {
        ParseLoopHeader(pLine, pVars);
        return ParseLoopBlock(pReader, pVars);
    }
    return FALSE;
}

// 0x52C730
void CGScript::ParseLoopHeader(CStringProcessW* pLine, LVector<SScriptLoopVar>::Type* pVars)
{
    SScriptLoopVar var;
    LWString strToken;
    STRING_SEPARATORS_W separators;
    InitScriptSeparators(separators);
    pLine->ReadToken(&strToken, &separators, true, false);     // "SS_LOOP"
    pLine->ReadToken(&strToken, &separators, true, false);
    var.nFrom = _wtol(strToken.c_str());
    var.nCur = var.nFrom;
    pLine->ReadToken(&strToken, &separators, true, false);
    var.nTo = _wtol(strToken.c_str());
    pLine->ReadToken(&strToken, &separators, true, false);
    var.nStep = _wtol(strToken.c_str());
    pLine->ReadToken(&strToken, &separators, true, false);
    var.strName.assign(strToken, 0, LWString::npos);
    var.nNameLength = (int)strToken.size();
    pVars->push_back(var);
}

// 0x528690
void CGScript::ReadLoopBody(CStringLineReaderW* pReader, LVector<LWString>::Type* pBody)
{
    // A body without its "}" line ends with the text (the original reads past it).
    CStringProcessW* pLine = pReader->NextNonEmptyLine();
    while ( pLine && wcsncmp(pLine->m_pszLine, kBlockEnd, 1) )
    {
        pBody->push_back(LWString(pLine->m_pszLine));
        pLine = pReader->NextNonEmptyLine();
    }
}

// 0x520E70
BOOL CGScript::ExpandLoop(LVector<SScriptLoopVar>::Type* pVars, int* pnDepth, LVector<LWString>::Type* pBody)
{
    int nDepth = *pnDepth - 1;
    for ( DWORD i = (DWORD)(*pVars)[nDepth].nFrom; i < (DWORD)(*pVars)[nDepth].nTo; ++i )
    {
        (*pVars)[nDepth].nCur = (int)i;
        // A body line that does not parse is not reported (the result is dropped).
        if ( nDepth )
            ExpandLoop(pVars, &nDepth, pBody);
        else
            ExpandLoopBody(pVars, &nDepth, pBody);
    }
    return TRUE;
}

// 0x5205E0
BOOL CGScript::ExpandLoopBody(LVector<SScriptLoopVar>::Type* pVars, int* /*pnDepth*/,
                              LVector<LWString>::Type* pBody)
{
    LVector<SScriptLoopVar>::Type& vars = *pVars;
    wchar_t szLine[kExpandBufferChars];
    memset(szLine, 0, sizeof(szLine));
    for ( size_t nBodyLine = 0; nBodyLine < pBody->size(); ++nBodyLine )
    {
        const LWString strBodyLine((*pBody)[nBodyLine]);
        if ( strBodyLine.c_str()[0] == L'}' )
            break;
        LWString strSource(strBodyLine);

        // "#loop(<n>,<name>)", the last one first: n plus the variable's value.
        size_t nMark = strSource.rfind(kLoopValue, LWString::npos, kLoopValueChars);
        while ( nMark != LWString::npos )
        {
            const size_t nNumber = nMark + kLoopValueChars;
            const size_t nComma = strSource.find(L',', nNumber);
            if ( nComma == LWString::npos )
                break;
            const size_t nClose = strSource.find(L')', nComma);
            if ( nClose == LWString::npos )
                break;
            size_t nVar = 0;
            while ( nVar < vars.size()
                    && wcsncmp(vars[nVar].strName.c_str(), strSource.c_str() + nComma + 1, nClose - nComma - 1) )
                ++nVar;
            if ( nVar >= vars.size() )
                break;

            wchar_t szNumber[11] = { 0 };
            wcsncpy_s(szNumber, 10, strSource.c_str() + nNumber, nComma - nNumber);
            const int nValue = vars[nVar].nCur * vars[nVar].nStep + _wtol(szNumber);
            wchar_t szValue[kLoopValueTextChars] = { 0 };
            _itow_s(nValue, szValue, kLoopValueTextChars, 10);
            LWString strExpanded = strSource.substr(0, nMark);
            strExpanded.append(szValue, wcslen(szValue));
            strExpanded.append(strSource.substr(nClose + 1, strSource.size() - nClose - 1), 0, LWString::npos);
            strSource.assign(strExpanded, 0, LWString::npos);
            nMark = strSource.rfind(kLoopValue, LWString::npos, kLoopValueChars);
        }

        // Every <name> of every variable: its value.
        for ( size_t nVar = 0; nVar < vars.size(); ++nVar )
        {
            memset(szLine, 0, sizeof(szLine));
            size_t nOut = 0;
            for ( ;; )
            {
                const SScriptLoopVar& var = vars[nVar];
                const wchar_t* pszName = var.strName.c_str();
                const size_t nFound = strSource.find(pszName, 0, wcslen(pszName));
                if ( nFound == LWString::npos )
                    break;
                wchar_t szValue[16] = { 0 };
                _itow_s(var.nCur * var.nStep, szValue, 16, 10);
                const size_t nValueLength = wcslen(szValue);
                wcsncpy_s(&szLine[nOut], kExpandBufferChars - nOut, strSource.c_str(), nFound);
                nOut += nFound;
                wcsncpy_s(&szLine[nOut], kExpandBufferChars - nOut, szValue, nValueLength);
                nOut += nValueLength;
                const wchar_t* pszRest = strSource.c_str() + nFound + var.nNameLength;
                strSource.assign(pszRest, wcslen(pszRest));
            }
            wcscpy_s(&szLine[nOut], kExpandBufferChars - nOut, strSource.c_str());
            strSource.assign(szLine, wcslen(szLine));
        }

        CStringProcessW line;
        line.Attach(const_cast<wchar_t*>(strSource.c_str()));
        if ( !ParseCommand(&line) )
            return FALSE;
    }
    return TRUE;
}

// 0x51E4C0
BOOL CGScript::ParseCommand(CStringProcessW* pSource)
{
    LWString strText;
    ExpandExpressions(pSource, &strText);   // the result is not checked
    CStringProcessW line;
    line.Attach(const_cast<wchar_t*>(strText.c_str()));

    LWString strToken;
    STRING_SEPARATORS_W separators;
    InitScriptSeparators(separators);
    line.ReadToken(&strToken, &separators, true, false);
    const float fSeconds = (float)_wtof(strToken.c_str());
    const DWORD dwTimeMs = (DWORD)(__int64)(fSeconds * 1000.0);

    line.ReadToken(&strToken, &separators, true, false);
    const PFN_SCRIPT_PARSE pfnParse = FindScriptFunction(strToken).pfnParse;
    if ( !pfnParse )
    {
        ReportScriptError(this, (strToken + kNotFound).c_str());
        return FALSE;
    }
    CScriptCommandBase* pCommand = NULL;
    (this->*pfnParse)(&pCommand, &line, &separators);
    if ( !pCommand )
        return FALSE;   // the handler made no command (the original writes through the unset pointer)

    LWString strProcess(kProcessPrefix, wcslen(kProcessPrefix));
    strProcess.append(strToken, 0, LWString::npos);
    const PFN_SCRIPT_PROCESS pfnProcess = FindScriptFunction(strProcess).pfnProcess;
    if ( !pfnProcess )
    {
        // (The message names the token, not "Process_<token>".)
        ReportScriptError(this, (strToken + kNotFound).c_str());
        delete pCommand;
        return FALSE;
    }
    pCommand->m_pfnProcess = pfnProcess;
    pCommand->m_dwTimeMs = dwTimeMs;
    m_lstParsed.push_back(pCommand);
    return TRUE;
}

// 0x513810
BOOL CGScript::ExpandExpressions(CStringProcessW* pLine, LWString* pstrOut)
{
    STRING_SEPARATORS_W separators;
    InitScriptSeparators(separators);
    wchar_t szLine[kExpandBufferChars];
    memset(szLine, 0, sizeof(szLine));
    LWString strSource(pLine->m_pszLine + pLine->m_nPos);

    // "#rand(<min>,<max>)": min plus a random whole number below max - min, as "%0.1f".
    size_t nMark = strSource.find(kRandValue, 0, kRandValueChars);
    while ( nMark != LWString::npos )
    {
        memset(szLine, 0, sizeof(szLine));
        wcsncpy_s(szLine, kExpandBufferChars, strSource.c_str(), nMark);
        LWString strToken;
        LWString strValue = strSource.substr(nMark, strSource.size() - nMark);
        CStringProcessW expression;
        expression.Attach(const_cast<wchar_t*>(strValue.c_str()));
        expression.ReadToken(&strToken, &separators, true, false);
        const size_t nComma = strToken.find(L',', 0);
        strValue = strToken.substr(kRandValueChars, nComma - kRandValueChars);
        const double dMin = _wtof(strValue.c_str());
        const size_t nClose = strToken.find(L')', 0);
        strValue = strToken.substr(nComma + 1, nClose - nComma - 1);
        const double dMax = _wtof(strValue.c_str());
        const unsigned int nRange = (unsigned int)(__int64)(dMax - dMin);
        const unsigned int nRandom = rand() % nRange;
        wchar_t szValue[kRandTextChars + 1] = { 0 };
        swprintf_s(szValue, kRandTextChars, L"%0.1f", (double)nRandom + dMin);
        const size_t nValueLength = wcslen(szValue);
        wcsncpy_s(&szLine[nMark], kExpandBufferChars - nMark, szValue, nValueLength);
        wcscpy_s(&szLine[nMark + nValueLength], kExpandBufferChars - nValueLength - nMark,
                 strSource.c_str() + nMark + nClose + 1);
        strSource.assign(szLine, wcslen(szLine));
        nMark = strSource.find(kRandValue, 0, kRandValueChars);
    }

    // "#party(<n>)": the name of party member n.
    nMark = strSource.find(kPartyValue, 0, kPartyValueChars);
    if ( nMark == LWString::npos )
    {
        pstrOut->assign(strSource, 0, LWString::npos);
        return TRUE;
    }
    while ( g_charDependentData.IsPartyActive() )
    {
        memset(szLine, 0, sizeof(szLine));
        wcsncpy_s(szLine, kExpandBufferChars, strSource.c_str(), nMark);
        LWString strToken;
        LWString strValue = strSource.substr(nMark, strSource.size() - nMark);
        CStringProcessW expression;
        expression.Attach(const_cast<wchar_t*>(strValue.c_str()));
        expression.ReadToken(&strToken, &separators, true, false);
        const size_t nClose = strToken.find(L')', 0);
        strValue = strToken.substr(kPartyValueChars, nClose - kPartyValueChars);
        const int nWanted = _wtol(strValue.c_str());

        LList<SPartyMember>::Type& members = g_charDependentData.GetParty()->listMembers;
        if ( members.empty() )
            break;                      // no member to name (the original dereferences the list end)
        LList<SPartyMember>::Type::iterator it = members.begin();
        int nIndex = 0;
        for ( ; it != members.end(); ++it )
        {
            if ( nIndex == nWanted )
                break;
            ++nIndex;
        }
        if ( nIndex != nWanted || it == members.end() )
        {
            // Past the last member (n equal to the member count too; the original dereferences the
            // list end there): the last one.
            DebugLog(kPartyIndexClamped);
            --it;
        }
        const LWString& strName = it->strName;
        wcscpy_s(&szLine[nMark], kExpandBufferChars - nMark, strName.c_str());
        wcscpy_s(&szLine[nMark + strName.size()], kExpandBufferChars - strName.size() - nMark,
                 strSource.c_str() + nMark + nClose + 1);
        strSource.assign(szLine, wcslen(szLine));
        nMark = strSource.find(kPartyValue, 0, kPartyValueChars);
        if ( nMark == LWString::npos )
        {
            pstrOut->assign(strSource, 0, LWString::npos);
            return TRUE;
        }
    }
    ReportScriptError(this, kNotPartyMode);
    return FALSE;
}

// 0x510F40
void CGScript::ExpandText(LWString& strText)
{
    LWString strWork;
    if ( strText.c_str()[0] == L'"' )
    {
        const wchar_t* pszInner = strText.c_str() + 1;
        strWork.assign(pszInner, wcslen(pszInner));
    }
    else
    {
        strWork.assign(strText, 0, LWString::npos);
    }
    if ( strWork.c_str()[strWork.size() - 1] == L'"' )
        strWork.assign(strWork.substr(0, strWork.size() - 1), 0, LWString::npos);

    // "*<key>,...": the text of the key (up to the comma, or to the end).
    int nTextEnd = 0;
    int nStar = (int)strWork.find(L'*', 0);
    while ( nStar >= 0 )
    {
        LWString strHead;
        LWString strTail;
        const int nComma = (int)strWork.find(L',', nStar);
        if ( nComma < 0 )
        {
            strHead = strWork.substr(0, nStar);
            strTail = strWork.substr(nStar, strWork.size() - nStar - nTextEnd);
            strTail.assign(g_TextStringManager.GetText(strTail.substr(1, strTail.size() - 1))->c_str());
            strWork.assign(strHead, 0, LWString::npos);
            strWork.append(strTail, 0, LWString::npos);
            break;
        }
        strHead = strWork.substr(nTextEnd, nComma - nTextEnd);
        strTail = strWork.substr(nComma, strWork.size() - nComma - nStar - nTextEnd);
        strWork.assign(g_TextStringManager.GetText(strHead.substr(1, strHead.size() - 1))->c_str());
        nTextEnd = (int)strWork.size();
        strWork.append(strTail, 0, LWString::npos);
        nStar = (int)strWork.find(L'*', nTextEnd);
    }

    // "...%s...,<argument>,...": every "%s" / "%d" takes the argument after the first comma.
    if ( strWork.find(L',', 0) != LWString::npos )
    {
        int nFrom = 0;
        int nPercent = (int)strWork.find(L'%', 0);
        while ( nPercent >= 0 )
        {
            const wchar_t chType = strWork.c_str()[nPercent + 1];
            if ( chType == L's' || chType == L'd' )
            {
                const LWString strBefore = strWork.substr(nFrom, nPercent - nFrom);
                const int nArgument = (int)strWork.find(L',', 0) + 1;
                if ( nArgument == -1 )
                {
                    DebugLog(L"%s", kNoFormatArgument);
                    return;
                }
                int nArgumentEnd = (int)strWork.find(L',', nArgument);
                if ( nArgumentEnd == -1 )
                    nArgumentEnd = (int)strWork.size();
                const LWString strAfter = strWork.substr(nPercent + 2, nArgument - nPercent - nFrom - 3);
                const LWString strArgument = strWork.substr(nArgument, nArgumentEnd - nArgument);
                const LWString strRest = strWork.substr(nArgumentEnd, strWork.size() - nArgumentEnd - nArgument - 1);
                strWork.assign(strBefore, 0, LWString::npos);
                strWork.append(strArgument, 0, LWString::npos);
                strWork.append(strAfter, 0, LWString::npos);
                strWork.append(strRest, 0, LWString::npos);
                nFrom = 0;
            }
            else
            {
                nFrom = nPercent + 1;
            }
            nPercent = (int)strWork.find(L'%', nFrom);
        }
    }
    strText.assign(strWork, 0, LWString::npos);
}

// 0x50E9A0
void CGScript::DebugLog(const wchar_t* pszFormat, ...)
{
    if ( !g_pScriptLogTextBox )
        return;
    wchar_t szText[1024];
    memset(szText, 0, sizeof(szText));
    va_list args;
    va_start(args, pszFormat);
    vswprintf_s(szText, 1024, pszFormat, args);
    va_end(args);
    LWString strText(L"===> ", 5);
    strText.append(szText, wcslen(szText));
    g_pScriptLogTextBox->AddTextW(strText, 0, kErrorColor, (DWORD)-1, (DWORD)-1, 0, 1);
}

// 0x51CBE0
UScriptFunction CGScript::FindScriptFunction(const LWString& strName)
{
    UScriptFunction function;
    function.pfnProcess = NULL;
    if ( s_hashScriptFunctions.empty() )
        return function;
    LHashMap<LWString, UScriptFunction>::Type::iterator it = s_hashScriptFunctions.find(strName);
    if ( it != s_hashScriptFunctions.end() )
        function = it->second;
    return function;
}

// 0x520260
DWORD CGScript::RegisterObjectName(const LWString& strName)
{
    LHashMap<LWString, DWORD>::Type::iterator it = m_hashObjectNames.find(strName);
    if ( it != m_hashObjectNames.end() )
        return it->second;
    m_hashObjectNames.insert(LHashMap<LWString, DWORD>::Type::value_type(strName, m_dwNextObjectId));
    return m_dwNextObjectId++;
}

// 0x520370
DWORD CGScript::ResolveObjectName(const LWString& strName)
{
    LHashMap<LWString, DWORD>::Type::iterator it = m_hashObjectNames.find(strName);
    if ( it == m_hashObjectNames.end() )
        return RegisterObjectName(strName);
    return it->second;
}

// 0x520580
int CGScript::HandleRegionTransition(const LString& strArea)
{
    if ( strcmp(strArea.c_str(), "CHINA_WHARF") && !strcmp(strArea.c_str(), "EUROP_CONSTANTINOPLE") )
        SpawnEuropeIntroObjects();
    return 1;
}

// --- the script objects, windows and animation files ---

// 0x51AA50
CICharactor* CGScript::GetScriptObject(DWORD dwObjectId)
{
    LMap<DWORD, CICharactor*>::Type::iterator it = m_mapObject.find(dwObjectId);
    if ( it == m_mapObject.end() )
    {
        DebugLog(L"%s", L"GetScriptObject, it == m_mapObject.end()");
        return NULL;
    }
    return it->second;
}

// 0x51AAC0
CIFWnd* CGScript::GetIFWnd(DWORD dwId)
{
    LMap<DWORD, CIFWnd*>::Type::iterator it = m_mapIFWnd.find(dwId);
    if ( it == m_mapIFWnd.end() )
    {
        DebugLog(L"%s", L"GetIFWnd, it == m_mapIFWnd.end()");
        return NULL;
    }
    return it->second;
}

// 0x51AB30
void CGScript::ReleaseIFWnd(DWORD dwId)
{
    LMap<DWORD, CIFWnd*>::Type::iterator it = m_mapIFWnd.find(dwId);
    if ( it == m_mapIFWnd.end() )
        DebugLog(L"%s", L"ReleaseIFWnd, it == m_mapIFWnd.end()");
    else
        m_mapIFWnd.erase(it);
}

// 0x51ABA0
BOOL CGScript::ScriptObjectRelease(DWORD dwObjectId)
{
    LMap<DWORD, CICharactor*>::Type::iterator it = m_mapObject.find(dwObjectId);
    if ( it == m_mapObject.end() )
    {
        DebugLog(L"%s", L"ScriptObjectRelease, it == m_mapObject.end()");
        return FALSE;
    }
    CICharactor* pObject = it->second;
    if ( g_pEntityManager->FindEntity(pObject->m_dwEntityId) )
        g_pEntityManager->DeferEntityRemoval(pObject);
    m_mapObject.erase(it);
    return TRUE;
}

// 0x51D3E0
void* CGScript::GetPrimAni(const LWString& strName)
{
    LHashMap<LString, SAnimation>::Type::iterator it = m_hashAnimations.find(WideToLString(strName));
    if ( it == m_hashAnimations.end() )
        return NULL;
    return it->second.pPrimitive;
}

// 0x51D4D0
void* CGScript::FindAnimationHandle(const LWString& strName)
{
    LHashMap<LString, SAnimation>::Type::iterator it = m_hashAnimations.find(WideToLString(strName));
    if ( it == m_hashAnimations.end() )
        return NULL;
    return it->second.pHandle;
}

// 0x51D5C0
void CGScript::SetAnimationHandle(const LWString& strName, void* pHandle)
{
    LHashMap<LString, SAnimation>::Type::iterator it = m_hashAnimations.find(WideToLString(strName));
    if ( it != m_hashAnimations.end() )
        it->second.pHandle = pHandle;
}

// 0x5203E0
void* CGScript::LoadAnimation(const LWString& strName)
{
    const LString strKey = WideToLString(strName);
    LHashMap<LString, SAnimation>::Type::iterator it = m_hashAnimations.find(strKey);
    if ( it != m_hashAnimations.end() )
        return it->second.pPrimitive;
    void* pPrimitive = g_GlobalObj.GetResourceManager()->AcquireAnimation(const_cast<LString*>(&strKey), 1);
    SAnimation animation;
    animation.pHandle = NULL;   // the original leaves it unset until the first play
    animation.pPrimitive = pPrimitive;
    m_hashAnimations.insert(LHashMap<LString, SAnimation>::Type::value_type(strKey, animation));
    return pPrimitive;
}

// --- the commands ---

namespace
{
    // The next argument of a command line into strArg; false when the line has none left.
    bool ReadArgument(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators, LWString& strArg)
    {
        pLine->ReadToken(&strArg, pSeparators, true, false);
        return !strArg.empty();
    }

    // The animation name of an S_ObjectAniToName* line: the text between the line's first two quotes
    // (strFallback when the line has none), then expanded and lowered by the caller.
    void ReadQuotedName(CStringProcessW* pLine, const LWString& strFallback, LWString& strName)
    {
        const LWString strLine(pLine->m_pszLine);
        const int nOpen = (int)strLine.find(L'"', 0);
        const int nClose = (int)strLine.find(L'"', nOpen + 1);
        if ( nOpen <= 0 || nClose <= 0 )
            strName.assign(strFallback, 0, LWString::npos);
        else
            strName.assign(strLine.substr(nOpen + 1, nClose - nOpen - 1), 0, LWString::npos);
    }

    // The lower case of a string in place.
    void LowerString(LWString& str)
    {
        _wcslwr_s(&str[0], str.size() + 1);
    }

    // "*SCR_ANI_NOBLEND" (0xD857F8): the S_ObjectAniTo* mix argument that stops the running animations.
    const wchar_t kAniNoBlend[] = L"*SCR_ANI_NOBLEND";

    // The S_ObjectOptionSet options (SC_ObjectOptionSet::m_nOption), tried in this order; each name is
    // compared over nChars characters (0xD85724 .. 0xD85628).
    enum
    {
        OPTION_NOIDLE     = 1,   // no idle emotes (CICharactor::m_dwUnknown464 bit 0)
        OPTION_NODRAWNAME = 2,   // no name (bit 1)
        OPTION_WALKSPEED  = 3,
        OPTION_RUNSPEED   = 4,
        OPTION_NODRAW     = 5,   // CIObject::RENDER_HIDDEN on
        OPTION_DRAW       = 6,   // and off
        OPTION_NOFRUSTUM  = 7,   // CIObject::RENDER_NO_CULL on
        OPTION_FRUSTUM    = 8,   // and off
    };
    struct SObjectOptionName
    {
        const wchar_t* pszName;
        size_t         nChars;
        int            nOption;
    };
    const SObjectOptionName kObjectOptionNames[] =
    {
        { L"*SCR_OBJ_NOIDLE",     15, OPTION_NOIDLE },
        { L"*SCR_OBJ_NODRAWNAME", 17, OPTION_NODRAWNAME },
        { L"*SCR_OBJ_WALKSPEED",  16, OPTION_WALKSPEED },
        { L"*SCR_OBJ_RUNSPEED",   15, OPTION_RUNSPEED },
        { L"*SCR_OBJ_NODRAW",     15, OPTION_NODRAW },
        { L"*SCR_OBJ_DRAW",       13, OPTION_DRAW },
        { L"*SCR_OBJ_NOFRUSTUM",  18, OPTION_NOFRUSTUM },
        { L"*SCR_OBJ_FRUSTUM",    16, OPTION_FRUSTUM },
    };
    const DWORD kNoIdleFlag      = 0x01;   // CICharactor::m_dwUnknown464 (inline 0x9C7A90)
    const DWORD kNoDrawNameFlag  = 0x02;
    const int   kMotionWalk      = 0;      // SMovementCtl::SetSpeed
    const int   kMotionRun       = 1;
    const BYTE  kStateMoving     = 9;      // CICharactor::TryEnterState
    const double kDegreesToRadians = 0.01745329238474369;
    const DWORD kAnimationFade   = 200;    // the animation blend times (ms)
}

// 0x522280
void CGScript::Parse_S_ObjectRelease(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                     STRING_SEPARATORS_W* pSeparators)
{
    SC_ObjectRelease* pCommand = new SC_ObjectRelease;
    *ppCommand = pCommand;
    LWString strArg;
    if ( ReadArgument(pLine, pSeparators, strArg) )
        pCommand->m_dwObjectId = ResolveObjectName(strArg);
}

// 0x522370
void CGScript::Parse_S_ObjectMoveTo(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                    STRING_SEPARATORS_W* pSeparators)
{
    SC_ObjectMoveTo* pCommand = new SC_ObjectMoveTo;
    *ppCommand = pCommand;
    LWString strArg;
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_dwObjectId = ResolveObjectName(strArg);
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_byRegionX = (BYTE)_wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_byRegionZ = (BYTE)_wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_vPosition.x = (float)_wtof(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_vPosition.y = (float)_wtof(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_vPosition.z = (float)_wtof(strArg.c_str());
}

// 0x5225A0
void CGScript::Parse_S_ObjectTurn(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                  STRING_SEPARATORS_W* pSeparators)
{
    SC_ObjectTurn* pCommand = new SC_ObjectTurn;
    *ppCommand = pCommand;
    LWString strArg;
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_dwObjectId = ResolveObjectName(strArg);
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_fDegrees = (float)_wtof(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_bWithPlayer = (BYTE)_wtol(strArg.c_str());
}

// 0x522720
void CGScript::Parse_S_ObjectMotionState(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                         STRING_SEPARATORS_W* pSeparators)
{
    SC_ObjectMotionState* pCommand = new SC_ObjectMotionState;
    *ppCommand = pCommand;
    LWString strArg;
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_dwObjectId = ResolveObjectName(strArg);
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_byState = (BYTE)_wtol(strArg.c_str());
}

// 0x521520
void CGScript::Parse_S_ObjectOptionSet(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                       STRING_SEPARATORS_W* pSeparators)
{
    SC_ObjectOptionSet* pCommand = new SC_ObjectOptionSet;
    *ppCommand = pCommand;
    LWString strArg;
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_dwObjectId = ResolveObjectName(strArg);
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    for ( size_t i = 0; i < sizeof(kObjectOptionNames) / sizeof(kObjectOptionNames[0]); ++i )
    {
        if ( wcsncmp(strArg.c_str(), kObjectOptionNames[i].pszName, kObjectOptionNames[i].nChars) )
            continue;
        pCommand->m_nOption = kObjectOptionNames[i].nOption;
        if ( pCommand->m_nOption == OPTION_WALKSPEED || pCommand->m_nOption == OPTION_RUNSPEED )
        {
            if ( ReadArgument(pLine, pSeparators, strArg) )
                pCommand->m_fSpeed = (float)_wtof(strArg.c_str());
        }
        return;
    }
}

// 0x526E50
void CGScript::Parse_S_ObjectEquipSet(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                      STRING_SEPARATORS_W* pSeparators)
{
    SC_ObjectEquipSet* pCommand = new SC_ObjectEquipSet;
    *ppCommand = pCommand;
    LWString strArg;
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_dwObjectId = ResolveObjectName(strArg);
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_dwItemId = g_GlobalDataManager.GetItemIdByWideName(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_byPlus = (BYTE)_wtol(strArg.c_str());
}

// 0x526FD0
void CGScript::Parse_S_ObjectAniToName(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                       STRING_SEPARATORS_W* pSeparators)
{
    SC_ObjectAniToName* pCommand = new SC_ObjectAniToName;
    *ppCommand = pCommand;
    LWString strArg;
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_dwObjectId = ResolveObjectName(strArg);
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_bMix = wcscmp(strArg.c_str(), kAniNoBlend) != 0;
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_fBlend = (float)_wtof(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    ReadQuotedName(pLine, strArg, pCommand->m_strAnimation);
    ExpandText(pCommand->m_strAnimation);
    LowerString(pCommand->m_strAnimation);
    LoadAnimation(pCommand->m_strAnimation);
}

// 0x5272A0
void CGScript::Parse_S_ObjectAniToNameDel(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                          STRING_SEPARATORS_W* pSeparators)
{
    SC_AniToNameDel* pCommand = new SC_AniToNameDel;
    *ppCommand = pCommand;
    LWString strArg;
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_dwObjectId = ResolveObjectName(strArg);
    LWString strName(pLine->m_pszLine);
    const int nOpen = (int)strName.find(L'"', 0);
    const int nClose = (int)strName.find(L'"', nOpen + 1);
    if ( nOpen > 0 && nClose > 0 )
        strName.assign(strName.substr(nOpen + 1, nClose - nOpen - 1), 0, LWString::npos);
    ExpandText(strName);
    LowerString(strName);
    pCommand->m_dwAnimation = reinterpret_cast<DWORD_PTR>(FindAnimationHandle(strName));
}

// 0x5274D0
void CGScript::Parse_S_ObjectAniToIndex(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                        STRING_SEPARATORS_W* pSeparators)
{
    SC_ObjectAniToIndex* pCommand = new SC_ObjectAniToIndex;
    *ppCommand = pCommand;
    LWString strArg;
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_dwObjectId = ResolveObjectName(strArg);
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_bMix = wcscmp(strArg.c_str(), kAniNoBlend) != 0;
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_fBlend = (float)_wtof(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    // "*ANI_<name>": the name without the star (an argument without it looks up "").
    LWString strName;
    if ( strArg.c_str()[0] == L'*' )
        strName.assign(strArg.substr(1, strArg.size() - 1), 0, LWString::npos);
    pCommand->m_dwAnimation = (DWORD)g_ICScriptObjManager.GetAnimationID(strName);
}

// 0x527730
void CGScript::Parse_S_ObjectAniToIndexDel(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                           STRING_SEPARATORS_W* pSeparators)
{
    SC_AniToNameDel* pCommand = new SC_AniToNameDel;
    *ppCommand = pCommand;
    LWString strArg;
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_dwObjectId = ResolveObjectName(strArg);
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    LWString strName;
    if ( strArg.c_str()[0] == L'*' )
        strName.assign(strArg.substr(1, strArg.size() - 1), 0, LWString::npos);
    // Not in the original (fix): the name resolves through the animation index table, as in
    // S_ObjectAniToIndex; the original looks it up among the loaded animation files and passes the
    // handle as an index.
    pCommand->m_dwAnimation = (DWORD)g_ICScriptObjManager.GetAnimationID(strName);
}

// 0x527900
void CGScript::Parse_S_ObjectAniStopAll(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                        STRING_SEPARATORS_W* pSeparators)
{
    SC_AniToNameDel* pCommand = new SC_AniToNameDel;
    *ppCommand = pCommand;
    LWString strArg;
    if ( ReadArgument(pLine, pSeparators, strArg) )
        pCommand->m_dwObjectId = ResolveObjectName(strArg);
}

// 0x51AE40
int CGScript::Process_S_ObjectOptionSet(CScriptCommandBase* pCommandBase)
{
    SC_ObjectOptionSet* pCommand = static_cast<SC_ObjectOptionSet*>(pCommandBase);
    CICharactor* pObject = GetScriptObject(pCommand->m_dwObjectId);
    if ( !pObject )
    {
        DebugLog(L"%s", L"Process_S_ObjectOptionSet, pObj == NULL");
        return 0;
    }
    switch ( pCommand->m_nOption )
    {
    case OPTION_NOIDLE:     pObject->m_dwUnknown464 |= kNoIdleFlag; break;
    case OPTION_NODRAWNAME: pObject->m_dwUnknown464 |= kNoDrawNameFlag; break;
    case OPTION_WALKSPEED:  pObject->m_movement.SetSpeed(kMotionWalk, pCommand->m_fSpeed, 1.0f, 1.0f); break;
    case OPTION_RUNSPEED:   pObject->m_movement.SetSpeed(kMotionRun, pCommand->m_fSpeed, 1.0f, 1.0f); break;
    case OPTION_NODRAW:     pObject->AddRenderFlags(CIObject::RENDER_HIDDEN); break;
    case OPTION_DRAW:       pObject->RemoveRenderFlags(CIObject::RENDER_HIDDEN); break;
    case OPTION_NOFRUSTUM:  pObject->AddRenderFlags(CIObject::RENDER_NO_CULL); break;
    case OPTION_FRUSTUM:    pObject->RemoveRenderFlags(CIObject::RENDER_NO_CULL); break;
    }
    return 1;
}

// 0x51B000
int CGScript::Process_S_ObjectEquipSet(CScriptCommandBase* pCommandBase)
{
    SC_ObjectEquipSet* pCommand = static_cast<SC_ObjectEquipSet*>(pCommandBase);
    CICharactor* pObject = GetScriptObject(pCommand->m_dwObjectId);
    if ( !pObject )
    {
        DebugLog(L"%s", L"Process_S_ObjectEquipSet, pObj == NULL");
        return 0;
    }
    if ( !pObject->IsExactKindOf(&g_CICUserRuntimeClass) )
    {
        DebugLog(L"%s", L"Process_S_ObjectEquipSet, pObj != GFX_RUNTIME_CLASS(CICUser)");
        return 0;
    }
    CItemData* pItem = g_GlobalDataManager.FindItemDataOnDemand(pCommand->m_dwItemId);
    const int nSlot = GetEquipSlotFromTypeId(pItem->GetRecord()->wTypeBits);
    static_cast<CICUser*>(pObject)->SetEquipVisual(nSlot, pItem->GetRecord()->dwID, pCommand->m_byPlus);
    pObject->RefreshModel();
    return 1;
}

// 0x51B0A0
int CGScript::Process_S_ObjectRelease(CScriptCommandBase* pCommandBase)
{
    SC_ObjectRelease* pCommand = static_cast<SC_ObjectRelease*>(pCommandBase);
    if ( ScriptObjectRelease(pCommand->m_dwObjectId) )
        return 1;
    DebugLog(L"%s", L"Process_SCRObjectRelease, dwObjID == SCR_INVALID_VALUE");
    return 0;
}

// 0x51B0E0
int CGScript::Process_S_ObjectMoveTo(CScriptCommandBase* pCommandBase)
{
    SC_ObjectMoveTo* pCommand = static_cast<SC_ObjectMoveTo*>(pCommandBase);
    CICharactor* pObject = GetScriptObject(pCommand->m_dwObjectId);
    if ( !pObject )
    {
        DebugLog(L"%s", L"Process_SCRObjectMoveTo, pUser == NULL");
        return 0;
    }
    pObject->m_movement.BeginMoveToPosition(MAKEWORD(pCommand->m_byRegionX, pCommand->m_byRegionZ),
                                            &pCommand->m_vPosition);
    pObject->TryEnterState(kStateMoving, 0);
    return 1;
}

// 0x51B140
int CGScript::Process_S_ObjectAniToNameDel(CScriptCommandBase* pCommandBase)
{
    SC_AniToNameDel* pCommand = static_cast<SC_AniToNameDel*>(pCommandBase);
    CICharactor* pObject = GetScriptObject(pCommand->m_dwObjectId);
    if ( !pObject )
    {
        DebugLog(L"%s", L"Process_S_ObjectAniToNameDel, pObj == NULL");
        return 0;
    }
    if ( !pCommand->m_dwAnimation )
    {
        DebugLog(L"%s", L"Process_S_ObjectAniToNameDel, dwRTAni == 0");
        return 0;
    }
    ICompoundObj* pModel = pObject->m_pAnimation->m_pAnim;
    void* pHandle = reinterpret_cast<void*>(pCommand->m_dwAnimation);
    const int nType = pModel->GetAttachedOperationIndex(pHandle);
    if ( nType == -1 )
    {
        DebugLog(L"%s", L"Process_S_ObjectAniToNameDel, type == ANI_INVALID");
        return 0;
    }
    if ( nType == 0 )
        pModel->QueueGeometryCommandTypeTwo(pHandle, kAnimationFade);
    else if ( nType == 1 )
        pModel->QueueGeometryCommandTypeFive(pHandle, kAnimationFade);
    return 1;
}

// 0x51B1F0
int CGScript::Process_S_ObjectAniToIndex(CScriptCommandBase* pCommandBase)
{
    SC_ObjectAniToIndex* pCommand = static_cast<SC_ObjectAniToIndex*>(pCommandBase);
    CICharactor* pObject = GetScriptObject(pCommand->m_dwObjectId);
    if ( !pObject )
    {
        DebugLog(L"%s", L"Process_S_ObjectAniToIndex, pObj == NULL");
        return 0;
    }
    if ( pCommand->m_dwAnimation == (DWORD)-1 )
    {
        DebugLog(L"%s", L"Process_S_ObjectAniToIndex, dwAni == SCR_INVALID_VALUE");
        return 0;
    }
    if ( !pCommand->m_bMix )
        pObject->ResetAnimation();
    pObject->PlayAnimation((int)pCommand->m_dwAnimation, kAnimationFade, kAnimationFade, 0, pCommand->m_fBlend, 1.0f);
    return 1;
}

// 0x51B280
int CGScript::Process_S_ObjectAniToIndexDel(CScriptCommandBase* pCommandBase)
{
    SC_AniToNameDel* pCommand = static_cast<SC_AniToNameDel*>(pCommandBase);
    CICharactor* pObject = GetScriptObject(pCommand->m_dwObjectId);
    if ( !pObject )
    {
        DebugLog(L"%s", L"Process_S_ObjectAniToIndexDel, pObj == NULL");
        return 0;
    }
    if ( pCommand->m_dwAnimation == (DWORD)-1 )
    {
        DebugLog(L"%s", L"Process_S_ObjectAniToIndexDel, dwAni == SCR_INVALID_VALUE");
        return 0;
    }
    pObject->SetAnimationOption((int)pCommand->m_dwAnimation, 0);
    return 1;
}

// 0x51B2E0
int CGScript::Process_S_ObjectAniStopAll(CScriptCommandBase* pCommandBase)
{
    SC_AniToNameDel* pCommand = static_cast<SC_AniToNameDel*>(pCommandBase);
    CICharactor* pObject = GetScriptObject(pCommand->m_dwObjectId);
    if ( !pObject )
    {
        DebugLog(L"%s", L"Process_S_ObjectAniStopAll, pObj == NULL");
        return 0;
    }
    pObject->ResetAnimation();
    return 1;
}

// 0x51B330
int CGScript::Process_S_ObjectTurn(CScriptCommandBase* pCommandBase)
{
    SC_ObjectTurn* pCommand = static_cast<SC_ObjectTurn*>(pCommandBase);
    CICharactor* pObject = GetScriptObject(pCommand->m_dwObjectId);
    if ( !pObject )
    {
        DebugLog(L"%s", L"Process_SCRObjectTurn, pUser == NULL");
        return 0;
    }
    const float fHeading = (float)(pCommand->m_fDegrees * kDegreesToRadians);
    if ( !pObject->m_movement.bCorrecting )
        pObject->m_movement.TurnTowards(fHeading, 0);
    pObject->m_movement.SetTargetHeading(fHeading);
    if ( pCommand->m_bWithPlayer == 1 && g_pLocalPlayer )
    {
        CICharactor* pDisplay = g_pLocalPlayer->GetDisplayCharacter();
        const float fPlayerHeading = (float)(pCommand->m_fDegrees * kDegreesToRadians);
        if ( !pDisplay->m_movement.bCorrecting )
            pDisplay->m_movement.TurnTowards(fPlayerHeading, 0);
        pDisplay->m_movement.SetTargetHeading(fPlayerHeading);
    }
    return 1;
}

// 0x51B410
int CGScript::Process_S_ObjectMotionState(CScriptCommandBase* pCommandBase)
{
    SC_ObjectMotionState* pCommand = static_cast<SC_ObjectMotionState*>(pCommandBase);
    CICharactor* pObject = GetScriptObject(pCommand->m_dwObjectId);
    if ( !pObject )
    {
        DebugLog(L"%s", L"Process_SCRObjectMotionState, pChar == NULL");
        return 0;
    }
    switch ( pCommand->m_byState )
    {
    case 0: pObject->SetMotionMode(0); break;
    case 1: pObject->SetMotionMode(2); break;
    case 2: pObject->SetMotionMode(3); break;
    case 3: pObject->SetMotionMode(4); break;
    }
    return 1;
}

// 0x51EEA0
int CGScript::Process_S_ObjectAniToName(CScriptCommandBase* pCommandBase)
{
    SC_ObjectAniToName* pCommand = static_cast<SC_ObjectAniToName*>(pCommandBase);
    CICharactor* pObject = GetScriptObject(pCommand->m_dwObjectId);
    if ( !pObject )
    {
        DebugLog(L"%s", L"Process_S_ObjectAniToName, pObj == NULL");
        return 0;
    }
    void* pPrimitive = GetPrimAni(pCommand->m_strAnimation);
    if ( !pPrimitive )
    {
        DebugLog(L"%s", L"Process_S_ObjectAniToName, pPrimAni == NULL");
        return 0;
    }
    if ( !pCommand->m_bMix )
        pObject->ResetAnimation();
    ICompoundObj* pModel = pObject->m_pAnimation->m_pAnim;
    void* pHandle = pModel->SetGeometryAnimation(1, pPrimitive);
    SetAnimationHandle(pCommand->m_strAnimation, pHandle);
    const int nType = pModel->GetAttachedOperationIndex(pHandle);
    if ( nType == -1 )
    {
        DebugLog(L"%s", L"Process_S_ObjectAniToName, type == ANI_INVALID");
        return 0;
    }
    if ( nType == 0 )
        pModel->QueueGeometryCommandTypeZero(pHandle, 1.0f, kAnimationFade, pCommand->m_fBlend, 0);
    else if ( nType == 1 )
        pModel->QueueGeometryCommandTypeOne(pHandle, kAnimationFade, kAnimationFade, pCommand->m_fBlend, 0);
    return 1;
}

// --- the script windows: text labels (CIFStatic) and text boxes (CIFTextBox) ---

namespace
{
    // 0xD84464 / 0xD84CC0: "is not a CIFTextBox" (Korean; two spellings).
    const wchar_t kNotTextBox[]       = L"CIFTextBox\uAC00 \uC544\uB2C8\uB2E4";
    const wchar_t kNotTextBoxSpaced[] = L"CIFTextBox \uAC00\uC544\uB2C8\uB2E4";
}

// 0x503EB0: the screen position (x, y) on a nWidth x nHeight screen.
void CGScript::ScaleToScreen(int nWidth, int nHeight, int x, int y, int* px, int* py)
{
    const float fScaleY = (float)((double)y / (double)m_nScreenHeight);
    const float fScreenY = (float)(fScaleY * (double)nHeight);
    const float fScaleX = (float)((double)x / (double)m_nScreenWidth);
    const float fScreenX = (float)(fScaleX * (double)nWidth);
    *px = (int)fScreenX;
    *py = (int)fScreenY;
}

// 0x503F10
POINT* CGScript::CalcAnchoredPosition(POINT* pPoint, BYTE byScreenAnchorX, BYTE byScreenAnchorY,
                                      BYTE bySelfAnchorX, BYTE bySelfAnchorY, UINT nWidth, UINT nHeight,
                                      int nOffsetX, int nOffsetY)
{
    if ( byScreenAnchorX == ANCHOR_FAR )
        pPoint->x = m_nScreenWidth;
    else if ( byScreenAnchorX == ANCHOR_CENTER )
        pPoint->x = m_nScreenWidth / 2;
    else
        pPoint->x = 0;
    if ( byScreenAnchorY == ANCHOR_FAR )
        pPoint->y = m_nScreenHeight;
    else if ( byScreenAnchorY == ANCHOR_CENTER )
        pPoint->y = m_nScreenHeight / 2;
    else
        pPoint->y = 0;
    if ( bySelfAnchorX == ANCHOR_FAR )
        pPoint->x -= nWidth;
    else if ( bySelfAnchorX == ANCHOR_CENTER )
        pPoint->x -= nWidth >> 1;
    if ( bySelfAnchorY == ANCHOR_FAR )
        pPoint->y -= nHeight;
    else if ( bySelfAnchorY == ANCHOR_CENTER )
        pPoint->y -= nHeight >> 1;
    pPoint->x += nOffsetX;
    pPoint->y += nOffsetY;
    return pPoint;
}

// 0x51A900 (OnChangedScreenSize)
int CGScript::RepositionWindows(int nWidth, int nHeight)
{
    for ( LMap<DWORD, CIFWnd*>::Type::iterator it = m_mapIFWnd.begin(); it != m_mapIFWnd.end(); ++it )
    {
        CIFWnd* pWnd = it->second;
        if ( !pWnd )
        {
            ReportScriptError(this, L"OnChangedScreenSize, pIFWnd == NULL");
            return 0;
        }
        // Only text boxes are expected (a script text label stops the update here).
        if ( !pWnd->IsExactKindOf(&g_CIFTextBoxRuntimeClass) )
        {
            ReportScriptError(this, kNotTextBox);
            return 0;
        }
        POINT pt;
        pWnd->GetPosition(&pt);
        int x;
        int y;
        ScaleToScreen(nWidth, nHeight, pt.x, pt.y, &x, &y);
        pWnd->MoveTo(x, y);
    }
    m_nScreenWidth = nWidth;
    m_nScreenHeight = nHeight;
    return 0;
}

namespace
{
    // "POS_LEFT" / "POS_TOP", "POS_CENTER", "POS_RIGHT" / "POS_BOTTOM" (0xD857E4 .. 0xD85790): the
    // anchors 0 / 1 / 2 of the *Ex window commands; another word leaves nAnchor as it is.
    const wchar_t kPosLeft[]   = L"POS_LEFT";
    const wchar_t kPosCenter[] = L"POS_CENTER";
    const wchar_t kPosRight[]  = L"POS_RIGHT";
    const wchar_t kPosTop[]    = L"POS_TOP";
    const wchar_t kPosBottom[] = L"POS_BOTTOM";
    template <class T>
    void ReadAnchor(const LWString& strArg, const wchar_t* pszNear, const wchar_t* pszFar, T& nAnchor)
    {
        if ( !wcscmp(pszNear, strArg.c_str()) )
            nAnchor = (T)CGScript::ANCHOR_NEAR;
        else if ( !wcscmp(kPosCenter, strArg.c_str()) )
            nAnchor = (T)CGScript::ANCHOR_CENTER;
        else if ( !wcscmp(pszFar, strArg.c_str()) )
            nAnchor = (T)CGScript::ANCHOR_FAR;
    }

    // The text alignment of a window (CTextBoard::SetLayoutValue1 / 2): 1 and 2 as they are, the rest 0.
    int ClampAlign(int nAlign)
    {
        return nAlign == 2 ? 2 : (nAlign == 1);
    }

    // The row height of a text box line in font nFont.
    int RowHeightForFont(int nFont)
    {
        switch ( nFont )
        {
        case 0:  return 15;
        case 1:  return 14;
        case 2:  return 18;
        case 3:  return 17;
        default: return 21;
        }
    }

    DWORD OpaqueColor(BYTE byRed, BYTE byGreen, BYTE byBlue)
    {
        return 0xFF000000 | ((DWORD)byRed << 16) | ((DWORD)byGreen << 8) | byBlue;
    }

    // S_TextBoxCreate / S_TextBoxAniCreate (the same arguments; the classes differ in their layout).
    template <class T>
    void ParseTextBoxCreate(CGScript* pScript, T* pCommand, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
    {
        LWString strArg;
        if ( !ReadArgument(pLine, pSeparators, strArg) )
            return;
        pCommand->m_dwId = pScript->RegisterObjectName(strArg);
        if ( !ReadArgument(pLine, pSeparators, strArg) )
            return;
        pCommand->m_nX = _wtol(strArg.c_str());
        if ( !ReadArgument(pLine, pSeparators, strArg) )
            return;
        pCommand->m_nY = _wtol(strArg.c_str());
        if ( !ReadArgument(pLine, pSeparators, strArg) )
            return;
        pCommand->m_nWidth = _wtol(strArg.c_str());
        if ( !ReadArgument(pLine, pSeparators, strArg) )
            return;
        pCommand->m_nHeight = _wtol(strArg.c_str());
        if ( !ReadArgument(pLine, pSeparators, strArg) )
            return;
        pCommand->m_byRows = (BYTE)_wtol(strArg.c_str());
        if ( !ReadArgument(pLine, pSeparators, strArg) )
            return;
        pCommand->m_byRowHeight = (BYTE)_wtol(strArg.c_str());
        if ( !ReadArgument(pLine, pSeparators, strArg) )
            return;
        pCommand->m_bBottomAlign = _wtol(strArg.c_str()) != 0;
        if ( !ReadArgument(pLine, pSeparators, strArg) )
            return;
        pCommand->m_nAlign = _wtol(strArg.c_str());
        pScript->ScaleScreenCoordinates(pCommand->m_nX, pCommand->m_nY, &pCommand->m_nX, &pCommand->m_nY);
    }

    // S_TextBoxCreateEx / S_TextBoxAniCreateEx (the same layout, separate classes).
    template <class T>
    void ParseTextBoxCreateEx(CGScript* pScript, T* pCommand, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
    {
        LWString strArg;
        if ( !ReadArgument(pLine, pSeparators, strArg) )
            return;
        pCommand->m_dwId = pScript->RegisterObjectName(strArg);
        if ( !ReadArgument(pLine, pSeparators, strArg) )
            return;
        ReadAnchor(strArg, kPosLeft, kPosRight, pCommand->m_byScreenAnchorX);
        if ( !ReadArgument(pLine, pSeparators, strArg) )
            return;
        ReadAnchor(strArg, kPosTop, kPosBottom, pCommand->m_byScreenAnchorY);
        if ( !ReadArgument(pLine, pSeparators, strArg) )
            return;
        ReadAnchor(strArg, kPosLeft, kPosRight, pCommand->m_bySelfAnchorX);
        if ( !ReadArgument(pLine, pSeparators, strArg) )
            return;
        ReadAnchor(strArg, kPosTop, kPosBottom, pCommand->m_bySelfAnchorY);
        if ( !ReadArgument(pLine, pSeparators, strArg) )
            return;
        pCommand->m_nWidth = _wtol(strArg.c_str());
        if ( !ReadArgument(pLine, pSeparators, strArg) )
            return;
        pCommand->m_nHeight = _wtol(strArg.c_str());
        if ( !ReadArgument(pLine, pSeparators, strArg) )
            return;
        pCommand->m_nOffsetX = _wtol(strArg.c_str());
        if ( !ReadArgument(pLine, pSeparators, strArg) )
            return;
        pCommand->m_nOffsetY = _wtol(strArg.c_str());
        if ( !ReadArgument(pLine, pSeparators, strArg) )
            return;
        ReadAnchor(strArg, kPosLeft, kPosRight, pCommand->m_nAlign);
        if ( !ReadArgument(pLine, pSeparators, strArg) )
            return;
        pCommand->m_nRows = _wtol(strArg.c_str());
        if ( !ReadArgument(pLine, pSeparators, strArg) )
            return;
        pCommand->m_nRowHeight = _wtol(strArg.c_str());
        if ( !ReadArgument(pLine, pSeparators, strArg) )
            return;
        pCommand->m_bBottomAlign = _wtol(strArg.c_str()) != 0;
    }

    // A new script text box of rc (no parent control id), kept under dwId.
    CIFTextBox* CreateScriptTextBox(CGScript* pScript, DWORD dwId, const RECT& rc)
    {
        CIFTextBox* pBox = static_cast<CIFTextBox*>(
            CGWnd::CreateWnd(pScript, &g_CIFTextBoxRuntimeClass, &rc, 0, 0));
        pScript->m_mapIFWnd.insert(LMap<DWORD, CIFWnd*>::Type::value_type(dwId, pBox));
        pBox->SetVisible(1);
        return pBox;
    }

    // The common settings of a new script text box.
    void SetupScriptTextBox(CIFTextBox* pBox, int nRowHeight, int nRows, BYTE bBottomAlign, int nAlign)
    {
        pBox->SetRowHeight(nRowHeight);
        pBox->m_nMaxItems = nRows;
        pBox->m_nMaxVisibleRows = nRows;
        pBox->m_bBottomAlign = bBottomAlign;     // inline 0x638B50
        pBox->SetIndentWrappedLines(1);
        pBox->SetLayoutValue1(ClampAlign(nAlign));
    }

    template <class T>
    void ProcessTextBoxCreateEx(CGScript* pScript, T* pCommand)
    {
        POINT pt;
        pScript->CalcAnchoredPosition(&pt, pCommand->m_byScreenAnchorX, pCommand->m_byScreenAnchorY,
                                      pCommand->m_bySelfAnchorX, pCommand->m_bySelfAnchorY,
                                      pCommand->m_nWidth, pCommand->m_nHeight,
                                      pCommand->m_nOffsetX, pCommand->m_nOffsetY);
        RECT rc;
        SetRect(&rc, pt.x, pt.y, pCommand->m_nWidth, pCommand->m_nHeight);
        CIFTextBox* pBox = CreateScriptTextBox(pScript, pCommand->m_dwId, rc);
        SetupScriptTextBox(pBox, pCommand->m_nRowHeight, pCommand->m_nRows, pCommand->m_bBottomAlign,
                           pCommand->m_nAlign);
    }

    // The script text box dwId, cleared, for the release / clear commands; NULL (logged) when it is
    // missing or not a text box.
    CIFTextBox* FindScriptTextBox(CGScript* pScript, DWORD dwId, const wchar_t* pszNoWindow,
                                  const wchar_t* pszNotTextBox)
    {
        CIFWnd* pWnd = pScript->GetIFWnd(dwId);
        if ( !pWnd )
        {
            pScript->DebugLog(L"%s", pszNoWindow);
            return NULL;
        }
        if ( !pWnd->IsExactKindOf(&g_CIFTextBoxRuntimeClass) )
        {
            pScript->DebugLog(L"%s", pszNotTextBox);
            return NULL;
        }
        return static_cast<CIFTextBox*>(pWnd);
    }
}

// 0x5232E0
void CGScript::Parse_S_StaticCreate(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                    STRING_SEPARATORS_W* pSeparators)
{
    SC_StaticCreate* pCommand = new SC_StaticCreate;
    *ppCommand = pCommand;
    LWString strArg;
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_dwId = RegisterObjectName(strArg);
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_nX = _wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_nY = _wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_nWidth = _wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_nHeight = _wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_nFont = _wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_byRed = (BYTE)_wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_byGreen = (BYTE)_wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_byBlue = (BYTE)_wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_nAlign = _wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    ReadQuotedName(pLine, strArg, pCommand->m_strText);
    ExpandText(pCommand->m_strText);
    ScaleScreenCoordinates(pCommand->m_nX, pCommand->m_nY, &pCommand->m_nX, &pCommand->m_nY);
}

// 0x523700
void CGScript::Parse_S_StaticCreateEx(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                      STRING_SEPARATORS_W* pSeparators)
{
    SC_StaticCreateEx* pCommand = new SC_StaticCreateEx;
    *ppCommand = pCommand;
    LWString strArg;
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_dwId = RegisterObjectName(strArg);
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    ReadAnchor(strArg, kPosLeft, kPosRight, pCommand->m_byScreenAnchorX);
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    ReadAnchor(strArg, kPosTop, kPosBottom, pCommand->m_byScreenAnchorY);
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    ReadAnchor(strArg, kPosLeft, kPosRight, pCommand->m_bySelfAnchorX);
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    ReadAnchor(strArg, kPosTop, kPosBottom, pCommand->m_bySelfAnchorY);
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_nWidth = _wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_nHeight = _wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_nOffsetX = _wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_nOffsetY = _wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_byAlignX = (BYTE)_wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_byAlignY = (BYTE)_wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_byRed = (BYTE)_wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_byGreen = (BYTE)_wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_byBlue = (BYTE)_wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_byFont = (BYTE)_wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    ReadQuotedName(pLine, strArg, pCommand->m_strText);
    ExpandText(pCommand->m_strText);
}

// 0x523F40
void CGScript::Parse_S_StaticRelease(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                     STRING_SEPARATORS_W* pSeparators)
{
    SC_StaticRelease* pCommand = new SC_StaticRelease;
    *ppCommand = pCommand;
    LWString strArg;
    if ( ReadArgument(pLine, pSeparators, strArg) )
        pCommand->m_dwId = ResolveObjectName(strArg);
}

// 0x524030
void CGScript::Parse_S_TextBoxCreate(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                     STRING_SEPARATORS_W* pSeparators)
{
    SC_TextBoxCreate* pCommand = new SC_TextBoxCreate;
    *ppCommand = pCommand;
    ParseTextBoxCreate(this, pCommand, pLine, pSeparators);
}

// 0x524330
void CGScript::Parse_S_TextBoxCreateEx(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                       STRING_SEPARATORS_W* pSeparators)
{
    SC_TextBoxCreateEx* pCommand = new SC_TextBoxCreateEx;
    *ppCommand = pCommand;
    ParseTextBoxCreateEx(this, pCommand, pLine, pSeparators);
}

// 0x524AF0
void CGScript::Parse_S_TextBoxAdd(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                  STRING_SEPARATORS_W* pSeparators)
{
    SC_TextBoxAdd* pCommand = new SC_TextBoxAdd;
    *ppCommand = pCommand;
    LWString strArg;
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_dwId = ResolveObjectName(strArg);
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_byFont = (BYTE)_wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_byRed = (BYTE)_wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_byGreen = (BYTE)_wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_byBlue = (BYTE)_wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    ReadQuotedName(pLine, strArg, pCommand->m_strText);
    ExpandText(pCommand->m_strText);
}

// 0x524DD0
void CGScript::Parse_S_TextBoxRelease(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                      STRING_SEPARATORS_W* pSeparators)
{
    SC_TextBoxRelease* pCommand = new SC_TextBoxRelease;
    *ppCommand = pCommand;
    LWString strArg;
    if ( ReadArgument(pLine, pSeparators, strArg) )
        pCommand->m_dwId = ResolveObjectName(strArg);
}

// 0x524EC0
void CGScript::Parse_S_TextBoxDel(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                  STRING_SEPARATORS_W* pSeparators)
{
    SC_TextBoxDel* pCommand = new SC_TextBoxDel;
    *ppCommand = pCommand;
    LWString strArg;
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_dwId = ResolveObjectName(strArg);
    if ( ReadArgument(pLine, pSeparators, strArg) )
        pCommand->m_nLine = _wtol(strArg.c_str());
}

// 0x524FF0
void CGScript::Parse_S_TextBoxDelAll(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                     STRING_SEPARATORS_W* pSeparators)
{
    SC_TextBoxDelAll* pCommand = new SC_TextBoxDelAll;
    *ppCommand = pCommand;
    LWString strArg;
    if ( ReadArgument(pLine, pSeparators, strArg) )
        pCommand->m_dwId = ResolveObjectName(strArg);
}

// 0x5250E0
void CGScript::Parse_S_TextBoxAniCreate(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                        STRING_SEPARATORS_W* pSeparators)
{
    SC_TextBoxAniCreate* pCommand = new SC_TextBoxAniCreate;
    *ppCommand = pCommand;
    ParseTextBoxCreate(this, pCommand, pLine, pSeparators);
}

// 0x5253E0
void CGScript::Parse_S_TextBoxAniCreateEx(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                          STRING_SEPARATORS_W* pSeparators)
{
    SC_TextBoxAniCreateEx* pCommand = new SC_TextBoxAniCreateEx;
    *ppCommand = pCommand;
    ParseTextBoxCreateEx(this, pCommand, pLine, pSeparators);
}

// 0x525BA0
void CGScript::Parse_S_TextBoxAniRelease(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                         STRING_SEPARATORS_W* pSeparators)
{
    SC_TextBoxAniRelease* pCommand = new SC_TextBoxAniRelease;
    *ppCommand = pCommand;
    LWString strArg;
    if ( ReadArgument(pLine, pSeparators, strArg) )
        pCommand->m_dwId = ResolveObjectName(strArg);
}

// 0x525C90
void CGScript::Parse_S_TextBoxAniAdd(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                     STRING_SEPARATORS_W* pSeparators)
{
    // The line is read again from its start: the command's own time is its first typing step.
    pLine->m_nPos = 0;
    LWString strArg;
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    const double dStartSeconds = _wtof(strArg.c_str());
    const DWORD dwStartMs = (DWORD)(__int64)(dStartSeconds * 1000.0);
    // Without the token no command is made (ParseCommand fails the line).
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    SC_TextBoxAniAdd* pCommand = new SC_TextBoxAniAdd;
    *ppCommand = pCommand;
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_dwId = ResolveObjectName(strArg);
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    const double dIntervalSeconds = _wtof(strArg.c_str());
    pCommand->m_dwStartMs = dwStartMs;
    pCommand->m_dwIntervalMs = (DWORD)(__int64)(dIntervalSeconds * 1000.0);
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_nFont = _wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_byRed = (BYTE)_wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_byGreen = (BYTE)_wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_byBlue = (BYTE)_wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    ReadQuotedName(pLine, strArg, pCommand->m_strText);
    ExpandText(pCommand->m_strText);
}

// 0x526060
void CGScript::Parse_S_TextBoxAniDelAll(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                        STRING_SEPARATORS_W* pSeparators)
{
    SC_TextBoxAniDelAll* pCommand = new SC_TextBoxAniDelAll;
    *ppCommand = pCommand;
    LWString strArg;
    if ( ReadArgument(pLine, pSeparators, strArg) )
        pCommand->m_dwId = ResolveObjectName(strArg);
}

// 0x51B5D0
int CGScript::Process_S_StaticCreate(CScriptCommandBase* pCommandBase)
{
    SC_StaticCreate* pCommand = static_cast<SC_StaticCreate*>(pCommandBase);
    RECT rc;
    SetRect(&rc, pCommand->m_nX, pCommand->m_nY, pCommand->m_nWidth, pCommand->m_nHeight);
    CIFStatic* pStatic = static_cast<CIFStatic*>(CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &rc, 0, 0));
    m_mapIFWnd.insert(LMap<DWORD, CIFWnd*>::Type::value_type(pCommand->m_dwId, pStatic));
    pStatic->SetLayoutValue1(ClampAlign(pCommand->m_nAlign));
    pStatic->SetFontHandle(g_pMainFrame->GetFontHandle(pCommand->m_nFont));
    pStatic->FontTexture().SetAllColorSlots(OpaqueColor(pCommand->m_byRed, pCommand->m_byGreen, pCommand->m_byBlue));
    pStatic->SetText(pCommand->m_strText.c_str());
    return 1;
}

// 0x51B6C0
int CGScript::Process_S_StaticCreateEx(CScriptCommandBase* pCommandBase)
{
    SC_StaticCreateEx* pCommand = static_cast<SC_StaticCreateEx*>(pCommandBase);
    POINT pt;
    CalcAnchoredPosition(&pt, pCommand->m_byScreenAnchorX, pCommand->m_byScreenAnchorY, pCommand->m_bySelfAnchorX,
                         pCommand->m_bySelfAnchorY, pCommand->m_nWidth, pCommand->m_nHeight,
                         pCommand->m_nOffsetX, pCommand->m_nOffsetY);
    RECT rc;
    SetRect(&rc, pt.x, pt.y, pCommand->m_nWidth, pCommand->m_nHeight);
    CIFStatic* pStatic = static_cast<CIFStatic*>(CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &rc, 0, 0));
    m_mapIFWnd.insert(LMap<DWORD, CIFWnd*>::Type::value_type(pCommand->m_dwId, pStatic));
    pStatic->SetLayoutValue1(ClampAlign(pCommand->m_byAlignX));
    pStatic->SetLayoutValue2(ClampAlign(pCommand->m_byAlignY));
    pStatic->SetFontHandle(g_pMainFrame->GetFontHandle(pCommand->m_byFont));
    pStatic->FontTexture().SetAllColorSlots(OpaqueColor(pCommand->m_byRed, pCommand->m_byGreen, pCommand->m_byBlue));
    pStatic->SetText(pCommand->m_strText.c_str());
    return 1;
}

// 0x51B810
int CGScript::Process_S_StaticRelease(CScriptCommandBase* pCommandBase)
{
    SC_StaticRelease* pCommand = static_cast<SC_StaticRelease*>(pCommandBase);
    CIFWnd* pWnd = GetIFWnd(pCommand->m_dwId);
    if ( !pWnd )
    {
        DebugLog(L"%s", L"Process_S_StaticRelease, pIFWnd == NULL");
        return 0;
    }
    if ( !pWnd->IsExactKindOf(&g_CIFStaticRuntimeClass) )
    {
        DebugLog(L"%s", L"CIFStatic\uAC00 \uC544\uB2C8\uB2E4");
        return 0;
    }
    CGWnd::DestroyWnd(pWnd);
    ReleaseIFWnd(pCommand->m_dwId);
    return 1;
}

// 0x51B880
int CGScript::Process_S_TextBoxCreate(CScriptCommandBase* pCommandBase)
{
    SC_TextBoxCreate* pCommand = static_cast<SC_TextBoxCreate*>(pCommandBase);
    RECT rc;
    SetRect(&rc, pCommand->m_nX, pCommand->m_nY, pCommand->m_nWidth, pCommand->m_nHeight);
    CIFTextBox* pBox = CreateScriptTextBox(this, pCommand->m_dwId, rc);
    SetupScriptTextBox(pBox, pCommand->m_byRowHeight, pCommand->m_byRows, pCommand->m_bBottomAlign,
                       pCommand->m_nAlign);
    return 1;
}

// 0x51B960
int CGScript::Process_S_TextBoxCreateEx(CScriptCommandBase* pCommandBase)
{
    ProcessTextBoxCreateEx(this, static_cast<SC_TextBoxCreateEx*>(pCommandBase));
    return 1;
}

// 0x51BA60
int CGScript::Process_S_TextBoxAdd(CScriptCommandBase* pCommandBase)
{
    SC_TextBoxAdd* pCommand = static_cast<SC_TextBoxAdd*>(pCommandBase);
    CIFWnd* pWnd = GetIFWnd(pCommand->m_dwId);
    if ( !pWnd )
    {
        DebugLog(L"%s", L"Process_S_TextBoxAdd, pIFWnd == NULL");
        return 0;
    }
    if ( !pWnd->IsExactKindOf(&g_CIFTextBoxRuntimeClass) )
    {
        DebugLog(L"%s", kNotTextBoxSpaced);
        return 0;
    }
    CIFTextBox* pBox = static_cast<CIFTextBox*>(pWnd);
    pBox->SetFontHandle(g_pMainFrame->GetFontHandle(pCommand->m_byFont));
    pBox->SetRowHeight(RowHeightForFont(pCommand->m_byFont));
    pBox->AddTextW(pCommand->m_strText, 0, OpaqueColor(pCommand->m_byRed, pCommand->m_byGreen, pCommand->m_byBlue),
                   (DWORD)-1, (DWORD)-1, 0, 1);
    return 1;
}

// 0x51BB40
int CGScript::Process_S_TextBoxRelease(CScriptCommandBase* pCommandBase)
{
    SC_TextBoxRelease* pCommand = static_cast<SC_TextBoxRelease*>(pCommandBase);
    CIFTextBox* pBox = FindScriptTextBox(this, pCommand->m_dwId, L"Process_S_TextBoxRelease, pIFWnd == NULL",
                                         kNotTextBoxSpaced);
    if ( !pBox )
        return 0;
    pBox->Clear();
    CGWnd::DestroyWnd(pBox);
    ReleaseIFWnd(pCommand->m_dwId);
    return 1;
}

// 0x51BBB0
int CGScript::Process_S_TextBoxDel(CScriptCommandBase* pCommandBase)
{
    SC_TextBoxDel* pCommand = static_cast<SC_TextBoxDel*>(pCommandBase);
    CIFTextBox* pBox = FindScriptTextBox(this, pCommand->m_dwId, L"Process_S_TextBoxDel, pIFWnd == NULL",
                                         kNotTextBox);
    if ( !pBox )
        return 0;
    if ( (DWORD)(pCommand->m_nLine + 1) <= (DWORD)pBox->GetContentExtent() )
    {
        pBox->DeleteItem(pCommand->m_nLine);
        pBox->AddTextA(LString(""), 0, (DWORD)-1, (DWORD)-1, (DWORD)-1, 0, 1);
    }
    return 1;
}

// 0x51BCA0
int CGScript::Process_S_TextBoxDelAll(CScriptCommandBase* pCommandBase)
{
    SC_TextBoxDelAll* pCommand = static_cast<SC_TextBoxDelAll*>(pCommandBase);
    CIFTextBox* pBox = FindScriptTextBox(this, pCommand->m_dwId, L"Process_S_TextBoxDelAll, pIFWnd == NULL",
                                         kNotTextBox);
    if ( !pBox )
        return 0;
    pBox->Clear();
    return 1;
}

// 0x51BD00
int CGScript::Process_S_TextBoxAniCreate(CScriptCommandBase* pCommandBase)
{
    SC_TextBoxAniCreate* pCommand = static_cast<SC_TextBoxAniCreate*>(pCommandBase);
    RECT rc;
    SetRect(&rc, pCommand->m_nX, pCommand->m_nY, pCommand->m_nWidth, pCommand->m_nHeight);
    CIFTextBox* pBox = CreateScriptTextBox(this, pCommand->m_dwId, rc);
    SetupScriptTextBox(pBox, pCommand->m_byRowHeight, pCommand->m_byRows, pCommand->m_bBottomAlign,
                       pCommand->m_nAlign);
    return 1;
}

// 0x51BDE0
int CGScript::Process_S_TextBoxAniCreateEx(CScriptCommandBase* pCommandBase)
{
    ProcessTextBoxCreateEx(this, static_cast<SC_TextBoxAniCreateEx*>(pCommandBase));
    return 1;
}

// 0x51BEE0
int CGScript::Process_S_TextBoxAniRelease(CScriptCommandBase* pCommandBase)
{
    SC_TextBoxAniRelease* pCommand = static_cast<SC_TextBoxAniRelease*>(pCommandBase);
    CIFTextBox* pBox = FindScriptTextBox(this, pCommand->m_dwId, L"Process_S_TextBoxRelease, pIFWnd == NULL",
                                         L"Process_SCRTextBoxAniRelease, CIFTextBox\uAC00 \uC544\uB2C8\uB2E4");
    if ( !pBox )
        return 0;
    pBox->Clear();
    CGWnd::DestroyWnd(pBox);
    ReleaseIFWnd(pCommand->m_dwId);
    return 1;
}

// 0x51BF50
int CGScript::Process_S_TextBoxAniAdd(CScriptCommandBase* pCommandBase)
{
    SC_TextBoxAniAdd* pCommand = static_cast<SC_TextBoxAniAdd*>(pCommandBase);
    CIFWnd* pWnd = GetIFWnd(pCommand->m_dwId);
    if ( !pWnd )
    {
        DebugLog(L"%s", L"Process_SCRTextBoxAniAdd, pIFWnd == NULL");
        return 0;
    }
    // The characters typed so far: one per interval since the start, plus one.
    DWORD nSteps = pCommand->m_dwTimeMs - pCommand->m_dwStartMs;
    if ( nSteps )
        nSteps /= pCommand->m_dwIntervalMs;
    DWORD nShown = 0;
    for ( const wchar_t* p = pCommand->m_strText.c_str(); *p && nShown <= nSteps; ++p )
        ++nShown;
    const LWString strShown = pCommand->m_strText.substr(0, nShown);
    if ( strShown.size() > pCommand->m_strText.size() )
        return 1;
    if ( !pWnd->IsExactKindOf(&g_CIFTextBoxRuntimeClass) )
    {
        DebugLog(L"%s", L"Process_SCRTextBoxAniAdd, CIFTextBox\uAC00 \uC544\uB2C8\uB2E4");
        return 0;
    }
    CIFTextBox* pBox = static_cast<CIFTextBox*>(pWnd);
    pBox->Clear();
    pBox->SetFontHandle(g_pMainFrame->GetFontHandle(pCommand->m_nFont));
    pBox->SetRowHeight(RowHeightForFont(pCommand->m_nFont));
    pBox->AddTextW(strShown, 0, OpaqueColor(pCommand->m_byRed, pCommand->m_byGreen, pCommand->m_byBlue),
                   (DWORD)-1, (DWORD)-1, 0, 1);
    if ( strShown.size() < pCommand->m_strText.size() )
    {
        // The next step: a copy of this command one interval later.
        SC_TextBoxAniAdd* pNext = new SC_TextBoxAniAdd;
        pNext->m_pfnProcess = pCommand->m_pfnProcess;
        pNext->m_dwTimeMs = pCommand->m_dwIntervalMs + pCommand->m_dwTimeMs;
        pNext->m_dwId = pCommand->m_dwId;
        pNext->m_dwStartMs = pCommand->m_dwStartMs;
        pNext->m_dwIntervalMs = pCommand->m_dwIntervalMs;
        pNext->m_nFont = pCommand->m_nFont;
        pNext->m_strText.assign(pCommand->m_strText, 0, LWString::npos);
        pNext->m_byRed = pCommand->m_byRed;
        pNext->m_byGreen = pCommand->m_byGreen;
        pNext->m_byBlue = pCommand->m_byBlue;
        m_lstQueue.push_back(pNext);
    }
    return 1;
}

// 0x51C190
int CGScript::Process_S_TextBoxAniDelAll(CScriptCommandBase* pCommandBase)
{
    SC_TextBoxAniDelAll* pCommand = static_cast<SC_TextBoxAniDelAll*>(pCommandBase);
    CIFTextBox* pBox = FindScriptTextBox(this, pCommand->m_dwId, L"Process_S_TextBoxAniDelAll, pIFWnd == NULL",
                                         L"Process_SCRTextBoxDelAll, CIFTextBox\uAC00 \uC544\uB2C8\uB2E4");
    if ( !pBox )
        return 0;
    pBox->Clear();
    return 1;
}

// --- the world, sound and cinema-bar commands ---

namespace
{
    const float kHoursPerDay       = 24.0f;
    const UINT  kScriptMusicPriority = 3;       // CGEffSoundBody::SetMusicPriority
    const wchar_t kSubTitleStart[]  = L"STITLE_START";
    const wchar_t kSubTitleFinish[] = L"STITLE_FINISH";
}

// 0x50A750
void CGScript::Parse_S_SetWorldTime(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                    STRING_SEPARATORS_W* pSeparators)
{
    SC_SetWorldTime* pCommand = new SC_SetWorldTime;
    *ppCommand = pCommand;
    LWString strArg;
    if ( ReadArgument(pLine, pSeparators, strArg) )
        pCommand->m_byHour = (BYTE)_wtol(strArg.c_str());
}

// 0x50B600
void CGScript::Parse_S_CameraSetState(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                      STRING_SEPARATORS_W* pSeparators)
{
    SC_CameraSetState* pCommand = new SC_CameraSetState;
    *ppCommand = pCommand;
    LWString strArg;
    if ( ReadArgument(pLine, pSeparators, strArg) )
        pCommand->m_bCustomCamera = (BYTE)_wtol(strArg.c_str());
}

// 0x50B710
void CGScript::Parse_S_ViewSightRanger(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                       STRING_SEPARATORS_W* pSeparators)
{
    SC_ViewSightRanger* pCommand = new SC_ViewSightRanger;
    *ppCommand = pCommand;
    LWString strArg;
    if ( ReadArgument(pLine, pSeparators, strArg) )
        pCommand->m_nRange = (short)(_wtol(strArg.c_str()) - 1);
}

// 0x50B880
void CGScript::Parse_S_SubTitle(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                STRING_SEPARATORS_W* pSeparators)
{
    SC_SubTitle* pCommand = new SC_SubTitle;
    *ppCommand = pCommand;
    LWString strArg;
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    if ( !wcscmp(kSubTitleStart, strArg.c_str()) )
        pCommand->m_byMode = SScriptLetterbox::MODE_START;
    else if ( !wcscmp(kSubTitleFinish, strArg.c_str()) )
        pCommand->m_byMode = SScriptLetterbox::MODE_FINISH;
    else
        return;
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_dwDurationMs = (DWORD)(__int64)(_wtof(strArg.c_str()) * 1000.0);
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_nBarHeight = _wtol(strArg.c_str());
}

// 0x511BF0
void CGScript::Parse_S_SoundPlay(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                 STRING_SEPARATORS_W* pSeparators)
{
    SC_SoundPlay* pCommand = new SC_SoundPlay;
    *ppCommand = pCommand;
    LWString strArg;
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    ReadQuotedName(pLine, strArg, pCommand->m_strFile);
    ExpandText(pCommand->m_strFile);
    LowerString(pCommand->m_strFile);
}

// 0x511E20
void CGScript::Parse_S_SetBGM(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                              STRING_SEPARATORS_W* pSeparators)
{
    SC_SetBGM* pCommand = new SC_SetBGM;
    *ppCommand = pCommand;
    LWString strArg;
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_strFile.assign(strArg, 0, LWString::npos);
    ReadQuotedName(pLine, strArg, pCommand->m_strFile);
    ExpandText(pCommand->m_strFile);
    LowerString(pCommand->m_strFile);
    if ( ReadArgument(pLine, pSeparators, strArg) )
        pCommand->m_nUnused = _wtol(strArg.c_str());
}

// 0x5041B0
int CGScript::Process_S_SetWorldTime(CScriptCommandBase* pCommandBase)
{
    SC_SetWorldTime* pCommand = static_cast<SC_SetWorldTime*>(pCommandBase);
    g_World.SetTimeOfDay((float)((double)pCommand->m_byHour / kHoursPerDay), 0);
    return 1;
}

// 0x504480
int CGScript::Process_S_CameraSetState(CScriptCommandBase* pCommandBase)
{
    m_bCustomCamera = static_cast<SC_CameraSetState*>(pCommandBase)->m_bCustomCamera;
    return 1;
}

// 0x5044A0
int CGScript::Process_S_ViewSightRanger(CScriptCommandBase* pCommandBase)
{
    SC_ViewSightRanger* pCommand = static_cast<SC_ViewSightRanger*>(pCommandBase);
    if ( m_nSavedViewRange == -1 )
        m_nSavedViewRange = g_World.IsOptionEnabled(WORLD_OPTION_VIEW_RANGE);
    g_World.SetOption(WORLD_OPTION_VIEW_RANGE, pCommand->m_nRange);
    return 1;
}

// 0x507190
int CGScript::Process_S_SubTitle(CScriptCommandBase* pCommandBase)
{
    SC_SubTitle* pCommand = static_cast<SC_SubTitle*>(pCommandBase);
    m_letterbox.Reset();   // inline 0x504520
    m_letterbox.byMode = pCommand->m_byMode;
    m_letterbox.dwDurationMs = pCommand->m_dwDurationMs;
    m_letterbox.nBarHeight = pCommand->m_nBarHeight;
    return 1;
}

// 0x5098C0
int CGScript::Process_S_SoundPlay(CScriptCommandBase* pCommandBase)
{
    SC_SoundPlay* pCommand = static_cast<SC_SoundPlay*>(pCommandBase);
    g_pSoundBody->PlayOneShotSound(WideToLString(pCommand->m_strFile), NULL, 1.0f);
    return 1;
}

// 0x509950
int CGScript::Process_S_SetBGM(CScriptCommandBase* pCommandBase)
{
    SC_SetBGM* pCommand = static_cast<SC_SetBGM*>(pCommandBase);
    const LString strFile = WideToLString(pCommand->m_strFile);
    g_pSoundBody->SetMusicPriority(strFile.c_str(), kScriptMusicPriority, 1);
    return 1;
}

// --- the game state around a script ---

// 0x503C70
void CGScript::SetUiModeActive(int bActive)
{
    if ( !g_pCGInterface )
        return;
    if ( bActive )
    {
        if ( !g_pCGInterface->m_bHideStatusBars )   // inline 0x798DA0
            g_pCGInterface->SetHideAllWndsMode(1);
        g_pCGInterface->m_bInputLock = 1;           // inline 0x779290
    }
    else
    {
        g_pCGInterface->SetHideAllWndsMode(0);
        g_pCGInterface->m_bInputLock = 0;
    }
}

// 0x5161F0
void CGScript::SetPlayerObjectsVisible(BYTE bVisible)
{
    if ( !g_pLocalPlayer )
        return;
    CCOSDataMgr* pCosManager = g_pLocalPlayer->GetCosDataMgr();
    if ( !pCosManager )
        return;
    for ( CCOSDataMgr::CosMap::iterator it = pCosManager->m_mapCos.begin(); it != pCosManager->m_mapCos.end(); ++it )
    {
        CIGIDObject* pCos = CIGIDObject::GetGidObjectChecked(it->first, kScriptSourceFile, 875);
        if ( !pCos->IsExactKindOf(&g_CICCosRuntimeClass) )
            continue;
        if ( bVisible == 1 )
            pCos->RemoveRenderFlags(CIObject::RENDER_HIDDEN);
        else
            pCos->AddRenderFlags(CIObject::RENDER_HIDDEN);
    }
}

// --- the camera commands ---

namespace
{
    // 0xD83340: "camera working is running" (Korean).
    const wchar_t kCameraRunning[] = L"\uCE74\uBA54\uB77C \uC6CC\uD0B9\uC774 \uC2E4\uD589\uC911";
    const float kTwoPi = 6.283184051513672f;

    // 0x504120 (stdcall, index NormalizeAngle2Pi): a positive angle wrapped below 2 pi, a negative one
    // above -2 pi.
    void NormalizeAngle2Pi(float* pfAngle)
    {
        if ( *pfAngle > 0.0f )
        {
            for ( ; *pfAngle >= kTwoPi; *pfAngle -= kTwoPi )
                ;
        }
        else if ( *pfAngle < 0.0f && *pfAngle <= -kTwoPi )
        {
            do
                *pfAngle += kTwoPi;
            while ( *pfAngle <= -kTwoPi );
        }
    }

    // The region arguments of the camera commands: the x sector into the low byte, the z sector into the
    // high byte of the region id.
    void SetRegionSectorX(WORD& wRegionId, BYTE bySector)
    {
        wRegionId = (WORD)((wRegionId & 0xFF00) | bySector);
    }
    void SetRegionSectorZ(WORD& wRegionId, BYTE bySector)
    {
        wRegionId = (WORD)((wRegionId & 0x00FF) | (bySector << 8));
    }
}

// (inline in 0x506F40 / 0x507000)
void CGScript::BeginScriptCamera()
{
    if ( m_bCameraActive )
        return;
    m_bCameraActive = 1;
    const SGFXCamera& camera = g_pMainFrame->m_Camera;
    m_vSavedLookAt = camera.vLookAt;
    m_fSavedPitch = camera.fPitch;
    m_fSavedYaw = camera.fYaw;
    m_fSavedRoll = camera.fRoll;
    m_fSavedDistance = camera.fDistance;
    WORD wRegionId;
    m_wSavedRegionId = *g_World.GetCurrentRegion(&wRegionId);
}

// 0x506AD0
void CGScript::EndCinematicMode()
{
    if ( m_pCameraTrack )
    {
        m_pCameraTrack->Clear();
        SetCameraTrackEnabled(FALSE);
        delete m_pCameraTrack;
        m_pCameraTrack = NULL;
    }
    if ( m_dwFlags & FLAG_END_KEEP_CAMERA )
    {
        g_pCGInterface->SetCameraDistanceBoth(g_pMainFrame->m_Camera.fDistance);
    }
    else if ( m_bCameraActive )
    {
        SGFXCamera& camera = g_pMainFrame->m_Camera;
        camera.vLookAt = m_vSavedLookAt;
        camera.fPitch = m_fSavedPitch;
        camera.fYaw = m_fSavedYaw;
        camera.fRoll = m_fSavedRoll;
        camera.fDistance = m_fSavedDistance;
        SetOriginRegion(m_wSavedRegionId);
    }
    m_bCameraActive = 0;
}

// 0x50AD90
void CGScript::Parse_S_CameraCreate(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                    STRING_SEPARATORS_W* pSeparators)
{
    SC_CameraCreate* pCommand = new SC_CameraCreate;
    *ppCommand = pCommand;
    LWString strArg;
    if ( ReadArgument(pLine, pSeparators, strArg) )
        pCommand->m_bNormalizeYaw = _wtol(strArg.c_str()) != 0;
}

// 0x504370
void CGScript::Parse_S_CameraRelease(CScriptCommandBase** ppCommand, CStringProcessW* /*pLine*/,
                                     STRING_SEPARATORS_W* /*pSeparators*/)
{
    *ppCommand = new CScriptCommandBase;
}

// 0x50AEA0
void CGScript::Parse_S_CameraInsert(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                    STRING_SEPARATORS_W* pSeparators)
{
    SC_CameraInsert* pCommand = new SC_CameraInsert;
    *ppCommand = pCommand;
    LWString strArg;
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_fTime = (float)_wtof(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    SetRegionSectorX(pCommand->m_wRegionId, (BYTE)_wtol(strArg.c_str()));
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    SetRegionSectorZ(pCommand->m_wRegionId, (BYTE)_wtol(strArg.c_str()));
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_vPosition.x = (float)_wtof(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_vPosition.y = (float)_wtof(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_vPosition.z = (float)_wtof(strArg.c_str());
    for ( int i = 0; i < 4; ++i )
    {
        if ( !ReadArgument(pLine, pSeparators, strArg) )
            return;
        pCommand->m_afTrack[i] = (float)_wtof(strArg.c_str());
    }
}

// 0x5043A0
void CGScript::Parse_S_CameraStart(CScriptCommandBase** ppCommand, CStringProcessW* /*pLine*/,
                                   STRING_SEPARATORS_W* /*pSeparators*/)
{
    *ppCommand = new CScriptCommandBase;
}

// 0x50B1A0
void CGScript::Parse_S_CameraTeleport(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                      STRING_SEPARATORS_W* pSeparators)
{
    SC_CameraTeleport* pCommand = new SC_CameraTeleport;
    *ppCommand = pCommand;
    LWString strArg;
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    SetRegionSectorX(pCommand->m_wRegionId, (BYTE)_wtol(strArg.c_str()));
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    SetRegionSectorZ(pCommand->m_wRegionId, (BYTE)_wtol(strArg.c_str()));
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_vLookAt.x = (float)_wtof(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_vLookAt.y = (float)_wtof(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_vLookAt.z = (float)_wtof(strArg.c_str());
    for ( int i = 0; i < 4; ++i )
    {
        if ( !ReadArgument(pLine, pSeparators, strArg) )
            return;
        pCommand->m_afTrack[i] = (float)_wtof(strArg.c_str());
    }
}

// 0x50B460
void CGScript::Parse_S_CameraShake(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                   STRING_SEPARATORS_W* pSeparators)
{
    SC_CameraShake* pCommand = new SC_CameraShake;
    *ppCommand = pCommand;
    LWString strArg;
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_nAxis = _wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_nAmplitude = _wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_dwDurationMs = _wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_dwIntervalMs = _wtol(strArg.c_str());
}

// 0x50EB10
int CGScript::Process_S_CameraCreate(CScriptCommandBase* pCommandBase)
{
    SC_CameraCreate* pCommand = static_cast<SC_CameraCreate*>(pCommandBase);
    if ( m_pCameraTrack )
    {
        DebugLog(L"%s", kCameraRunning);
        EndCinematicMode();
    }
    if ( pCommand->m_bNormalizeYaw )
    {
        NormalizeAngle2Pi(&g_pMainFrame->m_Camera.fYaw);
        m_fSavedYaw = g_pMainFrame->m_Camera.fYaw;
    }
    m_pCameraTrack = new CCameraScenario;
    m_pCameraTrack->SetSubdivisions(1);
    return 1;
}

// 0x504400
int CGScript::Process_S_CameraRelease(CScriptCommandBase* /*pCommand*/)
{
    if ( m_pCameraTrack )
    {
        delete m_pCameraTrack;
        m_pCameraTrack = NULL;
        SetCameraTrackEnabled(FALSE);
    }
    return 1;
}

// 0x504440 (through the thunk 0x4E7EB0); m_pCameraTrack is not checked
int CGScript::Process_S_CameraInsert(CScriptCommandBase* pCommandBase)
{
    SC_CameraInsert* pCommand = static_cast<SC_CameraInsert*>(pCommandBase);
    m_pCameraTrack->AddEntry(0.0f, pCommand->m_fTime, &pCommand->m_wRegionId, &pCommand->m_vPosition,
                             pCommand->m_afTrack);
    return 1;
}

// 0x506F40; m_pCameraTrack is not checked
int CGScript::Process_S_CameraStart(CScriptCommandBase* /*pCommand*/)
{
    BeginScriptCamera();
    m_pCameraTrack->Rebuild();
    SetCameraTrackEnabled(TRUE);
    return 1;
}

// 0x507000
int CGScript::Process_S_CameraTeleport(CScriptCommandBase* pCommandBase)
{
    SC_CameraTeleport* pCommand = static_cast<SC_CameraTeleport*>(pCommandBase);
    BeginScriptCamera();
    m_vCameraLookAt = pCommand->m_vLookAt;
    m_fCameraPitch = pCommand->m_afTrack[0];
    m_fCameraYaw = pCommand->m_afTrack[1];
    m_fCameraRoll = pCommand->m_afTrack[2];
    m_fCameraDistance = pCommand->m_afTrack[3];
    SetOriginRegion(pCommand->m_wRegionId);
    return SCRIPT_YIELD;
}

// 0x5070F0
int CGScript::Process_S_CameraShake(CScriptCommandBase* pCommandBase)
{
    SC_CameraShake* pCommand = static_cast<SC_CameraShake*>(pCommandBase);
    m_cameraShake.Reset();
    m_cameraShake.nAxis = pCommand->m_nAxis;
    m_cameraShake.nAmplitude = pCommand->m_nAmplitude;
    m_cameraShake.dwDurationMs = pCommand->m_dwDurationMs;
    m_cameraShake.bActive = 1;
    m_cameraShake.dwIntervalMs = pCommand->m_dwIntervalMs;
    if ( HasTimer(TIMER_CAMERA_END) )
        KillTimer(TIMER_CAMERA_END);
    if ( HasTimer(TIMER_CAMERA_SHAKE) )
        KillTimer(TIMER_CAMERA_SHAKE);
    AddTimer(TIMER_CAMERA_END, m_cameraShake.dwDurationMs);
    AddTimer(TIMER_CAMERA_SHAKE, m_cameraShake.dwIntervalMs);
    return 1;
}

// --- the start / end, chat, object creation, effect, teleport, fade, lighting and ride commands ---

namespace
{
    // S_Start's hide flags (SC_Start::m_dwHideFlags; 0xD85600 / 0xD855E0).
    const wchar_t kHidePlayerFlag[] = L"INVISIBLE_PLAYER";
    const wchar_t kHideUsersFlag[]  = L"INVISIBLE_USER";
    const wchar_t kFlagSeparator[]  = L"|";
    const wchar_t kPlayerObjectName[] = L"*player";
    const int   kNotifyControlId    = 20;     // the notify window of S_ChatNotice (inline 0x777BF0)
    const int   kCharacterViewFadeMs = 300;   // SetupScriptCharacterView: the first model update
    const float kDefaultHwanSpeed   = 10.0f;
    const float kHwanSpeedScale     = 100.0f;
    const int   kAssertSaveGameLine = 897;
    const int   kAssertRandomWeaponLine = 7103;
    const int   kAssertArmorLine    = 7019;
    const int   kEquipSlotsCopied   = 9;      // SaveGameData: the equipment slots of the clone
    const int   kAvatarSlots        = 5;
    const BYTE  kMotionModeScript   = 3;      // CICharactor::SetMotionMode
    const DWORD kSkillHitDamage     = 0x100;  // S_DecoSkillTarget: the hit records of the skill packet
    const wchar_t kProcessDecoSkillTargetFire[] = L"Process_S_DecoSkillTargetFire";   // 0xD8546C

    // S_TextureFade's anchors (0xD857E4 / 0xD857CC / 0xD857B8).
    const wchar_t kAnchorLeft[]   = L"POS_LEFT";
    const wchar_t kAnchorCenter[] = L"POS_CENTER";
    const wchar_t kAnchorRight[]  = L"POS_RIGHT";

    // S_DecoEftAdd: the model parts a palette effect can name (0xD85784, then the cloaks).
    const wchar_t kPartBip01[] = L"Bip01";
    const wchar_t* const kCloakParts[] = { L"cloak01", L"cloak02", L"cloak03", L"cloak04" };

    // S_ObjectCreateIndex: the player-character models by index (0xD83FC8 .. 0xD83FF8).
    const wchar_t* const kPlayerCharacterCodeNames[] =
    {
        L"CHAR_CH_MAN_ADVENTURER",    L"CHAR_CH_MAN_BOGY",           L"CHAR_CH_MAN_FIGHTER",
        L"CHAR_CH_MAN_MERCHANT",      L"CHAR_CH_MAN_MONK",           L"CHAR_CH_MAN_MONKEY",
        L"CHAR_CH_MAN_NECROMANCER",   L"CHAR_CH_MAN_NOBLEBOY",       L"CHAR_CH_MAN_PERFORMER",
        L"CHAR_CH_MAN_PRIEST",        L"CHAR_CH_MAN_SCHOLAR",        L"CHAR_CH_MAN_TATTOO",
        L"CHAR_CH_MAN_WARRIOR",       L"CHAR_CH_WOMAN_ADVENTURER",   L"CHAR_CH_WOMAN_ASSASSIN",
        L"CHAR_CH_WOMAN_BOGY",        L"CHAR_CH_WOMAN_FIGHTER",      L"CHAR_CH_WOMAN_FOX",
        L"CHAR_CH_WOMAN_KANGSI",      L"CHAR_CH_WOMAN_KISAENG",      L"CHAR_CH_WOMAN_MERCHANT",
        L"CHAR_CH_WOMAN_NECROMENCERB", L"CHAR_CH_WOMAN_NECROMENCERW", L"CHAR_CH_WOMAN_NOBLEGIRL",
        L"CHAR_CH_WOMAN_SCHOLAR",     L"CHAR_CH_WOMAN_WARRIOR",      L"CHAR_EU_MAN_ADVENTURER",
        L"CHAR_EU_MAN_ANGEL",         L"CHAR_EU_MAN_BARBARIAN",      L"CHAR_EU_MAN_DEVIL",
        L"CHAR_EU_MAN_EXORCIST",      L"CHAR_EU_MAN_GLADIATOR",      L"CHAR_EU_MAN_KNIGHT",
        L"CHAR_EU_MAN_MERCHANT",      L"CHAR_EU_MAN_NECROMENCER",    L"CHAR_EU_MAN_NOBLE",
        L"CHAR_EU_MAN_PRIEST",        L"CHAR_EU_MAN_WARRIOR",        L"CHAR_EU_MAN_WEREWOLF",
        L"CHAR_EU_WOMAN_ADVENTURER",  L"CHAR_EU_WOMAN_AMAZONESS",    L"CHAR_EU_WOMAN_ANGEL",
        L"CHAR_EU_WOMAN_CRUSADER",    L"CHAR_EU_WOMAN_DEVIL",        L"CHAR_EU_WOMAN_GLADIATOR",
        L"CHAR_EU_WOMAN_KNIGHT",      L"CHAR_EU_WOMAN_MERCHANT",     L"CHAR_EU_WOMAN_NOBLE",
        L"CHAR_EU_WOMAN_ORACLE",      L"CHAR_EU_WOMAN_SUCCUBUS",     L"CHAR_EU_WOMAN_SUMMONER",
        L"CHAR_EU_WOMAN_WITCH",
    };
    const UINT kPlayerCharacterCount = sizeof(kPlayerCharacterCodeNames) / sizeof(kPlayerCharacterCodeNames[0]);
    C_ASSERT(sizeof(kPlayerCharacterCodeNames) / sizeof(kPlayerCharacterCodeNames[0]) == 52);

    // BuildRandomItemCodes / BuildArmorItemCodes: the item degree of a level (the first degree whose
    // threshold is above the level, at most 14).
    const int kDegreeLevels[] = { 1, 8, 16, 24, 32, 42, 52, 64, 76, 90, 104, 120, 141, 164 };
    const int kDegreeCount = sizeof(kDegreeLevels) / sizeof(kDegreeLevels[0]);
    int DegreeOfLevel(int nLevel)
    {
        int nDegree = 1;
        for ( ; nDegree < kDegreeCount; ++nDegree )
        {
            if ( nLevel < kDegreeLevels[nDegree] )
                break;
        }
        return nDegree;
    }

    // The item country prefix of a character country (SObjectDefinition::byCountry: 0 / 3 China, 1 Europe).
    enum { COUNTRY_CHINA = 0, COUNTRY_EUROPE = 1, COUNTRY_CHINA_3 = 3 };
    const int kItemCodeChars = 512;
    const int kCountryChars  = 5;

    // The weapon part names by weapon kind 2 .. 15 (BuildRandomItemCodes); kinds 2, 3, 7 and 15 add a shield.
    const wchar_t* WeaponPartOfKind(int nKind)
    {
        switch ( nKind )
        {
        case 2:  return L"SWORD";
        case 3:  return L"BLADE";
        case 4:  return L"SPEAR";
        case 5:  return L"TBLADE";
        case 6:  return L"BOW";
        case 7:  return L"SWORD";
        case 8:  return L"TSWORD";
        case 9:  return L"AXE";
        case 10: return L"DARKSTAFF";
        case 11: return L"TSTAFF";
        case 12: return L"CROSSBOW";
        case 13: return L"DAGGER";
        case 14: return L"HARP";
        case 15: return L"STAFF";
        default: return NULL;
        }
    }

    // The CICharactor of a link of the CClassLink<CICharactor> list.
    CICharactor* CharactorFromLink(CClassLink<CICharactor>* pLink)
    {
        return reinterpret_cast<CICharactor*>(reinterpret_cast<BYTE*>(pLink) - FIELD_OFFSET(CICharactor, m_charLink));
    }

    // An S_TextureFade anchor name: ANCHOR_*; -1 when it is none of them (the command keeps its value).
    int AnchorOfName(const LWString& strName)
    {
        if ( !wcscmp(kAnchorLeft, strName.c_str()) )
            return CGScript::ANCHOR_NEAR;
        if ( !wcscmp(kAnchorCenter, strName.c_str()) )
            return CGScript::ANCHOR_CENTER;
        if ( !wcscmp(kAnchorRight, strName.c_str()) )
            return CGScript::ANCHOR_FAR;
        return -1;
    }
    void ReadAnchor(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators, LWString& strArg, BYTE& byAnchor,
                    bool& bRead)
    {
        bRead = ReadArgument(pLine, pSeparators, strArg);
        if ( !bRead )
            return;
        const int nAnchor = AnchorOfName(strArg);
        if ( nAnchor != -1 )
            byAnchor = (BYTE)nAnchor;
    }

    // Show the item of the wide code name strCode on the user (plus byPlus). FALSE when there is no such item.
    bool EquipItemCode(CICUser* pUser, const LWString& strCode, BYTE byPlus)
    {
        CItemData* pItem = g_GlobalDataManager.FindItemDataByWideName(strCode.c_str());
        if ( !pItem )
            return false;
        const int nSlot = GetEquipSlotFromTypeId(pItem->GetRecord()->wTypeBits);
        pUser->SetEquipVisual(nSlot, pItem->GetRecord()->dwID, byPlus);
        return true;
    }
}

// 0x520F40
void CGScript::Parse_S_Start(CScriptCommandBase** ppCommand, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    SC_Start* pCommand = new SC_Start;
    *ppCommand = pCommand;
    LWString strArg;
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_bSaveGame = _wtol(strArg.c_str()) != 0;
    if ( ReadArgument(pLine, pSeparators, strArg) )
    {
        // the hide flags, separated by "|"
        DWORD dwFlags = 0;
        LWString strFlag;
        const int nLength = (int)strArg.size();
        int nPos = 0;
        do
        {
            const int nBar = (int)strArg.find(kFlagSeparator, nPos, 1);
            if ( nBar == -1 )
            {
                strFlag.assign(strArg.substr(nPos, nLength - nPos), 0, LWString::npos);
                nPos = nLength;
            }
            else
            {
                strFlag.assign(strArg.substr(nPos, nBar - nPos), 0, LWString::npos);
                // The next flag starts after the bar (the original adds nBar to the position).
                nPos = nBar + 1;
            }
            if ( !wcscmp(strFlag.c_str(), kHidePlayerFlag) )
                dwFlags |= HIDE_PLAYER;
            else if ( !wcscmp(strFlag.c_str(), kHideUsersFlag) )
                dwFlags |= HIDE_USERS;
        }
        while ( nPos < nLength );
        pCommand->m_dwHideFlags = dwFlags;
    }
    if ( pCommand->m_bSaveGame )
        pCommand->m_dwPlayerObjectId = RegisterObjectName(LWString(kPlayerObjectName));
}

// 0x51AC50
int CGScript::Process_S_Start(CScriptCommandBase* pCommandBase)
{
    SC_Start* pCommand = static_cast<SC_Start*>(pCommandBase);
    if ( pCommand->m_bSaveGame )
        SaveGameData(pCommand->m_dwPlayerObjectId);
    if ( m_bGameStateSaved )
        SetUiModeActive(1);
    const DWORD dwFlags = pCommand->m_dwHideFlags;
    if ( dwFlags )
    {
        for ( CClassLink<CICharactor>* pLink = CClassLink<CICharactor>::IterFirst(); pLink;
              pLink = CClassLink<CICharactor>::IterNext() )
        {
            CICharactor* pCharactor = CharactorFromLink(pLink);
            const bool bCameraTarget = static_cast<CIObject*>(pCharactor) == m_pCameraTarget;
            bool bHide;
            if ( pCharactor->IsExactKindOf(&g_CICUserRuntimeClass) )
            {
                if ( (dwFlags & HIDE_PLAYER) && bCameraTarget )
                    bHide = true;
                else if ( dwFlags & HIDE_USERS )
                    bHide = !bCameraTarget;
                else
                    bHide = false;
            }
            else
            {
                bHide = pCharactor->IsExactKindOf(&g_CICCosRuntimeClass);
            }
            if ( bHide )
                pCharactor->m_dwRenderFlags |= CIObject::RENDER_HIDDEN;
        }
    }
    g_pCGInterface->m_by3CC = 0;   // inline 0x78DB40
    return 1;
}

// 0x50A860
void CGScript::Parse_S_End(CScriptCommandBase** ppCommand, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    SC_End* pCommand = new SC_End;
    *ppCommand = pCommand;
    LWString strArg;
    if ( ReadArgument(pLine, pSeparators, strArg) )
        pCommand->m_bKeepCamera = _wtol(strArg.c_str()) != 0;
}

// 0x508020
int CGScript::Process_S_End(CScriptCommandBase* pCommandBase)
{
    SC_End* pCommand = static_cast<SC_End*>(pCommandBase);
    if ( pCommand->m_bKeepCamera )
        m_dwFlags |= FLAG_END_KEEP_CAMERA;
    for ( CClassLink<CICharactor>* pLink = CClassLink<CICharactor>::IterFirst(); pLink;
          pLink = CClassLink<CICharactor>::IterNext() )
        CharactorFromLink(pLink)->m_dwRenderFlags &= ~CIObject::RENDER_HIDDEN;
    g_pCGInterface->m_by3CC = 1;   // inline 0x78DB40
    g_pSoundBody->ClearMusicPriority(FALSE, kScriptMusicPriority);
    return SCRIPT_STOP;
}

// 0x521270
void CGScript::Parse_S_ChatPlayer(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                  STRING_SEPARATORS_W* pSeparators)
{
    SC_ChatPlayer* pCommand = new SC_ChatPlayer;
    *ppCommand = pCommand;
    LWString strArg;
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_dwObjectId = ResolveObjectName(strArg);
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_byRed = (BYTE)_wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_byGreen = (BYTE)_wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_byBlue = (BYTE)_wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    ReadQuotedName(pLine, strArg, pCommand->m_strText);
    ExpandText(pCommand->m_strText);
}

// 0x51AD30
int CGScript::Process_S_ChatPlayer(CScriptCommandBase* pCommandBase)
{
    SC_ChatPlayer* pCommand = static_cast<SC_ChatPlayer*>(pCommandBase);
    CICharactor* pObject = GetScriptObject(pCommand->m_dwObjectId);
    if ( !pObject )
    {
        DebugLog(L"%s", L"Process_SCRChatPlayer, pUser == NULL");
        return 0;
    }
    pObject->ShowChatMessage(&pCommand->m_strText,
                             0xFF000000 | (pCommand->m_byRed << 16) | (pCommand->m_byGreen << 8) | pCommand->m_byBlue);
    return 1;
}

// 0x5119E0
void CGScript::Parse_S_ChatNotice(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                  STRING_SEPARATORS_W* pSeparators)
{
    SC_ChatNotice* pCommand = new SC_ChatNotice;
    *ppCommand = pCommand;
    LWString strArg;
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    ReadQuotedName(pLine, strArg, pCommand->m_strText);
    ExpandText(pCommand->m_strText);
}

// 0x50EAD0
int CGScript::Process_S_ChatNotice(CScriptCommandBase* pCommandBase)
{
    SC_ChatNotice* pCommand = static_cast<SC_ChatNotice*>(pCommandBase);
    if ( !g_pCGInterface )
    {
        DebugLog(L"%s", L"Process_SCRChatNotice, CObjChild::m_pGInterface == NULL");
        return 0;
    }
    // inline 0x777BF0
    static_cast<CIFNotify*>(g_pCGInterface->m_windows.FindValueByKey(kNotifyControlId, true))->ShowNotification(&pCommand->m_strText);
    return 1;
}

// 0x50F1B0 (cdecl)
CICharactor* CGScript::SetupScriptCharacterView(DWORD dwRefObjId, const WORD* pwRegionId, const D3DXVECTOR3* pvPosition,
                                                float fAngleDegrees, float fScale)
{
    CCharacterData* pData = g_GlobalDataManager.FindCharacterDataOnDemand(dwRefObjId);
    if ( !pData )
        return NULL;
    SCharacterRecord* pRecord = pData->GetRecord();
    CICharactor* pCharactor = static_cast<CICharactor*>(CIGIDObject::CreateIGIDObjectByType(pRecord->dwID));
    if ( !pCharactor )
        return NULL;                            // an unhandled TypeID
    pCharactor->SetSpawnRegionId(pwRegionId);
    pCharactor->SetSpawnPosition(pvPosition);
    pCharactor->m_fSpawnAngle = (float)(fAngleDegrees * kDegreesToRadians);   // inline 0x9C7B00
    pCharactor->m_byUnknown770 = 0;                                            // inline 0x9C7B10
    pCharactor->runSpeed = (float)(int)pRecord->dwSpeed2;
    pCharactor->walkSpeed = (float)(int)pRecord->dwSpeed1;
    pCharactor->m_fHwanSpeed = g_pLocalPlayer ? g_pLocalPlayer->m_fHwanSpeed : kDefaultHwanSpeed;
    pCharactor->m_fHwanSpeedRatio =
        kHwanSpeedScale / (g_pLocalPlayer ? g_pLocalPlayer->m_fHwanSpeed : kDefaultHwanSpeed);
    const LWString strName(g_TextStringManager.GetText(pRecord->strNameStrID)->c_str());
    pCharactor->SetScale(fScale);
    pCharactor->m_dwUnknown464 |= kNoIdleFlag;                                 // inline 0x9C7A90
    // The model keeps the record (the original stores the CCharacterData object itself).
    pCharactor->m_pAnimation->m_pResData = pData->GetRecord();
    pCharactor->ResetReferenceData();
    pCharactor->SetScale(fScale);
    pCharactor->GetCompoundObj()->Update(kCharacterViewFadeMs, 1, 0.0f);
    pCharactor->SetName(&strName, 1);
    return pCharactor;
}

// 0x526B70
void CGScript::Parse_S_ObjectCreate(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                    STRING_SEPARATORS_W* pSeparators)
{
    SC_ObjectCreate* pCommand = new SC_ObjectCreate;
    *ppCommand = pCommand;
    LWString strArg;
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_dwObjectId = RegisterObjectName(strArg);
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    // no check of the code name
    pCommand->m_dwRefObjId = g_GlobalDataManager.FindCharacterDataByCodeName(strArg)->GetRecord()->dwID;
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    SetRegionSectorX(pCommand->m_wRegionId, (BYTE)_wtol(strArg.c_str()));
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    SetRegionSectorZ(pCommand->m_wRegionId, (BYTE)_wtol(strArg.c_str()));
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_vPosition.x = (float)_wtof(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_vPosition.y = (float)_wtof(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_vPosition.z = (float)_wtof(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_fAngle = (float)_wtof(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_fScale = (float)_wtof(strArg.c_str());
}

// 0x521810
void CGScript::Parse_S_ObjectCreateIndex(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                         STRING_SEPARATORS_W* pSeparators)
{
    SC_ObjectCreateIndex* pCommand = new SC_ObjectCreateIndex;
    *ppCommand = pCommand;
    LWString strArg;
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_dwObjectId = RegisterObjectName(strArg);
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    UINT nIndex = (UINT)_wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    SetRegionSectorX(pCommand->m_wRegionId, (BYTE)_wtol(strArg.c_str()));
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    SetRegionSectorZ(pCommand->m_wRegionId, (BYTE)_wtol(strArg.c_str()));
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_vPosition.x = (float)_wtof(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_vPosition.y = (float)_wtof(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_vPosition.z = (float)_wtof(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_fAngle = (float)_wtof(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_fScale = (float)_wtof(strArg.c_str());
    if ( nIndex >= kPlayerCharacterCount )
        nIndex = 0;
    // no check of the code name
    pCommand->m_dwRefObjId =
        g_GlobalDataManager.FindCharacterDataByCodeName(LWString(kPlayerCharacterCodeNames[nIndex]))->GetRecord()->dwID;
}

// 0x51ADA0
int CGScript::Process_S_ObjectCreate(CScriptCommandBase* pCommandBase)
{
    SC_ObjectCreate* pCommand = static_cast<SC_ObjectCreate*>(pCommandBase);
    CICharactor* pCharactor = SetupScriptCharacterView(pCommand->m_dwRefObjId, &pCommand->m_wRegionId,
                                                       &pCommand->m_vPosition, pCommand->m_fAngle, pCommand->m_fScale);
    if ( !pCharactor )
    {
        DebugLog(L"%s", L"Process_S_ObjectCreate, pChar == NULL");
        return 0;
    }
    g_pLocalPlayer->OnTimer(CICPlayer::TIMER_DISTANCE_INDEX);
    m_mapObject.insert(LMap<DWORD, CICharactor*>::Type::value_type(pCommand->m_dwObjectId, pCharactor));
    return 1;
}

// 0x51AF60
int CGScript::Process_S_ObjectCreateIndex(CScriptCommandBase* pCommandBase)
{
    SC_ObjectCreateIndex* pCommand = static_cast<SC_ObjectCreateIndex*>(pCommandBase);
    CICharactor* pCharactor = SetupScriptCharacterView(pCommand->m_dwRefObjId, &pCommand->m_wRegionId,
                                                       &pCommand->m_vPosition, pCommand->m_fAngle, pCommand->m_fScale);
    if ( !pCharactor )
    {
        DebugLog(L"%s", L"Process_S_ObjectCreate, pChar == NULL");
        return 0;
    }
    if ( g_pLocalPlayer )
        g_pLocalPlayer->OnTimer(CICPlayer::TIMER_DISTANCE_INDEX);
    m_mapObject.insert(LMap<DWORD, CICharactor*>::Type::value_type(pCommand->m_dwObjectId, pCharactor));
    return 1;
}

// 0x50EBE0 (usercall)
void CGScript::BuildRandomItemCodes(LWString* pstrWeapon, LWString* pstrShield, BYTE byCountry, DWORD /*dwGender*/,
                                    int nLevel, int nWeaponKind, BYTE bRare)
{
    const int nDegree = DegreeOfLevel(nLevel);
    wchar_t szCountry[kCountryChars] = L"";
    int nKind = nWeaponKind;
    if ( byCountry == COUNTRY_CHINA || byCountry == COUNTRY_CHINA_3 )
    {
        swprintf_s(szCountry, kCountryChars, L"CH");
        if ( nKind > 6 || nKind <= 1 )
            nKind = rand() % 5 + 2;
    }
    else if ( byCountry == COUNTRY_EUROPE )
    {
        swprintf_s(szCountry, kCountryChars, L"EU");
        if ( nKind < 7 || nKind > 15 )
            nKind = rand() % 9 + 7;
    }
    else if ( !BSAssertDialog(kAssertRandomWeaponLine, kScriptSourceFile, "NULL") )
    {
        __debugbreak();
    }

    wchar_t szCode[kItemCodeChars];
    szCode[0] = 0;
    const wchar_t* pszWeapon = WeaponPartOfKind(nKind);
    if ( pszWeapon )
        swprintf_s(szCode, kItemCodeChars, bRare ? L"ITEM_%s_%s_%02d_A_RARE" : L"ITEM_%s_%s_%02d_A", szCountry,
                   pszWeapon, nDegree);
    pstrWeapon->assign(szCode);

    szCode[0] = 0;
    if ( nKind == 2 || nKind == 3 || nKind == 7 || nKind == 15 )
        swprintf_s(szCode, kItemCodeChars, bRare ? L"ITEM_%s_SHIELD_%02d_A_RARE" : L"ITEM_%s_SHIELD_%02d_A", szCountry,
                   nDegree);
    pstrShield->assign(szCode);
}

// 0x5287A0 (cdecl)
void CGScript::BuildArmorItemCodes(LVector<LWString>::Type* pCodes, BYTE byCountry, DWORD dwGender, int nLevel,
                                   int nArmorType)
{
    const int nDegree = DegreeOfLevel(nLevel);
    wchar_t szCountry[kCountryChars] = L"";
    if ( byCountry == COUNTRY_CHINA || byCountry == COUNTRY_CHINA_3 )
        swprintf_s(szCountry, kCountryChars, L"CH");
    else if ( byCountry == COUNTRY_EUROPE )
        swprintf_s(szCountry, kCountryChars, L"EU");
    else if ( !BSAssertDialog(kAssertArmorLine, kScriptSourceFile, "NULL") )
        __debugbreak();
    if ( nArmorType < 0 )
        return;

    // 0x00EE76A0 (guard 0x00EE7748, atexit 0xD7BEC0): the armor parts (0xD858FC .. 0xD858D4).
    static LWString s_astrParts[] = { L"CA", L"SA", L"BA", L"LA", L"AA", L"FA" };
    // The head part is CA or, on a coin flip, the helmet ("HA", 0xD858CC), per call (the original writes
    // HA into the static table for good).
    s_astrParts[0].assign(rand() % 2 == 1 ? L"HA" : L"CA", 2);
    const wchar_t wcGender = dwGender ? L'M' : L'W';
    for ( size_t i = 0; i < sizeof(s_astrParts) / sizeof(s_astrParts[0]); ++i )
    {
        const wchar_t* pszType = NULL;
        switch ( nArmorType )
        {
        case 1: pszType = L"CLOTHES"; break;
        case 2: pszType = L"LIGHT";   break;
        case 3: pszType = L"HEAVY";   break;
        }
        if ( !pszType )
            continue;
        wchar_t szCode[kItemCodeChars];
        swprintf_s(szCode, kItemCodeChars, L"ITEM_%s_%C_%s_%02d_%s_A", szCountry, wcGender, pszType, nDegree,
                   s_astrParts[i].c_str());
        if ( szCode[0] )
            pCodes->push_back(LWString(szCode));
    }
}

// 0x522070
void CGScript::Parse_S_ObjectEquipSetIndex(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                           STRING_SEPARATORS_W* pSeparators)
{
    SC_ObjectEquipSetIndex* pCommand = new SC_ObjectEquipSetIndex;
    *ppCommand = pCommand;
    LWString strArg;
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_dwObjectId = ResolveObjectName(strArg);
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_nLevel = _wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_nArmorType = _wtol(strArg.c_str());
    if ( !pCommand->m_nArmorType || (UINT)pCommand->m_nArmorType > 3 )
        pCommand->m_nArmorType = 1;
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_nWeaponKind = _wtol(strArg.c_str());
    if ( !pCommand->m_nWeaponKind || (UINT)pCommand->m_nWeaponKind > 15 )
        pCommand->m_nWeaponKind = 1;
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_bRare = _wtol(strArg.c_str()) != 0;
}

// 0x5290D0
int CGScript::Process_S_ObjectEquipSetIndex(CScriptCommandBase* pCommandBase)
{
    SC_ObjectEquipSetIndex* pCommand = static_cast<SC_ObjectEquipSetIndex*>(pCommandBase);
    CICharactor* pObject = GetScriptObject(pCommand->m_dwObjectId);
    if ( !pObject )
    {
        DebugLog(L"%s", L"Process_S_ObjectEquipSetIndex, pObj == NULL");
        return 0;
    }
    if ( !pObject->IsExactKindOf(&g_CICUserRuntimeClass) )
    {
        DebugLog(L"%s", L"Process_S_ObjectEquipSetIndex, pObj != GFX_RUNTIME_CLASS(CICUser)");
        return 0;
    }
    CICUser* pUser = static_cast<CICUser*>(pObject);
    const BYTE byPlus = (BYTE)pCommand->m_nLevel;

    LWString strWeapon;
    LWString strShield;
    SCharacterRecord* pRecord = static_cast<SCharacterRecord*>(pUser->GetEffectiveReferenceData());
    BuildRandomItemCodes(&strWeapon, &strShield, pRecord->byCountry, pRecord->dwExt1C4, pCommand->m_nLevel,
                         pCommand->m_nWeaponKind, pCommand->m_bRare);
    if ( !EquipItemCode(pUser, strWeapon, byPlus) )
    {
        DebugLog(L"%s", strWeapon.c_str());
        return 0;
    }
    if ( !strShield.empty() && !EquipItemCode(pUser, strShield, byPlus) )
    {
        DebugLog(L"%s", L"Process_S_ObjectEquipSetIndex, strCodeNameShield == NULL");
        return 0;
    }

    LVector<LWString>::Type vecArmor;
    pRecord = static_cast<SCharacterRecord*>(pUser->GetEffectiveReferenceData());
    BuildArmorItemCodes(&vecArmor, pRecord->byCountry, pRecord->dwExt1C4, pCommand->m_nLevel, pCommand->m_nArmorType);
    for ( LVector<LWString>::Type::iterator it = vecArmor.begin(); it != vecArmor.end(); ++it )
    {
        if ( !EquipItemCode(pUser, *it, byPlus) )
        {
            DebugLog(L"%s", L"Process_S_ObjectEquipSetIndex, pItemDataArmor == NULL");
            return 0;
        }
    }
    pUser->RefreshModel();
    return 1;
}

// 0x522850
void CGScript::Parse_S_EffectCreate(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                    STRING_SEPARATORS_W* pSeparators)
{
    SC_EffectCreate* pCommand = new SC_EffectCreate;
    *ppCommand = pCommand;
    LWString strArg;
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_dwObjectId = RegisterObjectName(strArg);
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    ReadQuotedName(pLine, strArg, pCommand->m_strEffect);
    ExpandText(pCommand->m_strEffect);
    LowerString(pCommand->m_strEffect);
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    SetRegionSectorX(pCommand->m_wRegionId, (BYTE)_wtol(strArg.c_str()));
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    SetRegionSectorZ(pCommand->m_wRegionId, (BYTE)_wtol(strArg.c_str()));
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_vPosition.x = (float)_wtof(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_vPosition.y = (float)_wtof(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_vPosition.z = (float)_wtof(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_fAngle = (float)_wtof(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_fScale = (float)_wtof(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_bPlay = _wtol(strArg.c_str()) != 0;
}

// 0x5163A0
int CGScript::Process_S_EffectCreate(CScriptCommandBase* pCommandBase)
{
    SC_EffectCreate* pCommand = static_cast<SC_EffectCreate*>(pCommandBase);
    CIDecoStopObj* pStopObj =
        static_cast<CIDecoStopObj*>(g_pEntityManager->CreateEntity(&g_CIDecoStopObjRuntimeClass, NULL));
    const LString strEffect = WideToLString(pCommand->m_strEffect);
    pStopObj->InitializeEffectAtPosition(&strEffect, pCommand->m_wRegionId, &pCommand->m_vPosition,
                                         (float)(pCommand->m_fAngle * kDegreesToRadians));
    IEasyFxEffect* pEffect = pStopObj->m_effect.pEffect;
    pEffect->SetScale(pCommand->m_fScale);
    pEffect->SetLoop(pCommand->m_bPlay);
    m_mapStopEffects.insert(LMap<DWORD, DWORD>::Type::value_type(pCommand->m_dwObjectId, pStopObj->m_dwEntityId));
    return 1;
}

// 0x522C50
void CGScript::Parse_S_EffectRelease(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                     STRING_SEPARATORS_W* pSeparators)
{
    SC_EffectRelease* pCommand = new SC_EffectRelease;
    *ppCommand = pCommand;
    LWString strArg;
    if ( ReadArgument(pLine, pSeparators, strArg) )
        pCommand->m_dwObjectId = ResolveObjectName(strArg);
}

// 0x516330
DWORD CGScript::FindObjectHandle(DWORD dwObjectId)
{
    LMap<DWORD, DWORD>::Type::iterator it = m_mapStopEffects.find(dwObjectId);
    if ( it == m_mapStopEffects.end() )
    {
        DebugLog(L"%s", L"GetParticle, it == m_mapParticle.end()");
        return STOP_EFFECT_NONE;
    }
    return it->second;
}

// 0x51EFD0
int CGScript::Process_S_EffectRelease(CScriptCommandBase* pCommandBase)
{
    SC_EffectRelease* pCommand = static_cast<SC_EffectRelease*>(pCommandBase);
    const DWORD dwEntityId = FindObjectHandle(pCommand->m_dwObjectId);
    if ( dwEntityId == STOP_EFFECT_NONE )
    {
        DebugLog(L"%s", L"Process_SCREffectRelease, dwObjID == SCR_INVALID_VALUE");
        return 0;
    }
    CIDecoStopObj* pStopObj = static_cast<CIDecoStopObj*>(g_pEntityManager->FindEntity(dwEntityId));
    if ( pStopObj )
    {
        IEasyFxEffect* pEffect = pStopObj->m_effect.pEffect;
        if ( pEffect )
            pEffect->SetLoop(0);
    }
    m_mapStopEffects.erase(pCommand->m_dwObjectId);
    return 1;
}

// 0x522D40
void CGScript::Parse_S_DecoEftAdd(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                  STRING_SEPARATORS_W* pSeparators)
{
    SC_DecoEftAdd* pCommand = new SC_DecoEftAdd;
    *ppCommand = pCommand;
    LWString strArg;
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_dwObjectId = ResolveObjectName(strArg);
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_vOffset.x = (float)_wtof(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_vOffset.y = (float)_wtof(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_vOffset.z = (float)_wtof(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_bOption = _wtol(strArg.c_str()) != 0;
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_fValue = (float)_wtof(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_dwDurationMs = (DWORD)(__int64)((float)_wtof(strArg.c_str()) * 1000.0);
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    ReadQuotedName(pLine, strArg, pCommand->m_strEffect);
    LowerString(pCommand->m_strEffect);

    // the model part: from its name up to the next quote
    const LWString strLine(pLine->m_pszLine);
    int nPart = (int)strLine.find(kPartBip01, 0);
    if ( nPart == -1 )
    {
        for ( size_t i = 0; i < sizeof(kCloakParts) / sizeof(kCloakParts[0]); ++i )
        {
            if ( (int)strLine.find(kCloakParts[i], 0) != -1 )
            {
                nPart = (int)strLine.find(kCloakParts[i], 0);
                break;
            }
        }
    }
    const int nQuote = (int)strLine.find(L'"', nPart + 1);
    if ( nPart <= 0 || nQuote <= 0 )
        pCommand->m_strPart.assign(L"");
    else
        pCommand->m_strPart.assign(strLine.substr(nPart, nQuote - nPart), 0, LWString::npos);
}

// 0x51B4A0
int CGScript::Process_S_DecoEftAdd(CScriptCommandBase* pCommandBase)
{
    SC_DecoEftAdd* pCommand = static_cast<SC_DecoEftAdd*>(pCommandBase);
    CICharactor* pObject = GetScriptObject(pCommand->m_dwObjectId);
    if ( pObject )
    {
        const LString strPart = WideToLString(pCommand->m_strPart);
        const LString strEffect = WideToLString(pCommand->m_strEffect);
        // ICompoundObj slot 51 takes the pointers as int arguments
        pObject->GetCompoundObj()->ConfigurePaletteModifier(1, reinterpret_cast<INT_PTR>(&strEffect),
                                                            reinterpret_cast<INT_PTR>(&strPart),
                                                            reinterpret_cast<INT_PTR>(&pCommand->m_vOffset),
                                                            pCommand->m_bOption, pCommand->m_fValue,
                                                            (int)pCommand->m_dwDurationMs);
    }
    return 1;
}

// 0x5231F0
void CGScript::Parse_S_DecoEftClear(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                    STRING_SEPARATORS_W* pSeparators)
{
    SC_DecoEftClear* pCommand = new SC_DecoEftClear;
    *ppCommand = pCommand;
    LWString strArg;
    if ( ReadArgument(pLine, pSeparators, strArg) )
        pCommand->m_dwObjectId = ResolveObjectName(strArg);
}

// 0x51B5A0
int CGScript::Process_S_DecoEftClear(CScriptCommandBase* pCommandBase)
{
    SC_DecoEftClear* pCommand = static_cast<SC_DecoEftClear*>(pCommandBase);
    CICharactor* pObject = GetScriptObject(pCommand->m_dwObjectId);
    if ( pObject )
        pObject->GetCompoundObj()->ClearPaletteModifiers();
    return 1;
}

// 0x526150
void CGScript::Parse_S_Teleport(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                STRING_SEPARATORS_W* pSeparators)
{
    SC_Teleport* pCommand = new SC_Teleport;
    *ppCommand = pCommand;
    LWString strArg;
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_dwObjectId = ResolveObjectName(strArg);
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    SetRegionSectorX(pCommand->m_wRegionId, (BYTE)_wtol(strArg.c_str()));
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    SetRegionSectorZ(pCommand->m_wRegionId, (BYTE)_wtol(strArg.c_str()));
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_vPosition.x = (float)_wtof(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_vPosition.y = (float)_wtof(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_vPosition.z = (float)_wtof(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_fAngle = (float)((float)_wtof(strArg.c_str()) * kDegreesToRadians);
}

// 0x51C1F0
int CGScript::Process_S_Teleport(CScriptCommandBase* pCommandBase)
{
    SC_Teleport* pCommand = static_cast<SC_Teleport*>(pCommandBase);
    CICharactor* pObject = GetScriptObject(pCommand->m_dwObjectId);
    if ( !pObject )
    {
        DebugLog(L"%s", L"Process_SCRTeleport, pUser == NULL");
        return 0;
    }
    NavPlace place;
    place.dw00 = 0;
    place.dw04 = 0;
    place.wRegionID = pCommand->m_wRegionId;
    place.w0A = 0;
    place.pos.x = pCommand->m_vPosition.x;
    place.pos.y = pCommand->m_vPosition.y;
    place.pos.z = pCommand->m_vPosition.z;
    pObject->m_movement.SetHeadingImmediate(pCommand->m_fAngle);
    pObject->m_movement.SetTargetHeading(pCommand->m_fAngle);
    g_pGWorld->LoadRegionWithNeighbours(place.wRegionID, true);
    pObject->m_movement.ApplyMovementPacket(&place);
    return 1;
}

// 0x503FD0: nWidth x nHeight scaled to the screen size of OnCreate, keeping the aspect: a size larger than
// the screen on either side shrinks to fit the side it overflows more (or the only one), a size smaller
// on both grows to the side it is closer to.
SIZE* CGScript::FitSizeToScreenAspect(SIZE* pSize, UINT nWidth, UINT nHeight)
{
    const UINT nScreenWidth = (UINT)m_nScreenWidth;
    const UINT nScreenHeight = (UINT)m_nScreenHeight;
    const float fWidth = (float)nWidth;
    const float fHeight = (float)nHeight;
    const float fOverflowX = fWidth / (float)m_nScreenWidth - 1.0f;
    const float fOverflowY = fHeight / (float)m_nScreenHeight - 1.0f;
    bool bFitWidth;
    if ( nWidth >= nScreenWidth && nHeight < nScreenHeight )
        bFitWidth = true;
    else if ( nWidth < nScreenWidth && nHeight >= nScreenHeight )
        bFitWidth = false;
    else
        bFitWidth = fOverflowY < fOverflowX;
    const float fScale = bFitWidth ? (float)m_nScreenWidth / fWidth : (float)m_nScreenHeight / fHeight;
    pSize->cx = (LONG)(__int64)(fWidth * fScale);
    pSize->cy = (LONG)(__int64)(fScale * fHeight);
    return pSize;
}

// 0x5263D0
void CGScript::Parse_S_TextureFade(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                   STRING_SEPARATORS_W* pSeparators)
{
    SC_Fade* pCommand = new SC_Fade;
    *ppCommand = pCommand;
    LWString strArg;
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_dwObjectId = ResolveObjectName(strArg);
    bool bRead;
    ReadAnchor(pLine, pSeparators, strArg, pCommand->m_byScreenAnchorX, bRead);
    if ( !bRead )
        return;
    ReadAnchor(pLine, pSeparators, strArg, pCommand->m_byScreenAnchorY, bRead);
    if ( !bRead )
        return;
    ReadAnchor(pLine, pSeparators, strArg, pCommand->m_bySelfAnchorX, bRead);
    if ( !bRead )
        return;
    ReadAnchor(pLine, pSeparators, strArg, pCommand->m_bySelfAnchorY, bRead);
    if ( !bRead )
        return;
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_nWidth = _wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_nHeight = _wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_nOffsetX = _wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_nOffsetY = _wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_fFadeInSec = (float)_wtof(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_fHoldSec = (float)_wtof(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_fFadeOutSec = (float)_wtof(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    ReadQuotedName(pLine, strArg, pCommand->m_strTexture);
    ExpandText(pCommand->m_strTexture);
    LowerString(pCommand->m_strTexture);
}

// 0x5143B0
int CGScript::Process_S_TextureFade(CScriptCommandBase* pCommandBase)
{
    SC_Fade* pCommand = static_cast<SC_Fade*>(pCommandBase);
    sIFStaticFade* pFade = new sIFStaticFade;
    SIZE size;
    FitSizeToScreenAspect(&size, pCommand->m_nWidth, pCommand->m_nHeight);
    POINT pt;
    CalcAnchoredPosition(&pt, pCommand->m_byScreenAnchorX, pCommand->m_byScreenAnchorY, pCommand->m_bySelfAnchorX,
                         pCommand->m_bySelfAnchorY, (UINT)size.cx, (UINT)size.cy, pCommand->m_nOffsetX,
                         pCommand->m_nOffsetY);
    RECT rc;
    SetRect(&rc, pt.x, pt.y, size.cx, size.cy);
    CIFStatic* pStatic = static_cast<CIFStatic*>(CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &rc, 0, 0));
    pFade->m_pStatic = pStatic;
    pStatic->SetPrimaryTextureName(WideToLString(pCommand->m_strTexture), 0, 0);
    pFade->m_fadeInDuration = (int)(__int64)(pCommand->m_fFadeInSec * 1000.0);
    pFade->m_holdDuration = (int)(__int64)(pCommand->m_fHoldSec * 1000.0);
    pFade->m_fadeOutDuration = (int)(__int64)(1000.0 * pCommand->m_fFadeOutSec);
    m_lstStaticFades.push_back(pFade);
    return 1;
}

// 0x50A9D0
void CGScript::Parse_S_Lighting(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                STRING_SEPARATORS_W* pSeparators)
{
    SC_Lighting* pCommand = new SC_Lighting;
    *ppCommand = pCommand;
    LWString strArg;
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_fDurationSec = (float)_wtof(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_byAlpha = (BYTE)_wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_byRed = (BYTE)_wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_byGreen = (BYTE)_wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_byBlue = (BYTE)_wtol(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_byMode = (BYTE)_wtol(strArg.c_str());
    if ( pCommand->m_byMode != sSLightingTime::MODE_TIMELINE )
        return;
    // the timeline in whole seconds of 0 .. 255
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_fFadeInSec = (float)(BYTE)(int)_wtof(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_fHoldSec = (float)(BYTE)(int)_wtof(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_fFadeOutSec = (float)(BYTE)(int)_wtof(strArg.c_str());
}

// 0x514260
int CGScript::Process_S_Lighting(CScriptCommandBase* pCommandBase)
{
    SC_Lighting* pCommand = static_cast<SC_Lighting*>(pCommandBase);
    sSLightingTime* pLighting = new sSLightingTime;
    pLighting->dwDurationMs = (DWORD)(__int64)(pCommand->m_fDurationSec * 1000.0);
    pLighting->byAlpha = pCommand->m_byAlpha;
    pLighting->byRed = pCommand->m_byRed;
    pLighting->byGreen = pCommand->m_byGreen;
    pLighting->byBlue = pCommand->m_byBlue;
    pLighting->byMode = pCommand->m_byMode;
    if ( pLighting->byMode == sSLightingTime::MODE_TIMELINE )
    {
        pLighting->m_fadeInDuration = (int)(__int64)(pCommand->m_fFadeInSec * 1000.0);
        pLighting->m_holdDuration = (int)(__int64)(pCommand->m_fHoldSec * 1000.0);
        pLighting->m_fadeOutDuration = (int)(__int64)(1000.0 * pCommand->m_fFadeOutSec);
    }
    m_lstLightings.push_back(pLighting);
    return 1;
}

// 0x5279F0
void CGScript::Parse_S_NonCharacterCreate(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                          STRING_SEPARATORS_W* pSeparators)
{
    SC_NonCharacterCreate* pCommand = new SC_NonCharacterCreate;
    *ppCommand = pCommand;
    LWString strArg;
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_dwObjectId = RegisterObjectName(strArg);
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    SetRegionSectorX(pCommand->m_wRegionId, (BYTE)_wtol(strArg.c_str()));
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    SetRegionSectorZ(pCommand->m_wRegionId, (BYTE)_wtol(strArg.c_str()));
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_vPosition.x = (float)_wtof(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_vPosition.y = (float)_wtof(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_vPosition.z = (float)_wtof(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_fAngle = (float)_wtof(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_fScale = (float)_wtof(strArg.c_str());
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    ReadQuotedName(pLine, strArg, pCommand->m_strModel);
    LowerString(pCommand->m_strModel);
}

// 0x5164B0
int CGScript::Process_S_NonCharacterCreate(CScriptCommandBase* pCommandBase)
{
    SC_NonCharacterCreate* pCommand = static_cast<SC_NonCharacterCreate*>(pCommandBase);
    int nKey = -1;
    CICScriptObj* pObject = g_ICScriptObjManager.CreateScriptObject(&nKey);
    if ( !pObject )
        return 0;
    CCharacterData* pData = new CCharacterData;
    SCharacterRecord* pRecord = pData->GetRecord();
    m_mapScriptObjects.insert(LMap<DWORD, DWORD>::Type::value_type(pCommand->m_dwObjectId, (DWORD)nKey));
    m_mapCharacterData.insert(LMap<DWORD, CCharacterData*>::Type::value_type(pCommand->m_dwObjectId, pData));
    pRecord->strModelFile.assign(WideToLString(pCommand->m_strModel), 0, LString::npos);
    if ( pObject->InitializeScriptCharacter(pData, pCommand->m_wRegionId, &pCommand->m_vPosition,
                                            (float)(pCommand->m_fAngle * kDegreesToRadians), pCommand->m_fScale, 0) )
        return 1;

    // the object did not initialise: it goes (its map entry stays), its character data is deleted
    LMap<DWORD, DWORD>::Type::iterator itObject = m_mapScriptObjects.find(pCommand->m_dwObjectId);
    if ( itObject != m_mapScriptObjects.end() )
        g_ICScriptObjManager.RemoveObjectByKey((int)itObject->second, 1);
    LMap<DWORD, CCharacterData*>::Type::iterator itData = m_mapCharacterData.find(pCommand->m_dwObjectId);
    if ( itData != m_mapCharacterData.end() )
    {
        delete itData->second;
        m_mapCharacterData.erase(itData);
    }
    return 0;
}

// 0x527DA0
void CGScript::Parse_S_DecoSkillTarget(CScriptCommandBase** ppCommand, CStringProcessW* pLine,
                                       STRING_SEPARATORS_W* pSeparators)
{
    SC_DecoSkillTarget* pCommand = new SC_DecoSkillTarget;
    *ppCommand = pCommand;
    LWString strArg;
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_dwObjectId = ResolveObjectName(strArg);
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_dwSourceId = ResolveObjectName(strArg);
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_dwTargetId = ResolveObjectName(strArg);
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_dwSkillId = (DWORD)ResolveNameToId(strArg.c_str(), NULL);
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_dwFireDelayMs = (DWORD)(__int64)(_wtof(strArg.c_str()) * 1000.0);
}

// 0x51F050
int CGScript::Process_S_DecoSkillTarget(CScriptCommandBase* pCommandBase)
{
    SC_DecoSkillTarget* pCommand = static_cast<SC_DecoSkillTarget*>(pCommandBase);
    CICharactor* pSource = GetScriptObject(pCommand->m_dwSourceId);
    if ( !pSource )
    {
        DebugLog(L"%s", L"Process_S_DecoSkillTarget, pOwner == NULL");
        return 0;
    }
    CICharactor* pTarget = GetScriptObject(pCommand->m_dwTargetId);
    if ( !pTarget )
    {
        DebugLog(L"%s", L"Process_S_DecoSkillTarget, pTarget == NULL");
        return 0;
    }
    if ( !pCommand->m_dwSkillId )
    {
        DebugLog(L"%s", L"Process_S_DecoSkillTarget, dwSkillID == 0");
        return 0;
    }
    // no check of the definition
    const SSkillEffectDef* pDef = g_GlobalEffectManager.FindSkillEffectDef(pCommand->m_dwSkillId);

    // the action parameters: no token, one target with byHitCount hits
    const DWORD dwZero = 0;
    const BYTE  byOne = 1;
    const BYTE  byHitCount = pDef->byKeyEntryCount;
    const BYTE  byNoFlags = 0;
    const DWORD dwHitDamage = kSkillHitDamage;
    CMsgStreamBuffer params;
    params.BeginWrite();
    params.WriteBytes(&dwZero, sizeof(dwZero));
    params.WriteBytes(&byOne, sizeof(byOne));
    params.WriteBytes(&byHitCount, sizeof(byHitCount));
    params.WriteBytes(&byOne, sizeof(byOne));
    params.WriteBytes(&dwZero, sizeof(dwZero));
    for ( BYTE i = byHitCount; i; --i )
    {
        params.WriteBytes(&byNoFlags, sizeof(byNoFlags));
        params.WriteBytes(&dwHitDamage, sizeof(dwHitDamage));
        params.WriteBytes(&dwZero, sizeof(dwZero));
    }
    params.BeginRead();

    CIDecoSkill* pDeco = CIDecoSkill::CreateObject();
    pDeco->BeginSkillAction(0, pSource, pCommand->m_dwSkillId, &params, pTarget);
    m_mapDecoSkills.insert(LMap<DWORD, CIEntity*>::Type::value_type(pCommand->m_dwObjectId, pDeco));
    if ( !pCommand->m_dwFireDelayMs )
        return 1;
    // a ready - wait - shot skill has animations in both of its first two groups (+0x08 / +0x09)
    if ( !pDef->abAnimationCount[0] || !pDef->abAnimationCount[1] )
    {
        // 0xD85400: "... ready - wait - shot: not that form" (Korean)
        DebugLog(L"%s", L"Process_S_DecoSkillTarget, ready - wait - shot \uD615\uC2DD\uC774 \uC544\uB2D8");
        return 0;
    }
    SC_DecoSkillTargetFire* pFire = new SC_DecoSkillTargetFire;
    pFire->m_dwObjectId = pCommand->m_dwObjectId;
    pFire->m_dwTimeMs = pCommand->m_dwFireDelayMs + pCommand->m_dwTimeMs;
    pFire->m_pfnProcess = FindScriptFunction(LWString(kProcessDecoSkillTargetFire)).pfnProcess;
    m_lstQueue.push_back(pFire);
    return 1;
}

// 0x51C2A0
int CGScript::Process_S_DecoSkillTargetFire(CScriptCommandBase* pCommandBase)
{
    SC_DecoSkillTargetFire* pCommand = static_cast<SC_DecoSkillTargetFire*>(pCommandBase);
    LMap<DWORD, CIEntity*>::Type::iterator it = m_mapDecoSkills.find(pCommand->m_dwObjectId);
    if ( it == m_mapDecoSkills.end() )
    {
        DebugLog(L"%s", L"Process_S_DecoSkillTargetFire, p->m_dwScriptID >= m_vecDecoSkill.size()");
        return 0;
    }
    static_cast<CIDecoSkill*>(it->second)->ExecuteFinalEffectGroup();
    return 1;
}

// 0x527FB0
void CGScript::Parse_S_Ride(CScriptCommandBase** ppCommand, CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    SC_Ride* pCommand = new SC_Ride;
    *ppCommand = pCommand;
    LWString strArg;
    if ( !ReadArgument(pLine, pSeparators, strArg) )
        return;
    pCommand->m_dwRiderId = ResolveObjectName(strArg);
    if ( ReadArgument(pLine, pSeparators, strArg) )
        pCommand->m_dwMountId = ResolveObjectName(strArg);
}

// 0x51C320
int CGScript::Process_S_Ride(CScriptCommandBase* pCommandBase)
{
    SC_Ride* pCommand = static_cast<SC_Ride*>(pCommandBase);
    CICharactor* pRider = GetScriptObject(pCommand->m_dwRiderId);
    CICharactor* pMount = GetScriptObject(pCommand->m_dwMountId);
    if ( !pRider || !pMount )
    {
        DebugLog(L"%s", L"Process_S_Ride, pUser == NULL || pCos == NULL");
        return 0;
    }
    pRider->SetRideGid(pMount);
    pRider->SetRideState(1);
    pRider->ResetAnimation();
    pMount->SetRiderGid(pRider);
    pRider->SetRideGid(pMount);
    pRider->GetCompoundObj()->SetAttachmentVisibility(1, 0);
    static_cast<CCObjCharacter*>(pRider->m_pAnimation)->m_pAnimationSetName = &g_aAnimationSetNames[ANIMSET_CART];
    pRider->SetAnimation(&g_aAnimationSetNames[ANIMSET_CART], 0, 0, 0, 0, 1.0f, 1.0f);
    return 1;
}

// 0x518370
void CGScript::SaveGameData(DWORD dwObjectId)
{
    if ( dwObjectId == (DWORD)-1 )
    {
        if ( !BSAssertDialog(kAssertSaveGameLine, kScriptSourceFile, "SaveGameData(), dwID == SCR_INVALID_VALUE") )
            __debugbreak();
        return;
    }

    // a clone of the local player stands in for it during the scene
    const LWString strCodeName(g_pLocalPlayer->GetEffectiveReferenceData()->strCodeName);
    CCharacterData* pData = g_GlobalDataManager.FindCharacterDataByCodeName(strCodeName);
    CICUser* pClone = static_cast<CICUser*>(
        CIGIDObject::CreateGidObjectOfClass(&g_CICUserRuntimeClass, pData->GetRecord()->dwID));
    for ( int nSlot = 0; nSlot < kEquipSlotsCopied; ++nSlot )
    {
        const DWORD dwItemId = g_pLocalPlayer->GetEquipmentItem(nSlot);
        const BYTE byPlus = (BYTE)g_pLocalPlayer->GetEquipmentVariant(nSlot);
        pClone->SetEquipVisual(nSlot, dwItemId, byPlus);
    }
    CIFWnd* pEquipment = g_pCGInterface->GetMainPopup()->GetEquipment();
    if ( pEquipment )
    {
        for ( int nSlot = 0; nSlot < kAvatarSlots; ++nSlot )
        {
            CSOItem* pItem = static_cast<CIFEquipment*>(pEquipment)->GetAvatarSlotItem(nSlot);
            if ( pItem->IsValid() )
                pClone->ApplyItemVisualChange(pItem->GetRefItemId());
        }
    }

    const WORD wRegionId = g_pLocalPlayer->m_wRegionId;
    const D3DXVECTOR3 vPosition = g_pLocalPlayer->m_vLocalPos;
    pClone->SetSpawnRegionId(&wRegionId);
    pClone->SetSpawnPosition(&vPosition);
    pClone->m_fSpawnAngle = g_pLocalPlayer->m_fYaw;                      // inline 0x9C7B00
    pClone->m_byUnknown770 = 0;                                          // inline 0x9C7B10
    pClone->SetNameColor(g_pLocalPlayer->m_nameFont.m_dwDefaultColor);
    pClone->SetName(&g_pLocalPlayer->m_strName, 1);
    pClone->ApplyHostileAndNameFlags(g_pLocalPlayer->GetNameEffects());
    pClone->walkSpeed = g_pLocalPlayer->walkSpeed;
    pClone->runSpeed = g_pLocalPlayer->runSpeed;
    pClone->m_fAnimSpeed = g_pLocalPlayer->m_fAnimSpeed;
    pClone->m_fHwanSpeed = g_pLocalPlayer->m_fHwanSpeed;
    pClone->m_fHwanSpeedRatio = kHwanSpeedScale / g_pLocalPlayer->m_fHwanSpeed;
    pClone->m_pAnimation->m_pResData = g_pLocalPlayer->m_pAnimation->m_pResData;
    pClone->ResetReferenceData();
    pClone->SetMotionMode(kMotionModeScript);
    static_cast<CCObjCharacter*>(pClone->m_pAnimation)->SetBodyShape(
        static_cast<CCObjCharacter*>(g_pLocalPlayer->m_pAnimation)->m_byBodyShape, 1);

    g_pLocalPlayer->m_dwRenderFlags |= CIObject::RENDER_HIDDEN;
    SetPlayerObjectsVisible(0);
    if ( !m_bCameraActive )
    {
        BeginScriptCamera();
        m_vCameraLookAt = m_vSavedLookAt;
        m_fCameraPitch = m_fSavedPitch;
        m_fCameraYaw = m_fSavedYaw;
        m_fCameraRoll = m_fSavedRoll;
        m_fCameraDistance = m_fSavedDistance;
    }
    m_bGameStateSaved = 1;
    g_pLocalPlayer->OnTimer(CICPlayer::TIMER_DISTANCE_INDEX);
    m_pCameraTarget = pClone;
    m_mapObject.insert(LMap<DWORD, CICharactor*>::Type::value_type(dwObjectId, pClone));
}

// --- the screen overlays ---

namespace
{
    const DWORD kScreenQuadFVF   = D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1;   // 0x144
    const float kScreenQuadZ     = 1.0f;
    const float kScreenQuadRhw   = 0.1f;
    const float kFullAlpha       = 255.0f;
    const DWORD kBarColor        = 0xFF000000;   // the cinema bars: opaque black
    const DWORD kBarSpeedDivisor = 30;           // m_byBarSpeed: pixels per 30 ms

    // The colour-only states of the screen quads (no texture, the diffuse colour and alpha).
    void BeginScreenQuads()
    {
        g_RStateMgr.SetFVF(kScreenQuadFVF);
        g_RStateMgr.SetTexture(0, NULL);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
    }
    // The colour stage back to the texture.
    void EndScreenQuads()
    {
        g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    }
    // One corner of a screen quad (the texture coordinates are left as they are).
    void SetScreenVertex(SScriptLetterbox::SVertex& vertex, float x, float y, DWORD dwColor)
    {
        vertex.x = x;
        vertex.y = y;
        vertex.z = kScreenQuadZ;
        vertex.rhw = kScreenQuadRhw;
        vertex.dwColor = dwColor;
    }
    // An alpha of 0 .. 255 from fAlpha (clamped).
    BYTE ClampAlpha(float fAlpha)
    {
        if ( fAlpha > kFullAlpha )
            return (BYTE)(int)kFullAlpha;
        if ( fAlpha < 0.0f )
            return 0;
        return (BYTE)(int)fAlpha;
    }
}

// 0x51EA20
void CGScript::RenderLighting()
{
    if ( m_lstLightings.empty() )
        return;
    BeginScreenQuads();
    LList<sSLightingTime*>::Type::iterator it = m_lstLightings.begin();
    while ( it != m_lstLightings.end() )
    {
        sSLightingTime* pLighting = *it;
        pLighting->m_currentTime += g_dwElapsedTime;
        const DWORD dwElapsedMs = (DWORD)pLighting->m_currentTime;
        if ( pLighting->dwDurationMs < dwElapsedMs )
        {
            delete pLighting;   // the original: ~sFadeBase, then free
            it = m_lstLightings.erase(it);
            continue;
        }
        const float fRemaining = (float)((double)(pLighting->dwDurationMs - dwElapsedMs) / (double)pLighting->dwDurationMs);
        switch ( pLighting->byMode )
        {
        case sSLightingTime::MODE_FADE_OUT:
            pLighting->byAlpha = ClampAlpha(fRemaining * kFullAlpha);
            break;
        case sSLightingTime::MODE_FADE_IN:
            pLighting->byAlpha = ClampAlpha(kFullAlpha - fRemaining * kFullAlpha);
            break;
        case sSLightingTime::MODE_TIMELINE:
            // The position was advanced above (the original passes the frame time again, which runs the
            // timeline at twice the speed).
            pLighting->Update(0);
            break;
        }
        const DWORD dwColor = ((DWORD)pLighting->byAlpha << 24) | ((DWORD)pLighting->byRed << 16)
                              | ((DWORD)pLighting->byGreen << 8) | pLighting->byBlue;
        const float fWidth = (float)m_nScreenWidth;
        const float fHeight = (float)m_nScreenHeight;
        SetScreenVertex(pLighting->aVertices[0], 0.0f, 0.0f, dwColor);
        SetScreenVertex(pLighting->aVertices[1], fWidth, 0.0f, dwColor);
        SetScreenVertex(pLighting->aVertices[2], fWidth, fHeight, dwColor);
        SetScreenVertex(pLighting->aVertices[3], 0.0f, fHeight, dwColor);
        g_RStateMgr.DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, pLighting->aVertices, sizeof(SScriptLetterbox::SVertex));
        ++it;
    }
    EndScreenQuads();
}

// 0x51D890
void CGScript::RenderLetterbox()
{
    if ( m_nBarTargetHeight == m_nBarHeight && !m_nBarHeight )
        return;
    const int nBackBufferWidth = g_nBackBufferWidth;
    const int nBackBufferHeight = g_nBackBufferHeight;
    // slide the bar height towards the target
    const int nStep = (int)(g_dwElapsedTime * m_byBarSpeed / kBarSpeedDivisor);
    if ( m_nBarHeight < m_nBarTargetHeight )
    {
        m_nBarHeight += nStep;
        if ( m_nBarHeight > m_nBarTargetHeight )
            m_nBarHeight = m_nBarTargetHeight;
    }
    else if ( m_nBarHeight > m_nBarTargetHeight )
    {
        m_nBarHeight -= nStep;
        if ( m_nBarHeight < m_nBarTargetHeight )
            m_nBarHeight = m_nBarTargetHeight;
    }

    // the top bar, then the same quad moved to the bottom
    SScriptLetterbox::SVertex aBar[4];
    const float fWidth = (float)nBackBufferWidth;
    const float fHeight = (float)m_nBarHeight;
    SetScreenVertex(aBar[0], 0.0f, 0.0f, kBarColor);
    SetScreenVertex(aBar[1], fWidth, 0.0f, kBarColor);
    SetScreenVertex(aBar[2], fWidth, fHeight, kBarColor);
    SetScreenVertex(aBar[3], 0.0f, fHeight, kBarColor);
    BeginScreenQuads();
    g_RStateMgr.DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, aBar, sizeof(SScriptLetterbox::SVertex));
    const float fBottom = (float)(nBackBufferHeight - m_nBarHeight);
    for ( int i = 0; i < 4; ++i )
        aBar[i].y += fBottom;
    g_RStateMgr.DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, aBar, sizeof(SScriptLetterbox::SVertex));
    EndScreenQuads();
}

// --- the function table ---

namespace
{
    // RegisterScriptFunctions: the script tokens and their parse handlers (0xD86C60 .. 0xD865A8), then
    // "Process_<token>" and the execute handlers (0xD86578 .. 0xD85B70), in the order of the original.
    struct SScriptParseEntry
    {
        const wchar_t*   pszName;
        PFN_SCRIPT_PARSE pfnParse;
    };
    struct SScriptProcessEntry
    {
        const wchar_t*     pszName;
        PFN_SCRIPT_PROCESS pfnProcess;
    };
    const SScriptParseEntry kScriptParseEntries[] =
    {
        { L"S_SetWorldTime",         &CGScript::Parse_S_SetWorldTime },
        { L"S_Start",                &CGScript::Parse_S_Start },
        { L"S_End",                  &CGScript::Parse_S_End },
        { L"S_SubTitle",             &CGScript::Parse_S_SubTitle },
        { L"S_ChatPlayer",           &CGScript::Parse_S_ChatPlayer },
        { L"S_ChatNotice",           &CGScript::Parse_S_ChatNotice },
        { L"S_ObjectCreate",         &CGScript::Parse_S_ObjectCreate },
        { L"S_ObjectCreateIndex",    &CGScript::Parse_S_ObjectCreateIndex },
        { L"S_ObjectOptionSet",      &CGScript::Parse_S_ObjectOptionSet },
        { L"S_ObjectEquipSet",       &CGScript::Parse_S_ObjectEquipSet },
        { L"S_ObjectEquipSetIndex",  &CGScript::Parse_S_ObjectEquipSetIndex },
        { L"S_ObjectRelease",        &CGScript::Parse_S_ObjectRelease },
        { L"S_ObjectMoveTo",         &CGScript::Parse_S_ObjectMoveTo },
        { L"S_ObjectAniToName",      &CGScript::Parse_S_ObjectAniToName },
        { L"S_ObjectAniToNameDel",   &CGScript::Parse_S_ObjectAniToNameDel },
        { L"S_ObjectAniToIndex",     &CGScript::Parse_S_ObjectAniToIndex },
        { L"S_ObjectAniToIndexDel",  &CGScript::Parse_S_ObjectAniToIndexDel },
        { L"S_ObjectAniStopAll",     &CGScript::Parse_S_ObjectAniStopAll },
        { L"S_ObjectTurn",           &CGScript::Parse_S_ObjectTurn },
        { L"S_ObjectMotionState",    &CGScript::Parse_S_ObjectMotionState },
        { L"S_EffectCreate",         &CGScript::Parse_S_EffectCreate },
        { L"S_EffectRelease",        &CGScript::Parse_S_EffectRelease },
        { L"S_DecoEftAdd",           &CGScript::Parse_S_DecoEftAdd },
        { L"S_DecoEftClear",         &CGScript::Parse_S_DecoEftClear },
        { L"S_StaticCreate",         &CGScript::Parse_S_StaticCreate },
        { L"S_StaticCreateEx",       &CGScript::Parse_S_StaticCreateEx },
        { L"S_StaticRelease",        &CGScript::Parse_S_StaticRelease },
        { L"S_TextBoxCreate",        &CGScript::Parse_S_TextBoxCreate },
        { L"S_TextBoxCreateEx",      &CGScript::Parse_S_TextBoxCreateEx },
        { L"S_TextBoxAdd",           &CGScript::Parse_S_TextBoxAdd },
        { L"S_TextBoxRelease",       &CGScript::Parse_S_TextBoxRelease },
        { L"S_TextBoxDel",           &CGScript::Parse_S_TextBoxDel },
        { L"S_TextBoxDelAll",        &CGScript::Parse_S_TextBoxDelAll },
        { L"S_TextBoxAniCreate",     &CGScript::Parse_S_TextBoxAniCreate },
        { L"S_TextBoxAniCreateEx",   &CGScript::Parse_S_TextBoxAniCreateEx },
        { L"S_TextBoxAniRelease",    &CGScript::Parse_S_TextBoxAniRelease },
        { L"S_TextBoxAniAdd",        &CGScript::Parse_S_TextBoxAniAdd },
        { L"S_TextBoxAniDelAll",     &CGScript::Parse_S_TextBoxAniDelAll },
        { L"S_Teleport",             &CGScript::Parse_S_Teleport },
        { L"S_Lighting",             &CGScript::Parse_S_Lighting },
        { L"S_SoundPlay",            &CGScript::Parse_S_SoundPlay },
        { L"S_CameraCreate",         &CGScript::Parse_S_CameraCreate },
        { L"S_CameraRelease",        &CGScript::Parse_S_CameraRelease },
        { L"S_CameraInsert",         &CGScript::Parse_S_CameraInsert },
        { L"S_CameraStart",          &CGScript::Parse_S_CameraStart },
        { L"S_CameraTeleport",       &CGScript::Parse_S_CameraTeleport },
        { L"S_CameraShake",          &CGScript::Parse_S_CameraShake },
        { L"S_CameraSetState",       &CGScript::Parse_S_CameraSetState },
        { L"S_TextureFade",          &CGScript::Parse_S_TextureFade },
        { L"S_NonCharacterCreate",   &CGScript::Parse_S_NonCharacterCreate },
        { L"S_DecoSkillTarget",      &CGScript::Parse_S_DecoSkillTarget },
        { L"S_Ride",                 &CGScript::Parse_S_Ride },
        { L"S_SetBGM",               &CGScript::Parse_S_SetBGM },
        { L"S_ViewSightRanger",      &CGScript::Parse_S_ViewSightRanger },
    };
    const SScriptProcessEntry kScriptProcessEntries[] =
    {
        { L"Process_S_SetWorldTime",         &CGScript::Process_S_SetWorldTime },
        { L"Process_S_Start",                &CGScript::Process_S_Start },
        { L"Process_S_End",                  &CGScript::Process_S_End },
        { L"Process_S_SubTitle",             &CGScript::Process_S_SubTitle },
        { L"Process_S_ChatPlayer",           &CGScript::Process_S_ChatPlayer },
        { L"Process_S_ChatNotice",           &CGScript::Process_S_ChatNotice },
        { L"Process_S_ObjectCreate",         &CGScript::Process_S_ObjectCreate },
        { L"Process_S_ObjectOptionSet",      &CGScript::Process_S_ObjectOptionSet },
        { L"Process_S_ObjectCreateIndex",    &CGScript::Process_S_ObjectCreateIndex },
        { L"Process_S_ObjectEquipSet",       &CGScript::Process_S_ObjectEquipSet },
        { L"Process_S_ObjectEquipSetIndex",  &CGScript::Process_S_ObjectEquipSetIndex },
        { L"Process_S_ObjectRelease",        &CGScript::Process_S_ObjectRelease },
        { L"Process_S_ObjectMoveTo",         &CGScript::Process_S_ObjectMoveTo },
        { L"Process_S_ObjectAniToName",      &CGScript::Process_S_ObjectAniToName },
        { L"Process_S_ObjectAniToNameDel",   &CGScript::Process_S_ObjectAniToNameDel },
        { L"Process_S_ObjectAniToIndex",     &CGScript::Process_S_ObjectAniToIndex },
        { L"Process_S_ObjectAniToIndexDel",  &CGScript::Process_S_ObjectAniToIndexDel },
        { L"Process_S_ObjectAniStopAll",     &CGScript::Process_S_ObjectAniStopAll },
        { L"Process_S_ObjectTurn",           &CGScript::Process_S_ObjectTurn },
        { L"Process_S_ObjectMotionState",    &CGScript::Process_S_ObjectMotionState },
        { L"Process_S_EffectCreate",         &CGScript::Process_S_EffectCreate },
        { L"Process_S_EffectRelease",        &CGScript::Process_S_EffectRelease },
        { L"Process_S_DecoEftAdd",           &CGScript::Process_S_DecoEftAdd },
        { L"Process_S_DecoEftClear",         &CGScript::Process_S_DecoEftClear },
        { L"Process_S_StaticCreate",         &CGScript::Process_S_StaticCreate },
        { L"Process_S_StaticCreateEx",       &CGScript::Process_S_StaticCreateEx },
        { L"Process_S_StaticRelease",        &CGScript::Process_S_StaticRelease },
        { L"Process_S_TextBoxCreate",        &CGScript::Process_S_TextBoxCreate },
        { L"Process_S_TextBoxCreateEx",      &CGScript::Process_S_TextBoxCreateEx },
        { L"Process_S_TextBoxAdd",           &CGScript::Process_S_TextBoxAdd },
        { L"Process_S_TextBoxRelease",       &CGScript::Process_S_TextBoxRelease },
        { L"Process_S_TextBoxDel",           &CGScript::Process_S_TextBoxDel },
        { L"Process_S_TextBoxDelAll",        &CGScript::Process_S_TextBoxDelAll },
        { L"Process_S_TextBoxAniCreate",     &CGScript::Process_S_TextBoxAniCreate },
        { L"Process_S_TextBoxAniCreateEx",   &CGScript::Process_S_TextBoxAniCreateEx },
        { L"Process_S_TextBoxAniRelease",    &CGScript::Process_S_TextBoxAniRelease },
        { L"Process_S_TextBoxAniAdd",        &CGScript::Process_S_TextBoxAniAdd },
        { L"Process_S_TextBoxAniDelAll",     &CGScript::Process_S_TextBoxAniDelAll },
        { L"Process_S_Teleport",             &CGScript::Process_S_Teleport },
        { L"Process_S_Lighting",             &CGScript::Process_S_Lighting },
        { L"Process_S_SoundPlay",            &CGScript::Process_S_SoundPlay },
        { L"Process_S_CameraCreate",         &CGScript::Process_S_CameraCreate },
        { L"Process_S_CameraRelease",        &CGScript::Process_S_CameraRelease },
        { L"Process_S_CameraInsert",         &CGScript::Process_S_CameraInsert },
        { L"Process_S_CameraStart",          &CGScript::Process_S_CameraStart },
        { L"Process_S_CameraTeleport",       &CGScript::Process_S_CameraTeleport },
        { L"Process_S_CameraShake",          &CGScript::Process_S_CameraShake },
        { L"Process_S_CameraSetState",       &CGScript::Process_S_CameraSetState },
        { L"Process_S_TextureFade",          &CGScript::Process_S_TextureFade },
        { L"Process_S_NonCharacterCreate",   &CGScript::Process_S_NonCharacterCreate },
        { L"Process_S_DecoSkillTarget",      &CGScript::Process_S_DecoSkillTarget },
        { L"Process_S_DecoSkillTargetFire",  &CGScript::Process_S_DecoSkillTargetFire },
        { L"Process_S_Ride",                 &CGScript::Process_S_Ride },
        { L"Process_S_SetBGM",               &CGScript::Process_S_SetBGM },
        { L"Process_S_ViewSightRanger",      &CGScript::Process_S_ViewSightRanger },
    };
}

// 0x529580 (index RegisterScriptFunctions; called by the constructor): fill the function table once.
void CGScript::RegisterScriptFunctions()
{
    if ( !s_hashScriptFunctions.empty() )
        return;
    for ( size_t i = 0; i < sizeof(kScriptParseEntries) / sizeof(kScriptParseEntries[0]); ++i )
    {
        UScriptFunction function;
        function.pfnParse = kScriptParseEntries[i].pfnParse;
        s_hashScriptFunctions.insert(LHashMap<LWString, UScriptFunction>::Type::value_type(
            LWString(kScriptParseEntries[i].pszName), function));
    }
    for ( size_t i = 0; i < sizeof(kScriptProcessEntries) / sizeof(kScriptProcessEntries[0]); ++i )
    {
        UScriptFunction function;
        function.pfnProcess = kScriptProcessEntries[i].pfnProcess;
        s_hashScriptFunctions.insert(LHashMap<LWString, UScriptFunction>::Type::value_type(
            LWString(kScriptProcessEntries[i].pszName), function));
    }
}

// ---------------------------------------------------------------------------------------------------------
// The random crowds of the intro scripts ("|EUROP_INTRO" / "|CHINA_JANGAN", ExecuteScriptFile).
// ---------------------------------------------------------------------------------------------------------

namespace
{
    const float kRegionSize = 1920.0f;          // a field region's X / Z extent

    // The character code names of the crowd (SpawnRandomObjects builds the 60 strings on its stack each
    // call): the European and Chinese player look-alikes and the COS mounts.
    const wchar_t* const kCrowdCodeNames[] =
    {
        L"CHAR_EU_MAN_ADVENTURER",      L"CHAR_EU_MAN_ANGEL",           L"CHAR_EU_MAN_BARBARIAN",
        L"CHAR_EU_MAN_DEVIL",           L"CHAR_EU_MAN_EXORCIST",        L"CHAR_EU_MAN_GLADIATOR",
        L"CHAR_EU_MAN_KNIGHT",          L"CHAR_EU_MAN_MERCHANT",        L"CHAR_EU_MAN_NECROMENCER",
        L"CHAR_EU_MAN_NOBLE",           L"CHAR_EU_MAN_PRIEST",          L"CHAR_EU_MAN_WARRIOR",
        L"CHAR_EU_MAN_WEREWOLF",        L"CHAR_EU_WOMAN_ADVENTURER",    L"CHAR_EU_WOMAN_AMAZONESS",
        L"CHAR_EU_WOMAN_ANGEL",         L"CHAR_EU_WOMAN_CRUSADER",      L"CHAR_EU_WOMAN_DEVIL",
        L"CHAR_EU_WOMAN_GLADIATOR",     L"CHAR_EU_WOMAN_KNIGHT",        L"CHAR_EU_WOMAN_MERCHANT",
        L"CHAR_EU_WOMAN_NOBLE",         L"CHAR_EU_WOMAN_ORACLE",        L"CHAR_EU_WOMAN_SUCCUBUS",
        L"CHAR_EU_WOMAN_SUMMONER",      L"CHAR_EU_WOMAN_WITCH",         L"CHAR_CH_MAN_ADVENTURER",
        L"CHAR_CH_MAN_BOGY",            L"CHAR_CH_MAN_FIGHTER",         L"CHAR_CH_MAN_MERCHANT",
        L"CHAR_CH_MAN_MONK",            L"CHAR_CH_MAN_MONKEY",          L"CHAR_CH_MAN_NECROMANCER",
        L"CHAR_CH_MAN_NOBLEBOY",        L"CHAR_CH_MAN_PERFORMER",       L"CHAR_CH_MAN_PRIEST",
        L"CHAR_CH_MAN_SCHOLAR",         L"CHAR_CH_MAN_TATTOO",          L"CHAR_CH_MAN_WARRIOR",
        L"CHAR_CH_WOMAN_ADVENTURER",    L"CHAR_CH_WOMAN_ASSASSIN",      L"CHAR_CH_WOMAN_BOGY",
        L"CHAR_CH_WOMAN_FIGHTER",       L"CHAR_CH_WOMAN_FOX",           L"CHAR_CH_WOMAN_KANGSI",
        L"CHAR_CH_WOMAN_KISAENG",       L"CHAR_CH_WOMAN_MERCHANT",      L"CHAR_CH_WOMAN_NECROMENCERB",
        L"CHAR_CH_WOMAN_NECROMENCERW",  L"CHAR_CH_WOMAN_NOBLEGIRL",     L"CHAR_CH_WOMAN_SCHOLAR",
        L"CHAR_CH_WOMAN_WARRIOR",       L"COS_T_DONKEY",                L"COS_T_HORSE1",
        L"COS_T_HORSE2",                L"COS_T_HORSE3",                L"COS_T_CAMEL1",
        L"COS_T_CAMEL2",                L"COS_T_CAMEL3",                L"COS_T_DHORSE1",
    };
    const int kCrowdCodeNameCount = sizeof(kCrowdCodeNames) / sizeof(kCrowdCodeNames[0]);
    C_ASSERT(sizeof(kCrowdCodeNames) / sizeof(kCrowdCodeNames[0]) == 60);

    const int   kStartPointTries    = 30;       // SpawnRandomObjects: a start point
    const int   kRiderTries         = 20;       //                     a rider for a mount
    const int   kRoutePointTries    = 10;       //                     a route point in a circle
    const int   kWalkablePointTries = 50;       // PickRandomWalkablePoint
    const BYTE  kCrowdState         = 3;        // CICharactor::TryEnterState
    const BYTE  kCrowdMotionMode    = 2;        // CICharactor::SetMotionMode
    const BYTE  kMoveOnce           = 1;        // CICScriptObj::QueueMoveCommand flags

    // The weapon kinds RandomizeCharacterLook picks from (rand() % 5 / rand() % 8, in case order).
    const int kChinaWeaponKinds[]  = { 3, 2, 5, 4, 6 };
    const int kEuropeWeaponKinds[] = { 7, 8, 9, 15, 11, 12, 13, 14 };

    // A random crowd scale 0.9 .. 1.099.
    float RandomCrowdScale()
    {
        return (float)((double)(rand() % 200) / 1000.0 + 0.9f);
    }

    // IsLineWalkable: the ResolveMove result bits that stop the walk.
    const DWORD kMoveBlocked   = 0x00000001;
    const DWORD kMoveOutOfMesh = 0x10000000;

    // The circles of SpawnChinaJanganObjects (0x51DBA0; Jangan, regions 24999 .. 25001).
    const SScriptSpawnArea kChinaJanganAreas[] =
    {
        { 25000, 0, D3DXVECTOR3(1007.0f, -32.6f, 1118.0f), 200.0f },
        { 25000, 0, D3DXVECTOR3( 987.0f,  -3.9f, 1721.0f), 200.0f },
        { 24999, 0, D3DXVECTOR3( 628.0f,  -5.0f, 1888.0f), 200.0f },
        { 25001, 0, D3DXVECTOR3(1148.0f,  -4.9f, 1796.0f), 200.0f },
        { 25000, 0, D3DXVECTOR3( 498.0f,  -0.5f, 1371.0f), 100.0f },
        { 25000, 0, D3DXVECTOR3( 401.0f,  -6.0f, 1777.0f), 100.0f },
        { 24999, 0, D3DXVECTOR3(1702.0f,  -6.5f, 1830.0f), 100.0f },
        { 25000, 0, D3DXVECTOR3(1424.0f,  -0.4f, 1518.0f), 100.0f },
        { 25000, 0, D3DXVECTOR3(1606.0f,  -6.0f, 1738.0f), 100.0f },
        { 25001, 0, D3DXVECTOR3( 279.0f,  -4.6f, 1821.0f), 100.0f },
    };
    const int kChinaJanganCrowd = 1000;

    // The circles of SpawnEuropeIntroObjects (0x51DEA0; Constantinople, regions 26959 / 26960). The
    // original fills 20 entries but passes 19: the last one (0, 80, 0) is never used.
    const WORD kConstantinopleRegion1 = 26959;  // 0x694F
    const WORD kConstantinopleRegion2 = 26960;  // 0x6950
    const SScriptSpawnArea kEuropeIntroAreas[] =
    {
        { 26959, 0, D3DXVECTOR3(1693.0f, 80.0f, 1075.0f), 100.0f },
        { 26960, 0, D3DXVECTOR3( 127.0f, 80.0f, 1030.0f), 200.0f },
        { 26960, 0, D3DXVECTOR3( 317.0f, 80.0f,  857.0f), 200.0f },
        { 26959, 0, D3DXVECTOR3(1411.0f, 80.0f, 1074.0f), 200.0f },
        { 26959, 0, D3DXVECTOR3(1188.0f, 80.0f, 1174.0f), 300.0f },
        { 26959, 0, D3DXVECTOR3(1898.8f, 84.0f, 1165.8f), 100.0f },
        { 26959, 0, D3DXVECTOR3(1177.0f, 80.0f,  964.0f), 100.0f },
        { 26959, 0, D3DXVECTOR3( 996.0f, 83.7f,  855.0f), 100.0f },
        { 26959, 0, D3DXVECTOR3( 946.0f, 83.7f,  708.0f), 100.0f },
        { 26959, 0, D3DXVECTOR3(1119.0f, 80.0f,  491.0f), 100.0f },
        { 26959, 0, D3DXVECTOR3( 811.0f, 80.9f,  467.0f), 100.0f },
        { 26959, 0, D3DXVECTOR3( 237.0f, 80.1f,  532.0f), 200.0f },
        { 26959, 0, D3DXVECTOR3( 158.0f, 80.0f,  750.0f), 200.0f },
        { 26959, 0, D3DXVECTOR3( 216.0f, 79.7f,  947.0f), 200.0f },
        { 26959, 0, D3DXVECTOR3( 305.0f, 79.9f, 1254.0f), 200.0f },
        { 26959, 0, D3DXVECTOR3( 779.0f, 80.0f, 1378.0f), 200.0f },
        { 26959, 0, D3DXVECTOR3( 197.0f, 80.0f,  746.0f), 100.0f },
        { 26959, 0, D3DXVECTOR3( 414.0f, 83.7f,  688.0f),  50.0f },
        { 26959, 0, D3DXVECTOR3( 373.0f, 83.7f,  953.0f),  50.0f },
        { 26959, 0, D3DXVECTOR3(   0.0f, 80.0f,    0.0f), 200.0f },
    };
    const int kEuropeIntroAreasUsed = 19;
    const int kEuropeIntroCrowd     = 150;
}

// 0x506710
BOOL CGScript::IsLineWalkable(WORD wFromRegion, const D3DXVECTOR3* pFrom, WORD wToRegion, const D3DXVECTOR3* pTo)
{
    NavPlace from;
    from.dw00      = 0;
    from.dw04      = 0;
    from.wRegionID = wFromRegion;
    from.w0A       = 0;     // not set by the original (stack residue)
    from.x         = pFrom->x;
    from.y         = pFrom->y;
    from.z         = pFrom->z;
    NavPlace to;
    to.dw00 = 0;
    to.dw04 = 0;
    to.w0A  = 0;            // not set by the original (stack residue)
    // The client's region manager (0x0111A02C) is the shared NavMesh_new one (slots 11 and 12).
    if ( !g_pRegionManager->ResolveCell(&from, NULL) )
        return FALSE;
    to.x         = pTo->x;
    to.y         = pTo->y;
    to.z         = pTo->z;
    to.wRegionID = wToRegion;
    if ( wToRegion == wFromRegion )
    {
        if ( fabs(from.x - to.x) >= kRegionSize || fabs(from.z - to.z) >= kRegionSize )
            return FALSE;
    }
    else
    {
        // The target in the start region's coordinates (region X in the low byte, Z in the high byte).
        const float fToX = (float)((double)(LOBYTE(wToRegion) - LOBYTE(wFromRegion)) * kRegionSize + pTo->x);
        if ( fabs(from.x - fToX) >= kRegionSize )
            return FALSE;
        const float fToZ = (float)((double)(HIBYTE(wToRegion) - HIBYTE(wFromRegion)) * kRegionSize + pTo->z);
        if ( fabs(from.z - fToZ) >= kRegionSize )
            return FALSE;
    }
    const DWORD dwResult = g_pRegionManager->ResolveMove(0, 1, &from, &to, NULL, NULL);
    return (dwResult & kMoveOutOfMesh) == 0 && (dwResult & kMoveBlocked) == 0;
}

// 0x5068F0
BOOL CGScript::PickRandomWalkablePoint(WORD wRegion, const D3DXVECTOR3* pCenter, int nRadius, WORD* pwOutRegion,
                                       D3DXVECTOR3* pvOut)
{
    for ( int nTry = 0; ; )
    {
        const float fAngle    = (float)((double)(rand() % 360) * kDegreesToRadians);
        const float fDistance = (float)((double)(rand() % (10 * nRadius)) / 10.0);
        const D3DXVECTOR3 vDirection(sinf(fAngle), 0.0f, -cosf(fAngle));
        *pvOut = *pCenter + vDirection * fDistance;
        // Past the region's far edges the point moves into the next region (no step below 0).
        BYTE byRegionX = LOBYTE(wRegion);
        BYTE byRegionZ = HIBYTE(wRegion);
        for ( ; pvOut->x > kRegionSize; pvOut->x -= kRegionSize )
            ++byRegionX;
        for ( ; pvOut->z > kRegionSize; pvOut->z -= kRegionSize )
            ++byRegionZ;
        *pwOutRegion = MAKEWORD(byRegionX, byRegionZ);
        if ( IsLineWalkable(wRegion, pCenter, *pwOutRegion, pvOut) )
            return TRUE;
        if ( ++nTry >= kWalkablePointTries )
            return FALSE;
    }
}

// 0x506BF0
void CGScript::RandomizeCharacterLook(STypeID type, CICharactor* pCharactor)
{
    if ( !type.IsPlayer() )
        return;
    const BYTE  byCountry = pCharactor->GetEffectiveReferenceData()->byCountry;   // 0 China, 1 Europe
    const DWORD dwGender  = pCharactor->m_pCharRecord->dwExt1C4;
    int nArmorClass;
    switch ( rand() % 3 )
    {
    case 0:  nArmorClass = 3; break;
    case 1:  nArmorClass = 2; break;
    default: nArmorClass = 1; break;
    }
    int nLevel;
    int nWeaponKind;
    if ( byCountry == 0 )
    {
        nLevel = rand() % 88 + 1;
        nWeaponKind = kChinaWeaponKinds[rand() % 5];
    }
    else if ( byCountry == 1 )
    {
        nLevel = rand() % 14 + 1;
        // (the original's switch also has an unreachable case 8: weapon kind 10)
        nWeaponKind = kEuropeWeaponKinds[rand() % 8];
    }
    else
    {
        nLevel = (int)dwGender;
        nWeaponKind = (int)dwGender;
    }
    pCharactor->EquipGearByLevel(byCountry, (int)dwGender, nLevel, nArmorClass, nWeaponKind, 0);
}

// 0x507F30
BOOL CGScript::LoadUtf16TextFile(wchar_t** ppszText, DWORD* pnChars, const LString& strPath)
{
    HANDLE hFile = CreateFileA(strPath.c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                               FILE_ATTRIBUTE_NORMAL, NULL);
    if ( hFile == INVALID_HANDLE_VALUE )
        return FALSE;
    const DWORD dwFileSize = GetFileSize(hFile, NULL);
    if ( !dwFileSize )
    {
        CloseHandle(hFile);
        return FALSE;
    }
    // UTF-16LE: the byte-order mark, then the text; the last character becomes the terminator. A
    // one-byte file fails like an empty one (the original writes the terminator before the buffer).
    const DWORD nChars = dwFileSize >> 1;
    if ( !nChars )
    {
        CloseHandle(hFile);
        return FALSE;
    }
    wchar_t* pszText = new wchar_t[nChars];
    *ppszText = pszText;
    pszText[nChars - 1] = 0;
    DWORD dwByteOrderMark = 0;
    DWORD dwRead = 0;
    ReadFile(hFile, &dwByteOrderMark, sizeof(wchar_t), &dwRead, NULL);
    ReadFile(hFile, pszText, 2 * nChars - 2, &dwRead, NULL);
    CloseHandle(hFile);
    *pnChars = nChars;
    return TRUE;
}

// 0x518920
void CGScript::SpawnRandomObjects(int nCount, int nAreas, const SScriptSpawnArea* pAreas)
{
    LVector<int>::Type vecAreaOrder;
    for ( int nObject = 0; nObject < nCount; ++nObject )
    {
        // A random character at a walkable point of a random circle.
        const LWString strCodeName(kCrowdCodeNames[rand() % kCrowdCodeNameCount]);
        WORD wRegion = 0;
        D3DXVECTOR3 vPosition;
        BOOL bPlaced = FALSE;
        for ( int nTry = 0; nTry < kStartPointTries; ++nTry )
        {
            const SScriptSpawnArea& area = pAreas[rand() % nAreas];
            if ( PickRandomWalkablePoint(area.wRegionId, &area.vCenter, (int)area.fRadius, &wRegion, &vPosition) )
            {
                bPlaced = TRUE;
                break;
            }
        }
        if ( !bPlaced )
            continue;
        const float fAngle = (float)((double)(rand() % 360) * kDegreesToRadians);
        const float fScale = RandomCrowdScale();
        int nKey = -1;
        CICScriptObj* pObject = g_ICScriptObjManager.CreateScriptObject(&nKey);
        if ( !pObject )
            continue;
        if ( !pObject->SetupScriptCharacter(strCodeName, wRegion, &vPosition, fAngle, fScale) )
        {
            g_ICScriptObjManager.RemoveObjectByKey(nKey, 0);
            continue;
        }
        m_lstScriptObjKeys.push_back(nKey);
        if ( !pObject->m_pAnimation->m_pAnim )
            continue;

        // The object that walks: the character itself, or for a mount its rider / the mount carrying it.
        CICScriptObj* pWalker = pObject;
        STypeID type = g_GlobalDataManager.GetTIDFromObjectID(pObject->m_dwRefObjId);
        if ( type.Bionic() )
        {
            if ( type.IsTypeId_1_2_3() )
            {
                // A COS mount: a random player character beside it, which it follows or which rides it.
                CICScriptObj* pMount = pObject;
                const int nMountKey = nKey;
                pMount->TryEnterState(kCrowdState, 0);
                pMount->SetMotionMode(kCrowdMotionMode);
                int nRide = 0;
                if ( pMount->m_pCharRecord->byExt1D4 )
                    nRide = rand() % 3;
                const float fRiderScale = RandomCrowdScale();
                CICScriptObj* pRider = g_ICScriptObjManager.CreateScriptObject(&nKey);
                if ( !pRider )
                    continue;
                BOOL bRider = FALSE;
                for ( int nTry = 0; nTry < kRiderTries; ++nTry )
                {
                    const LWString strRiderName(kCrowdCodeNames[rand() % kCrowdCodeNameCount]);
                    CCharacterData* pData = g_GlobalDataManager.FindCharacterDataByCodeName(strRiderName);
                    if ( !pData )
                        continue;
                    type = g_GlobalDataManager.GetTIDFromObjectID(pData->GetRecord()->dwID);
                    if ( type.IsPlayer()
                         && pRider->SetupScriptCharacter(strRiderName, wRegion, &vPosition, fAngle, fRiderScale)
                         && pRider->m_pAnimation->m_pAnim )
                    {
                        bRider = TRUE;
                        break;
                    }
                }
                m_lstScriptObjKeys.push_back(nKey);
                pWalker = pRider;
                if ( bRider )
                {
                    RandomizeCharacterLook(type, pRider);
                    pMount->SetFollowTarget(nKey);
                    if ( nRide )
                    {
                        pRider->AttachToScriptObject(nMountKey);
                        pWalker = pMount;
                    }
                }
            }
            else if ( type.IsPlayer() )
            {
                RandomizeCharacterLook(type, pObject);
            }
        }
        pWalker->TryEnterState(kCrowdState, 0);
        pWalker->SetMotionMode(kCrowdMotionMode);

        // A route through every circle in random order: a walkable point of each circle reachable in a
        // straight line from the previous one, 1 .. 5 s after the previous walk.
        vecAreaOrder.clear();
        for ( int i = 0; i < nAreas; ++i )
            vecAreaOrder.push_back(i);
        for ( int nStep = 0; nStep < nAreas; ++nStep )
        {
            const size_t nPick = rand() % vecAreaOrder.size();
            const SScriptSpawnArea& area = pAreas[vecAreaOrder[nPick]];
            vecAreaOrder.erase(vecAreaOrder.begin() + nPick);
            if ( !IsLineWalkable(wRegion, &vPosition, area.wRegionId, &area.vCenter) )
                continue;
            for ( int nTry = 0; nTry < kRoutePointTries; ++nTry )
            {
                WORD wNextRegion = 0;
                D3DXVECTOR3 vNext;
                if ( !PickRandomWalkablePoint(area.wRegionId, &area.vCenter, (int)area.fRadius, &wNextRegion,
                                              &vNext) )
                    break;
                if ( IsLineWalkable(wRegion, &vPosition, wNextRegion, &vNext) )
                {
                    wRegion = wNextRegion;
                    vPosition = vNext;
                    pWalker->QueueMoveCommand(kMoveOnce, wRegion, &vPosition, rand() % 4000 + 1000);
                    break;
                }
            }
        }
    }
}

// 0x519900: the compiler kept a second, byte-identical body of SpawnRandomObjects.
void CGScript::SpawnRandomObjects2(int nCount, int nAreas, const SScriptSpawnArea* pAreas)
{
    SpawnRandomObjects(nCount, nAreas, pAreas);
}

// 0x51DBA0
int CGScript::SpawnChinaJanganObjects()
{
    SpawnRandomObjects2(kChinaJanganCrowd, sizeof(kChinaJanganAreas) / sizeof(kChinaJanganAreas[0]),
                        kChinaJanganAreas);
    return 1;
}

// 0x51DEA0
int CGScript::SpawnEuropeIntroObjects()
{
    g_pGWorld->LoadRegionWithNeighbours(kConstantinopleRegion1, true);
    g_pGWorld->LoadRegionWithNeighbours(kConstantinopleRegion2, true);
    SpawnRandomObjects(kEuropeIntroCrowd, kEuropeIntroAreasUsed, kEuropeIntroAreas);
    return 1;
}

// 0x513680
void CGScript::ShowPartyMembers(BOOL bShow)
{
    SPartyInfo* pParty = g_charDependentData.GetParty();
    if ( !pParty->listMembers.size() )
        return;
    for ( LList<SPartyMember>::Type::iterator it = pParty->listMembers.begin(); it != pParty->listMembers.end(); ++it )
    {
        const SPartyMember member = *it;   // the original walks a copy of each member
        CIGIDObject* pObject = CIGIDObject::GetGidObjectByName(member.strName);
        if ( !pObject )
            continue;
        if ( bShow == TRUE )
            pObject->m_dwRenderFlags &= ~CIObject::RENDER_HIDDEN;
        else
            pObject->m_dwRenderFlags |= CIObject::RENDER_HIDDEN;
    }
}

// 0x515FC0
void CGScript::DestroyAllScripts()
{
    for ( LSet<CGScript*>::Type::iterator it = s_setInstances.begin(); it != s_setInstances.end(); ++it )
        CGWnd::ScheduleWindowDelete(*it);
    s_setInstances.clear();
}

// 0x503E40
int CGScript::OnKeyUp(int /*nChar*/, int /*nRepeat*/, int /*nFlags*/)
{
    return 1;
}

// 0x516080
void CGScript::DestroyAllScriptsNow()
{
    for ( LSet<CGScript*>::Type::iterator it = s_setInstances.begin(); it != s_setInstances.end(); ++it )
        CGWnd::DestroyWnd(*it);
    s_setInstances.clear();
}

// 0x516140
void CGScript::DestroyScript(CGScript* pScript)
{
    LSet<CGScript*>::Type::iterator it = s_setInstances.find(pScript);
    if ( it != s_setInstances.end() )
    {
        s_setInstances.erase(it);
        CGWnd::DestroyWnd(pScript);
    }
}

// 0x518190
LWString CGScript::GetScriptFunctionName(PFN_SCRIPT_PROCESS pfnProcess)
{
    if ( s_hashScriptFunctions.size() == 0 )
        return LWString(L"g_GScriptFunction.size() == 0");
    for ( LHashMap<LWString, UScriptFunction>::Type::iterator it = s_hashScriptFunctions.begin();
          it != s_hashScriptFunctions.end(); ++it )
    {
        if ( it->second.pfnProcess == pfnProcess )
            return it->first;
    }
    // Not in the original (fix): the original built the result from a NULL string here (an access violation); an
    // unknown handler gives an empty name.
    return LWString();
}

// 0x518250
LWString CGScript::FormatScriptCommand(CScriptCommandBase* pCommand)
{
    wchar_t szTime[16] = { 0 };
    LWString strText(L"Time : ");
    _itow_s((int)pCommand->m_dwTimeMs, szTime, 16, 10);
    strText.append(szTime);
    strText.append(L", FunName: ");
    strText.append(GetScriptFunctionName(pCommand->m_pfnProcess));
    return strText;
}
