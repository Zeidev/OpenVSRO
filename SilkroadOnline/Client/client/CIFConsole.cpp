#include "NavMesh_new/RegionManagerBody.h"      // g_pRegionManager (winsock2.h before windows.h)
#include "CIFConsole.h"
#include "ConsoleHexString.h"                  // ParseHexString / ParsePrefixedWideHexString (0x53B9B0 / 0x53B830)
#include "gfx/gfxmainframe/RegistryString.h"   // WriteRegistryDword (0xBB78C0)
#include "CIFListCtrl.h"
#include "CIFEdit.h"
#include "CIFStatic.h"
#include "CIFTextBox.h"                         // g_pScriptLogTextBox (CGScript.cpp)
#include "CIFTreeCtrl.h"
#include "CIFEventGate.h"
#include "CIFConsoleObj.h"
#include "CIFCameraDataWnd.h"
#include "CIFCameraDataMainWnd.h"
#include "CIFVerticalScroll.h"
#include "CIFPopupListCtrl.h"
#include "CICUser.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CGFXMainFrame.h"                      // g_pMainFrame (program directory, fonts, process)
#include "CGame.h"                              // g_Game, BeginNetRequest / SendNetMessage
#include "CNGFontCharManager.h"                 // SNGFont
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CICScriptObj.h"
#include "ICScriptObjManager.h"                 // g_ICScriptObjManager
#include "CGScript.h"
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CRStateMgr.h"                         // g_RStateMgr
#include "MsgStreamBuffer.h"
#include "SChatMessage.h"
#include "StringConvert.h"                      // WideToLString / MultiToLWString / ...
#include "ScriptText.h"                         // LoadNamedFileSection, StripComments (0x4EFDF0)
#include "TypeID.h"
#include "Data/CItemData.h"                     // SItemRecord
#include "Data/CCharacterData.h"                // CCharacterData::GetRecord
#include "SGWndRuntimeClass.h"
#include "BSLib/BSDebug.h"                      // BSDebugOutput / BSAssertDialog
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "gfx/gfxmainframe/FrameTime.h"         // g_fElapsedTime
#include "gfx/gfxmainframe/StringLineReaderW.h" // CStringLineReaderW
#include "BSLib/Util/StringCheck.h"           // CStringLineReader / STRING_SEPARATORS
#include "gfx/gfxmainframe/StringSeparatorsW.h" // STRING_SEPARATORS_W
#include "Landscape/MapEngine/SWorld.h"         // g_World
#include "CGWorld.h"                            // g_pGWorld
#include "CIFGhaCha.h"
#include "CIF_NPCWindow.h"
#include "CIFSlotWithHelp.h"
#include "CSOItem.h"
#include "CIFChatViewer.h"
#include "CIFMainPopup.h"
#include "CIFEquipment.h"
#include "CCObjCharacter.h"
#include "CCameraScenario.h"
#include "CCamerWorkingObject.h"
#include "CEntityManager.h"                     // g_pEntityManager
#include "CGEffSoundBody.h"                     // g_pSoundBody
#include "CControler.h"                         // g_pControler, g_nScreenShotJpegQuality
#include "CNInterfaceResource.h"                // g_NInterfaceResource
#include "CNIFWnd.h"
#include "GlobalEffectManager.h"                // g_GlobalEffectManager
#include "SCharLodData.h"
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "CProcess.h"
#include "EventActionScript.h"                  // LoadEventActionScript (0x4F3310)
#include <algorithm>                            // std::transform
#include <time.h>
#include <strsafe.h>                            // StringCchPrintfA (last: it deprecates the unsafe CRT names)
#include <stdio.h>
#include <stdarg.h>                             // va_list (ConsolePrintf)
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE78A8 (registered at 0xD65950): "CIFConsole", sizeof 0x5A4, base CIFWnd.
SGWndRuntimeClass g_CIFConsoleRuntimeClass("CIFConsole", CIFConsole::CreateObject, CIFConsole::DestroyObject,
                                           &g_CIFWndRuntimeClass, sizeof(CIFConsole), 0);

// 0xD877BC: the CIFConsole message map (base CIFWnd's 0xD9E6CC, entries 0xEAF790: OnKeyDown,
// OnSpecialKeyDown, OnCompletionRowSelected), walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFConsole, CIFWnd)
    MSGMAP_ENTRY(0x102, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CIFConsole::OnKeyDown)          // 0x5585D0
    MSGMAP_ENTRY(0x101, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CIFConsole::OnSpecialKeyDown)   // 0x556CA0
    MSGMAP_ENTRY(0x2, 0x806D, 1, 1, MSGSIG_V_MESSAGE_HWND, CIFConsole::OnCompletionRowSelected)   // 0x551250
END_MSGMAP()

// --- console globals (IFConsole.cpp) ---
// 0x00EE7860: the script characters of "Script_Object_Create" / "Add_TempPos": name -> the key of the
// CICScriptObj in g_ICScriptObjManager. Its objects are removed (and the map emptied) when a console
// is destroyed.
LHashMap<LWString, int>::Type g_mapConsoleScriptObjects;
// 0x00EE78C8: the window "Script_Release" deletes (no writer in the console).
CGWnd*   g_pConsoleScriptReleaseWnd = NULL;
// 0x00EE78CC: the CIFConsoleObj region drawer of "Reg_Draw" (NULL while off).
CIEntity* g_pConsoleRegionDrawer = NULL;
// 0x00EE78D0: the CGScript window the last "Script" command ran.
CGWnd*   g_pConsoleScriptWnd = NULL;

// --- unported callees and globals ---
extern CIFTextBox* g_pScriptLogTextBox;               // 0x00EE785C  (CGScript.cpp)

#include "GhostUserSpawn.h"                     // SpawnGhostUsers (0x8AD030)
#include "CIFTargetWindow.h"                   // the target window (16)
#include "CPSMission.h"                        // the game screen process (its local clock)
// The forced object LOD of "PLOD" (level 0 = off, distance).
extern int  g_nForcedLodLevel;      // 0x01114D54
extern int  g_nForcedLodDistance;   // 0x01114D58
extern BYTE g_bShowCharacterLabels; // 0x00EC4B58  titles and names are drawn (CICharactor.cpp)

namespace
{
    // The console's text colours.
    const DWORD COLOR_OUTPUT_DEFAULT = 0xFFC8C8C8;  // the empty rows of OnCreate, "Window"
    const DWORD COLOR_OUTPUT_ECHO    = 0xFFDBC99B;  // macros, waypoints, the "IDWrite" name
    const DWORD COLOR_INPUT_TEXT     = 0xFFFF80FF;  // the prompt and the edit box
    const DWORD COLOR_COMMAND_FILE   = 0xFF9AFFD0;  // "[CF:n] - line", "[CF Kill]"
    const DWORD COLOR_GM_RESULT      = 0xFFFFFF00;  // "IsAttack"

    // Request 0x7010: a GM command (WORD command, then its arguments); answer 0xB010.
    const WORD OPCODE_GM_COMMAND = 0x7010;
    // Request 0x7025: a chat line ('~' lines of the console are GM chat, type 7).
    const WORD OPCODE_CHAT = 0x7025;
    // Request 0x7118: one gacha coin of the open gacha window (GachaStart).
    const WORD OPCODE_GACHA_PLAY = 0x7118;

    // The GM command numbers the console sends (the first WORD of request 0x7010).
    enum
    {
        GM_FIND_USER        = 1,
        GM_GO_TOWN          = 2,
        GM_TO_TOWN          = 3,
        GM_WORLD_STATUS     = 4,
        GM_STAT             = 5,
        GM_LOAD_MONSTER     = 6,
        GM_MAKE_ITEM        = 7,
        GM_MOVE_TO_USER     = 8,
        GM_SET_TIME         = 10,
        GM_ZOE              = 12,
        GM_BAN              = 13,
        GM_INVISIBLE        = 14,
        GM_INVINCIBLE       = 15,
        GM_WARP             = 16,
        GM_RECALL_USER      = 17,
        GM_RECALL_GUILD     = 18,
        GM_INSTANCE         = 19,
        GM_MOB_KILL         = 20,
        GM_LIE_NAME         = 25,
        GM_REAL_NAME        = 26,
        GM_INIT_QUEST       = 27,
        GM_RESET_QUEST      = 28,
        GM_COMPLETE_QUEST   = 29,
        GM_REMOVE_QUEST     = 30,
        GM_MOVE_TO_NPC      = 31,
        GM_SIEGE_STRUCTURE  = 32,
        GM_SIEGE_STATE      = 33,
        GM_MAKE_RENT_ITEM   = 38,
        GM_SPAWN_UNIQUE_LOC = 42,
        GM_SPAWN_UNIQUE_ALL = 43,
        GM_BATTLE_ARENA     = 50,
        GM_TRIGGER_ACTION   = 55
    };

    // The text of argument nIndex (the words are std::wstring-like; the original checks the index).
    inline const wchar_t* Arg(LVector<LWString>::Type& vecArgs, int nIndex)
    {
        return vecArgs[nIndex].c_str();
    }

    // Request 0x7010 with only the command number (GoTown, WorldStatus, Invisible, ...).
    void SendGmCommand(WORD wCommand)
    {
        if ( !BeginNetRequest(OPCODE_GM_COMMAND, FALSE) )
            return;
        CMsgStreamBuffer msg(OPCODE_GM_COMMAND);
        msg.BeginWrite();
        msg << wCommand;
        msg.BeginRead();
        SendNetMessage(&msg);
    }

    // Request 0x7010 with the command number and a character name (FindUser, ToTown, Ban, ...): the
    // name is sent narrow with a 16-bit length.
    void SendGmCommandWithName(WORD wCommand, const LWString& strName)
    {
        if ( !BeginNetRequest(OPCODE_GM_COMMAND, FALSE) )
            return;
        CMsgStreamBuffer msg(OPCODE_GM_COMMAND);
        msg.BeginWrite();
        const LString strNarrow = WideToLString(strName);
        msg << wCommand;
        msg.WriteString(strNarrow.c_str());
        msg.BeginRead();
        SendNetMessage(&msg);
    }

    // The two-word commands that send the command number and the name in vecArgs[1].
    int GmCommandWithNameArg(WORD wCommand, LVector<LWString>::Type& vecArgs)
    {
        if ( vecArgs.size() != 2 || vecArgs[1].empty() )
            return 0;
        SendGmCommandWithName(wCommand, vecArgs[1]);
        return 1;
    }

    // The one-word commands that send only the command number.
    int GmCommandNoArg(WORD wCommand, LVector<LWString>::Type& vecArgs)
    {
        if ( vecArgs.size() != 1 )
            return 0;
        SendGmCommand(wCommand);
        return 1;
    }

    // CGInterface panels the console reads.
    const int CONTROL_GHACHA  = 140;    // CIFGhaCha
    const int WND_TARGET_INFO = 16;     // the target window (its +0x370: the selected object's GID)

    // SWorld::SetOption numbers of the weather (kind 1 clear, 2 rain, 3 snow; amount 0..255).
    const UINT WORLD_OPTION_WEATHER_KIND   = 3;
    const UINT WORLD_OPTION_WEATHER_AMOUNT = 4;
    const int  WEATHER_CLEAR = 1;
    const int  WEATHER_RAIN  = 2;
    const int  WEATHER_SNOW  = 3;


    // A monster's object record: bionic, TypeID1 1, TypeID2 2, TypeID3 1.
    bool IsMonsterType(WORD wTypeBits)
    {
        const STypeID type(wTypeBits);
        return type.Bionic() && type.GetTID1() == 1 && type.GetTID2() == 2 && type.GetTID3() == 1;
    }

    // The settings path <program directory>\Setting\<pszFile> into szPath.
    void BuildSettingPath(char* szPath, size_t nSize, const char* pszFile)
    {
        sprintf_s(szPath, nSize, "%s\\Setting\\%s", g_pMainFrame->m_szProgramDir, pszFile);
    }
}

// 0x558410: the containers empty, no child windows, hidden.
CIFConsole::CIFConsole()   // : CIFWnd() (0x654520)
    : m_pOutputList(NULL),
      m_pInputEdit(NULL),
      m_pPrompt(NULL),
      m_pWidgetTree(NULL),
      m_nHistoryCursor(0),
      m_nSlideState(SLIDE_HIDDEN),
      m_pDebugVertices(NULL),
      m_bDebugGrid(0)
{
    // m_rcInput, m_bFocusPending and m_nDebugTriangles are set before use (OnCreate, SetVisible,
    // BuildTerrainDebugTriangles).
}

// 0x556900 (scalar deleting 0x5585B0, CTextBoard thunk 0x556C80): the debug grid freed, every script
// character of the console removed; the members, then ~CIFWnd (0x653720).
CIFConsole::~CIFConsole()
{
    if ( m_pDebugVertices )
        delete[] m_pDebugVertices;
    if ( !g_mapConsoleScriptObjects.empty() )
    {
        for ( LHashMap<LWString, int>::Type::iterator it = g_mapConsoleScriptObjects.begin();
              it != g_mapConsoleScriptObjects.end(); ++it )
        {
            g_ICScriptObjManager.RemoveObjectByKey(it->second, 0);
        }
        g_mapConsoleScriptObjects.clear();
    }
    // m_dequeTimedCommands only releases its blocks; queued SConsoleTimedCommand objects leak
    // (exact: the original tidies the deque the same way).
}

// 0x559CD0
CIFConsole* CIFConsole::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFConsole));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFConsole();
}

// 0x5379B0
void CIFConsole::DestroyObject(CIFConsole* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFConsole();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x556C70)
void* CIFConsole::GetClassMetadataAddress()
{
    return &g_CIFConsoleRuntimeClass;
}

// slot 1 (0x556C90): the dword at record+0x0C (0xEE78B4).
INT_PTR CIFConsole::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFConsoleRuntimeClass.pParent;
}

// slot 3 (0x537BB0)
void* CIFConsole::GetSharedDispatchMetadata()
{
    return &g_CIFConsoleMessageMap;
}

// slot 10 (0x559D40)
char CIFConsole::OnCreate(int nParam)
{
    m_dwBackColor = 0x40000000;   // inlined setter 0x652DF0
    GetRect(&m_rcInput);
    m_rcInput.top += 2;
    m_rcInput.bottom -= 18;
    m_rcInput.left = 5;

    // The output list over the whole console but the input row: 7 rows shown, 100 kept.
    m_pOutputList = static_cast<CIFListCtrl*>(
        CGWnd::CreateWnd(this, &g_CIFListCtrlRuntimeClass, &m_rcInput, CONTROL_OUTPUT, 0));
    m_pOutputList->SetLayoutValue2(0);
    m_pOutputList->SetLayoutValue1(0);
    m_pOutputList->m_nMaxVisibleRows = 7;
    const SNGFont* pFont = reinterpret_cast<const SNGFont*>(g_pMainFrame->GetFontHandle(0));
    m_pOutputList->SetRowHeight(pFont->pointSize + 4);
    m_pOutputList->m_nMaxItems = 100;
    m_rcInput.bottom += 18;
    for ( int i = 0; i < 10; ++i )
        m_pOutputList->AddItem(m_pOutputList->GetContentExtent(), LWString(L""), 0, COLOR_OUTPUT_DEFAULT);

    // The input row: the "C:>" prompt, the edit box (SetVisible) right of it.
    m_rcInput.top = m_rcInput.bottom - 16;
    m_rcInput.bottom = 16;
    m_pPrompt = static_cast<CIFStatic*>(CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &m_rcInput, 0, 0));
    m_pPrompt->FontTexture().SetAllColorSlots(COLOR_INPUT_TEXT);
    m_pPrompt->SetLayoutValue1(0);
    m_pPrompt->SetText(L"C:>");
    m_rcInput.left += m_pPrompt->FontTexture().m_nTextWidth + 2;

    // The F5..F12 macros, one line each (the line break cut off).
    char szPath[512];
    BuildSettingPath(szPath, sizeof(szPath), "srch.txt");
    FILE* pFile = NULL;
    fopen_s(&pFile, szPath, "rt+");
    if ( pFile )
    {
        for ( int i = 0; i < MACRO_COUNT; ++i )
        {
            char szLine[256];
            memset(szLine, 0, sizeof(szLine));
            // fgets gets the size of the line buffer (the original gives 512 for its 256 bytes).
            fgets(szLine, sizeof(szLine), pFile);
            MultiToWide(szLine, &m_astrMacros[i]);
        }
        fclose(pFile);
        for ( int i = 0; i < MACRO_COUNT; ++i )
            m_astrMacros[i] = m_astrMacros[i].substr(0, m_astrMacros[i].size() - 1);
    }

    LoadWaypoints();
    RegisterCommands();
    return 1;
}

// slot 12 (0x539A10)
void CIFConsole::UpdateChildrenAndOrder()
{
    if ( m_bFocusPending )
    {
        m_bFocusPending = 0;
        FocusInputEdit();
    }
    RECT rc;
    GetRect(&rc);   // {x, y, cx, cy}
    int nStep = (int)(g_fElapsedTime * 400.0);
    if ( m_nSlideState == SLIDE_OPENING )
    {
        // Down until the top reaches the screen top.
        if ( -rc.top <= nStep )
        {
            m_nSlideState = SLIDE_OPEN;
            nStep = -rc.top;
        }
        TranslateSubtree(0, nStep);
    }
    else if ( m_nSlideState == SLIDE_CLOSING )
    {
        // Up until the bottom leaves the screen, then hidden.
        if ( rc.top + rc.bottom <= nStep )
        {
            SetVisible(0);
            m_nSlideState = SLIDE_HIDDEN;
            nStep = rc.top + rc.bottom;
        }
        TranslateSubtree(0, -nStep);
    }
}

// slot 13 (0x555260): a translucent black-to-clear quad over the window (pre-transformed vertices, no
// texture), then the debug grid; the stage-0 colour states are put back to texture modulation.
int CIFConsole::DispatchEnabledPhases()
{
    // D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1 (28-byte vertices; the texture coordinates are
    // left unset by the original).
    struct SPanelVertex
    {
        float x, y, z, rhw;
        DWORD dwColor;
        float u, v;
    };
    RECT rc;
    GetRect(&rc);   // {x, y, cx, cy}
    const float fRight  = (float)(rc.left + (int)(m_fExtentMulX * (float)rc.right));
    const float fBottom = (float)(rc.top + (int)(m_fExtentMulY * (float)rc.bottom));
    const DWORD dwShade = 0xC8000000;
    SPanelVertex aQuad[4] =
    {
        { (float)rc.left, (float)rc.top, 1.0f, 0.1f, dwShade, 0.0f, 0.0f },
        { fRight,         (float)rc.top, 1.0f, 0.1f, 0,       0.0f, 0.0f },
        { fRight,         fBottom,       1.0f, 0.1f, 0,       0.0f, 0.0f },
        { (float)rc.left, fBottom,       1.0f, 0.1f, dwShade, 0.0f, 0.0f }
    };
    g_RStateMgr.SetFVF(D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1);
    g_RStateMgr.SetTexture(0, NULL);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
    int nResult = g_RStateMgr.DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, aQuad, sizeof(SPanelVertex));
    if ( m_bDebugGrid )
        RenderDebugTriangles();
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    return nResult;
}

