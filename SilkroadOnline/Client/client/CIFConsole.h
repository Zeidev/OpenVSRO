#pragma once

#include <windows.h>          // MSG, RECT
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LVector / LList / LDeque / LMap / LHashMap / LWString
#include "CIFWnd.h"
#include "NavMesh_new/RegionID.h"   // NavPlace
#include "SConsoleWaypoint.h"
#include "SConsoleTimedCommand.h"
#include "SConsoleDebugVertex.h"

class CIFListCtrl;
class CIFEdit;
class CIFStatic;
class CIFTreeCtrl;
struct SGWndRuntimeClass;
class CICharactor;

// CIFConsole (RTTI .?AVCIFConsole@@, source "IFConsole.cpp"): the in-game GM / debug console of the
// client. A box that slides down from the top of the screen (Shift + the console key, CGame keeps it as
// m_pConsole) with an output list (control 2), a "C:>" prompt and an edit box (control 3, created
// while the console is shown). An input line starting with '/' is a console command: its first word
// (case-insensitive, without the '/') selects a handler in m_mapCommands (RegisterCommands fills it
// with ~130 commands: GM packets 0x7010, debug switches, waypoints, script objects, weather, ...),
// the handler gets every word of the line. A line starting with '~' is sent as a GM chat line. F1..F4
// complete the word at the caret from the command names, the character / skill / item names and the
// waypoints; F5..F12 type (or, with Ctrl, store) a macro line; Up / Down walk the input history.
// "CF" plays a command file: one line per timer-100 tick (m_dequeTimedCommands).
// sizeof 0x5A4 (the factory CreateObject 0x559CD0 allocates 1444 bytes). Runtime-class record
// 0xEE78A8 (registered at 0xD65950, deleter 0x5379B0), base CIFWnd.
//
// Primary vtable 0xD883EC (CIFWnd's 49 slots); overrides:
//   0 0x556C70 GetClassMetadataAddress   1 0x556C90 GetClassMetadataValue   2 0x5585B0 ~CIFConsole
//   3 0x537BB0 GetSharedDispatchMetadata 5 0x5587B0 OnTimer               10 0x559D40 OnCreate
//  12 0x539A10 UpdateChildrenAndOrder (the slide animation)  13 0x555260 DispatchEnabledPhases
//  23 0x5416C0 SetVisible
// Secondary (CTextBoard, 0xD883A4): only slot 0 0x556C80 (dtor thunk).
// Message map 0xD877BC (base CIFWnd's 0xD9E6CC, entries 0xEAF790, filled by the dynamic initializer at
// 0xD65930): OnKeyDown 0x5585D0 (Enter / Escape), OnSpecialKeyDown 0x556CA0 (history, completion,
// macros), OnCompletionRowSelected 0x551250.
class CIFConsole : public CIFWnd
{
public:
    // A console command handler: the words of the input line (vecArgs[0] is "/name"); non-zero when
    // the command was accepted ("Cheat Key Success !!!"). The handlers are plain members; the command
    // table keeps them as member pointers (the hash node holds the {function, this-adjust} pair, which
    // ExecuteRegisteredCommand 0x552960 calls on this).
    typedef int (CIFConsole::*PFN_COMMAND)(LVector<LWString>::Type& vecArgs);

    // --- CIFWnd slot overrides ---
    // slot 0 (0x556C70): the CIFConsole runtime-class record (0xEE78A8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x556C90): the record's +0x0C dword (0xEE78B4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x556900 (scalar deleting 0x5585B0 frees through MemCacheFree).
    virtual ~CIFConsole();
    // slot 3 (0x537BB0): the message map 0xD877BC.
    virtual void* GetSharedDispatchMetadata();
    // slot 5 (0x5587B0): timer 1 ends (the SpawnUnique cool-down); timer 100 runs the next queued
    // command line and re-arms itself with that line's delay.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x559D40): the output list, the prompt, the macros from srch.txt, the waypoints, the
    // command table. AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x539A10): the slide animation (400 pixels a second) and the deferred edit-box focus.
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x555260): the translucent panel, then the debug grid when one was built.
    virtual int DispatchEnabledPhases();
    // slot 23 (0x5416C0): on a change: CIFWnd's, then create (shown) or delete (hidden, its text kept)
    // the edit box.
    virtual int SetVisible(unsigned char bVisible);

public:
    // 0x558410
    CIFConsole();

    // 0x559CD0: factory create entry of the runtime-class record: MemCacheAlloc(0x5A4) + ctor; NULL
    // when the allocation fails.
    static CIFConsole* CreateObject();
    // 0x5379B0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFConsole* pObject);

    // --- console state ---
    // 0x537C60: the console key: with bRequireShift only together with Shift; developer mode only.
    // Hidden -> show and slide in; open / opening -> slide out; closing -> slide in again.
    void  ToggleConsole(int bRequireShift);
    // 0x537CE0: give the edit box the keyboard focus while the console is shown. 1 when it did.
    int   FocusInputEdit();
    // 0x53D920 (developer mode): write the eight macros to <GamePath>\Setting\srch.txt ("empty" for an
    // empty one).
    void  SaveMacros();
    // 0x5417B0 (developer mode, edit box present): F<nKey> (5..12): with Ctrl store the edit text as
    // the macro (echoed, saved), else put the macro into the edit box.
    void  HandleFunctionKeyMacro(int nKey);

    // --- input lines ---
    // 0x557930 (cdecl; also used by CIFChatViewer 0x7ADF70): split pszLine at the blanks into
    // *pvecArgs (appended, at most 100 words then the rest). Returns the word count.
    static int SplitCommandLine(const wchar_t* pszLine, LVector<LWString>::Type* pvecArgs);
    // 0x557AF0: run an input line: "~text" is a GM chat line (request 0x7025), "/cmd ..." a console
    // command. 0 for anything else or a line of one character.
    int   ExecuteInputLine(const wchar_t* pszLine);
    // 0x552960: look up vecArgs[0] (without its first character, lower case) and run the handler;
    // "Cheat Key Success / Failure !!!" in the system messages.
    void  ExecuteRegisteredCommand(LVector<LWString>::Type& vecArgs);
    // 0x555DB0: add command strName (stored lower case) with handler pfnHandler; a duplicate name
    // asserts (IFConsole.cpp line 2624).
    void  RegisterCommand(LWString strName, PFN_COMMAND pfnHandler);
    // 0x558910: the whole command table.
    void  RegisterCommands();

    // --- completion (F1..F4) ---
    // 0x555520: list mapMatches (key: the name, value: the text shown) in pList (the completion
    // popup's list), remembering row -> name in m_mapCompletionRows. true (the end of the map).
    bool  ListCompletionMatches(const LMap<LWString, LWString>::Type& mapMatches, CIFListCtrl* pList);

    // --- waypoints ---
    // 0x555680 (cdecl in the original, this in ECX): the old <GamePath>\Setting\gmwp.dat into
    // m_mapWaypoints (16-byte records, area id 1). 0 when the file does not open.
    int   LoadLegacyWaypoints();
    // 0x555920: <GamePath>\Setting\gmwpfort.dat into m_mapWaypoints; an old gmwp.dat is merged in,
    // saved in the new format and deleted. 1.
    int   LoadWaypoints();
    // 0x5513B0: m_mapWaypoints to <GamePath>\Setting\gmwpfort.dat.
    void  SaveWaypoints();

    // --- script objects / debug draw ---
    // 0x555B90: a script character ("MOB_CH_MANGNYANG") named strName at the local player's place.
    int   SpawnMobAtPlayer(const LWString& strName);
    // 0x5527C0: the debug grid as a wireframe triangle list.
    void  RenderDebugTriangles();

    // --- message-map handlers ---
    // 0x5585D0 (key down): Enter runs the edit text (echoed, kept in the history); Escape slides out.
    int   OnKeyDown(DWORD dwKey, DWORD dwParam2, DWORD dwParam3);
    // 0x556CA0 (key down): Up / Down walk the history, F1..F4 complete the word at the caret, F5..F12
    // run HandleFunctionKeyMacro.
    int   OnSpecialKeyDown(DWORD dwKey, DWORD dwParam2, DWORD dwParam3);
    // 0x551250 (a completion row picked): the edit text becomes prefix + the row's name + suffix.
    void  OnCompletionRowSelected(const MSG* pMsg, int nParam);

    // --- command handlers (RegisterCommands order) ---
    int   CmdHwanMode(LVector<LWString>::Type& vecArgs);            // 0x5470F0 Hwanmode
    int   CmdVerify(LVector<LWString>::Type& vecArgs);              // 0x537DF0 VERIFY
    int   CmdNullWrite(LVector<LWString>::Type& vecArgs);           // 0x537E20 NULL
    int   ExecuteFileLineCommand(LVector<LWString>::Type& vecArgs); // 0x557D70 SF
    int   QueueTimedFileCommands(LVector<LWString>::Type& vecArgs); // 0x557FE0 CF
    int   ClearQueuedCommands(LVector<LWString>::Type& vecArgs);    // 0x5515D0 CF_Clear
    int   CmdSendMsg(LVector<LWString>::Type& vecArgs);             // 0x547290 SendMsg
    int   CmdScreenShotFull(LVector<LWString>::Type& vecArgs);      // 0x539AE0 ScreenShotFull
    int   CmdGetCurPos(LVector<LWString>::Type& vecArgs);           // 0x539B20 GetCurPos
    int   CmdGetCurPosCam(LVector<LWString>::Type& vecArgs);        // 0x539C00 GetCurPos_Cam
    int   CmdMsgShow(LVector<LWString>::Type& vecArgs);             // 0x539D40 MsgShow
    int   CmdPlod(LVector<LWString>::Type& vecArgs);                // 0x547450 PLOD
    int   CmdShowCLod(LVector<LWString>::Type& vecArgs);            // 0x539E00 ShowCLOD
    int   CmdShowFunCLod(LVector<LWString>::Type& vecArgs);         // 0x53EA10 ShowFunCLod
    int   CmdAddTempPos(LVector<LWString>::Type& vecArgs);          // 0x555F60 Add_TempPos
    int   CmdIsAttack(LVector<LWString>::Type& vecArgs);            // 0x552B90 IsAttack
    int   CmdMsg(LVector<LWString>::Type& vecArgs);                 // 0x547510 MSG
    int   CmdSendNet(LVector<LWString>::Type& vecArgs);             // 0x539E60 SendNet
    int   CmdTreeCtrl(LVector<LWString>::Type& vecArgs);            // 0x539EB0 TreeCtrl
    int   ShowWidgetAncestors(LVector<LWString>::Type& vecArgs);    // 0x54F380 Dropper
    int   ShowWidgetTree(LVector<LWString>::Type& vecArgs);         // 0x54F640 DropperAll
    int   CmdGMSkill(LVector<LWString>::Type& vecArgs);             // 0x547690 GMSkill
    int   CmdFindUser(LVector<LWString>::Type& vecArgs);            // 0x547730 FindUser
    int   CmdGoTown(LVector<LWString>::Type& vecArgs);              // 0x53DB50 GoTown
    int   CmdToTown(LVector<LWString>::Type& vecArgs);              // 0x5478B0 ToTown
    int   CmdRecallUser(LVector<LWString>::Type& vecArgs);          // 0x547A30 RecallUser
    int   CmdRecallGuild(LVector<LWString>::Type& vecArgs);         // 0x547BB0 RecallGuild
    int   CmdWorldStatus(LVector<LWString>::Type& vecArgs);         // 0x53DC60 WorldStatus
    int   CmdStat(LVector<LWString>::Type& vecArgs);                // 0x547D30 Stat
    int   CmdLoadMonster(LVector<LWString>::Type& vecArgs);         // 0x547EB0 LoadMonster
    int   CmdZoe(LVector<LWString>::Type& vecArgs);                 // 0x5481C0 Zoe
    int   CmdZoe2(LVector<LWString>::Type& vecArgs);                // 0x5516F0 Zoe2
    int   CmdMakeItem(LVector<LWString>::Type& vecArgs);            // 0x5483C0 MakeItem
    int   CmdMoveToUser(LVector<LWString>::Type& vecArgs);          // 0x5485B0 MoveToUser
    int   CmdSetTime(LVector<LWString>::Type& vecArgs);             // 0x548730 SetTime
    int   CmdBan(LVector<LWString>::Type& vecArgs);                 // 0x5488B0 Ban
    int   CmdAddWaypoint(LVector<LWString>::Type& vecArgs);         // 0x5560C0 AddWP
    int   DeleteWaypoint(LVector<LWString>::Type& vecArgs);         // 0x552CC0 DelWP
    int   CmdListWaypoints(LVector<LWString>::Type& vecArgs);       // 0x551BB0 ShowWP
    int   TeleportToWaypoint(LVector<LWString>::Type& vecArgs);     // 0x552F00 WP
    int   CmdInvisible(LVector<LWString>::Type& vecArgs);           // 0x53DD80 Invisible
    int   CmdInvincible(LVector<LWString>::Type& vecArgs);          // 0x53DEA0 Invincible
    int   CmdInstance(LVector<LWString>::Type& vecArgs);            // 0x548A30 Instance
    int   CmdMobKill(LVector<LWString>::Type& vecArgs);             // 0x548BF0 MobKill
    int   CmdEventOn(LVector<LWString>::Type& vecArgs);             // 0x548E30 EventOn
    int   CmdEventOff(LVector<LWString>::Type& vecArgs);            // 0x548FE0 EventOff
    int   SetWindowModeCommand(LVector<LWString>::Type& vecArgs);   // 0x5490B0 Window
    int   CmdRealName(LVector<LWString>::Type& vecArgs);            // 0x5491E0 RealName
    int   CmdLieName(LVector<LWString>::Type& vecArgs);             // 0x549360 LieName
    int   CmdWarp(LVector<LWString>::Type& vecArgs);                // 0x5494E0 Warp
    int   CmdChatString(LVector<LWString>::Type& vecArgs);          // 0x549630 CM
    int   CmdTextChat(LVector<LWString>::Type& vecArgs);            // 0x549810 TextChat
    int   CmdSpawnUniqueAll(LVector<LWString>::Type& vecArgs);      // 0x53DFC0 SpawnUnique_All
    int   CmdSpawnUniqueLoc(LVector<LWString>::Type& vecArgs);      // 0x53E0F0 SpawnUnique_Loc
    int   CmdGachaStart(LVector<LWString>::Type& vecArgs);          // 0x549880 GachaStart
    int   CmdGNColor(LVector<LWString>::Type& vecArgs);             // 0x549A90 GNColor
    int   CmdIDWrite(LVector<LWString>::Type& vecArgs);             // 0x541EC0 IDWrite
    int   CmdMoveToNPC(LVector<LWString>::Type& vecArgs);           // 0x549BB0 MoveToNPC
    int   CmdInitQuest(LVector<LWString>::Type& vecArgs);           // 0x549D30 InitQ
    int   CmdCompleteQuest(LVector<LWString>::Type& vecArgs);       // 0x549EB0 CompQ
    int   CmdRemoveQuest(LVector<LWString>::Type& vecArgs);         // 0x54A030 RemoveQ
    int   CmdResetQuest(LVector<LWString>::Type& vecArgs);          // 0x53E220 ResetQ
    int   CmdUseSkill(LVector<LWString>::Type& vecArgs);            // 0x54A1B0 UseSkill
    int   CmdPosTo(LVector<LWString>::Type& vecArgs);               // 0x54A240 PosTo
    int   CmdPutGWndLogTop10(LVector<LWString>::Type& vecArgs);     // 0x539F40 PutGWndLogTop10
    int   CmdFlagWorld(LVector<LWString>::Type& vecArgs);           // 0x537EB0 FlagWorld
    int   CmdSiege(LVector<LWString>::Type& vecArgs);               // 0x54A4D0 Siege
    int   CmdScriptRelease(LVector<LWString>::Type& vecArgs);       // 0x539F80 Script_Release
    int   CmdScript(LVector<LWString>::Type& vecArgs);              // 0x54AAB0 Script
    int   CmdScriptErrMsg(LVector<LWString>::Type& vecArgs);        // 0x539FD0 Script_ErrMsg
    int   CmdScriptClear(LVector<LWString>::Type& vecArgs);         // 0x53A150 Script_Clear
    int   CmdScriptShow(LVector<LWString>::Type& vecArgs);          // 0x53A1B0 Script_Show
    int   CmdRegDraw(LVector<LWString>::Type& vecArgs);             // 0x53A220 Reg_Draw
    int   CmdLinerClear(LVector<LWString>::Type& vecArgs);          // 0x53A290 Liner_Clear
    int   BuildTerrainDebugTriangles(LVector<LWString>::Type& vecArgs); // 0x54AC40 Liner_Draw
    int   CmdScriptObjectCreate(LVector<LWString>::Type& vecArgs);  // 0x556310 Script_Object_Create
    int   CmdScriptObjectDel(LVector<LWString>::Type& vecArgs);     // 0x551E40 Script_Object_Del
    int   CmdObjectCreate(LVector<LWString>::Type& vecArgs);        // 0x556370 Object_Create
    int   DeleteDebugObject(LVector<LWString>::Type& vecArgs);      // 0x553100 Object_Delete
    int   CmdObjectAni(LVector<LWString>::Type& vecArgs);           // 0x553250 Object_Ani
    int   CmdScriptReleaseDebug(LVector<LWString>::Type& vecArgs);  // 0x53A2E0 Script_ReleaseDebug
    int   CmdScriptCWExport(LVector<LWString>::Type& vecArgs);      // 0x54B4F0 Script_CW_Export
    int   CmdDumpMsg(LVector<LWString>::Type& vecArgs);             // 0x54B570 Dump_Msg
    int   CmdClearScript(LVector<LWString>::Type& vecArgs);         // 0x53A330 ClearScript
    int   CmdAddRallyPoint(LVector<LWString>::Type& vecArgs);       // 0x542080 AddRallyPoint
    int   CmdChatClear(LVector<LWString>::Type& vecArgs);           // 0x53A370 ChatClear
    int   CmdTimeOff(LVector<LWString>::Type& vecArgs);             // 0x53A430 TimeOff
    int   CmdTimeOn(LVector<LWString>::Type& vecArgs);              // 0x53A480 TimeOn
    int   CmdTime(LVector<LWString>::Type& vecArgs);                // 0x54BA30 Time
    int   CmdDay(LVector<LWString>::Type& vecArgs);                 // 0x53A4D0 Day
    int   CmdNight(LVector<LWString>::Type& vecArgs);               // 0x53A520 Night
    int   CmdRain(LVector<LWString>::Type& vecArgs);                // 0x54BB30 Rain
    int   CmdSnow(LVector<LWString>::Type& vecArgs);                // 0x54BBF0 Snow
    int   CmdClearWeather(LVector<LWString>::Type& vecArgs);        // 0x53A570 Clear
    int   CmdFrame(LVector<LWString>::Type& vecArgs);               // 0x53A5E0 Frame
    int   CmdCursor(LVector<LWString>::Type& vecArgs);              // 0x53A630 Cursor
    int   CmdShowLabels(LVector<LWString>::Type& vecArgs);          // 0x53A680 ID
    int   CmdWire(LVector<LWString>::Type& vecArgs);                // 0x53A6D0 Wire
    int   CmdGround(LVector<LWString>::Type& vecArgs);              // 0x53A740 Ground
    int   CmdSky(LVector<LWString>::Type& vecArgs);                 // 0x53A7B0 Sky
    int   CmdMapObj(LVector<LWString>::Type& vecArgs);              // 0x53A820 MapObj
    int   CmdChar(LVector<LWString>::Type& vecArgs);                // 0x53A890 Char
    int   CmdLod(LVector<LWString>::Type& vecArgs);                 // 0x53A900 Lod
    int   CmdItem(LVector<LWString>::Type& vecArgs);                // 0x54BCB0 Item
    int   CmdSetSpeed(LVector<LWString>::Type& vecArgs);            // 0x54BD40 SetSpeed
    int   CmdZoom(LVector<LWString>::Type& vecArgs);                // 0x53A970 Zoom
    int   CmdCamera(LVector<LWString>::Type& vecArgs);              // 0x542300 Camera
    int   CmdCameraCol(LVector<LWString>::Type& vecArgs);           // 0x53A9C0 CameraCol
    int   CmdCWClear(LVector<LWString>::Type& vecArgs);             // 0x53AA10 CWClear
    int   CmdCWGo(LVector<LWString>::Type& vecArgs);                // 0x537F40 CWGo
    int   CmdCWStop(LVector<LWString>::Type& vecArgs);              // 0x53AA70 CWStop
    int   CmdCS(LVector<LWString>::Type& vecArgs);                  // 0x54BE40 CS
    int   CmdSnd(LVector<LWString>::Type& vecArgs);                 // 0x54BEF0 Snd
    int   CmdSetServerTime(LVector<LWString>::Type& vecArgs);       // 0x54F6B0 setservertime
    int   CmdUnlockServerTime(LVector<LWString>::Type& vecArgs);    // 0x537F90 unlockservertime
    int   CmdShowServerTime(LVector<LWString>::Type& vecArgs);      // 0x542580 showservertime
    int   CmdSetOptimizeCloth(LVector<LWString>::Type& vecArgs);    // 0x54C010 SetOptimizeCloth
    int   CmdWearTakeOff(LVector<LWString>::Type& vecArgs);         // 0x54C110 WearTakeOff
    int   CmdMakeGhostUser(LVector<LWString>::Type& vecArgs);       // 0x54C280 makeghostuser
    int   CmdEventCardOn(LVector<LWString>::Type& vecArgs);         // 0x54C450 eventcardon
    int   CmdEventGuideTest(LVector<LWString>::Type& vecArgs);      // 0x54C780 EventGuideTest
    int   CmdClearEventGuideStatus(LVector<LWString>::Type& vecArgs); // 0x537FB0 ClearEventGuideStatus
    int   CmdCheckEventGuideID(LVector<LWString>::Type& vecArgs);   // 0x54C810 CheckEventGuideID
    int   CmdSearchEventGuideID(LVector<LWString>::Type& vecArgs);  // 0x53EBB0 SearchEventGuideID
    int   CmdSoloPosTo(LVector<LWString>::Type& vecArgs);           // 0x537FD0 soloposto
    int   CmdSolo(LVector<LWString>::Type& vecArgs);                // 0x537FE0 solo
    int   CmdBattleArena(LVector<LWString>::Type& vecArgs);         // 0x54C9A0 barena
    int   CmdBattleArenaTest(LVector<LWString>::Type& vecArgs);     // 0x537FF0 batest
    int   CmdBattleArenaTest1(LVector<LWString>::Type& vecArgs);    // 0x538010 batest1
    int   CmdRoc(LVector<LWString>::Type& vecArgs);                 // 0x538040 roc
    int   CmdSetHitPos(LVector<LWString>::Type& vecArgs);           // 0x54CC50 sethitpos
    int   CmdMakeRentItem(LVector<LWString>::Type& vecArgs);        // 0x54CD00 makerentitem
    int   CmdTriggerAction(LVector<LWString>::Type& vecArgs);       // 0x54D020 triggeraction
    int   CmdBanSelected(LVector<LWString>::Type& vecArgs);         // 0x5427A0 bansel

    // --- IFConsole.cpp helpers (free functions of the original) ---
    // 0x537BC0: a GM account (CICPlayer account flag 0) or the client's developer switch (settings
    // +0x12F).
    static bool IsDevModeEnabled();
    // 0x537BF0: the word of pszText that ends before nCaret (blank-separated) into pszWord; returns its
    // start index.
    static int  ExtractLastWord(const wchar_t* pszText, int nCaret, wchar_t* pszWord);
    // 0x537D10: append the zero-terminated pszText to the file pszFile (created when missing).
    static void AppendTextToFile(const char* pszFile, const char* pszText);
    // 0x537D80: paste pszText into an open Notepad (its edit child, at the end).
    static void PasteToNotepad(const char* pszText);
    // 0x53B7D0: strText is all digits ('0'..'9' and ':'); false when empty.
    static bool IsNumericWString(const LWString& strText);
    // 0x53FD40 / 0x53FD90: *pstrOut = psz with A..Z (a..z) changed to lower (upper) case.
    static void MakeLowerCase(LWString* pstrOut, const wchar_t* psz);
    static void MakeUpperCase(LWString* pstrOut, const wchar_t* psz);
    // 0x541930: a packet file: hex bytes separated by tabs / blanks / commas ("0x" optional); the
    // first one is the opcode (*pwOpcode), the rest is written into *pMsg. 0 when the file is missing,
    // empty or malformed.
    static int  LoadHexByteResourceFile(const LString& strPath, WORD* pwOpcode, class CMsgStreamBuffer* pMsg);
    // 0x54F170 (recursive): the child windows of pParent under tree node dwParentNode of pTree, one
    // line each (name, ids, rectangle, visibility); with bCollapsed != TRUE the new nodes are set to
    // bCollapsed (their children shown), else they stay collapsed.
    static void PopulateWidgetTree(CGWnd* pParent, CIFTreeCtrl* pTree, DWORD dwParentNode, BOOL bCollapsed);

    enum
    {
        CONTROL_OUTPUT = 2,
        CONTROL_INPUT  = 3,

        TIMER_SPAWN_UNIQUE = 1,     // the SpawnUnique cool-down (600 s)
        TIMER_COMMAND_FILE = 100,   // the next m_dequeTimedCommands line

        MACRO_FIRST_KEY = 5,        // F5 .. F12
        MACRO_COUNT     = 8,

        HISTORY_MAX = 200,

        SLIDE_HIDDEN  = 0,
        SLIDE_OPENING = 1,
        SLIDE_CLOSING = 2,
        SLIDE_OPEN    = 3
    };