// 0x5527C0
void CIFConsole::RenderDebugTriangles()
{
    g_RStateMgr.SetFVF(D3DFVF_XYZ | D3DFVF_DIFFUSE);
    g_RStateMgr.SetTexture(0, NULL);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
    g_RStateMgr.SetRenderState(D3DRS_FILLMODE, D3DFILL_WIREFRAME);
    g_RStateMgr.DrawPrimitiveUP(D3DPT_TRIANGLELIST, m_nDebugTriangles, m_pDebugVertices,
                                sizeof(SConsoleDebugVertex));
    g_RStateMgr.SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);
}

// slot 23 (0x5416C0)
int CIFConsole::SetVisible(unsigned char bVisible)
{
    if ( IsVisible() == bVisible )
        return 0;
    int nResult = CIFWnd::SetVisible(bVisible);
    if ( bVisible )
    {
        if ( !m_pInputEdit )
        {
            m_pInputEdit = static_cast<CIFEdit*>(
                CGWnd::CreateWnd(this, &g_CIFEditRuntimeClass, &m_rcInput, CONTROL_INPUT, 0));
            m_pInputEdit->AddEditStyle(0x1302);
            m_pInputEdit->FontTexture().SetAllColorSlots(COLOR_INPUT_TEXT);
            nResult = m_pInputEdit->SetText(m_strSavedInput.c_str());
            m_bFocusPending = 1;
        }
    }
    else
    {
        if ( m_pInputEdit )
        {
            m_strSavedInput = m_pInputEdit->GetText();
            nResult = CGWnd::ScheduleWindowDelete(m_pInputEdit);
        }
        m_pInputEdit = NULL;
    }
    return nResult;
}

// slot 5 (0x5587B0)
void CIFConsole::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId == TIMER_SPAWN_UNIQUE )
    {
        KillTimer(TIMER_SPAWN_UNIQUE);
        return;
    }
    if ( dwTimerId != TIMER_COMMAND_FILE )
        return;
    if ( m_dequeTimedCommands.empty() )
    {
        KillTimer(TIMER_COMMAND_FILE);
        g_pCGInterface->ShowSystemMessageColorFormat(255, COLOR_COMMAND_FILE, 1, L"[CF Kill]");
        return;
    }
    g_pCGInterface->ShowSystemMessageColorFormat(255, COLOR_COMMAND_FILE, 1, L"[CF:%d] - %s",
                                                 (int)m_dequeTimedCommands.size(),
                                                 m_dequeTimedCommands.front()->strLine.c_str());
    SConsoleTimedCommand* pCommand = m_dequeTimedCommands.front();
    m_dequeTimedCommands.pop_front();
    ExecuteInputLine(pCommand->strLine.c_str());
    if ( !m_dequeTimedCommands.empty() && pCommand->dwDelayMs != m_dequeTimedCommands.front()->dwDelayMs )
    {
        KillTimer(TIMER_COMMAND_FILE);
        AddTimer(TIMER_COMMAND_FILE, m_dequeTimedCommands.front()->dwDelayMs);
    }
    delete pCommand;   // the original tidies the string and frees the block
}

// 0x537C60
void CIFConsole::ToggleConsole(int bRequireShift)
{
    const unsigned char bVisible = IsVisible();
    if ( !IsDevModeEnabled() )
        return;
    if ( bRequireShift && !(GetKeyState(VK_SHIFT) & 0x8000) )
        return;
    switch ( m_nSlideState )
    {
    case SLIDE_HIDDEN:
        if ( !bVisible )
            SetVisible(1);
        m_nSlideState = SLIDE_OPENING;
        break;
    case SLIDE_OPENING:
    case SLIDE_OPEN:
        m_nSlideState = SLIDE_CLOSING;
        break;
    case SLIDE_CLOSING:
        m_nSlideState = SLIDE_OPENING;
        break;
    }
}

// 0x537CE0
int CIFConsole::FocusInputEdit()
{
    if ( !IsVisible() )
        return 0;
    m_pInputEdit->SetFocusWindow();
    return 1;
}

// 0x53D920
void CIFConsole::SaveMacros()
{
    if ( !IsDevModeEnabled() )
        return;
    char szPath[512];
    BuildSettingPath(szPath, sizeof(szPath), "srch.txt");
    FILE* pFile = NULL;
    fopen_s(&pFile, szPath, "wt+");
    if ( !pFile )
        return;
    for ( int i = 0; i < MACRO_COUNT; ++i )
    {
        if ( m_astrMacros[i].size() )
        {
            fputs(WideToLString(m_astrMacros[i].c_str()).c_str(), pFile);
            fprintf(pFile, "\n");
        }
        else
        {
            fputs("empty", pFile);
            fprintf(pFile, "\n");
        }
    }
    fclose(pFile);
}

// 0x5417B0
void CIFConsole::HandleFunctionKeyMacro(int nKey)
{
    if ( !m_pInputEdit || !IsDevModeEnabled() )
        return;
    LWString& strMacro = m_astrMacros[nKey - MACRO_FIRST_KEY];
    if ( GetKeyState(VK_CONTROL) < 0 )
    {
        strMacro = m_pInputEdit->GetText();
        wchar_t szEcho[255];
        swprintf_s(szEcho, 255, L"F%d : %s", nKey, strMacro.c_str());
        m_pOutputList->AddItem(m_pOutputList->GetContentExtent(), LWString(szEcho), 0, COLOR_OUTPUT_ECHO);
        SaveMacros();
    }
    else
    {
        m_pInputEdit->SetText(strMacro.c_str());
    }
}

// 0x557930
int CIFConsole::SplitCommandLine(const wchar_t* pszLine, LVector<LWString>::Type* pvecArgs)
{
    pvecArgs->clear();
    LWString strRest(pszLine);
    int nWords = 0;
    for ( ;; )
    {
        const LWString::size_type nBlank = strRest.find(L" ", 0, 1);
        if ( nBlank == LWString::npos )
        {
            pvecArgs->push_back(strRest);
            break;
        }
        pvecArgs->push_back(strRest.substr(0, nBlank));
        ++nWords;
        strRest = strRest.substr(nBlank + 1);
        if ( nWords >= 100 )
            break;   // the rest of the line is dropped
    }
    return (int)pvecArgs->size();
}

// 0x557AF0
int CIFConsole::ExecuteInputLine(const wchar_t* pszLine)
{
    if ( wcslen(pszLine) <= 1 )
        return 0;
    BSDebugOutput("Cheat - %s", pszLine);
    LVector<LWString>::Type vecArgs;
    SplitCommandLine(pszLine, &vecArgs);
    if ( *pszLine == L'~' )
    {
        // A GM chat line (type 7) of the rest.
        SChatMessage message;
        message.byChatType = 7;
        message.strMessage = pszLine + 1;
        g_pCGInterface->QueueChatMessage(&message);
        if ( BeginNetRequest(OPCODE_CHAT, FALSE) )
        {
            CMsgStreamBuffer msg(OPCODE_CHAT);
            msg.BeginWrite();
            msg << message.byChatType;
            msg << message.bySequence;
            LString strNarrow;
            WideToMulti(message.strMessage.c_str(), &strNarrow);
            msg.WriteString(strNarrow.c_str());
            msg.BeginRead();
            SendNetMessage(&msg);
        }
        m_pInputEdit->SetText(L"~");
        return 1;
    }
    if ( *pszLine != L'/' )
        return 0;
    ExecuteRegisteredCommand(vecArgs);
    return 1;
}

// 0x552960
void CIFConsole::ExecuteRegisteredCommand(LVector<LWString>::Type& vecArgs)
{
    const LWString strName = vecArgs[0].substr(1, vecArgs[0].size() - 1);
    LWString strKey;
    MakeLowerCase(&strKey, strName.c_str());
    LHashMap<LWString, PFN_COMMAND>::Type::iterator it = m_mapCommands.find(strKey);
    if ( it == m_mapCommands.end() )
    {
        if ( g_pCGInterface )
            g_pCGInterface->ShowSystemMessageByType(0, L"Cheat Key Failure !!!");
        return;
    }
    const int nResult = (this->*(it->second))(vecArgs);
    if ( g_pCGInterface )
        g_pCGInterface->ShowSystemMessageByType(0, nResult ? L"Cheat Key Success !!!" : L"Cheat Key Failure !!!");
}

// 0x555DB0
void CIFConsole::RegisterCommand(LWString strName, PFN_COMMAND pfnHandler)
{
    LWString strKey;
    MakeLowerCase(&strKey, strName.c_str());
    if ( m_mapCommands.find(strKey) == m_mapCommands.end() )
    {
        m_mapCommands.insert(LHashMap<LWString, PFN_COMMAND>::Type::value_type(strKey, pfnHandler));
    }
    else if ( !BSAssertDialog(2624, "D:\\vss-od\\Silkroad\\Client\\client\\IFConsole.cpp", "0") )
    {
        __debugbreak();
    }
}

// 0x558910
void CIFConsole::RegisterCommands()
{
    RegisterCommand(L"Hwanmode",              &CIFConsole::CmdHwanMode);
    RegisterCommand(L"VERIFY",                &CIFConsole::CmdVerify);
    RegisterCommand(L"NULL",                  &CIFConsole::CmdNullWrite);
    RegisterCommand(L"SF",                    &CIFConsole::ExecuteFileLineCommand);
    RegisterCommand(L"CF",                    &CIFConsole::QueueTimedFileCommands);
    RegisterCommand(L"CF_Clear",              &CIFConsole::ClearQueuedCommands);
    RegisterCommand(L"SendMsg",               &CIFConsole::CmdSendMsg);
    RegisterCommand(L"ScreenShotFull",        &CIFConsole::CmdScreenShotFull);
    RegisterCommand(L"GetCurPos",             &CIFConsole::CmdGetCurPos);
    RegisterCommand(L"GetCurPos_Cam",         &CIFConsole::CmdGetCurPosCam);
    RegisterCommand(L"MsgShow",               &CIFConsole::CmdMsgShow);
    RegisterCommand(L"PLOD",                  &CIFConsole::CmdPlod);
    RegisterCommand(L"ShowCLOD",              &CIFConsole::CmdShowCLod);
    RegisterCommand(L"ShowFunCLod",           &CIFConsole::CmdShowFunCLod);
    RegisterCommand(L"Add_TempPos",           &CIFConsole::CmdAddTempPos);
    RegisterCommand(L"IsAttack",              &CIFConsole::CmdIsAttack);
    RegisterCommand(L"MSG",                   &CIFConsole::CmdMsg);
    RegisterCommand(L"SendNet",               &CIFConsole::CmdSendNet);
    RegisterCommand(L"TreeCtrl",              &CIFConsole::CmdTreeCtrl);
    RegisterCommand(L"Dropper",               &CIFConsole::ShowWidgetAncestors);
    RegisterCommand(L"DropperAll",            &CIFConsole::ShowWidgetTree);
    RegisterCommand(L"GMSkill",               &CIFConsole::CmdGMSkill);
    RegisterCommand(L"FindUser",              &CIFConsole::CmdFindUser);
    RegisterCommand(L"GoTown",                &CIFConsole::CmdGoTown);
    RegisterCommand(L"ToTown",                &CIFConsole::CmdToTown);
    RegisterCommand(L"RecallUser",            &CIFConsole::CmdRecallUser);
    RegisterCommand(L"RecallGuild",           &CIFConsole::CmdRecallGuild);
    RegisterCommand(L"WorldStatus",           &CIFConsole::CmdWorldStatus);
    RegisterCommand(L"Stat",                  &CIFConsole::CmdStat);
    RegisterCommand(L"LoadMonster",           &CIFConsole::CmdLoadMonster);
    RegisterCommand(L"Zoe",                   &CIFConsole::CmdZoe);
    RegisterCommand(L"Zoe2",                  &CIFConsole::CmdZoe2);
    RegisterCommand(L"MakeItem",              &CIFConsole::CmdMakeItem);
    RegisterCommand(L"MoveToUser",            &CIFConsole::CmdMoveToUser);
    RegisterCommand(L"SetTime",               &CIFConsole::CmdSetTime);
    RegisterCommand(L"Ban",                   &CIFConsole::CmdBan);
    RegisterCommand(L"AddWP",                 &CIFConsole::CmdAddWaypoint);
    RegisterCommand(L"DelWP",                 &CIFConsole::DeleteWaypoint);
    RegisterCommand(L"ShowWP",                &CIFConsole::CmdListWaypoints);
    RegisterCommand(L"WP",                    &CIFConsole::TeleportToWaypoint);
    RegisterCommand(L"Invisible",             &CIFConsole::CmdInvisible);
    RegisterCommand(L"Invincible",            &CIFConsole::CmdInvincible);
    RegisterCommand(L"Instance",              &CIFConsole::CmdInstance);
    RegisterCommand(L"MobKill",               &CIFConsole::CmdMobKill);
    RegisterCommand(L"EventOn",               &CIFConsole::CmdEventOn);
    RegisterCommand(L"EventOff",              &CIFConsole::CmdEventOff);
    RegisterCommand(L"Window",                &CIFConsole::SetWindowModeCommand);
    RegisterCommand(L"RealName",              &CIFConsole::CmdRealName);
    RegisterCommand(L"LieName",               &CIFConsole::CmdLieName);
    RegisterCommand(L"Warp",                  &CIFConsole::CmdWarp);
    RegisterCommand(L"CM",                    &CIFConsole::CmdChatString);
    RegisterCommand(L"TextChat",              &CIFConsole::CmdTextChat);
    RegisterCommand(L"SpawnUnique_All",       &CIFConsole::CmdSpawnUniqueAll);
    RegisterCommand(L"SpawnUnique_Loc",       &CIFConsole::CmdSpawnUniqueLoc);
    RegisterCommand(L"GachaStart",            &CIFConsole::CmdGachaStart);
    RegisterCommand(L"GNColor",               &CIFConsole::CmdGNColor);
    RegisterCommand(L"IDWrite",               &CIFConsole::CmdIDWrite);
    RegisterCommand(L"MoveToNPC",             &CIFConsole::CmdMoveToNPC);
    RegisterCommand(L"InitQ",                 &CIFConsole::CmdInitQuest);
    RegisterCommand(L"CompQ",                 &CIFConsole::CmdCompleteQuest);
    RegisterCommand(L"RemoveQ",               &CIFConsole::CmdRemoveQuest);
    RegisterCommand(L"ResetQ",                &CIFConsole::CmdResetQuest);
    RegisterCommand(L"UseSkill",              &CIFConsole::CmdUseSkill);
    RegisterCommand(L"PosTo",                 &CIFConsole::CmdPosTo);
    RegisterCommand(L"PutGWndLogTop10",       &CIFConsole::CmdPutGWndLogTop10);
    RegisterCommand(L"FlagWorld",             &CIFConsole::CmdFlagWorld);
    RegisterCommand(L"Siege",                 &CIFConsole::CmdSiege);
    RegisterCommand(L"Script_Release",        &CIFConsole::CmdScriptRelease);
    RegisterCommand(L"Script",                &CIFConsole::CmdScript);
    RegisterCommand(L"Script_ErrMsg",         &CIFConsole::CmdScriptErrMsg);
    RegisterCommand(L"Script_Clear",          &CIFConsole::CmdScriptClear);
    RegisterCommand(L"Script_Show",           &CIFConsole::CmdScriptShow);
    RegisterCommand(L"Reg_Draw",              &CIFConsole::CmdRegDraw);
    RegisterCommand(L"Liner_Clear",           &CIFConsole::CmdLinerClear);
    RegisterCommand(L"Liner_Draw",            &CIFConsole::BuildTerrainDebugTriangles);
    RegisterCommand(L"Script_Object_Create",  &CIFConsole::CmdScriptObjectCreate);
    RegisterCommand(L"Script_Object_Del",     &CIFConsole::CmdScriptObjectDel);
    RegisterCommand(L"Object_Create",         &CIFConsole::CmdObjectCreate);
    RegisterCommand(L"Object_Delete",         &CIFConsole::DeleteDebugObject);
    RegisterCommand(L"Object_Ani",            &CIFConsole::CmdObjectAni);
    RegisterCommand(L"Script_ReleaseDebug",   &CIFConsole::CmdScriptReleaseDebug);
    RegisterCommand(L"Script_CW_Export",      &CIFConsole::CmdScriptCWExport);
    RegisterCommand(L"Dump_Msg",              &CIFConsole::CmdDumpMsg);
    RegisterCommand(L"ClearScript",           &CIFConsole::CmdClearScript);
    RegisterCommand(L"AddRallyPoint",         &CIFConsole::CmdAddRallyPoint);
    RegisterCommand(L"ChatClear",             &CIFConsole::CmdChatClear);
    RegisterCommand(L"TimeOff",               &CIFConsole::CmdTimeOff);
    RegisterCommand(L"TimeOn",                &CIFConsole::CmdTimeOn);
    RegisterCommand(L"Time",                  &CIFConsole::CmdTime);
    RegisterCommand(L"Day",                   &CIFConsole::CmdDay);
    RegisterCommand(L"Night",                 &CIFConsole::CmdNight);
    RegisterCommand(L"Rain",                  &CIFConsole::CmdRain);
    RegisterCommand(L"Snow",                  &CIFConsole::CmdSnow);
    RegisterCommand(L"Clear",                 &CIFConsole::CmdClearWeather);
    RegisterCommand(L"Frame",                 &CIFConsole::CmdFrame);
    RegisterCommand(L"Cursor",                &CIFConsole::CmdCursor);
    RegisterCommand(L"ID",                    &CIFConsole::CmdShowLabels);
    RegisterCommand(L"Wire",                  &CIFConsole::CmdWire);
    RegisterCommand(L"Ground",                &CIFConsole::CmdGround);
    RegisterCommand(L"Sky",                   &CIFConsole::CmdSky);
    RegisterCommand(L"MapObj",                &CIFConsole::CmdMapObj);
    RegisterCommand(L"Char",                  &CIFConsole::CmdChar);
    RegisterCommand(L"Lod",                   &CIFConsole::CmdLod);
    RegisterCommand(L"Item",                  &CIFConsole::CmdItem);
    RegisterCommand(L"SetSpeed",              &CIFConsole::CmdSetSpeed);
    RegisterCommand(L"Zoom",                  &CIFConsole::CmdZoom);
    RegisterCommand(L"Camera",                &CIFConsole::CmdCamera);
    RegisterCommand(L"CameraCol",             &CIFConsole::CmdCameraCol);
    RegisterCommand(L"CWClear",               &CIFConsole::CmdCWClear);
    RegisterCommand(L"CWGo",                  &CIFConsole::CmdCWGo);
    RegisterCommand(L"CWStop",                &CIFConsole::CmdCWStop);
    RegisterCommand(L"CS",                    &CIFConsole::CmdCS);
    RegisterCommand(L"Snd",                   &CIFConsole::CmdSnd);
    RegisterCommand(L"setservertime",         &CIFConsole::CmdSetServerTime);
    RegisterCommand(L"unlockservertime",      &CIFConsole::CmdUnlockServerTime);
    RegisterCommand(L"showservertime",        &CIFConsole::CmdShowServerTime);
    RegisterCommand(L"SetOptimizeCloth",      &CIFConsole::CmdSetOptimizeCloth);
    RegisterCommand(L"WearTakeOff",           &CIFConsole::CmdWearTakeOff);
    RegisterCommand(L"makeghostuser",         &CIFConsole::CmdMakeGhostUser);
    RegisterCommand(L"eventcardon",           &CIFConsole::CmdEventCardOn);
    RegisterCommand(L"EventGuideTest",        &CIFConsole::CmdEventGuideTest);
    RegisterCommand(L"ClearEventGuideStatus", &CIFConsole::CmdClearEventGuideStatus);
    RegisterCommand(L"CheckEventGuideID",     &CIFConsole::CmdCheckEventGuideID);
    RegisterCommand(L"SearchEventGuideID",    &CIFConsole::CmdSearchEventGuideID);
    RegisterCommand(L"soloposto",             &CIFConsole::CmdSoloPosTo);
    RegisterCommand(L"solo",                  &CIFConsole::CmdSolo);
    RegisterCommand(L"barena",                &CIFConsole::CmdBattleArena);
    RegisterCommand(L"batest",                &CIFConsole::CmdBattleArenaTest);
    RegisterCommand(L"batest1",               &CIFConsole::CmdBattleArenaTest1);
    RegisterCommand(L"roc",                   &CIFConsole::CmdRoc);
    RegisterCommand(L"sethitpos",             &CIFConsole::CmdSetHitPos);
    RegisterCommand(L"makerentitem",          &CIFConsole::CmdMakeRentItem);
    RegisterCommand(L"triggeraction",         &CIFConsole::CmdTriggerAction);
    RegisterCommand(L"bansel",                &CIFConsole::CmdBanSelected);
}