public:
    CIFListCtrl*        m_pOutputList;          // +0x36C control 2 (OnCreate)
    CIFEdit*            m_pInputEdit;           // +0x370 control 3 while shown (SetVisible)
    CIFStatic*          m_pPrompt;              // +0x374 the "C:>" label (OnCreate)
    CIFTreeCtrl*        m_pWidgetTree;          // +0x378 the "TreeCtrl" window
    LList<LWString>::Type m_lstHistory;         // +0x37C the lines entered (at most HISTORY_MAX)
    LWString            m_strSavedInput;        // +0x388 the edit text while hidden
    int                 m_nHistoryCursor;       // +0x3A4 the m_lstHistory entry Up / Down shows
    RECT                m_rcInput;              // +0x3A8 the edit box rectangle {x, y, cx, cy}
    int                 m_nSlideState;          // +0x3B8 SLIDE_*
    DWORD               m_bFocusPending;        // +0x3BC focus the edit box on the next update
    SConsoleDebugVertex* m_pDebugVertices;      // +0x3C0 the debug grid (new; freed by "Liner_Clear")
    BYTE                m_bDebugGrid;           // +0x3C4 the grid exists and is drawn
    BYTE                abyPad3C5[3];           // +0x3C5
    int                 m_nDebugTriangles;      // +0x3C8
    LHashMap<LWString, NavPlace>::Type m_mapTempPositions;  // +0x3CC "Add_TempPos" (the player's place)
    LHashMap<LWString, CICharactor*>::Type m_mapScriptCharacters;       // +0x3F4 "Object_Create"
    LWString            m_astrMacros[MACRO_COUNT]; // +0x41C F5..F12 (srch.txt)
    LWString            m_strCompletionPrefix;  // +0x4FC the edit text before the completed word
    LWString            m_strCompletionSuffix;  // +0x518 the edit text after it
    LMap<int, LWString>::Type m_mapCompletionRows; // +0x534 output row -> completion name
    LHashMap<LWString, SConsoleWaypoint>::Type m_mapWaypoints;          // +0x540 "AddWP"
    LDeque<SConsoleTimedCommand*>::Type m_dequeTimedCommands;           // +0x568 "CF" lines
    LHashMap<LWString, PFN_COMMAND>::Type m_mapCommands;                // +0x57C lower-case name ->
                                                // handler (pair 40 bytes: the member pointer at +0x20)