// 0x555520
bool CIFConsole::ListCompletionMatches(const LMap<LWString, LWString>::Type& mapMatches, CIFListCtrl* pList)
{
    for ( LMap<LWString, LWString>::Type::const_iterator it = mapMatches.begin(); it != mapMatches.end(); ++it )
    {
        m_mapCompletionRows[pList->GetContentExtent()] = it->first;
        pList->AddItem(pList->GetContentExtent(), it->second, 0, 0);
    }
    return true;
}

// 0x5585D0
int CIFConsole::OnKeyDown(DWORD dwKey, DWORD dwParam2, DWORD dwParam3)
{
    if ( dwKey == VK_RETURN )
    {
        const LWString strLine(m_pInputEdit->GetText());
        if ( !strLine.empty() )
        {
            m_pOutputList->AddItem(m_pOutputList->GetContentExtent(), strLine, 0, COLOR_OUTPUT_DEFAULT);
            m_pInputEdit->SetText(L"");
            if ( !ExecuteInputLine(strLine.c_str()) )
                g_pCGInterface->ShowSystemMessageByType(0, L"Cheat Key Failure !!!");
            m_lstHistory.push_back(strLine);
            while ( m_lstHistory.size() > HISTORY_MAX )
                m_lstHistory.pop_front();
            m_nHistoryCursor = (int)m_lstHistory.size();
        }
    }
    else if ( dwKey == VK_ESCAPE )
    {
        ToggleConsole(0);
    }
    return 1;
}

// 0x551250
void CIFConsole::OnCompletionRowSelected(const MSG* pMsg, int nParam)
{
    LMap<int, LWString>::Type::iterator it = m_mapCompletionRows.find((int)pMsg->lParam);
    if ( it == m_mapCompletionRows.end() )
        return;
    it->second = m_strCompletionPrefix + it->second + m_strCompletionSuffix;
    m_pInputEdit->SetText(it->second.c_str());
}

// --- waypoints -------------------------------------------------------------------------------

// 0x555680
int CIFConsole::LoadLegacyWaypoints()
{
    char szPath[512];
    BuildSettingPath(szPath, sizeof(szPath), "gmwp.dat");
    FILE* pFile = NULL;
    fopen_s(&pFile, szPath, "rb+");
    if ( !pFile )
        return 0;
    int nCount = 0;
    fread(&nCount, 4, 1, pFile);
    for ( int i = 0; i < nCount; ++i )
    {
        UINT nNameLen = 0;
        fread(&nNameLen, 4, 1, pFile);
        char szName[256];
        memset(szName, 0, sizeof(szName));
        fread(szName, 1, nNameLen, pFile);
        SConsoleWaypoint waypoint;
        fread(&waypoint, 16, 1, pFile);   // the old record: region and position only
        waypoint.wAreaId = 1;
        const LWString strName = MultiToLWString(szName);
        if ( m_mapWaypoints.find(strName) == m_mapWaypoints.end() )
            m_mapWaypoints.insert(LHashMap<LWString, SConsoleWaypoint>::Type::value_type(strName, waypoint));
    }
    fclose(pFile);
    return 1;
}

// 0x555920
int CIFConsole::LoadWaypoints()
{
    char szPath[512];
    BuildSettingPath(szPath, sizeof(szPath), "gmwpfort.dat");
    FILE* pFile = NULL;
    fopen_s(&pFile, szPath, "rb+");
    if ( pFile )
    {
        int nCount = 0;
        fread(&nCount, 4, 1, pFile);
        for ( int i = 0; i < nCount; ++i )
        {
            UINT nNameLen = 0;
            fread(&nNameLen, 4, 1, pFile);
            char szName[256];
            memset(szName, 0, sizeof(szName));
            fread(szName, 1, nNameLen, pFile);
            SConsoleWaypoint waypoint;
            fread(&waypoint, sizeof(SConsoleWaypoint), 1, pFile);
            m_mapWaypoints.insert(LHashMap<LWString, SConsoleWaypoint>::Type::value_type(MultiToLWString(szName), waypoint));
        }
        fclose(pFile);
    }
    if ( LoadLegacyWaypoints() )
    {
        // Converted: the merged table in the new file, the old file deleted.
        SaveWaypoints();
        char szOldPath[512];
        BuildSettingPath(szOldPath, sizeof(szOldPath), "gmwp.dat");
        DeleteFileA(szOldPath);
    }
    return 1;
}

// 0x5513B0
void CIFConsole::SaveWaypoints()
{
    char szPath[512];
    BuildSettingPath(szPath, sizeof(szPath), "gmwpfort.dat");
    FILE* pFile = NULL;
    fopen_s(&pFile, szPath, "wb+");
    if ( !pFile )
        return;
    int nCount = (int)m_mapWaypoints.size();
    fwrite(&nCount, 4, 1, pFile);
    for ( LHashMap<LWString, SConsoleWaypoint>::Type::iterator it = m_mapWaypoints.begin();
          it != m_mapWaypoints.end(); ++it )
    {
        const LString strName = WideToLString(it->first);
        UINT nNameLen = static_cast<UINT>(strName.size());
        fwrite(&nNameLen, 4, 1, pFile);
        fwrite(strName.c_str(), 1, nNameLen, pFile);
        fwrite(&it->second, sizeof(SConsoleWaypoint), 1, pFile);
    }
    fclose(pFile);
}

// 0x556CA0
int CIFConsole::OnSpecialKeyDown(DWORD dwKey, DWORD dwParam2, DWORD dwParam3)
{
    if ( dwKey == VK_UP || dwKey == VK_DOWN )
    {
        // The previous / next history line into the edit box.
        if ( dwKey == VK_UP )
        {
            if ( m_nHistoryCursor < 0 )
                return 1;
            --m_nHistoryCursor;
        }
        else
        {
            if ( m_nHistoryCursor >= (int)m_lstHistory.size() )
                return 1;
            ++m_nHistoryCursor;
        }
        int nIndex = 0;
        for ( LList<LWString>::Type::iterator it = m_lstHistory.begin(); it != m_lstHistory.end(); ++it, ++nIndex )
        {
            if ( nIndex == m_nHistoryCursor )
            {
                m_pInputEdit->SetText(it->c_str());
                break;
            }
        }
        return 1;
    }
    if ( dwKey >= VK_F5 && dwKey <= VK_F12 )
    {
        HandleFunctionKeyMacro((int)(dwKey - VK_F1) + 1);
        return 1;
    }
    if ( dwKey < VK_F1 || dwKey > VK_F4 )
        return 1;

    // F1..F4: a popup list under the word at the caret with the names that contain it; picking a
    // row (OnCompletionRowSelected) puts the name between the text around the word.
    const wchar_t* pszText = m_pInputEdit->GetText();
    wchar_t szWord[1022];
    const int nWordStart = ExtractLastWord(pszText, m_pInputEdit->GetCaretIndex(1), szWord);
    const LString strFrame("interface\\ifcommon\\com_blacksquare_");
    RECT rcPopup;
    GetRect(&rcPopup);
    rcPopup.top += 20;
    rcPopup.right -= 20;
    rcPopup.bottom = 0;
    CIFPopupListCtrl* pPopup = static_cast<CIFPopupListCtrl*>(
        CGWnd::CreateWnd(g_pMainFrame->m_pProcess, &g_CIFPopupListCtrlRuntimeClass, &rcPopup, 1, 0));
    pPopup->SetOwnerId(GetWindowId());
    pPopup->LoadFrameTextures(strFrame);
    pPopup->VirtualHook47(0);
    pPopup->VirtualHook40();
    pPopup->m_dwBackColor = 0x80000000;   // inlined setter 0x652DF0
    CIFListCtrl* pList = pPopup->GetList();
    SIZE szPopup;
    pPopup->GetSize(&szPopup);
    szPopup.cy = 25 * pList->GetRowHeight() + 8;
    pList->SetLayoutValue1(0);
    pList->m_nMaxVisibleRows = 25;
    RECT rcEdit;
    m_pInputEdit->GetRect(&rcEdit);
    rcEdit.top += 20;

    // The text before and after the word.
    const LWString strText(pszText);
    const LWString strWord(szWord);
    m_strCompletionPrefix = strText.substr(0, nWordStart);
    m_strCompletionSuffix = strText.substr(nWordStart + strWord.size(), strText.size());
    CGFontTexture::SExtent16 extent;
    m_pInputEdit->FontTexture().MeasureText(&extent, nWordStart);
    m_mapCompletionRows.clear();
    pPopup->MoveTo(rcEdit.left + extent.cx - 4, rcEdit.top - 4);

    if ( dwKey == VK_F1 )
    {
        // The command names ("/name") that contain the lower-case word.
        LWString strPattern;
        MakeLowerCase(&strPattern, strWord.c_str());
        LVector<LWString>::Type vecMatches;
        for ( LHashMap<LWString, PFN_COMMAND>::Type::iterator it = m_mapCommands.begin(); it != m_mapCommands.end(); ++it )
        {
            const LWString strCommand = L'/' + it->first;
            if ( strCommand.find(strPattern.c_str(), 0, strPattern.size()) != LWString::npos )
                vecMatches.push_back(LWString(strCommand.c_str()));
        }
        for ( LVector<LWString>::Type::iterator it = vecMatches.begin(); it != vecMatches.end(); ++it )
        {
            m_mapCompletionRows[pList->GetContentExtent()] = it->c_str();
            pList->AddItem(pList->GetContentExtent(), LWString(it->c_str()), 0, 0);
        }
    }
    else if ( dwKey == VK_F2 )
    {
        // The skills (with Ctrl) or the characters whose code name contains the upper-case word.
        LWString strPattern;
        MakeUpperCase(&strPattern, strWord.c_str());
        LMap<LWString, LWString>::Type mapMatches;
        if ( GetKeyState(VK_CONTROL) < 0 )
            g_GlobalDataManager.ListSkillsMatching(&mapMatches, strPattern.c_str());
        else
            g_GlobalDataManager.ListCharactersMatching(&mapMatches, strPattern.c_str());
        ListCompletionMatches(mapMatches, pList);
    }
    else if ( dwKey == VK_F3 )
    {
        // The items and quests whose code name contains the upper-case word.
        LWString strPattern;
        MakeUpperCase(&strPattern, strWord.c_str());
        LMap<LWString, LWString>::Type mapMatches;
        g_GlobalDataManager.ListItemsAndQuestsMatching(&mapMatches, strPattern.c_str());
        ListCompletionMatches(mapMatches, pList);
    }
    else
    {
        // The waypoint names that contain the word.
        LVector<LWString>::Type vecMatches;
        for ( LHashMap<LWString, SConsoleWaypoint>::Type::iterator it = m_mapWaypoints.begin(); it != m_mapWaypoints.end(); ++it )
        {
            if ( it->first.find(strWord.c_str(), 0) != LWString::npos )
                vecMatches.push_back(LWString(it->first.c_str()));
        }
        for ( LVector<LWString>::Type::iterator it = vecMatches.begin(); it != vecMatches.end(); ++it )
        {
            m_mapCompletionRows[pList->GetContentExtent()] = it->c_str();
            pList->AddItem(pList->GetContentExtent(), LWString(it->c_str()), 0, 0);
        }
    }
    pPopup->SetExtent(szPopup.cx, szPopup.cy);
    return 1;
}

// --- IFConsole.cpp helpers ---------------------------------------------------------------------

// 0x537BC0
bool CIFConsole::IsDevModeEnabled()
{
    return (g_pLocalPlayer && g_pLocalPlayer->GetAccountFlag0()) || g_Game.m_settings.bLodDebug == 1;
}

// 0x537BF0
int CIFConsole::ExtractLastWord(const wchar_t* pszText, int nCaret, wchar_t* pszWord)
{
    const wchar_t* pEnd = pszText + nCaret;
    const wchar_t* pScan = pEnd - 1;
    while ( pScan >= pszText && *pScan != L' ' )
        --pScan;
    const wchar_t* pWord = pScan + 1;
    const int nStart = (int)(pWord - pszText);
    while ( *pWord && *pWord != L' ' && pWord < pEnd )
        *pszWord++ = *pWord++;
    *pszWord = 0;
    return nStart;
}

// 0x537D10
void CIFConsole::AppendTextToFile(const char* pszFile, const char* pszText)
{
    HANDLE hFile = CreateFileA(pszFile, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ, NULL, OPEN_ALWAYS,
                               FILE_ATTRIBUTE_NORMAL, NULL);
    if ( hFile == INVALID_HANDLE_VALUE )
        return;
    SetFilePointer(hFile, 0, NULL, FILE_END);
    DWORD dwWritten = 0;
    WriteFile(hFile, pszText, (DWORD)strlen(pszText), &dwWritten, NULL);
    CloseHandle(hFile);
}

// 0x537D80
void CIFConsole::PasteToNotepad(const char* pszText)
{
    HWND hNotepad = FindWindowA("Notepad", NULL);
    if ( !hNotepad || !IsWindow(hNotepad) )
        return;
    HWND hEdit = GetWindow(hNotepad, GW_CHILD);
    if ( !IsWindow(hEdit) )
        return;
    SendMessageA(hEdit, EM_SETSEL, (WPARAM)-1, -1);
    SendMessageA(hEdit, EM_REPLACESEL, 1, (LPARAM)pszText);
}

// 0x53B7D0
bool CIFConsole::IsNumericWString(const LWString& strText)
{
    const LWString::size_type nLen = strText.size();
    if ( !nLen )
        return false;
    for ( LWString::size_type i = 0; i < nLen; ++i )
    {
        if ( strText[i] < L'0' || strText[i] > L':' )
            return false;
    }
    return true;
}

// 0x53FD40
void CIFConsole::MakeLowerCase(LWString* pstrOut, const wchar_t* psz)
{
    pstrOut->erase();
    for ( ; *psz; ++psz )
    {
        wchar_t ch = *psz;
        if ( ch >= L'A' && ch <= L'Z' )
            ch += L'a' - L'A';
        pstrOut->append(1, ch);
    }
}

// 0x53FD90
void CIFConsole::MakeUpperCase(LWString* pstrOut, const wchar_t* psz)
{
    pstrOut->erase();
    for ( ; *psz; ++psz )
    {
        wchar_t ch = *psz;
        if ( ch >= L'a' && ch <= L'z' )
            ch -= L'a' - L'A';
        pstrOut->append(1, ch);
    }
}

// 0x541930
int CIFConsole::LoadHexByteResourceFile(const LString& strPath, WORD* pwOpcode, CMsgStreamBuffer* pMsg)
{
    HANDLE hFile = CreateFileA(strPath.c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                               FILE_ATTRIBUTE_NORMAL, NULL);
    if ( hFile == INVALID_HANDLE_VALUE )
        return 0;
    const DWORD dwSize = GetFileSize(hFile, NULL);
    if ( !dwSize )
    {
        CloseHandle(hFile);
        return 0;
    }
    char* pszText = new char[dwSize + 1];
    pszText[dwSize] = 0;
    DWORD dwRead = 0;
    ReadFile(hFile, pszText, dwSize, &dwRead, NULL);
    CloseHandle(hFile);
    if ( !StripComments(pszText) )
    {
        delete[] pszText;
        return 0;
    }
    CStringLineReader reader(TRUE, TRUE);
    reader.Attach(pszText, (int)dwSize);
    LString strToken;
    STRING_SEPARATORS separators;
    separators.Add('\t', 0);
    separators.Add(' ', 0);
    separators.Add(',', 0);
    DWORD dwValue = 0;

    // The opcode: the first token of the first line that has one (the rest of that line is skipped).
    CStringProcess* pLine = reader.NextNonEmptyLine();
    bool bOpcode = true;
    while ( pLine && bOpcode )
    {
        pLine->ReadToken(&strToken, &separators, true, false);
        if ( strToken.size() )
        {
            if ( strToken.compare(0, 2, "0X", 2) == 0 || strToken.substr(0, 2) == "0x" )
                strToken = strToken.substr(2, strToken.size() - 2);
            if ( !ParseHexString(strToken, &dwValue) )
            {
                delete[] pszText;
                return 0;
            }
            *pwOpcode = (WORD)dwValue;
            bOpcode = false;
        }
        pLine = reader.NextNonEmptyLine();
    }
    // The payload: two-digit hex bytes.
    for ( ; pLine; pLine = reader.NextNonEmptyLine() )
    {
        while ( pLine->m_nPos < pLine->m_nLen )
        {
            pLine->ReadToken(&strToken, &separators, true, false);
            if ( !strToken.size() )
                continue;
            if ( strToken.size() != 2 || !ParseHexString(strToken, &dwValue) )
            {
                delete[] pszText;
                return 0;
            }
            const BYTE byValue = (BYTE)dwValue;
            pMsg->WriteBytes(&byValue, 1);
        }
    }
    delete[] pszText;
    return 1;
}

// 0x54F170
void CIFConsole::PopulateWidgetTree(CGWnd* pParent, CIFTreeCtrl* pTree, DWORD dwParentNode, BOOL bCollapsed)
{
    LVector<DWORD>::Type vecChildIds;
    pParent->CollectChildWindowIds(&vecChildIds);
    for ( LVector<DWORD>::Type::iterator it = vecChildIds.begin(); it != vecChildIds.end(); ++it )
    {
        CGWnd* pChild = CGWnd::GetWindowById(*it);
        RECT rc;
        pChild->GetRect(&rc);
        const LWString strClass = MultiToLWString(static_cast<SGWndRuntimeClass*>(pChild->GetClassMetadataAddress())->pszName);
        wchar_t szLine[512];
        swprintf_s(szLine, 512, L"%s[H:%X,R:%X] L:%d, T:%d, R:%d, B:%d, %d%d", strClass.c_str(),
                   pChild->GetWindowId(), pChild->m_nControlId, rc.left, rc.top, rc.right, rc.bottom,
                   pChild->IsVisible() != 0, pChild->m_bEnabled != 0);
        const DWORD dwNode = pTree->AddNode(szLine, dwParentNode, 0);
        if ( bCollapsed != TRUE )
            pTree->SetNodeCollapsed(dwNode, bCollapsed);
        if ( pChild != pParent )
            PopulateWidgetTree(pChild, pTree, dwNode, TRUE);
    }
}

// --- command handlers ------------------------------------------------------------------------
// Every handler gets the words of the input line (vecArgs[0] is "/name") and returns non-zero when
// it accepted them.

// 0x5470F0 Hwanmode <n>: the local player's hwan (berserk) look: 0 off, 1 / 2 hwan level, 3 hwan with
// the second visibility.
int CIFConsole::CmdHwanMode(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 2 || vecArgs[1].empty() )
        return 0;
    const int nMode = atol(WideToLString(vecArgs[1].substr(0, 1)).c_str());
    switch ( nMode )
    {
    case 0:
        g_pLocalPlayer->SetVisibilityMode(0, 1, 0);
        return 1;
    case 1:
        g_pLocalPlayer->SetHwanMode(0);
        g_pLocalPlayer->SetVisibilityMode(1, 1, 0);
        return 1;
    case 2:
        g_pLocalPlayer->SetHwanMode(1);
        g_pLocalPlayer->SetVisibilityMode(1, 1, 0);
        return 1;
    case 3:
        g_pLocalPlayer->SetHwanMode(1);
        g_pLocalPlayer->SetVisibilityMode(1, 1, 1);
        return 1;
    }
    return 0;
}

// 0x537DF0 VERIFY: the assertion dialog (IFConsole.cpp line 2733).
int CIFConsole::CmdVerify(LVector<LWString>::Type& vecArgs)
{
    if ( !BSAssertDialog(2733, "D:\\vss-od\\Silkroad\\Client\\client\\IFConsole.cpp", "0") )
        __debugbreak();
    return 1;
}

// 0x537E20 NULL: a deliberate crash (a write through a null pointer).
int CIFConsole::CmdNullWrite(LVector<LWString>::Type& vecArgs)
{
    *(volatile int*)0 = 0;
    return 1;
}

// 0x557D70 SF <file> <line>: run line nLine (1..999, non-empty lines counted) of the UTF-16 file.
int CIFConsole::ExecuteFileLineCommand(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 3 )
        return 0;
    int nLine = _wtol(Arg(vecArgs, 2));
    if ( (unsigned int)(nLine - 1) > 998 )
        return 0;
    const LString strPath = WideToLString(vecArgs[1].c_str());
    wchar_t* pszText = NULL;
    DWORD nChars = 0;
    if ( CGScript::LoadUtf16TextFile(&pszText, &nChars, strPath) != 1 )
        return 0;
    CStringLineReaderW reader(TRUE, TRUE);
    reader.Attach(pszText, (int)nChars);
    CStringProcessW* pLine = NULL;
    for ( ; nLine > 0; --nLine )
        pLine = reader.NextNonEmptyLine();
    if ( pLine )
    {
        LWString strLine(pLine->m_pszLine);
        strLine = strLine.substr(0, strLine.size() - 1);   // the line end
        SplitCommandLine(strLine.c_str(), &vecArgs);
        ExecuteRegisteredCommand(vecArgs);
    }
    delete[] pszText;
    return 1;
}

// 0x557FE0 CF <file> <seconds>: queue every non-empty line of the UTF-16 file, one per <seconds>
// (timer 100), and run the first one now.
int CIFConsole::QueueTimedFileCommands(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 3 )
        return 0;
    const __int64 nDelayMs = (__int64)(_wtof(Arg(vecArgs, 2)) * 1000.0);
    const DWORD dwDelayMs = (DWORD)nDelayMs;
    if ( !dwDelayMs )
        return 1;
    AddTimer(TIMER_COMMAND_FILE, dwDelayMs);
    const LString strPath = WideToLString(vecArgs[1].c_str());
    wchar_t* pszText = NULL;
    DWORD nChars = 0;
    if ( CGScript::LoadUtf16TextFile(&pszText, &nChars, strPath) == 1 )
    {
        CStringLineReaderW reader(TRUE, TRUE);
        reader.Attach(pszText, (int)nChars);
        for ( CStringProcessW* pLine = reader.NextNonEmptyLine(); pLine; pLine = reader.NextNonEmptyLine() )
        {
            SConsoleTimedCommand* pCommand = new SConsoleTimedCommand;
            pCommand->dwDelayMs = 0;
            pCommand->strLine = pLine->m_pszLine;
            pCommand->dwDelayMs = dwDelayMs;
            m_dequeTimedCommands.push_back(pCommand);
        }
        delete[] pszText;
    }
    // A missing or empty file runs nothing (the original uses the front of the empty queue).
    if ( m_dequeTimedCommands.empty() )
        return 1;
    LWString strLine(m_dequeTimedCommands.front()->strLine);
    strLine = strLine.substr(0, strLine.size() - 1);
    g_pCGInterface->ShowSystemMessageColorFormat(255, COLOR_COMMAND_FILE, 1, L"[CF:%d] - %s",
                                                 (int)m_dequeTimedCommands.size(), strLine.c_str());
    ExecuteInputLine(strLine.c_str());
    if ( SConsoleTimedCommand* pFront = m_dequeTimedCommands.front() )
        delete pFront;
    m_dequeTimedCommands.pop_front();
    return 1;
}

// 0x5515D0 CF_Clear: stop timer 100 and drop the queued lines.
int CIFConsole::ClearQueuedCommands(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 1 )
        return 0;
    if ( HasTimer(TIMER_COMMAND_FILE) == 1 )
        KillTimer(TIMER_COMMAND_FILE);
    for ( LDeque<SConsoleTimedCommand*>::Type::iterator it = m_dequeTimedCommands.begin();
          it != m_dequeTimedCommands.end(); ++it )
    {
        if ( *it )
            delete *it;
    }
    m_dequeTimedCommands.clear();
    return 1;
}

// 0x547290 SendMsg <opcode> [<dword>]: a request of only that opcode and a DWORD (default 0).
int CIFConsole::CmdSendMsg(LVector<LWString>::Type& vecArgs)
{
    DWORD dwValue = 0;
    WORD wOpcode;
    if ( vecArgs.size() == 3 )
    {
        wOpcode = (WORD)_wtol(Arg(vecArgs, 1));
        dwValue = _wtol(Arg(vecArgs, 2));
    }
    else if ( vecArgs.size() == 2 )
    {
        wOpcode = (WORD)_wtol(Arg(vecArgs, 1));
    }
    else
    {
        return 0;
    }
    CMsgStreamBuffer msg(wOpcode);
    msg.BeginWrite();
    msg << dwValue;
    msg.BeginRead();
    SendNetMessage(&msg);
    return 1;
}

// 0x539AE0 ScreenShotFull: the next screenshots at JPEG quality 100. Returns the word count (1).
int CIFConsole::CmdScreenShotFull(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 1 )
        return 0;
    g_nScreenShotJpegQuality = 100;
    return (int)vecArgs.size();
}

// 0x539B20 GetCurPos: the local player's region and position.
int CIFConsole::CmdGetCurPos(LVector<LWString>::Type& vecArgs)
{
    if ( !g_pLocalPlayer || vecArgs.size() != 1 )
        return 0;
    wchar_t szText[100];
    swprintf_s(szText, 100, L"Pos : rx=%d,rz=%d (%.1f, %.1f,%.1f)",
               LOBYTE(g_pLocalPlayer->m_wRegionId), HIBYTE(g_pLocalPlayer->m_wRegionId),
               g_pLocalPlayer->m_vLocalPos.x, g_pLocalPlayer->m_vLocalPos.y, g_pLocalPlayer->m_vLocalPos.z);
    g_pCGInterface->ShowSystemMessageByType(0, szText);
    return 1;
}

// 0x539C00 GetCurPos_Cam: the region, the game camera's focus point and angles.
int CIFConsole::CmdGetCurPosCam(LVector<LWString>::Type& vecArgs)
{
    if ( !g_pLocalPlayer || vecArgs.size() != 1 )
        return 0;
    const SGFXCamera& camera = g_pMainFrame->m_Camera;
    // (The original's buffer has 100 characters, too few for the text: swprintf_s fails.)
    wchar_t szText[256];
    _snwprintf_s(szText, 256, _TRUNCATE, L"Region(rx=%d,rz=%d) Pos(%.2f, %.2f,%.2f) Rot(%.3f, %.3f, %.3f, %.3f) ",
               LOBYTE(g_pLocalPlayer->m_wRegionId), HIBYTE(g_pLocalPlayer->m_wRegionId),
               camera.vLookAt.x, camera.vLookAt.y, camera.vLookAt.z,
               camera.fPitch, camera.fYaw, camera.fRoll, camera.fDistance);
    g_pCGInterface->ShowSystemMessageByType(0, szText);
    return 1;
}

// 0x539D40 MsgShow: toggle the log of every sent opcode.
int CIFConsole::CmdMsgShow(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 1 )
        return 0;
    const int bWasOn = g_bShowSentOpcodes;
    g_bShowSentOpcodes = !g_bShowSentOpcodes;
    wchar_t szText[100];
    swprintf_s(szText, 100, bWasOn ? L"Message Show : Off" : L"Message Show : On");
    g_pCGInterface->ShowSystemMessageByType(0, szText);
    return 1;
}

// 0x547450 PLOD <n>: the forced object LOD (0 off; 1: level 2, else level 5; distance 10).
int CIFConsole::CmdPlod(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 2 || vecArgs[1].empty() )
        return 0;
    const int nValue = _wtol(Arg(vecArgs, 1));
    if ( nValue )
    {
        g_nForcedLodDistance = 10;
        g_nForcedLodLevel = (nValue == 1) ? 2 : 5;
    }
    else
    {
        g_nForcedLodLevel = 0;
        g_nForcedLodDistance = 0;
    }
    return 1;
}

// 0x539E00 ShowCLOD: toggle the LOD log of the selected object.
int CIFConsole::CmdShowCLod(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 1 )
        return 0;
    g_Game.m_settings.bLodDebugTarget = !g_Game.m_settings.bLodDebugTarget;
    return 1;
}

// 0x53EA10 ShowFunCLod (LOD debug on): the LOD scale formula.
int CIFConsole::CmdShowFunCLod(LVector<LWString>::Type& vecArgs)
{
    if ( !g_Game.m_settings.bLodDebug || vecArgs.size() != 1 )
        return 0;
    char szText[512];
    StringCchPrintfA(szText, 512, "Set LOD Level [ y = %f * scale + %f ]",
                     (double)g_Game.m_settings.fLodHeightFactor, (double)g_Game.m_settings.fLodHeightBias);
    g_pCGInterface->ShowSystemMessageByType(0, MultiToLWString(szText).c_str());
    return 1;
}

// 0x555F60 Add_TempPos <name>: remember the local player's place under the name and put a script
// character there.
int CIFConsole::CmdAddTempPos(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 2 || vecArgs[1].empty() )
        return 0;
    NavPlace place;
    place.dw00 = g_pLocalPlayer->m_dwUnknown74;
    place.dw04 = g_pLocalPlayer->m_dwUnknown78;
    place.wRegionID = g_pLocalPlayer->m_wRegionId;
    place.w0A = g_pLocalPlayer->m_wPad7E;
    place.x = g_pLocalPlayer->m_vLocalPos.x;
    place.y = g_pLocalPlayer->m_vLocalPos.y;
    place.z = g_pLocalPlayer->m_vLocalPos.z;
    m_mapTempPositions.insert(LHashMap<LWString, NavPlace>::Type::value_type(vecArgs[1], place));
    SpawnMobAtPlayer(vecArgs[1]);
    return 1;
}

// 0x552B90 IsAttack <name>: whether the place "Add_TempPos" stored can be seen from the local player.
int CIFConsole::CmdIsAttack(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 2 || vecArgs[1].empty() )
        return 0;
    LHashMap<LWString, NavPlace>::Type::iterator it = m_mapTempPositions.find(vecArgs[1]);
    if ( it == m_mapTempPositions.end() )
    {
        g_pCGInterface->ShowColoredSystemMessage(L"No - Object ..", COLOR_GM_RESULT, 1);
        return 1;
    }
    NavPlace target = it->second;
    // The original passes the player's own place block (CIObject +0x74).
    NavPlace from;
    from.dw00 = g_pLocalPlayer->m_dwUnknown74;
    from.dw04 = g_pLocalPlayer->m_dwUnknown78;
    from.wRegionID = g_pLocalPlayer->m_wRegionId;
    from.w0A = g_pLocalPlayer->m_wPad7E;
    from.x = g_pLocalPlayer->m_vLocalPos.x;
    from.y = g_pLocalPlayer->m_vLocalPos.y;
    from.z = g_pLocalPlayer->m_vLocalPos.z;
    if ( g_pRegionManager->CanSee(&from, &target, 1) == 1 )
        g_pCGInterface->ShowColoredSystemMessage(L"Success ..", COLOR_GM_RESULT, 1);
    else
        g_pCGInterface->ShowColoredSystemMessage(L"Fail ..", COLOR_GM_RESULT, 1);
    return 1;
}

// 0x547510 MSG <file>: a request from a hex packet file (opcode first), dispatched to the client's
// own handlers.
int CIFConsole::CmdMsg(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 2 || vecArgs[1].empty() )
        return 0;
    CMsgStreamBuffer msg;
    msg.BeginWrite();
    WORD wOpcode = 0;
    if ( !LoadHexByteResourceFile(WideToLString(vecArgs[1]), &wOpcode, &msg) )
        return 0;
    msg.BeginRead();
    msg.m_wMsgID = wOpcode;
    g_pMainFrame->m_pProcess->DispatchToHandlers(&msg);
    return 1;
}

// 0x539E60 SendNet: toggle the queueing of outgoing messages.
int CIFConsole::CmdSendNet(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 1 )
        return 0;
    g_bQueueNetMessages = !g_bQueueNetMessages;
    return 1;
}

// 0x539EB0 TreeCtrl: the window-tree window (once).
int CIFConsole::CmdTreeCtrl(LVector<LWString>::Type& vecArgs)
{
    if ( m_pWidgetTree || vecArgs.size() != 1 )
        return 0;
    RECT rc = { 0, 100, 300, 300 };
    m_pWidgetTree = static_cast<CIFTreeCtrl*>(CGWnd::CreateWnd(g_pCGInterface, &g_CIFTreeCtrlRuntimeClass, &rc, 0, 0));
    return 1;
}

// 0x54F380 Dropper: the window under the cursor and its parents, then its children, in the tree.
int CIFConsole::ShowWidgetAncestors(LVector<LWString>::Type& vecArgs)
{
    if ( !m_pWidgetTree || vecArgs.size() != 1 )
        return 0;
    m_pWidgetTree->ClearNodes();
    CGWnd* pHover = CGWnd::GetHoverWindow();
    if ( !pHover )
        return 1;
    // The chain from the hovered window up to the root, the root first.
    LList<CGWnd*>::Type lstChain;
    for ( CGWnd* pWnd = pHover; pWnd; pWnd = pWnd->GetParent() )
        lstChain.push_front(pWnd);
    DWORD dwNode = 0;
    for ( LList<CGWnd*>::Type::iterator it = lstChain.begin(); it != lstChain.end(); ++it )
    {
        const char* pszClass = static_cast<SGWndRuntimeClass*>((*it)->GetClassMetadataAddress())->pszName;
        dwNode = m_pWidgetTree->AddNode(MultiToLWString(pszClass).c_str(), dwNode, 0);
    }
    LVector<DWORD>::Type vecChildIds;
    pHover->CollectChildWindowIds(&vecChildIds);
    for ( LVector<DWORD>::Type::iterator it = vecChildIds.begin(); it != vecChildIds.end(); ++it )
    {
        CGWnd* pChild = CGWnd::GetWindowById(*it);
        const char* pszClass = static_cast<SGWndRuntimeClass*>(pChild->GetClassMetadataAddress())->pszName;
        m_pWidgetTree->AddNode(MultiToLWString(pszClass).c_str(), dwNode, 0);
    }
    return 1;
}

// 0x54F640 DropperAll: every window of the current process in the tree.
int CIFConsole::ShowWidgetTree(LVector<LWString>::Type& vecArgs)
{
    if ( !m_pWidgetTree || vecArgs.size() != 1 )
        return 0;
    m_pWidgetTree->ClearNodes();
    PopulateWidgetTree(g_pMainFrame->m_pProcess, m_pWidgetTree, 0, FALSE);
    return 1;
}

// 0x547690 GMSkill 0: use the GM harmony skill (SKILL_OP_HARMONY_A_01) on the target.
int CIFConsole::CmdGMSkill(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 2 || vecArgs[1].empty() )
        return 0;
    int nValue = 0;
    swscanf_s(Arg(vecArgs, 1), L"%d", &nValue);
    if ( !nValue )
    {
        const int nSkillId = ResolveNameToId(L"SKILL_OP_HARMONY_A_01", NULL);
        if ( nSkillId )
            g_InterfaceNetSender.RequestActionOnTarget(nSkillId, 0);
    }
    return 1;
}