private:
    CIFConsole(const CIFConsole&);            // not defined
    CIFConsole& operator=(const CIFConsole&); // not defined
};

C_ASSERT(sizeof(CIFConsole) == 0x5A4);
C_ASSERT(offsetof(CIFConsole, m_pOutputList)         == 0x36C);
C_ASSERT(offsetof(CIFConsole, m_pInputEdit)          == 0x370);
C_ASSERT(offsetof(CIFConsole, m_pWidgetTree)         == 0x378);
C_ASSERT(offsetof(CIFConsole, m_lstHistory)          == 0x37C);
C_ASSERT(offsetof(CIFConsole, m_strSavedInput)       == 0x388);
C_ASSERT(offsetof(CIFConsole, m_nHistoryCursor)      == 0x3A4);
C_ASSERT(offsetof(CIFConsole, m_rcInput)             == 0x3A8);
C_ASSERT(offsetof(CIFConsole, m_nSlideState)         == 0x3B8);
C_ASSERT(offsetof(CIFConsole, m_bFocusPending)       == 0x3BC);
C_ASSERT(offsetof(CIFConsole, m_pDebugVertices)      == 0x3C0);
C_ASSERT(offsetof(CIFConsole, m_bDebugGrid)          == 0x3C4);
C_ASSERT(offsetof(CIFConsole, m_nDebugTriangles)     == 0x3C8);
C_ASSERT(offsetof(CIFConsole, m_mapTempPositions)    == 0x3CC);
C_ASSERT(offsetof(CIFConsole, m_mapScriptCharacters) == 0x3F4);
C_ASSERT(offsetof(CIFConsole, m_astrMacros)          == 0x41C);
C_ASSERT(offsetof(CIFConsole, m_strCompletionPrefix) == 0x4FC);
C_ASSERT(offsetof(CIFConsole, m_strCompletionSuffix) == 0x518);
C_ASSERT(offsetof(CIFConsole, m_mapCompletionRows)   == 0x534);
C_ASSERT(offsetof(CIFConsole, m_mapWaypoints)        == 0x540);
C_ASSERT(offsetof(CIFConsole, m_dequeTimedCommands)  == 0x568);
C_ASSERT(offsetof(CIFConsole, m_mapCommands)         == 0x57C);

// 0x00EE78A8: the CIFConsole runtime-class record (defined in CIFConsole.cpp).
extern SGWndRuntimeClass g_CIFConsoleRuntimeClass;

// 0x541DB0: a printf-formatted line (at most 4096 characters) appended to the output list of the console
// window pConsole (a CIFConsole) in colour dwColor. Returns 1.
int ConsolePrintf(CGWnd* pConsole, DWORD dwColor, const wchar_t* pszFormat, ...);