// 0x547730 FindUser <name>
int CIFConsole::CmdFindUser(LVector<LWString>::Type& vecArgs)    { return GmCommandWithNameArg(GM_FIND_USER, vecArgs); }
// 0x53DB50 GoTown
int CIFConsole::CmdGoTown(LVector<LWString>::Type& vecArgs)      { return GmCommandNoArg(GM_GO_TOWN, vecArgs); }
// 0x5478B0 ToTown <name>
int CIFConsole::CmdToTown(LVector<LWString>::Type& vecArgs)      { return GmCommandWithNameArg(GM_TO_TOWN, vecArgs); }
// 0x547A30 RecallUser <name>
int CIFConsole::CmdRecallUser(LVector<LWString>::Type& vecArgs)  { return GmCommandWithNameArg(GM_RECALL_USER, vecArgs); }
// 0x547BB0 RecallGuild <name>
int CIFConsole::CmdRecallGuild(LVector<LWString>::Type& vecArgs) { return GmCommandWithNameArg(GM_RECALL_GUILD, vecArgs); }
// 0x53DC60 WorldStatus
int CIFConsole::CmdWorldStatus(LVector<LWString>::Type& vecArgs) { return GmCommandNoArg(GM_WORLD_STATUS, vecArgs); }
// 0x547D30 Stat <name>
int CIFConsole::CmdStat(LVector<LWString>::Type& vecArgs)        { return GmCommandWithNameArg(GM_STAT, vecArgs); }

// 0x547EB0 LoadMonster <code> <count> [CHAMP | GIANT | STRONG]: GM monster spawn (count 1 when not
// numeric, -1 over 255); the rarity: the record's own (3 words), else CHAMP 1, GIANT 4, STRONG 7, 0.
int CIFConsole::CmdLoadMonster(LVector<LWString>::Type& vecArgs)
{
    const size_t nArgs = vecArgs.size();
    if ( nArgs != 3 && nArgs != 4 )
        return 0;
    const SObjectDefinition* pRecord = g_GlobalDataManager.FindObjectRecordByCodeName(vecArgs[1]);
    if ( !pRecord || !IsMonsterType(pRecord->wTypeBits) )
        return 0;
    DWORD dwRefObjId = pRecord->dwID;
    BYTE byCount;
    if ( IsNumericWString(vecArgs[2]) )
    {
        int nCount = 0;
        swscanf_s(Arg(vecArgs, 2), L"%d", &nCount);
        byCount = (nCount <= 255) ? (BYTE)nCount : 0xFF;
    }
    else
    {
        byCount = 1;
    }
    BYTE byRarity = 0;
    if ( vecArgs.size() == 3 )
        byRarity = (BYTE)pRecord->dwRarity;
    if ( vecArgs.size() == 4 )
    {
        if ( !_wcsicmp(Arg(vecArgs, 3), L"CHAMP") )
            byRarity = 1;
        else if ( !_wcsicmp(Arg(vecArgs, 3), L"GIANT") )
            byRarity = 4;
        else if ( !_wcsicmp(Arg(vecArgs, 3), L"STRONG") )
            byRarity = 7;
    }
    if ( BeginNetRequest(OPCODE_GM_COMMAND, FALSE) )
    {
        CMsgStreamBuffer msg(OPCODE_GM_COMMAND);
        msg.BeginWrite();
        msg << (WORD)GM_LOAD_MONSTER << dwRefObjId << byCount << byRarity;
        msg.BeginRead();
        SendNetMessage(&msg);
    }
    return 1;
}

// 0x5481C0 Zoe <code> <count>: GM monster spawn of the "Zoe" kind (count 1 when not numeric, -1 over 255).
int CIFConsole::CmdZoe(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 3 )
        return 0;
    const SObjectDefinition* pRecord = g_GlobalDataManager.FindObjectRecordByCodeName(vecArgs[1]);
    if ( !pRecord || !IsMonsterType(pRecord->wTypeBits) )
        return 0;
    DWORD dwRefObjId = pRecord->dwID;
    BYTE byCount;
    if ( IsNumericWString(vecArgs[2]) )
    {
        int nCount = 0;
        swscanf_s(Arg(vecArgs, 2), L"%d", &nCount);
        byCount = (nCount <= 255) ? (BYTE)nCount : 0xFF;
    }
    else
    {
        byCount = 1;
    }
    if ( BeginNetRequest(OPCODE_GM_COMMAND, FALSE) )
    {
        CMsgStreamBuffer msg(OPCODE_GM_COMMAND);
        msg.BeginWrite();
        msg << (WORD)GM_ZOE << dwRefObjId << byCount;
        msg.BeginRead();
        SendNetMessage(&msg);
    }
    return 1;
}

// 0x5516F0 Zoe2 <code> <count> [<seconds>]: as Zoe; a count over 200 is sent 200 at a time: the
// remainder now, and count / 200 queued "/Zoe2 <code> 200" lines, one per <seconds> (timer 100).
int CIFConsole::CmdZoe2(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() < 3 )
        return 0;
    const SObjectDefinition* pRecord = g_GlobalDataManager.FindObjectRecordByCodeName(vecArgs[1]);
    if ( !pRecord || !IsMonsterType(pRecord->wTypeBits) )
        return 0;
    DWORD dwRefObjId = pRecord->dwID;
    unsigned int nCount;
    if ( IsNumericWString(vecArgs[2]) )
    {
        int nValue = 0;
        swscanf_s(Arg(vecArgs, 2), L"%d", &nValue);
        nCount = (unsigned int)nValue;
        if ( nValue > 200 )
        {
            float fSeconds = 0.0f;
            swscanf_s(Arg(vecArgs, 3), L"%f", &fSeconds);
            const DWORD dwDelayMs = (DWORD)(__int64)(fSeconds * 1000.0);
            const unsigned int nRest = (unsigned int)nValue % 200;
            unsigned int nBatches = (unsigned int)nValue / 200;
            if ( !HasTimer(TIMER_COMMAND_FILE) )
                AddTimer(TIMER_COMMAND_FILE, dwDelayMs);
            wchar_t szBatch[8] = { 0 };
            _itow_s(200, szBatch, 8, 10);
            LWString strBatchLine = LWString(vecArgs[0]) + L" " + vecArgs[1] + L" " + szBatch;
            for ( ; nBatches > 0; --nBatches )
            {
                SConsoleTimedCommand* pCommand = new SConsoleTimedCommand;
                pCommand->dwDelayMs = 0;
                pCommand->strLine = strBatchLine;
                pCommand->dwDelayMs = dwDelayMs;
                m_dequeTimedCommands.push_front(pCommand);
            }
            nCount = nRest;
            if ( !(BYTE)nRest )
            {
                // An exact multiple: send one batch now instead of a zero count.
                nCount = 200;
                if ( SConsoleTimedCommand* pFront = m_dequeTimedCommands.front() )
                    delete pFront;
                m_dequeTimedCommands.pop_front();
            }
        }
    }
    else
    {
        nCount = 1;
    }
    if ( BeginNetRequest(OPCODE_GM_COMMAND, FALSE) )
    {
        CMsgStreamBuffer msg(OPCODE_GM_COMMAND);
        msg.BeginWrite();
        BYTE byCount;
        if ( nCount <= 1 )
            byCount = 1;
        else if ( nCount == 255 )
            byCount = 0xFF;
        else
            byCount = (BYTE)nCount;
        msg << (WORD)GM_ZOE << dwRefObjId << byCount;
        msg.BeginRead();
        SendNetMessage(&msg);
    }
    return 1;
}

// 0x5483C0 MakeItem <code> <count>: GM item creation (an expendable's count limited to 1..its stack).
int CIFConsole::CmdMakeItem(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 3 )
        return 0;
    const SObjectDefinition* pRecord = g_GlobalDataManager.FindObjectRecordByCodeName(vecArgs[1]);
    if ( !pRecord || !STypeID(pRecord->wTypeBits).IsItem() )
        return 0;
    if ( BeginNetRequest(OPCODE_GM_COMMAND, FALSE) )
    {
        CMsgStreamBuffer msg(OPCODE_GM_COMMAND);
        msg.BeginWrite();
        DWORD dwRefObjId = pRecord->dwID;
        unsigned int nValue = 0;
        swscanf_s(Arg(vecArgs, 2), L"%d", &nValue);
        BYTE byCount = (BYTE)nValue;
        if ( STypeID(pRecord->wTypeBits).IsExpendable() )
        {
            const DWORD dwMaxStack = static_cast<const SItemRecord*>(pRecord)->dwExt1C0;
            const unsigned int nAtLeastOne = (nValue <= 1) ? 1 : nValue;
            if ( nAtLeastOne >= dwMaxStack )
                byCount = (BYTE)dwMaxStack;
            else
                byCount = (nValue <= 1) ? 1 : (BYTE)nValue;
        }
        msg << (WORD)GM_MAKE_ITEM << dwRefObjId << byCount;
        msg.BeginRead();
        SendNetMessage(&msg);
    }
    return 1;
}

// 0x5485B0 MoveToUser <name>
int CIFConsole::CmdMoveToUser(LVector<LWString>::Type& vecArgs)  { return GmCommandWithNameArg(GM_MOVE_TO_USER, vecArgs); }

// 0x548730 SetTime <hour>: the game hour (0..23, else 0).
int CIFConsole::CmdSetTime(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 2 || vecArgs[1].empty() )
        return 0;
    unsigned int nHour = 0;
    swscanf_s(Arg(vecArgs, 1), L"%d", &nHour);
    if ( nHour >= 24 )
        nHour = 0;
    if ( BeginNetRequest(OPCODE_GM_COMMAND, FALSE) )
    {
        CMsgStreamBuffer msg(OPCODE_GM_COMMAND);
        msg.BeginWrite();
        msg << (WORD)GM_SET_TIME << (BYTE)nHour;
        msg.BeginRead();
        SendNetMessage(&msg);
    }
    return 1;
}

// 0x5488B0 Ban <name>
int CIFConsole::CmdBan(LVector<LWString>::Type& vecArgs)         { return GmCommandWithNameArg(GM_BAN, vecArgs); }

// 0x5560C0 AddWP <name>: a waypoint at the local player (saved at once); an existing name is refused.
int CIFConsole::CmdAddWaypoint(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 2 || vecArgs[1].empty() )
        return 0;
    if ( m_mapWaypoints.find(vecArgs[1]) == m_mapWaypoints.end() )
    {
        SConsoleWaypoint waypoint;
        waypoint.wRegionId = g_pLocalPlayer->m_wRegionId;
        waypoint.vPos = g_pLocalPlayer->m_vLocalPos;
        waypoint.wAreaId = (WORD)g_pLocalPlayer->GetAreaId();
        m_mapWaypoints.insert(LHashMap<LWString, SConsoleWaypoint>::Type::value_type(vecArgs[1], waypoint));
        wchar_t szText[255];
        swprintf_s(szText, 255, L"New WP : %s", Arg(vecArgs, 1));
        m_pOutputList->AddItem(m_pOutputList->GetContentExtent(), LWString(szText), 0, COLOR_OUTPUT_ECHO);
    }
    else
    {
        m_pOutputList->AddItem(m_pOutputList->GetContentExtent(), LWString(L"Err : Existing WP Name"), 0,
                               COLOR_OUTPUT_ECHO);
    }
    SaveWaypoints();
    return 1;
}

// 0x552CC0 DelWP <name>: delete the waypoint (saved at once).
int CIFConsole::DeleteWaypoint(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 2 || vecArgs[1].empty() )
        return 0;
    LHashMap<LWString, SConsoleWaypoint>::Type::iterator it = m_mapWaypoints.find(vecArgs[1]);
    if ( it == m_mapWaypoints.end() )
    {
        m_pOutputList->AddItem(m_pOutputList->GetContentExtent(), LWString(L"Not Existing WP Name"), 0,
                               COLOR_OUTPUT_ECHO);
    }
    else
    {
        const LWString strName(it->first);
        wchar_t szText[255];
        swprintf_s(szText, 255, L"Deleted WP : %s", strName.c_str());
        m_pOutputList->AddItem(m_pOutputList->GetContentExtent(), LWString(szText), 0, COLOR_OUTPUT_ECHO);
        m_mapWaypoints.erase(it);
    }
    SaveWaypoints();
    return 1;
}

// 0x551BB0 ShowWP: the waypoint count and names.
int CIFConsole::CmdListWaypoints(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 1 )
        return 0;
    wchar_t szText[255];
    swprintf_s(szText, 255, L"Save WP Count : %d", (int)m_mapWaypoints.size());
    m_pOutputList->AddItem(m_pOutputList->GetContentExtent(), LWString(szText), 0, COLOR_OUTPUT_ECHO);
    for ( LHashMap<LWString, SConsoleWaypoint>::Type::iterator it = m_mapWaypoints.begin();
          it != m_mapWaypoints.end(); ++it )
    {
        const LWString strName(it->first);
        swprintf_s(szText, 255, L"WP : %s", strName.c_str());
        m_pOutputList->AddItem(m_pOutputList->GetContentExtent(), LWString(szText), 0, COLOR_OUTPUT_ECHO);
    }
    return 1;
}

// 0x552F00 WP <name>: the GM warp to the waypoint.
int CIFConsole::TeleportToWaypoint(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 2 || vecArgs[1].empty() )
        return 0;
    LHashMap<LWString, SConsoleWaypoint>::Type::iterator it = m_mapWaypoints.find(vecArgs[1]);
    if ( it == m_mapWaypoints.end() )
    {
        m_pOutputList->AddItem(m_pOutputList->GetContentExtent(), LWString(L"Illigal WP Name"), 0,
                               COLOR_OUTPUT_ECHO);
        return 1;
    }
    if ( !BeginNetRequest(OPCODE_GM_COMMAND, FALSE) )
        return 1;
    const SConsoleWaypoint& waypoint = it->second;
    CMsgStreamBuffer msg(OPCODE_GM_COMMAND);
    msg.BeginWrite();
    msg << (WORD)GM_WARP << waypoint.wRegionId;
    msg.WriteBytes(&waypoint.vPos, sizeof(waypoint.vPos));
    msg << waypoint.wAreaId;
    msg.BeginRead();
    SendNetMessage(&msg);
    return 1;
}

// 0x53DD80 Invisible
int CIFConsole::CmdInvisible(LVector<LWString>::Type& vecArgs)   { return GmCommandNoArg(GM_INVISIBLE, vecArgs); }
// 0x53DEA0 Invincible
int CIFConsole::CmdInvincible(LVector<LWString>::Type& vecArgs)  { return GmCommandNoArg(GM_INVINCIBLE, vecArgs); }

// 0x548A30 Instance <a> <b>: two WORDs.
int CIFConsole::CmdInstance(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 3 )
        return 0;
    int nFirst = 0;
    int nSecond = 0;
    swscanf_s(Arg(vecArgs, 1), L"%d", &nFirst);
    swscanf_s(Arg(vecArgs, 2), L"%d", &nSecond);
    if ( BeginNetRequest(OPCODE_GM_COMMAND, FALSE) )
    {
        CMsgStreamBuffer msg(OPCODE_GM_COMMAND);
        msg.BeginWrite();
        msg << (WORD)GM_INSTANCE << (WORD)nFirst << (WORD)nSecond;
        msg.BeginRead();
        SendNetMessage(&msg);
    }
    return 1;
}

// 0x548BF0 MobKill 0|1: kill the selected monster (the flag as a WORD).
int CIFConsole::CmdMobKill(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 2 || vecArgs[1].empty() || !g_pCGInterface )
        return 0;
    DWORD dwTargetId = g_pCGInterface->GetSelectedObjectId();
    if ( !dwTargetId )
        return 0;
    if ( wcscmp(Arg(vecArgs, 1), L"0") && wcscmp(Arg(vecArgs, 1), L"1") )
        return 0;
    int nFlag = 0;
    swscanf_s(Arg(vecArgs, 1), L"%d", &nFlag);
    if ( BeginNetRequest(OPCODE_GM_COMMAND, FALSE) )
    {
        CMsgStreamBuffer msg(OPCODE_GM_COMMAND);
        msg.BeginWrite();
        msg << (WORD)GM_MOB_KILL << dwTargetId << (WORD)nFlag;
        msg.BeginRead();
        SendNetMessage(&msg);
    }
    return 1;
}

// 0x548E30 EventOn <file>: register the event action script.
int CIFConsole::CmdEventOn(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 2 || vecArgs[1].empty() )
        return 0;
    const int bSent = LoadEventActionScript(WideToLString(vecArgs[1].c_str()).c_str());
    wchar_t szText[512];
    swprintf_s(szText, 512, bSent ? L"EventScript Regist : %s -> Send Ok" : L"EventScript Regist : %s -> Send Failed.",
               Arg(vecArgs, 1));
    g_pCGInterface->ShowSystemMessageByType(0, szText);
    return 1;
}

// 0x548FE0 EventOff <file>: only the message (no request).
int CIFConsole::CmdEventOff(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 2 || vecArgs[1].empty() )
        return 0;
    wchar_t szText[512];
    swprintf_s(szText, 512, L"EventScript UnRegist : %s -> Send Ok", Arg(vecArgs, 1));
    g_pCGInterface->ShowSystemMessageByType(0, szText);
    return 1;
}

// 0x5490B0 Window 0|1: the window mode of the next start (HKCU\Software\Joymax\Silkroad "window").
int CIFConsole::SetWindowModeCommand(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 2 )
        return 0;
    const int nMode = _wtol(Arg(vecArgs, 1));
    const wchar_t* pszText;
    if ( nMode == 0 )
        pszText = L"FullScreen Mode(Please Game Restart)";
    else if ( nMode == 1 )
        pszText = L"Window Mode(Please Game Restart)";
    else
        return 0;
    m_pOutputList->AddItem(m_pOutputList->GetContentExtent(), LWString(pszText), 0, COLOR_OUTPUT_DEFAULT);
    WriteRegistryDword(HKEY_CURRENT_USER, "Software\\Joymax\\Silkroad", "window", nMode);
    return 1;
}

// 0x5491E0 RealName <name>
int CIFConsole::CmdRealName(LVector<LWString>::Type& vecArgs)    { return GmCommandWithNameArg(GM_REAL_NAME, vecArgs); }
// 0x549360 LieName <name>
int CIFConsole::CmdLieName(LVector<LWString>::Type& vecArgs)     { return GmCommandWithNameArg(GM_LIE_NAME, vecArgs); }

// 0x5494E0 Warp <region> <x> <y> <z>: move the local player there at once (client side only).
int CIFConsole::CmdWarp(LVector<LWString>::Type& vecArgs)
{
    if ( !g_pLocalPlayer || vecArgs.size() != 5 )
        return 0;
    NavPlace place;
    place.dw00 = 0;
    place.dw04 = 0;
    int nRegion = 0;
    place.x = 0.0f;
    place.y = 0.0f;
    place.z = 0.0f;
    swscanf_s(Arg(vecArgs, 1), L"%d", &nRegion);
    swscanf_s(Arg(vecArgs, 2), L"%f", &place.x);
    swscanf_s(Arg(vecArgs, 3), L"%f", &place.y);
    swscanf_s(Arg(vecArgs, 4), L"%f", &place.z);
    place.wRegionID = (WORD)nRegion;
    g_pGWorld->LoadRegionWithNeighbours((WORD)nRegion, true);
    g_pLocalPlayer->m_movement.ApplyMovementPacket(&place);
    return 1;
}

// 0x549630 CM <section>: send the section of <program directory>ChatString.txt as a GM chat line.
int CIFConsole::CmdChatString(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 2 || vecArgs[1].empty() )
        return 0;
    LString strPath(g_pMainFrame->m_szProgramDir);
    strPath.append("ChatString.txt", 14);
    LWString strText;
    if ( LoadNamedFileSection(strPath, vecArgs[1], &strText) )
    {
        g_pCGInterface->SendChatMessage(3, strText, NULL);
    }
    else
    {
        wchar_t szText[512];
        swprintf_s(szText, 512, L"ChatString Error. -> %s", Arg(vecArgs, 1));
        g_pCGInterface->ShowSystemMessageByType(0, szText);
    }
    return 1;
}

// 0x549810 TextChat <key>: the text of the key as an all-chat line.
int CIFConsole::CmdTextChat(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 2 || vecArgs[1].empty() )
        return 0;
    g_pCGInterface->SendChatMessage(1, *g_TextStringManager.GetText(vecArgs[1]), NULL);
    return 1;
}

// 0x53DFC0 SpawnUnique_All: once per 10 minutes (timer 1).
int CIFConsole::CmdSpawnUniqueAll(LVector<LWString>::Type& vecArgs)
{
    if ( HasTimer(TIMER_SPAWN_UNIQUE) || vecArgs.size() != 1 )
        return 0;
    SendGmCommand(GM_SPAWN_UNIQUE_ALL);
    AddTimer(TIMER_SPAWN_UNIQUE, 600000);
    return 1;
}

// 0x53E0F0 SpawnUnique_Loc: once per 10 minutes (timer 1).
int CIFConsole::CmdSpawnUniqueLoc(LVector<LWString>::Type& vecArgs)
{
    if ( HasTimer(TIMER_SPAWN_UNIQUE) || vecArgs.size() != 1 )
        return 0;
    SendGmCommand(GM_SPAWN_UNIQUE_LOC);
    AddTimer(TIMER_SPAWN_UNIQUE, 600000);
    return 1;
}

// 0x549880 GachaStart: play every gacha coin of the inventory slots the open gacha window lists,
// 250 ms apart (request 0x7118 {NPC id, the chosen reward, slot + 13}).
int CIFConsole::CmdGachaStart(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 1 )
        return 0;
    DWORD dwNpcId = 0;
    CIF_NPCWindow* pNpcWindow = static_cast<CIF_NPCWindow*>(g_pCGInterface->GetNpcWindow());
    dwNpcId = pNpcWindow->GetNpcUniqueId();
    CIFGhaCha* pGhaCha = static_cast<CIFGhaCha*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_GHACHA, true));
    if ( !pGhaCha )
        return 0;
    DWORD dwRewardId = pGhaCha->m_dwSelectedRewardId;
    LVector<CIFSlotWithHelp*>::Type& vecSlots = pGhaCha->m_vecInventorySlots;
    if ( !dwNpcId || !dwRewardId )
        return 0;
    for ( size_t i = 0; i < vecSlots.size(); ++i )
    {
        CIFSlotWithHelp* pSlot = vecSlots[i];
        CSOItem* pItem = pSlot->GetSlotObject();
        if ( !pItem )
            continue;
        const SObjectDefinition* pRecord = pItem->GetRefObjData();
        if ( !STypeID(pRecord->wTypeBits).IsTypeId_3_3_14_1() )
            continue;
        BYTE bySlot = (BYTE)(pSlot->GetSourceSlot() + 13);
        if ( BeginNetRequest(OPCODE_GACHA_PLAY, FALSE) )
        {
            CMsgStreamBuffer msg(OPCODE_GACHA_PLAY);
            msg.BeginWrite();
            msg << dwNpcId << dwRewardId << bySlot;
            msg.BeginRead();
            SendNetMessage(&msg);
        }
        Sleep(250);
    }
    return 1;
}

// 0x549A90 GNColor <r> <g> <b>: the local player's title colour (opaque).
int CIFConsole::CmdGNColor(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 4 )
        return 0;
    const int nRed = _wtol(Arg(vecArgs, 1));
    const int nGreen = _wtol(Arg(vecArgs, 2));
    const int nBlue = _wtol(Arg(vecArgs, 3));
    g_pLocalPlayer->SetTitleColor((((nRed | 0xFFFFFF00) << 8 | nGreen) << 8) | nBlue);
    return 1;
}

// 0x541EC0 IDWrite: the selected player's name (and its length) to the output and an open Notepad.
int CIFConsole::CmdIDWrite(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 1 || !g_pCGInterface )
        return 0;
    CIGIDObject* pObject = CIGIDObject::GetGidObject(g_pCGInterface->GetSelectedObjectId());
    if ( !pObject || !pObject->IsKindOf(&g_CICharactorRuntimeClass) )
        return 0;
    const LWString strName(pObject->m_strName);
    wchar_t szText[256];
    swprintf_s(szText, 256, L"\"%s\" (%d bytes)", strName.c_str(), (int)strName.size());
    m_pOutputList->AddItem(m_pOutputList->GetContentExtent(), LWString(szText), 0, COLOR_OUTPUT_ECHO);
    wcscat_s(szText, 256, L"\r\n");
    PasteToNotepad(WideToLString(szText).c_str());
    return 1;
}

// 0x549BB0 MoveToNPC <name>
int CIFConsole::CmdMoveToNPC(LVector<LWString>::Type& vecArgs)     { return GmCommandWithNameArg(GM_MOVE_TO_NPC, vecArgs); }
// 0x549D30 InitQ <quest>
int CIFConsole::CmdInitQuest(LVector<LWString>::Type& vecArgs)     { return GmCommandWithNameArg(GM_INIT_QUEST, vecArgs); }
// 0x549EB0 CompQ <quest>
int CIFConsole::CmdCompleteQuest(LVector<LWString>::Type& vecArgs) { return GmCommandWithNameArg(GM_COMPLETE_QUEST, vecArgs); }
// 0x54A030 RemoveQ <quest>
int CIFConsole::CmdRemoveQuest(LVector<LWString>::Type& vecArgs)   { return GmCommandWithNameArg(GM_REMOVE_QUEST, vecArgs); }
// 0x53E220 ResetQ
int CIFConsole::CmdResetQuest(LVector<LWString>::Type& vecArgs)    { return GmCommandNoArg(GM_RESET_QUEST, vecArgs); }

// 0x54A1B0 UseSkill <id>: use the skill on the target (as an action key).
int CIFConsole::CmdUseSkill(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 2 || vecArgs[1].empty() || !vecArgs[1].size() )
        return 0;
    const int nSkillId = _wtol(Arg(vecArgs, 1));
    if ( nSkillId )
        g_InterfaceNetSender.RequestActionOnTarget(nSkillId, 1);
    return 1;
}

// 0x54A240 PosTo <rx> <rz> <x> <y> <z>: the GM warp to a position (area id 1).
int CIFConsole::CmdPosTo(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 6 )
        return 0;
    const int nRegionX = _wtol(Arg(vecArgs, 1));
    const int nRegionZ = _wtol(Arg(vecArgs, 2));
    WORD wRegionId = (WORD)((nRegionZ & 0xFF) << 8 | (nRegionX & 0xFF));
    D3DXVECTOR3 vPos;
    vPos.x = (float)_wtof(Arg(vecArgs, 3));
    vPos.y = (float)_wtof(Arg(vecArgs, 4));
    vPos.z = (float)_wtof(Arg(vecArgs, 5));
    if ( BeginNetRequest(OPCODE_GM_COMMAND, FALSE) )
    {
        CMsgStreamBuffer msg(OPCODE_GM_COMMAND);
        msg.BeginWrite();
        msg << (WORD)GM_WARP << wRegionId;
        msg.WriteBytes(&vPos, sizeof(vPos));
        msg << (WORD)1;
        msg.BeginRead();
        SendNetMessage(&msg);
    }
    return 1;
}

// 0x539F40 PutGWndLogTop10: the window statistics into the log.
int CIFConsole::CmdPutGWndLogTop10(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 1 )
        return 0;
    CGWnd::LogWindowStatistics();
    return 1;
}

// The commands without a body any more (return 0).
// 0x537EB0 FlagWorld
int CIFConsole::CmdFlagWorld(LVector<LWString>::Type& vecArgs)  { return 0; }
// 0x537FD0 soloposto
int CIFConsole::CmdSoloPosTo(LVector<LWString>::Type& vecArgs)  { return 0; }
// 0x537FE0 solo
int CIFConsole::CmdSolo(LVector<LWString>::Type& vecArgs)       { return 0; }
// 0x538040 roc
int CIFConsole::CmdRoc(LVector<LWString>::Type& vecArgs)        { return 0; }

// 0x54A4D0 Siege <command> [<a> [<b>]] (fortress war servers): the siege-manager message: a structure
// command (build / upgrade / repair / gate) or a war / tax / request state change.
int CIFConsole::CmdSiege(LVector<LWString>::Type& vecArgs)
{
    if ( !g_Game.m_settings.nGameType )
        return 0;
    if ( vecArgs.size() > 4 )
        return 0;
    DWORD dwParam1 = 0;
    BYTE byGateMode = 0;
    DWORD bValid = 0;
    if ( vecArgs.size() >= 3 )
    {
        swscanf_s(Arg(vecArgs, 2), L"%d", &dwParam1);
        if ( vecArgs.size() == 4 )
        {
            int nGateMode = 0;
            swscanf_s(Arg(vecArgs, 3), L"%d", &nGateMode);
            byGateMode = (BYTE)nGateMode;
        }
    }
    struct SSiegeCommand
    {
        const wchar_t* pszKey;   // a text key, or the literal name for the gate
        bool           bKey;
        BYTE           byKind;
    };
    static const SSiegeCommand s_aCommands[] =
    {
        { L"SR_IMPLE_COMMAND_SIEGE_STRUCTURE_BUILD",   true,  10 },
        { L"SR_IMPLE_COMMAND_SIEGE_STRUCTURE_UPGRADE", true,  11 },
        { L"SR_IMPLE_COMMAND_SIEGE_STRUCTURE_REPAIR",  true,  12 },
        { L"GATE",                                     false, 21 },
        { L"SR_IMPLE_COMMAND_SIEGE_STARTWAR",          true,  1 },
        { L"SR_IMPLE_COMMAND_SIEGE_ENDWAR",            true,  2 },
        { L"SR_IMPLE_COMMAND_SIEGE_STARTTAX",          true,  3 },
        { L"SR_IMPLE_COMMAND_SIEGE_ENDTAX",            true,  4 },
        { L"SR_IMPLE_COMMAND_SIEGE_STARTREQ",          true,  5 },
        { L"SR_IMPLE_COMMAND_SIEGE_ENDREQ",            true,  6 }
    };
    BYTE byKind = 0;
    for ( int i = 0; i < _countof(s_aCommands); ++i )
    {
        const wchar_t* pszName = s_aCommands[i].bKey ? g_TextStringManager.GetText(s_aCommands[i].pszKey)->c_str()
                                                     : s_aCommands[i].pszKey;
        if ( !_wcsicmp(Arg(vecArgs, 1), pszName) )
        {
            if ( s_aCommands[i].byKind == 21 && byGateMode )
                byGateMode = 2;
            byKind = s_aCommands[i].byKind;
            bValid = 1;
        }
    }
    if ( !bValid )
    {
        g_pCGInterface->ShowSystemMessageByType(0, L"SiegeManager MSG Send - Failed.");
        return 0;
    }
    if ( BeginNetRequest(OPCODE_GM_COMMAND, FALSE) )
    {
        CMsgStreamBuffer msg(OPCODE_GM_COMMAND);
        msg.BeginWrite();
        switch ( byKind )
        {
        case 1: case 2: case 3: case 4: case 5: case 6:
            msg << (WORD)GM_SIEGE_STATE << byKind;
            break;
        case 11:
        case 21:
            msg << (WORD)GM_SIEGE_STRUCTURE << byKind << bValid << dwParam1 << byGateMode;
            break;
        default:
            msg << (WORD)GM_SIEGE_STRUCTURE << byKind << bValid << dwParam1;
            break;
        }
        msg.BeginRead();
        SendNetMessage(&msg);
    }
    g_pCGInterface->ShowSystemMessageByType(0, L"SiegeManager MSG Send - Ok.");
    return 1;
}

// 0x539F80 Script_Release (with the script log box): delete the console's script window.
int CIFConsole::CmdScriptRelease(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 1 || !g_pScriptLogTextBox )
        return 0;
    CGWnd::ScheduleWindowDelete(g_pConsoleScriptReleaseWnd);
    return 1;
}

// 0x54AAB0 Script <file>: drop every script window and run the script file in a new one.
int CIFConsole::CmdScript(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 2 || vecArgs[1].empty() )
        return 0;
    CGScript::DestroyAllScripts();
    RECT rc = { 0, 0, 0, 0 };
    CGScript* pScript = static_cast<CGScript*>(
        CGWnd::CreateWnd(g_pMainFrame->m_pProcess, &g_CGScriptRuntimeClass, &rc, 0, 0));
    const LString strPath(WideToLString(vecArgs[1]).c_str());
    if ( !pScript->ExecuteScriptFile(strPath, NULL) )
        CGScript::DestroyAllScripts();
    g_pConsoleScriptWnd = pScript;
    return 1;
}

// 0x539FD0 Script_ErrMsg: the script log box (500 lines, 21 shown, bottom-aligned) with its scroll
// bar, shown (once).
int CIFConsole::CmdScriptErrMsg(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 1 || g_pScriptLogTextBox )
        return 0;
    RECT rcBox;
    SetRect(&rcBox, 25, 200, 300, 300);
    g_pScriptLogTextBox = static_cast<CIFTextBox*>(
        CGWnd::CreateWnd(g_pCGInterface, &g_CIFTextBoxRuntimeClass, &rcBox, 0, 0));
    g_pScriptLogTextBox->SetLayoutValue2(0);
    g_pScriptLogTextBox->SetLayoutValue1(0);
    g_pScriptLogTextBox->SetVisible(1);
    g_pScriptLogTextBox->SetRowHeight(14);
    g_pScriptLogTextBox->m_nMaxItems = 500;
    g_pScriptLogTextBox->m_nMaxVisibleRows = 21;
    g_pScriptLogTextBox->m_bBottomAlign = 1;
    g_pScriptLogTextBox->SetIndentWrappedLines(1);
    RECT rcScroll;
    SetRect(&rcScroll, 2, 220, 22, 240);
    CIFVerticalScroll* pScroll = static_cast<CIFVerticalScroll*>(
        CGWnd::CreateWnd(g_pCGInterface, &g_CIFVerticalScrollRuntimeClass, &rcScroll, 0, 0));
    pScroll->SetDrawTrack(0);
    pScroll->ScrollBy(999);
    g_pScriptLogTextBox->SetScrollBar(pScroll);
    return 1;
}

// 0x53A150 Script_Clear: empty the script log box.
int CIFConsole::CmdScriptClear(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 1 || !g_pScriptLogTextBox )
        return 0;
    g_pScriptLogTextBox->Clear();
    g_pScriptLogTextBox->UpdateScrollBar(1);
    return 1;
}

// 0x53A1B0 Script_Show: show / hide the script log box.
int CIFConsole::CmdScriptShow(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 1 || !g_pScriptLogTextBox )
        return 0;
    g_pScriptLogTextBox->SetVisible(g_pScriptLogTextBox->IsVisible() == 1 ? 0 : 1);
    return 1;
}

// 0x53A220 Reg_Draw: create / destroy the region drawer entity (CIFConsoleObj).
int CIFConsole::CmdRegDraw(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 1 )
        return 0;
    if ( g_pConsoleRegionDrawer )
    {
        g_pEntityManager->DestroyEntity(g_pConsoleRegionDrawer);
        g_pConsoleRegionDrawer = NULL;
    }
    else
    {
        g_pConsoleRegionDrawer = g_pEntityManager->CreateEntity(&g_CIFConsoleObjRuntimeClass, NULL);
    }
    return 1;
}

// 0x53A290 Liner_Clear: drop the debug grid.
int CIFConsole::CmdLinerClear(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 1 )
        return 0;
    // The pointer is cleared (the original keeps it, so the destructor or another Liner_Clear frees
    // it again).
    delete[] m_pDebugVertices;
    m_pDebugVertices = NULL;
    m_bDebugGrid = 0;
    return 1;
}

// 0x54AC40 Liner_Draw [<step>]: a 40 x 40 cell grid of <step> (default 50) units around the local
// player, 3 units above its height, shaded by row, as 3200 wireframe triangles (once until cleared).
int CIFConsole::BuildTerrainDebugTriangles(LVector<LWString>::Type& vecArgs)
{
    const size_t nArgs = vecArgs.size();
    if ( nArgs != 1 && nArgs != 2 )
        return 0;
    if ( !g_pLocalPlayer || m_bDebugGrid )
        return 0;
    int nStep = 50;
    if ( nArgs == 2 )
    {
        if ( !vecArgs[1].size() )
            return 0;
        nStep = _wtol(Arg(vecArgs, 1));
    }
    enum { GRID_CELLS = 40, GRID_POINTS = GRID_CELLS + 1 };
    const int nCenterY = (int)g_pLocalPlayer->m_vLocalPos.y;
    const int nStartX = (int)g_pLocalPlayer->m_vLocalPos.x - 20 * nStep;
    const int nStartZ = (int)g_pLocalPlayer->m_vLocalPos.z - 20 * nStep;
    m_pDebugVertices = new SConsoleDebugVertex[GRID_CELLS * GRID_CELLS * 6];
    SConsoleDebugVertex* pGrid = new SConsoleDebugVertex[GRID_POINTS * GRID_POINTS];
    // The original clears only the first 0x6910 bytes of the triangle buffer (the grid's size).
    memset(m_pDebugVertices, 0, GRID_POINTS * GRID_POINTS * sizeof(SConsoleDebugVertex));

    // The grid points: alpha 0x64, green 0xFF, red = blue = the row shade.
    const float fY = (float)(nCenterY + 3);
    int nZ = nStartZ;
    for ( int nRow = 0; nRow < GRID_POINTS; ++nRow )
    {
        // The shade term of the original's strength-reduced loop: 255 for the first two rows, then
        // ~((255 * (row - 1) - 1) / 40).
        const int nShade = (nRow == 0) ? 0 : (255 * (nRow - 1) - 1) / 40;
        const BYTE byShade = (BYTE)(-1 - nShade);
        int nX = nStartX;
        for ( int nCol = 0; nCol < GRID_POINTS; ++nCol )
        {
            SConsoleDebugVertex& point = pGrid[nRow * GRID_POINTS + nCol];
            point.x = (float)nX;
            point.y = fY;
            point.z = (float)nZ;
            point.dwColor = byShade | (byShade << 16) | 0x6400FF00;
            nX += nStep;
        }
        nZ += nStep;
    }
    // Two triangles per cell: (r,c) (r+1,c) (r,c+1) and (r,c+1) (r+1,c) (r+1,c+1).
    SConsoleDebugVertex* pOut = m_pDebugVertices;
    for ( int nRow = 0; nRow < GRID_CELLS; ++nRow )
    {
        for ( int nCol = 0; nCol < GRID_CELLS; ++nCol )
        {
            const SConsoleDebugVertex& near0 = pGrid[nRow * GRID_POINTS + nCol];
            const SConsoleDebugVertex& near1 = pGrid[nRow * GRID_POINTS + nCol + 1];
            const SConsoleDebugVertex& far0  = pGrid[(nRow + 1) * GRID_POINTS + nCol];
            const SConsoleDebugVertex& far1  = pGrid[(nRow + 1) * GRID_POINTS + nCol + 1];
            *pOut++ = near0;
            *pOut++ = far0;
            *pOut++ = near1;
            *pOut++ = near1;
            *pOut++ = far0;
            *pOut++ = far1;
        }
    }
    m_nDebugTriangles = GRID_CELLS * GRID_CELLS * 2;
    delete[] pGrid;
    m_bDebugGrid = 1;
    return 1;
}

// 0x556310 Script_Object_Create <name>: a script character at the local player.
int CIFConsole::CmdScriptObjectCreate(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 2 || vecArgs[1].empty() )
        return 0;
    SpawnMobAtPlayer(vecArgs[1]);
    return 1;
}

// 0x551E40 Script_Object_Del <name>: remove that script character (its name stays mapped).
int CIFConsole::CmdScriptObjectDel(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 2 || vecArgs[1].empty() )
        return 0;
    LHashMap<LWString, int>::Type::iterator it = g_mapConsoleScriptObjects.find(vecArgs[1]);
    if ( it != g_mapConsoleScriptObjects.end() )
        g_ICScriptObjManager.RemoveObjectByKey(it->second, 0);
    return 1;
}

// 0x555B90
int CIFConsole::SpawnMobAtPlayer(const LWString& strName)
{
    int nKey = -1;
    CICScriptObj* pObject = g_ICScriptObjManager.CreateScriptObject(&nKey);
    if ( !pObject )
        return 0;
    g_mapConsoleScriptObjects.insert(LHashMap<LWString, int>::Type::value_type(strName, nKey));
    const LWString strCodeName(L"MOB_CH_MANGNYANG");
    // The yaw is in radians already (the original converts it from degrees again), and a failed set-up
    // ends here (the original still sets up the removed object).
    const bool bFailed = pObject->SetupScriptCharacter(strCodeName, g_pLocalPlayer->m_wRegionId,
                                                      &g_pLocalPlayer->m_vLocalPos,
                                                      g_pLocalPlayer->m_fYaw, 1.0f) == 0;
    if ( bFailed )
    {
        LHashMap<LWString, int>::Type::iterator it = g_mapConsoleScriptObjects.find(strName);
        if ( it != g_mapConsoleScriptObjects.end() )
        {
            g_ICScriptObjManager.RemoveObjectByKey(it->second, 0);
            g_mapConsoleScriptObjects.erase(it);
        }
        return 1;
    }
    pObject->m_movement.SetTargetHeading(g_pLocalPlayer->m_fYaw);
    pObject->m_movement.SetHeadingImmediate(g_pLocalPlayer->m_fYaw);
    pObject->SetName(&strName, 1);
    pObject->m_dwUnknown464 &= ~2u;   // inlined 0x9C7AA0
    return 1;
}

// 0x556370 Object_Create <name> <code> <rx> <rz> <x> <y> <z> <angle> <scale>: a scripted character
// view of the code name, kept by name.
int CIFConsole::CmdObjectCreate(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 10 )
        return 0;
    const LWString strName(Arg(vecArgs, 1));
    const LWString strCodeName(Arg(vecArgs, 2));
    const WORD wRegionId = (WORD)(((BYTE)_wtol(Arg(vecArgs, 4)) << 8) | (BYTE)_wtol(Arg(vecArgs, 3)));
    D3DXVECTOR3 vPos;
    vPos.x = (float)_wtof(Arg(vecArgs, 5));
    vPos.y = (float)_wtof(Arg(vecArgs, 6));
    vPos.z = (float)_wtof(Arg(vecArgs, 7));
    const float fAngle = (float)_wtof(Arg(vecArgs, 8));
    const float fScale = (float)_wtof(Arg(vecArgs, 9));
    CCharacterData* pData = g_GlobalDataManager.FindCharacterDataByCodeName(strCodeName);
    CICharactor* pCharactor = CGScript::SetupScriptCharacterView(pData->GetRecord()->dwID, &wRegionId, &vPos,
                                                                 fAngle, fScale);
    if ( !pCharactor )
        return 0;
    pCharactor->SetName(&strName, 1);
    m_mapScriptCharacters.insert(LHashMap<LWString, CICharactor*>::Type::value_type(strName, pCharactor));
    pCharactor->AddRenderFlags(CIObject::RENDER_NO_CULL);
    return 1;
}

// 0x553100 Object_Delete <name>
int CIFConsole::DeleteDebugObject(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 2 || vecArgs[1].empty() )
        return 0;
    LHashMap<LWString, CICharactor*>::Type::iterator it = m_mapScriptCharacters.find(LWString(Arg(vecArgs, 1)));
    if ( it != m_mapScriptCharacters.end() )
    {
        CICharactor* pCharactor = it->second;
        if ( g_pEntityManager->FindEntity(pCharactor->m_dwEntityId) )
            g_pEntityManager->DeferEntityRemoval(pCharactor);
        m_mapScriptCharacters.erase(it);
    }
    return 1;
}

// 0x553250 Object_Ani <name> <animation> <blend>
int CIFConsole::CmdObjectAni(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 4 )
        return 0;
    const LWString strName(Arg(vecArgs, 1));
    const LWString strAnimation(Arg(vecArgs, 2));
    const float fBlend = (float)_wtof(Arg(vecArgs, 3));
    const int nAnimation = g_ICScriptObjManager.GetAnimationID(strAnimation);
    if ( nAnimation == -1 )
        return 0;
    LHashMap<LWString, CICharactor*>::Type::iterator it = m_mapScriptCharacters.find(LWString(strName.c_str()));
    if ( it == m_mapScriptCharacters.end() )
        return 0;
    it->second->PlayAnimation(nAnimation, 200, 200, 0, fBlend, 1.0f);
    return 1;
}

// 0x53A2E0 Script_ReleaseDebug: toggle the script errors in the chat window.
int CIFConsole::CmdScriptReleaseDebug(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 1 )
        return 0;
    CGScript::s_bEchoErrorsToChat = !CGScript::s_bEchoErrorsToChat;
    return 1;
}

// 0x54B4F0 Script_CW_Export <file>: save the camera tool's path as a camera script.
int CIFConsole::CmdScriptCWExport(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 2 || vecArgs[1].empty() )
        return 0;
    if ( CIFCameraDataWnd* pDataWnd = g_pCGInterface->m_pCameraDataWnd )
        pDataWnd->GetCameraObject()->GetScenario()->SaveScript(&vecArgs[1]);
    return 1;
}

// 0x54B570 Dump_Msg <file>: a request from a UTF-16 dump: "MSGID...:<hex>" lines add up the opcode,
// the other lines carry decimal bytes from their fifth word on. Queued when the opcode is not 0.
int CIFConsole::CmdDumpMsg(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 2 || vecArgs[1].empty() )
        return 0;
    const LString strPath = WideToLString(vecArgs[1]);
    wchar_t* pszText = NULL;
    DWORD nChars = 0;
    if ( CGScript::LoadUtf16TextFile(&pszText, &nChars, strPath) != 1 )
        return 0;
    DWORD dwOpcode = 0;
    CMsgStreamBuffer* pMsg = new CMsgStreamBuffer;
    pMsg->BeginWrite();
    CStringLineReaderW reader(TRUE, TRUE);
    reader.Attach(pszText, (int)nChars);
    STRING_SEPARATORS_W separators;
    separators.Add(L' ', 0);
    separators.Add(L'\t', 0);
    for ( CStringProcessW* pLine = reader.NextNonEmptyLine(); pLine; pLine = reader.NextNonEmptyLine() )
    {
        LWString strToken;
        pLine->ReadToken(&strToken, &separators, true, false);
        if ( wcsncmp(strToken.c_str(), L"MSGID", 5) )
        {
            pLine->ReadToken(&strToken, &separators, true, false);
            pLine->ReadToken(&strToken, &separators, true, false);
            pLine->ReadToken(&strToken, &separators, true, false);
            while ( strToken.size() )
            {
                const BYTE byValue = (BYTE)_wtol(strToken.c_str());
                pMsg->WriteBytes(&byValue, 1);
                pLine->ReadToken(&strToken, &separators, true, false);
            }
            continue;
        }
        const LWString::size_type nColon = strToken.find(L":", 0, 1);
        if ( nColon == LWString::npos )
            continue;
        strToken = strToken.substr(nColon + 1, strToken.size() - nColon - 1);
        DWORD dwValue = 0;
        if ( !ParsePrefixedWideHexString(&strToken, &dwValue) )
            break;
        dwOpcode += dwValue;
    }
    pMsg->m_wMsgID = (WORD)dwOpcode;
    pMsg->BeginRead();
    if ( (WORD)dwOpcode )
        g_Game.m_clientMsg.QueueMessage(pMsg);
    else
        delete pMsg;
    delete[] pszText;
    return 1;
}

// 0x53A330 ClearScript
int CIFConsole::CmdClearScript(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 1 )
        return 0;
    CGScript::DestroyAllScripts();
    return 1;
}

// 0x542080 AddRallyPoint: append "region,(x,y,z)" to RallyPoint.txt next to the executable.
int CIFConsole::CmdAddRallyPoint(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 1 )
        return 0;
    char szLine[512];
    StringCchPrintfA(szLine, 512, "%d,(%.1f,%.1f,%.1f)\r\n", g_pLocalPlayer->m_wRegionId,
                     (double)g_pLocalPlayer->m_vLocalPos.x, (double)g_pLocalPlayer->m_vLocalPos.y,
                     (double)g_pLocalPlayer->m_vLocalPos.z);
    char szModule[MAX_PATH];
    GetModuleFileNameA(NULL, szModule, MAX_PATH);
    const LString strModule(szModule);
    const LString::size_type nSlash = strModule.rfind('\\');
    if ( nSlash == LString::npos )
        return 0;
    memcpy(szModule, strModule.c_str(), nSlash);
    szModule[nSlash] = 0;
    char szFile[MAX_PATH];
    StringCchPrintfA(szFile, MAX_PATH, "%s\\RallyPoint.txt", szModule);
    LWString strEcho;
    MultiToWide(szLine, &strEcho);
    g_pCGInterface->ShowSystemMessageByType(0, strEcho.c_str());
    AppendTextToFile(szFile, szLine);
    return 1;
}

// 0x53A370 ChatClear: empty the general chat board.
int CIFConsole::CmdChatClear(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 1 )
        return 0;
    g_pCGInterface->m_dw7D8 = 0;
    CIFChatViewer* pChat = static_cast<CIFChatViewer*>(g_pCGInterface->GetChatViewer());
    while ( pChat->m_apBoards[0]->GetContentExtent() > 0 )
        pChat->m_apBoards[0]->DeleteItem(0);
    return 1;
}

// 0x53A430 TimeOff: the interface keeps the local time (time packets ignored).
int CIFConsole::CmdTimeOff(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 1 )
        return 0;
    g_pCGInterface->m_by7CD = 1;
    return 1;
}

// 0x53A480 TimeOn: the server's local time again.
int CIFConsole::CmdTimeOn(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 1 )
        return 0;
    g_pCGInterface->m_by7CD = 0;
    return 1;
}

// 0x54BA30 Time <hours>: restart the local clock at that hour (0..24) of the mission day.
int CIFConsole::CmdTime(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 2 || vecArgs[1].empty() )
        return 0;
    float fHours = (float)_wtof(Arg(vecArgs, 1));
    if ( fHours < 0.0f )
        fHours = 0.0f;
    else if ( fHours > 24.0f )
        fHours = 24.0f;
    // The current process is the game screen (the mission): its local real time and day.
    const CPSMission* pProcess = static_cast<const CPSMission*>(g_pMainFrame->m_pProcess);
    g_Game.m_settings.timeCheck.InitTimer(pProcess->m_dwLocalRealTime, pProcess->m_wLocalDay,
                         (int)fHours, (int)(60.0f * fHours) % 60, 0);
    return 1;
}

// 0x53A4D0 Day
int CIFConsole::CmdDay(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 1 )
        return 0;
    g_World.SetTimeOfDay(0.5f, 1);
    return 1;
}

// 0x53A520 Night
int CIFConsole::CmdNight(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 1 )
        return 0;
    g_World.SetTimeOfDay(1.0f, 1);
    return 1;
}

// 0x54BB30 Rain <0..255>: the interface keeps the weather; rain of that amount.
int CIFConsole::CmdRain(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 2 || vecArgs[1].empty() )
        return 0;
    g_pCGInterface->m_by7CC = 1;
    int nAmount = _wtol(Arg(vecArgs, 1));
    if ( nAmount >= 255 )
        nAmount = 255;
    else if ( nAmount <= 0 )
        nAmount = 0;
    g_World.SetOption(WORLD_OPTION_WEATHER_KIND, WEATHER_RAIN);
    g_World.SetOption(WORLD_OPTION_WEATHER_AMOUNT, nAmount);
    return 1;
}

// 0x54BBF0 Snow <0..255>: the interface keeps the weather; snow of that amount.
int CIFConsole::CmdSnow(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 2 || vecArgs[1].empty() )
        return 0;
    g_pCGInterface->m_by7CC = 1;
    int nAmount = _wtol(Arg(vecArgs, 1));
    if ( nAmount >= 255 )
        nAmount = 255;
    else if ( nAmount <= 0 )
        nAmount = 0;
    g_World.SetOption(WORLD_OPTION_WEATHER_KIND, WEATHER_SNOW);
    g_World.SetOption(WORLD_OPTION_WEATHER_AMOUNT, nAmount);
    return 1;
}

// 0x53A570 Clear: clear weather; the server's weather again.
int CIFConsole::CmdClearWeather(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 1 )
        return 0;
    g_pCGInterface->m_by7CC = 0;
    g_World.SetOption(WORLD_OPTION_WEATHER_KIND, WEATHER_CLEAR);
    g_World.SetOption(WORLD_OPTION_WEATHER_AMOUNT, 255);
    return 1;
}

// 0x53A5E0 Frame: toggle the debug overlay.
int CIFConsole::CmdFrame(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 1 )
        return 0;
    g_pMainFrame->m_bShowDebugInfo = !g_pMainFrame->m_bShowDebugInfo;
    return 1;
}

// 0x53A630 Cursor: toggle the mouse cursor.
int CIFConsole::CmdCursor(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 1 )
        return 0;
    g_pControler->ShowCursor(g_pControler->m_bShowCursor == 0);
    return 1;
}

// 0x53A680 ID: toggle the character titles and names.
int CIFConsole::CmdShowLabels(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 1 )
        return 0;
    g_bShowCharacterLabels = !g_bShowCharacterLabels;
    return 1;
}

// 0x53A6D0 .. 0x53A900 Wire / Ground / Sky / MapObj / Char / Lod: toggle world draw option 18 .. 23.
namespace
{
    int ToggleWorldOption(LVector<LWString>::Type& vecArgs, UINT nOption)
    {
        if ( vecArgs.size() != 1 )
            return 0;
        g_World.SetOption(nOption, g_World.IsOptionEnabled(nOption) == 0);
        return 1;
    }
}
// 0x53A6D0
int CIFConsole::CmdWire(LVector<LWString>::Type& vecArgs)   { return ToggleWorldOption(vecArgs, 18); }
// 0x53A740
int CIFConsole::CmdGround(LVector<LWString>::Type& vecArgs) { return ToggleWorldOption(vecArgs, 19); }
// 0x53A7B0
int CIFConsole::CmdSky(LVector<LWString>::Type& vecArgs)    { return ToggleWorldOption(vecArgs, 20); }
// 0x53A820
int CIFConsole::CmdMapObj(LVector<LWString>::Type& vecArgs) { return ToggleWorldOption(vecArgs, 21); }
// 0x53A890
int CIFConsole::CmdChar(LVector<LWString>::Type& vecArgs)   { return ToggleWorldOption(vecArgs, 22); }
// 0x53A900
int CIFConsole::CmdLod(LVector<LWString>::Type& vecArgs)    { return ToggleWorldOption(vecArgs, 23); }

// 0x54BCB0 Item <slot>: use the inventory item of the slot (0..127).
int CIFConsole::CmdItem(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 2 || vecArgs[1].empty() )
        return 0;
    const unsigned int nSlot = (unsigned int)_wtol(Arg(vecArgs, 1));
    if ( nSlot == (unsigned int)-1 || nSlot >= 0x80 )
        return 0;
    g_pCGInterface->SendUseItemPacket((int)nSlot, -1, -1);
    return 1;
}

// 0x54BD40 SetSpeed <n>: the run speed 10 * n (10..500) of the local player or its ride.
int CIFConsole::CmdSetSpeed(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 2 || vecArgs[1].empty() )
        return 0;
    unsigned int nSpeed = 10 * _wtol(Arg(vecArgs, 1));
    if ( nSpeed > 500 )
        nSpeed = 500;
    else if ( nSpeed < 10 )
        nSpeed = 10;
    CICharactor* pMover = g_pLocalPlayer->GetRideObject();
    if ( !pMover )
        pMover = g_pLocalPlayer;
    pMover->m_movement.afSpeed[1] = (float)nSpeed;
    return 1;
}

// 0x53A970 Zoom: toggle the mouse-wheel zoom.
int CIFConsole::CmdZoom(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 1 )
        return 0;
    g_pCGInterface->m_bWheelEnabled = !g_pCGInterface->m_bWheelEnabled;
    return 1;
}

// 0x542300 Camera: toggle the free camera tool (its key window and main window).
int CIFConsole::CmdCamera(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 1 )
        return 0;
    g_pCGInterface->m_bCameraFlag3CE = !g_pCGInterface->m_bCameraFlag3CE;
    CIFCameraDataWnd* pDataWnd = g_pCGInterface->m_pCameraDataWnd;
    CIFCameraDataMainWnd* pMainWnd = g_pCGInterface->m_pCameraDataMainWnd;
    wchar_t szText[256];
    if ( g_pCGInterface->m_bCameraFlag3CE )
    {
        if ( pDataWnd )
        {
            CGWnd::DestroyWnd(pDataWnd);
            CGWnd::DestroyWnd(pMainWnd);
        }
        RECT rcData = { 0, 0, 400, 200 };
        pDataWnd = static_cast<CIFCameraDataWnd*>(
            CGWnd::CreateWnd(g_pCGInterface, &g_CIFCameraDataWndRuntimeClass, &rcData, 9000000, 0));
        pDataWnd->SetPrimaryTextureName(LString("interface\\option\\opt_camera.ddj"), 0, 0);
        RECT rcMain = { 0, 0, 150, 120 };
        pMainWnd = static_cast<CIFCameraDataMainWnd*>(
            CGWnd::CreateWnd(g_pCGInterface, &g_CIFCameraDataMainWndRuntimeClass, &rcMain, 9000001, 0));
        pMainWnd->SetPrimaryTextureName(LString("interface\\option\\opt_camera.ddj"), 0, 0);
        pMainWnd->SetCameraObject(pDataWnd->GetCameraObject());
        g_pCGInterface->m_by3CC = 1;   // inline 0x78DB40
        swprintf_s(szText, 256, L"Free Camera On");
    }
    else
    {
        // Back to the region the tool's camera is in, with the game camera there.
        WORD wRegionId = 0;
        pDataWnd->GetCameraObject()->GetCameraPose(&wRegionId,
                                                   &g_pMainFrame->m_Camera.vLookAt, &g_pMainFrame->m_Camera.fPitch);
        g_World.SetCurrentRegion(wRegionId);
        CGWnd::DestroyWnd(pDataWnd);
        pDataWnd = NULL;
        CGWnd::DestroyWnd(pMainWnd);
        g_pCGInterface->m_bCameraFlag3CD = 0;
        pMainWnd = NULL;
        g_pCGInterface->m_by3CC = 1;   // inline 0x78DB40
        swprintf_s(szText, 256, L"Free Camera Off");
        g_pCGInterface->UpdateFollowCamera();
    }
    g_pCGInterface->ShowSystemMessageByType(0, szText);
    g_pCGInterface->m_pCameraDataWnd = pDataWnd;
    g_pCGInterface->m_pCameraDataMainWnd = pMainWnd;
    return 1;
}

// 0x53A9C0 CameraCol: camera collision on.
int CIFConsole::CmdCameraCol(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 1 )
        return 0;
    g_pCGInterface->m_by3CC = 1;   // inline 0x78DB40
    return 1;
}

// 0x53AA10 CWClear: clear the camera tool's path and stop it.
int CIFConsole::CmdCWClear(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 1 )
        return 0;
    g_pCGInterface->m_pCameraDataWnd->GetCameraObject()->GetScenario()->Clear();
    g_pCGInterface->m_bCameraFlag3CD = 0;
    return 1;
}

// 0x537F40 CWGo (camera tool open): play the camera tool's path.
int CIFConsole::CmdCWGo(LVector<LWString>::Type& vecArgs)
{
    if ( !g_pCGInterface->m_bCameraFlag3CE )
        return 0;
    if ( !g_pCGInterface->m_pCameraDataWnd->GetCameraObject()->GetScenario()->Rebuild() )
        return 0;
    g_pCGInterface->m_bCameraFlag3CD = 1;
    return 1;
}

// 0x53AA70 CWStop
int CIFConsole::CmdCWStop(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 1 )
        return 0;
    g_pCGInterface->m_bCameraFlag3CD = 0;
    return 1;
}

// 0x54BE40 CS <n>: the camera motion speed (1..500).
int CIFConsole::CmdCS(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 2 || vecArgs[1].empty() )
        return 0;
    unsigned int nSpeed = (unsigned int)_wtol(Arg(vecArgs, 1));
    if ( !nSpeed )
        nSpeed = 1;
    else if ( nSpeed > 500 )
        nSpeed = 500;
    g_pCGInterface->m_f7D0 = (float)nSpeed;
    return 1;
}

// 0x54BEF0 Snd [<file>]: only that sound file plays (no argument: all again).
int CIFConsole::CmdSnd(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() == 1 )
    {
        g_pSoundBody->SetSoundSoloFilter(NULL);
        return 1;
    }
    if ( vecArgs.size() != 2 || !vecArgs[1].size() )
        return 0;
    const LString strFile = WideToLString(vecArgs[1]);
    g_pSoundBody->SetSoundSoloFilter(strFile.c_str());
    return 1;
}

// 0x54F6B0 setservertime <year> <month> <day> [<hour> [<minute> [<second>]]]: lock the server clock
// at that date.
int CIFConsole::CmdSetServerTime(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() > 7 || vecArgs.size() < 4 )
        return 0;
    int anValue[6] = { 0, 0, 0, 0, 0, 0 };
    int* pValue = anValue;
    for ( LVector<LWString>::Type::iterator it = vecArgs.begin() + 1; it != vecArgs.end(); ++it )
        *pValue++ = _wtol(it->c_str());
    struct tm time;
    time.tm_year = anValue[0] - 1900;
    time.tm_wday = 0;
    time.tm_yday = 0;
    time.tm_isdst = 0;
    time.tm_hour = anValue[3];
    time.tm_mon = anValue[1] - 1;
    time.tm_mday = anValue[2];
    time.tm_min = anValue[4];
    time.tm_sec = anValue[5];
    _mktime32(&time);
    g_Game.SetServerTimeBase(&time);
    g_Game.ResetServerTimeBase();
    g_Game.m_by931 = 1;   // inline 0x834DD0
    return 1;
}

// 0x537F90 unlockservertime
int CIFConsole::CmdUnlockServerTime(LVector<LWString>::Type& vecArgs)
{
    g_Game.m_by931 = 0;   // inline 0x834DD0
    return 1;
}

// 0x542580 showservertime: the server date and whether it is locked.
int CIFConsole::CmdShowServerTime(LVector<LWString>::Type& vecArgs)
{
    LString strState("");
    LString strText("");
    struct tm time;
    memset(&time, 0, sizeof(time));
    g_Game.GetCurrentServerTime(&time);
    char szDate[259];
    asctime_s(szDate, 259, &time);
    if ( g_Game.m_by931 == 1 )   // inline 0x834DE0
        strState.assign(" [LOCKED]", 9);
    else
        strState.assign(" [UNLOCKED]", 11);
    strText.assign("ServerTime ", 11);
    strText.append(szDate, strlen(szDate));
    strText.append(strState, 0, LString::npos);
    if ( g_pCGInterface )
        g_pCGInterface->ShowSystemMessageByType(0, MultiToLWString(strText).c_str());
    return 1;
}

// 0x54C010 SetOptimizeCloth <n>: the local player's OptimizeCloth attachment.
int CIFConsole::CmdSetOptimizeCloth(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 2 || !g_pLocalPlayer || !g_pLocalPlayer->m_pAnimation )
        return 0;
    const int nAttachment = atol(WideToLString(vecArgs[1].c_str()).c_str());
    dynamic_cast<CCObjCharacter*>(g_pLocalPlayer->m_pAnimation)->SetSelectedAttachment(nAttachment);
    dynamic_cast<CCObjCharacter*>(g_pLocalPlayer->m_pAnimation)->RefreshAnimation();
    return 1;
}

// 0x54C110 WearTakeOff 0|1: the settings switch at +0x129; every user's model and the equipment
// preview are refreshed.
int CIFConsole::CmdWearTakeOff(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 2 )
        return 0;
    const bool bOn = atol(WideToLString(vecArgs[1].c_str()).c_str()) != 0;
    g_Game.m_settings.byLoginOption129 = bOn;
    for ( CClassLink<CICharactor>* pLink = CClassLink<CICharactor>::IterFirst(); pLink;
          pLink = CClassLink<CICharactor>::IterNext() )
    {
        CICharactor* pCharactor = reinterpret_cast<CICharactor*>(
            reinterpret_cast<BYTE*>(pLink) - FIELD_OFFSET(CICharactor, m_charLink));
        if ( pCharactor->IsKindOf(&g_CICUserRuntimeClass) == 1 )
            pCharactor->RefreshModel();
    }
    CIFEquipment* pEquipment = g_pCGInterface->GetMainPopup()->GetEquipment();
    if ( pEquipment )
    {
        pEquipment->m_preview.RefreshAnimation();
        LString* pName = const_cast<LString*>(pEquipment->m_preview.GetAnimationSetName());
        pEquipment->m_preview.PlayNamedAnimationWithFallback(pName, 0, 0, 0, 0, 1.0f, 1.0f);
    }
    return 1;
}

// 0x54C280 makeghostuser <count> <radius>: spawn ghost users around (timed).
int CIFConsole::CmdMakeGhostUser(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 3 )
        return 0;
    float fRadius = 20.0f;
    int nCount = 1;
    swscanf_s(Arg(vecArgs, 1), L"%d", &nCount);
    swscanf_s(Arg(vecArgs, 2), L"%f", &fRadius);
    const DWORD dwStart = GetTickCount();
    SpawnGhostUsers(nCount, fRadius);
    const DWORD dwEnd = GetTickCount();
    char szText[100];
    StringCchPrintfA(szText, 100, "Make Ghost User : %d, %.3f ( %ds)", nCount, (double)fRadius,
                     (int)((dwEnd - dwStart) / 1000));
    if ( g_pCGInterface )
        g_pCGInterface->ShowSystemMessageByType(0, Utf8ToLWString(szText).c_str());
    return 1;
}

// 0x54C450 eventcardon <file> (interface present): the event gate window from the UTF-16 layout file.
int CIFConsole::CmdEventCardOn(LVector<LWString>::Type& vecArgs)
{
    if ( !g_pCGInterface )
        return 0;
    if ( vecArgs.size() != 2 )
        return 1;
    const LString strPath = WideToLString(vecArgs[1]);
    HANDLE hFile = CreateFileA(strPath.c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                               FILE_ATTRIBUTE_NORMAL, NULL);
    if ( hFile == INVALID_HANDLE_VALUE )
        return 0;
    const DWORD dwSize = GetFileSize(hFile, NULL);
    wchar_t* pszText = new wchar_t[(dwSize >> 1) + 1];
    DWORD dwRead = 0;
    ReadFile(hFile, pszText, dwSize, &dwRead, NULL);
    CloseHandle(hFile);
    // The text after the byte-order mark; the separators { } , and blank.
    CStringLineReaderW reader(TRUE, TRUE);
    reader.Attach(pszText + 1, (int)(dwSize >> 1) - 1);
    STRING_SEPARATORS_W separators;
    separators.Add(L'{', 0);
    separators.Add(L'}', 0);
    separators.Add(L',', 0);
    separators.Add(L' ', 0);
    RECT rc = { 0, 0, 540, 232 };
    CIFEventGate* pGate = static_cast<CIFEventGate*>(CGWnd::CreateWnd(g_pCGInterface, &g_CIFEventGateRuntimeClass, &rc, 30000, 0));
    if ( !pGate->ReadInterfaceDefinition(&reader, &separators) )
    {
        delete[] pszText;
        return 0;
    }
    pGate->RefreshTexts();
    delete[] pszText;
    return 1;
}

// 0x54C780 EventGuideTest <kind> <param>
int CIFConsole::CmdEventGuideTest(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 3 )
        return 0;
    const int nParam = _wtol(Arg(vecArgs, 2));
    g_GlobalDataManager.RequestGuide(_wtol(Arg(vecArgs, 1)), nParam);
    return 1;
}

// 0x537FB0 ClearEventGuideStatus
int CIFConsole::CmdClearEventGuideStatus(LVector<LWString>::Type& vecArgs)
{
    g_GlobalDataManager.SetShownGuideMask(0);
    return 1;
}

// 0x54C810 CheckEventGuideID <id>: whether event guide <id> (50001 ..) was shown.
int CIFConsole::CmdCheckEventGuideID(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 2 )
        return 0;
    char szText[260];
    memset(szText, 0, sizeof(szText));
    const int nId = _wtol(Arg(vecArgs, 1));
    const ULONGLONG qwBit = (ULONGLONG)1 << ((nId - 50001) & 63);
    if ( qwBit & g_GlobalDataManager.GetShownGuideMask() )
        sprintf_s(szText, 260, "[ %d ] EventGuideID is already action", nId);
    else
        sprintf_s(szText, 260, "[ %d ] EventGuideID is not already action", nId);
    if ( g_pCGInterface )
        g_pCGInterface->ShowSystemMessageByType(0, MultiToLWString(szText).c_str());
    return 1;
}

// 0x53EBB0 SearchEventGuideID <any>: the ids of the shown event guides.
int CIFConsole::CmdSearchEventGuideID(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 2 || !g_pCGInterface )
        return 0;
    char szText[260];
    memset(szText, 0, sizeof(szText));
    for ( unsigned int i = 0; i < 64; ++i )
    {
        const ULONGLONG qwBit = (ULONGLONG)1 << i;
        if ( qwBit & g_GlobalDataManager.GetShownGuideMask() )
        {
            sprintf_s(szText, 260, "EventGuideID [ %d ]", i + 50001);
            g_pCGInterface->ShowSystemMessageByType(0, MultiToLWString(szText).c_str());
        }
    }
    return 1;
}

// 0x54C9A0 barena <kind> <a> [<b>]: the battle arena GM command (kind 6 and up carry <b>).
int CIFConsole::CmdBattleArena(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() < 3 )
        return 0;
    const BYTE byKind = (BYTE)_wtol(Arg(vecArgs, 1));
    const BYTE byFirst = (BYTE)_wtol(Arg(vecArgs, 2));
    if ( byKind < 6 )
    {
        if ( BeginNetRequest(OPCODE_GM_COMMAND, FALSE) )
        {
            CMsgStreamBuffer msg(OPCODE_GM_COMMAND);
            msg.BeginWrite();
            msg << (WORD)GM_BATTLE_ARENA << byKind << byFirst;
            msg.BeginRead();
            SendNetMessage(&msg);
        }
        return 1;
    }
    // <b> is needed for these kinds (the original reads it even when only three words were given).
    if ( vecArgs.size() < 4 )
        return 0;
    const BYTE bySecond = (BYTE)_wtol(Arg(vecArgs, 3));
    if ( BeginNetRequest(OPCODE_GM_COMMAND, FALSE) )
    {
        CMsgStreamBuffer msg(OPCODE_GM_COMMAND);
        msg.BeginWrite();
        msg << (WORD)GM_BATTLE_ARENA << byKind << byFirst << bySecond;
        msg.BeginRead();
        SendNetMessage(&msg);
    }
    return 1;
}

// 0x537FF0 batest: the arena rank window (layout res_ui\arena_game_rank.sit). Returns 0.
int CIFConsole::CmdBattleArenaTest(LVector<LWString>::Type& vecArgs)
{
    g_NInterfaceResource.LoadInterfaceFile("res_ui\\arena_game_rank.sit", g_pCGInterface, 0);
    return 0;
}

// 0x538010 batest1: interface window 163 fully transparent. Returns 0.
int CIFConsole::CmdBattleArenaTest1(LVector<LWString>::Type& vecArgs)
{
    g_NInterfaceResource.GetInterface(163)->SetAlpha(0);
    return 0;
}

// 0x54CC50 sethitpos <code> <height>: the configured hit height of the character code name.
int CIFConsole::CmdSetHitPos(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 3 || vecArgs[1].empty() )
        return 0;
    CCharacterData* pData = g_GlobalDataManager.FindCharacterDataByCodeName(vecArgs[1]);
    SCharLodData* pLod = g_GlobalEffectManager.FindCharLodData(pData->GetRecord()->dwID, pData->GetRecord());
    pLod->nConfiguredHeight = (short)_wtol(Arg(vecArgs, 2));
    return 1;
}

// 0x54CD00 makerentitem <code> <days>: GM rental item creation (the code name upper-cased in place).
int CIFConsole::CmdMakeRentItem(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 3 )
        return 0;
    LWString& strCodeName = vecArgs[1];
    std::transform(strCodeName.begin(), strCodeName.end(), strCodeName.begin(), toupper);
    int nDays = 0;
    swscanf_s(Arg(vecArgs, 2), L"%d", &nDays);
    const BYTE byDays = (BYTE)nDays;
    if ( BeginNetRequest(OPCODE_GM_COMMAND, FALSE) )
    {
        CMsgStreamBuffer msg(OPCODE_GM_COMMAND);
        msg.BeginWrite();
        const LString strNarrow = WideToLString(vecArgs[1]);
        msg << (WORD)GM_MAKE_RENT_ITEM;
        msg.WriteString(strNarrow.c_str());
        msg << byDays;
        msg.BeginRead();
        SendNetMessage(&msg);
    }
    return 1;
}

// 0x54D020 triggeraction <name>
int CIFConsole::CmdTriggerAction(LVector<LWString>::Type& vecArgs) { return GmCommandWithNameArg(GM_TRIGGER_ACTION, vecArgs); }

// 0x5427A0 bansel: ban the selected user (a hidden one's name gets a leading '*').
int CIFConsole::CmdBanSelected(LVector<LWString>::Type& vecArgs)
{
    if ( vecArgs.size() != 1 )
        return 0;
    const CIFTargetWindow* pTarget = static_cast<const CIFTargetWindow*>(
        g_pCGInterface->m_windows.FindValueByKey(WND_TARGET_INFO, true));
    CIGIDObject* pObject = CIGIDObject::GetGidObject(pTarget->m_dwTargetId);
    if ( !pObject )
    {
        g_pCGInterface->ShowSystemMessageColorFormat(255, COLOR_COMMAND_FILE, 1, L"Select a user, please.");
        return 0;
    }
    if ( !pObject->IsKindOf(&g_CICUserRuntimeClass) )
        return 0;
    LString strName(WideToLString(pObject->m_strName).c_str());
    if ( static_cast<CICharactor*>(pObject)->GetObjectKind() != CICharactor::KIND_DEFAULT )
        strName = "*" + strName;
    if ( BeginNetRequest(OPCODE_GM_COMMAND, FALSE) )
    {
        CMsgStreamBuffer msg(OPCODE_GM_COMMAND);
        msg.BeginWrite();
        msg << (WORD)GM_BAN;
        msg.WriteString(strName.c_str());
        msg.BeginRead();
        SendNetMessage(&msg);
    }
    return 1;
}

// 0x541DB0
int ConsolePrintf(CGWnd* pConsole, DWORD dwColor, const wchar_t* pszFormat, ...)
{
    wchar_t szLine[4096];
    va_list args;
    va_start(args, pszFormat);
    vswprintf_s(szLine, 4096, pszFormat, args);
    va_end(args);

    CIFListCtrl* pList = static_cast<CIFConsole*>(pConsole)->m_pOutputList;
    pList->AddItem(pList->GetContentExtent(), LWString(szLine), 0, dwColor);
    return 1;
}
