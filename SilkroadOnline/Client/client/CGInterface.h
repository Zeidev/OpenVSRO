#pragma once

#include <windows.h>          // MSG, RECT
#include <stddef.h>           // offsetof
#include <d3dx9math.h>        // D3DXVECTOR3
#include "BSLib/PoolStl.h"    // LList / LMap / LSet / LHashMap / LVector / LWString
#include "CIFWnd.h"
#include "CInterfaceResource.h"
#include "CMessageBoxManager.h"
#include "CNavigationDeadreckon.h"
#include "SGInterfaceTextRowA.h"
#include "SGInterfaceTextRowB.h"
#include "SGInterfaceValuePair.h"
#include "SGInterfaceChatLine.h"
#include "SGInterfaceAutoMatchQueue.h"
#include "SChatMessage.h"
#include "SGuildRecord.h"

class CObj;
class CPreUseItem;
class CGWnd;
class CSOItem;
class CQuestData;
class CCameraWorking;
class CCameraSlid;
class CIGIDObject;
struct SFortressGuildInfo;     // SFortressGuildInfo.h
class CIODecal;
class CMessageTipManager;
class CItemReuseDelayManager;
class CSkillCoolTimeManager;   // SkillCoolTimeManager.h
class CSkillRunTimeManager;    // unported
class CAutoPotion;             // AutoPotion.h
class CBattleArenaMgr;         // unported
class CNIFWnd;
class CIFMainPopup;
class CNIFUnderMenuBar;
class CIFMessageBox;
class CIFQuickPartyWnd;
class CIFHelperBubbleWindow;
class CIFCameraDataWnd;
class CIFCameraDataMainWnd;
class CICharactor;
struct SAbnormalState;
struct SItemRecord;
struct NavPlace;               // NavMesh_new/RegionID.h
class CNIFFreeBattlePvp;
struct SQuestInfo;

// CGInterface (RTTI .?AVCGInterface@@, source D:\vss-od\Silkroad\Client\client\GInterface.cpp): the
// in-game interface root. One instance, g_pCGInterface (0x0110F80C), set by the constructor and
// cleared by the destructor. Bases CIFWnd at +0 (primary vftable 0xDB95A4, 50 slots) with CTextBoard
// at +0x84 (secondary vftable 0xDB955C). sizeof 0x854: the factory 0x78D890 allocates 2132 bytes.
//
// The panels are not members: they are created from the layout file resinfo\ginterface.txt into the
// own CInterfaceResource at +0x36C and looked up by control id (FindValueByKey(id, 1)); the getters
// below (GetMainPopup = id 25, ...) are those lookups. Only a few windows are cached as members.
//
// Overridden slots: 0, 1, 2, 3 (message map 0xDB8D30), 5 OnTimer 0x789820, 10 OnCreate 0x78C910,
// 11 OnDestroy 0x787B60, 12 UpdateChildrenAndOrder 0x77B140, 17 DispatchInputTree 0x77C260,
// 28 DefaultReject 0x78ABE0 (the item-drop confirmation), 36 OnMouseWheel 0x77B460; the rest are
// CIFWnd's / CGWnd's. Secondary slot 0 is the this-adjusting destructor thunk 0x78C8F0.
class CGInterface : public CIFWnd
{
public:
    // --- slot overrides ---
    virtual void* GetClassMetadataAddress();          // slot 0  (0x78C8E0)
    virtual INT_PTR GetClassMetadataValue();               // slot 1  (0x78C900)
    virtual ~CGInterface();                            // slot 2  (0x78C210; deleting 0x78D870)
    virtual void* GetSharedDispatchMetadata();         // slot 3  (0x7778A0)
    virtual void OnTimer(DWORD dwTimerId);             // slot 5  (0x789820)
    virtual char OnCreate(int nParam);                 // slot 10 (0x78C910)
    virtual char OnDestroy();                          // slot 11 (0x787B60)
    virtual void UpdateChildrenAndOrder();             // slot 12 (0x77B140)
    virtual char DispatchInputTree(MSG* pMsg);         // slot 17 (0x77C260)
    virtual char DefaultReject(CGWnd* pSource, INT_PTR arg2, int nDepth);   // slot 28 (0x78ABE0)
    virtual int OnMouseWheel(int nKeys, int nDelta, int x, int y);      // slot 36 (0x77B460)

public:
    // 0x78D050
    CGInterface();

    // 0x78D890 / 0x777690 (the runtime-class factory and deleter)
    static CGInterface* CreateObject();
    static void DestroyObject(CGInterface* pObject);

    // --- panels by control id (inlined FindValueByKey(id, 1) on m_windows) ---
    CIFQuickPartyWnd* GetQuickPartyWnd();                   // 0x798CF0 (id 24)
    CIFMainPopup*     GetMainPopup();                       // 0x798D00 (id 25)
    CNIFUnderMenuBar* GetUnderMenuBar();                    // 0x7994E0 (id 175)
    CNIFFreeBattlePvp* GetFrPvpWnd();                       // 0x799A10 (id 187)
    CGWnd*            GetCommunityTabWnd();                 // 0x7994F0
    CGWnd*            GetCommunityWnd();                    // 0x799510 (id 176)
    CIFWnd*           GetWnd300();                          // 0x799770
    CIFWnd*           GetWnd301();                          // 0x799750
    CIFWnd*           GetWnd304();                          // 0x7997D0
    CIFWnd*           GetCosManagerWnd();                   // 0x799360 (id 39, CIFCOSManager)
    CIFWnd*           GetNewItemMallWnd();                  // 0x7995E0 (id 167)
    CIFWnd*           GetExtQuickSlotWnd();                 // 0x799840 (id 133, CIFExtQuickSlot)
    CGWnd*            GetAlarmGuideManager();               // 0x799900
    CGWnd*            GetWorldMapWnd();                     // 0x799920
    // 0x7999C0: an item move waits for its answer (the item operation lock 0xEE9B10; timer 10 ends
    // the wait after 3 s) or not.
    void              SetItemMovePending(BYTE bPending);
    CIFWnd*           FindWindow98();                       // 0x798D10
    CIFWnd*           GetNpcWindow();                       // 0x798D40 (id 30, CIF_NPCWindow)
    CIFWnd*           GetWindow99();                        // 0x798D50
    CIFWnd*           GetWindow55();                        // 0x799560
    CIFWnd*           GetQuestInfoWindow();                 // 0x7995A0 (id 45)
    CIFWnd*           GetChatViewer();                      // 0x799630 (id 1, CIFChatViewer)
    CIFWnd*           GetCheckConfirmWindow();              // 0x7996E0

    // --- cached members ---
    CGWnd* GetQuickStateWnd()     { return m_pQuickStateWnd; }       // 0x777A40
    CGWnd* GetQuickStateHalfWnd() { return m_pQuickStateHalfWnd; }   // 0x777A50
    CIFHelperBubbleWindow* GetHelperBubble() { return m_pHelperBubble; }   // 0x798DB0
    CGWnd* GetWindow103()         { return m_pWnd103; }              // 0x798DC0
    CAutoPotion* GetAutoPotionManager() { return m_pAutoPotion; }    // 0x741300
    DWORD GetSubstituteRefObjId() { return m_dwSubstituteRefObjId; } // 0x778E00
    CNavigationDeadreckon* GetMovementController() { return &m_navDeadreckon; }   // 0x78E4B0
    CMessageBoxManager* GetMessageBoxManager() { return &m_msgBoxManager; }     // 0x778B90
    DWORD GetSelectedObjectId()   { return m_dwSelectedObjectId; }   // 0x778B70
    int   GetCameraMode()         { return m_nCameraMode; }         // 0x777BE0
    char  ReadInterfaceOptionByte() { return m_bInterfaceOption; }   // 0x778B60
    char  WriteInterfaceOptionByte(char bValue) { m_bInterfaceOption = bValue; return bValue; }  // 0x778BE0
    DWORD* GetSecondaryKeyBindings() { return m_adwSecondaryKeyBinding; }  // 0x778BF0
    DWORD* GetPrimaryKeyBindings() { return m_adwPrimaryKeyBinding; }    // 0x778C00
    LList<SGInterfaceValuePair>::Type* GetPendingActionList() { return &m_listPendingActions; }  // 0x778EC0
    BOOL  IsTargetingModeActive() { return m_nTargetingMode != 0; }  // 0x779180 / 0x779190
    int   GetTargetingContext()   { return m_nTargetingContext; }    // 0x7792C0
    CPreUseItem* GetTargetingObject() { return m_pTargetingObject; }  // 0x7792D0
    LList<CQuestData*>::Type* GetQuestInfoEntries() { return &m_listQuestInfo; }   // 0x72FEE0
    int   GetQuestInfoEntryCount() { return m_nQuestInfoCount; }     // 0x72FEF0
    void  SetScreenCoordinates(int x, int y) { m_nScreenX = x; m_nScreenY = y; }   // 0x799370

    // 0x7789F0: remember the window pWnd in reference slot byIndex (0 / 1).
    BYTE  SetWindowReference(CGWnd* pWnd, BYTE byIndex);
    // 0x778A10: the chat module remembered in reference slot byIndex (1: the stall chat) appends pszText
    // in dwColor.
    void  AppendWindowRefChat(BYTE byIndex, const wchar_t* pszText, DWORD dwColor);
    // 0x7787E0: forget the message box when pWnd is a practice box (CObj::IsKindOf CIFPractice).
    void  ClearMessageBoxReference(CObj* pWnd);
    // 0x779340: the pending item record becomes the item of the code name pszCodeName unless one is
    // pending or the name is empty; 1 when taken.
    BOOL  LoadPendingResource(LPCWSTR pszCodeName);
    // 0x779390: keep pRecord as the pending item record unless one is pending; 1 when taken.
    BOOL  SetPendingResource(const SItemRecord* pRecord);
    // 0x7793C0: the battle arena manager, created on the first call.
    CBattleArenaMgr* GetOrCreateBattleArena();
    // 0x779430: delete the battle arena manager (when there is one) and forget it.
    void  DestroyBattleArena();
    // 0x777A30: the arena window (control 410).
    CGWnd* GetArenaWnd()          { return m_pWnd410; }
    // 0x785060: release every guild record of m_mapGuilds to the guild manager (and tell the bound
    // controls the guild is gone), then empty the map.
    void  ClearGuilds();
    // 0x785130 (index lib): queue the fortress conquest line strText; the first queued line starts
    // timer 24 (every 5 s, OnTimer shows the lines one by one).
    void  AddConquerString(LWString strText);
    // 0x777A70: while the local player exists and no camera flag 3CE is set: bCamera updates the follow
    // camera (keeping the frame time), bWorldMap refreshes the minimap (10) and the world map guide (NIF
    // 28, loaded and shown the first time) with the player's position.
    void  RefreshCameraAndWorldMap(BYTE bCamera, BYTE bWorldMap);
    // 0x779260: set the targeting mode; mode 0 also hides the selection marker and drops its target.
    void  SetTargetingMode(int nMode);
    // 0x778910 (CNetProcessIn::OnSkillActionResult): the skill dwSkillId starts its cool down; a skill
    // with a cool-time group delays the items of that group as well (its full reuse delay).
    void  ApplySkillReuseDelay(DWORD dwSkillId);
    // 0x778960: a reuse delay of nTime ms: dwKind other than REUSE_DELAY_KIND_ITEM directly; an item kind
    // delays the item pItem (or its cool-time group, also on the skill cooldowns).
    void  AddReuseDelayByType(DWORD dwKind, int nTime, const SItemRecord* pItem);
    // 0x778F90: interface message 14 (timed job) for dwItemId with dwValue and its configured cool time.
    void  SendMessageType14ForItem(DWORD dwItemId, DWORD dwValue);
    // 0x7792E0: timer 23 every second on (bOn) / off.
    void  SetTimer23(BYTE bOn);
    // 0x7795E0 / 0x779610 / 0x779640: delete the open-market windows (slot 2, flags 1) and forget them.
    void  DestroyWindow520();
    void  DestroyWindow521();
    void  DestroyWindow522();
    // 0x777C10: pszText in the chat viewer (control 1, slot 49) in colour dwColor (the debug console's
    // "IsAttack" results).
    void  ShowColoredSystemMessage(const wchar_t* pszText, DWORD dwColor, int nArg);
    // 0x7780C0 (ECX unused): the colour tier of a level byLevel against the local player's: 0 seven or
    // more below, 1 four to six below, 2 up to equal, 3 one to five above, 4 more than five above.
    static int GetLevelDiffTier(BYTE byLevel);
    // 0x778210 (cdecl varargs): a formatted ShowSystemMessageByType line of channel nType.
    void __cdecl ShowSystemMessageFormat(int nType, const wchar_t* pszFormat, ...);
    // 0x778280 (cdecl varargs): a formatted line in the system message window (control 68), appended
    // with alpha nAlpha, colour dwColor and the append flag nArg5.
    void __cdecl ShowSystemMessageColorFormat(int nAlpha, DWORD dwColor, int nArg5, const wchar_t* pszFormat, ...);
    // 0x778190: dispatch the system message nTextId of type nType to the system message window.
    void  ShowSystemMessage(int nType, int nTextId, DWORD dwColor, int nArg4, int nArg5);
    // 0x778860: the skill pages follow a change: the skill panel (shown: its points, else a refresh
    // later), the skill withdrawal window (43) and the skill removal box (31) when shown.
    void  RefreshHudAfterAction();
    // 0x778AC0 (ECX unused): with five Hwan orbs the local player releases the Hwan gauge (0x70A7).
    static void ReleaseHwanIfFull();
    // 0x778AE0: show the Hwan gauge count byHwanCount (stored in the local player) on the player info
    // window (control 11); bForce animates it even at 0.
    void  SetAutoFlagNotifyWnd11(BYTE byHwanCount, int bForce);
    // 0x778DA0: clear the countdown value and stop timer 22.
    void  StopTimer22();
    // 0x777F20: the magic state board (control 22) shows / refreshes (bAdd) or removes the special state
    // byKind (3..14) of dwId; each kind takes only its own arguments (CIFMagicStateBoard::UpdateSpecialState),
    // then the board lays its icons out again (also for other kinds).
    void  SendMessageByType(BYTE byKind, DWORD dwId, BYTE bAdd, DWORD dwRemaining, DWORD dwParam,
                            BYTE bPaused, BYTE byCategory);
    // 0x777EC0: remember the cursor resource nValue; while no override is set (m_nCursorOverride == -1) a changed
    // value goes to the controller at once.
    void  SetBaseValue(int nValue);
    // 0x77B6A0 (static, CPreUseItem's targeting): the ground point under the cursor of pMsg, seen from
    // the place pFrom: the world segment of the cursor ray (SWorld slot 34) gives *pTo, the region
    // manager must accept the move pFrom -> pTo; *pfDistanceSq gets the squared distance. FALSE when
    // the ray hits nothing or the point is off the mesh.
    static BOOL PickWorldPosition(const MSG* pMsg, const NavPlace* pFrom, float* pfDistanceSq, NavPlace* pTo);
    // 0x77B580 / 0x77B5B0: show pText in the notice window 35 / 42 unless it is empty.
    void  ShowNotificationIfNonEmpty(const LWString* pText);
    void  ShowNotificationIfNonEmpty42(const LWString* pText);
    // 0x77C190: read the hotkey table (+0x514) and the interface option byte from
    // Setting\SROptionSet.dat; FALSE when the file does not open.
    BOOL  LoadControlSettings();
    // 0x798B70 (stdcall, this unused): centre the interface window pWnd on the screen (slot 39).
    void  CenterWndOnScreen(CGWnd* pWnd, INT_PTR nUnused);
    // 0x78DB50: start the camera tween (kind, range, the periods of timers 4 and 5).
    void  StartCameraTween(int nKind, int nRange, int nTimer4Period, int nTimer5Period);
    // 0x798FE0: add / remove the letter alarm guide icon (55) on the alarm guide manager.
    void  ToggleLetterAlarmIcon(BYTE bOn);
    // 0x799440: show the beginner guide icon (30006) on the alarm guide manager.
    void  ShowBeginnerGuideIcon();
    // 0x799460: add / remove guide icon 179 (the quest achievement notice) on the alarm guide manager.
    void  ToggleAchievementGuideIcon(BYTE bOn);
    // 0x799B90 / 0x799C00: add / remove guide icon 165 (the mode toggle notice) / 198 (the open market)
    // on the alarm guide manager.
    void  ToggleModeGuideIcon(BYTE bOn);
    void  ShowOpenMarketIcon(BYTE bOn);
    // 0x799C30: load / remove the open-market interface (197, res_ui\open_market_2.2dt).
    void  ToggleOpenMarketResources(BYTE bOpen);
    // 0x799CC0: load (and place) / remove the free-PVP interface (187, res_uirpvp.2dt).
    void  ToggleFrPvpWnd(BYTE bOpen);
    // 0x799A20: put the free-PVP window at (screen width - 207, 77).
    void  PositionFrPvpWnd();
    // 0x79E5E0: when the server-event window (NIF 180) exists, toggle it and bring it up.
    void  FocusServerEventWnd();
    // 0x777A00: hide the window of control 161.
    void  HideWnd161();
    // 0x778C40: set the action flag (+0x4F8); a set flag also stamps the tick count (IsActionLocked
    // drops it after 20 s).
    void  SetActionFlag(BYTE bOn);
    // 0x778C70 (CNetProcessIn 0x30D5): the quest *pInfo joins the local player's quest manager; the
    // quest list window is rebuilt.
    void  AddQuest(const SQuestInfo* pInfo);
    // 0x778CB0: pQuest changed: the quest list window is rebuilt and the mini quest window shows it again.
    void  RefreshQuest(const SQuestInfo* pQuest);
    // 0x778D10: the quest dwQuestId leaves the quest manager, the quest list window and the mini quest
    // window; it is no longer the selected quest.
    void  RemoveQuest(DWORD dwQuestId);
    // 0x778E50: the three values at +0x4AC.
    void  SetValues4AC(DWORD dwA, DWORD dwB, DWORD dwC);
    // 0x778EF0 / 0x778F20: text row list n (1..3) of the A / B sets; NULL for another n.
    LList<SGInterfaceTextRowA>::Type* GetTextRowListA(BYTE byList);
    LList<SGInterfaceTextRowB>::Type* GetTextRowListB(BYTE byList);
    // 0x779680: restart timer byTimerId with byPeriod (+0x708 keeps byPeriod * 1000).
    void  RestartTimer(BYTE byTimerId, BYTE byPeriod);
    // 0x783B70 / 0x783CB0 / 0x784F70: the queued actions {nAction, nParam}.
    void  AddQueuedAction(int nAction, INT_PTR nParam);
    void  UpdateQueuedAction(int nAction, INT_PTR nParam);
    void  RemoveQueuedAction(int nAction);
    // 0x783D00 / 0x784FE0: transient item byIndex (NULL past the end) / delete it.
    CSOItem* GetTransientItem(BYTE byIndex);
    void  DeleteTransientItem(BYTE byIndex);
    // 0x78DB20
    void  SetCameraDistanceBoth(float fDistance);
    // 0x799140 (stdcall): the panel nId exists and is visible.
    BOOL  IsWndVisible(int nId);
    // 0x7992C0: hide the main popup (control 25).
    void  HideMainPopupWnd();
    // 0x799520 / 0x799540: the children 646 / 700 of NIF window 177.
    CGWndBase* FindWnd177Child646();
    CGWndBase* FindWnd177Child700();
    // 0x799B70: remove the server-event window (NIF 180) when it exists.
    void  CloseServerEventWnd();
    // 0x799BC0 / 0x799C80: load / remove the reputation (166) / quest_re (188) interfaces.
    void  ToggleReputationWnd(BYTE bOpen);
    void  ToggleQuestReWnd(BYTE bOpen);
    // 0x7990E0: flip the visibility of the quest list (NIF 76).
    void  ToggleQuestListWindow();
    // 0x799120: toggle the guild window (NIF 176), opened in the guild view.
    void  ToggleGuildWindow();
    // 0x788270: create a simple message box (CIFMessageBox, layout 9: text dialog 360 x 151) under
    // pParent (NULL: the interface) with the text strText, the title text key strTitleKey and the buttons
    // byListButtons; its buttons notify pNotifyTarget (NULL: the parent). It is centred, gets the next
    // simple box id (its control id is the id + 10000, kept in m_dwPayloadWndId) and is remembered in
    // m_mapSimpleMsgBox. NULL when the window cannot be created.
    CIFMessageBox* CreateSimpleMsgBox(CGWnd* pParent, LWString strText, LWString strTitleKey,
                                      BYTE byListButtons, CGWnd* pNotifyTarget);
    // 0x7884E0: as CreateSimpleMsgBox, but pParent is taken as it is (the original's NIF windows pass
    // themselves).
    CIFMessageBox* CreateSimpleMsgBoxEx(CGWnd* pParent, LWString strText, LWString strTitleKey,
                                        BYTE byListButtons, CGWnd* pNotifyTarget);
    // 0x7887E0 / 0x788750: the simple message box dwBoxId (NULL when none) / schedule its delete and
    // forget it (asserts that it exists).
    CGWnd* GetSimpleMsgBox(DWORD dwBoxId);
    void  CloseSimpleMsgBox(DWORD dwBoxId);
    // 0x788840 (message map): the answer nAnswer of the simple message box dwBox (an id of
    // CreateSimpleMsgBox or the box window itself) by its "simple_msgbox_type"; the box is closed. 1.
    int   HandleMessageBoxResult(DWORD_PTR dwBox, int nAnswer);
    // 0x79A7E0 (twin 0x79AB80; this in ECX, window on the stack): while the interface is shown, raise
    // a now visible pWnd (slot 20), restack the overlay windows and play the open sound; else the close
    // sound.
    void  OnWndToggled(CGWnd* pWnd);
    // 0x778DC0: start timer 11 with the period dwPeriod.
    void  StartTimer11(DWORD dwPeriod);
    // 0x77E0A0 / 0x77E0B0
    void  ClearPendingActions();
    void  ClearQueuedActions();
    // 0x783BC0 / 0x783C10
    void  AddPendingAction(int nAction, INT_PTR nParam);
    BOOL  HasPendingAction(int nAction);
    // 0x789380 / 0x7893F0 / 0x789450: the owned-data map (key -> data).
    BOOL  RegisterOwnedData(DWORD dwKey, void* pData);
    void* FindOwnedData(DWORD dwKey);
    void  RemoveOwnedData(DWORD dwKey);
    // 0x7891F0 (CNetProcessSecond, the fortress owners): fortress dwFortressId gets the owner guild
    // *pGuild unless it has one: the guild record acquired from the guild manager (its emblems
    // requested), kept in m_mapGuilds and shown on the controls bound to the fortress.
    void  AddFortressGuild(DWORD dwFortressId, SFortressGuildInfo* pGuild);
    // 0x789290 (index lib): fortress dwFortressId loses its owner guild (the record released).
    void  RemoveFortressGuild(DWORD dwFortressId);
    // 0x789300: the emblem of the guild dwGuildId (nSide 0 the guild's, 1 its union's) as the texture
    // handle a model's guild flag takes (CGame); 0 when the guild is not known. The original keys the
    // DWORD guild map with the full 32-bit argument: CNIFWorldMap::LoadGuildMarks (0x622750) passes
    // the DWORD fortress id without narrowing; CGame::BindControl (0x4FF8C0) zero-extends the low
    // word of its key (0x4FFA10 movzx ebx, di).
    CFTPRuntimeTexture* GetGuildEmblem(int nSide, DWORD dwGuildId);

    // 0x778650: select pTarget (NULL: clear the selection id only); the selection decal follows it.
    void  SetSelectedTarget(CIGIDObject* pTarget);
    // 0x777DD0 (index ExecuteActionAndClose): hand the answer of the message box pBox (its type, answer,
    // name, target id and "default" parameter; the party-match join box passes itself) to
    // OnMessageBoxResult, then close the box. The two other arguments are unused.
    bool  ExecuteActionAndClose(CIFMessageBox* pBox, int nUnused, LWString* pUnused);
    // 0x777E70: force the cursor resource nCursor (-1: back to the default cursor m_nDefaultCursor);
    // g_bClickToDrag is set only while the default cursor shows.
    void  SetCursor(int nCursor);
    // 0x777B50: m_dw61C = 46 when the equipment window's slot 6 holds an item, else 47.
    void  UpdateCachedIndex();
    // 0x777C30: the line pszText in the chat viewer (control 1) with the alpha nAlpha, the colour dwColor
    // and the channel argument nArg.
    void  PrintChat(int nAlpha, const wchar_t* pszText, DWORD dwColor, int nArg);
    // 0x777C60 (cdecl, varargs): format pszFormat into the chat viewer (control 1) with the alpha
    // nAlpha, the colour dwColor and the channel argument nArg.
    void  PrintFormattedChat(int nAlpha, DWORD dwColor, int nArg, const wchar_t* pszFormat, ...);
    // 0x78BB50: read config\command.txt (lines `<id> "<name>"`) into m_hashCommandIds; a duplicate
    // name asserts. FALSE when the file does not open.
    bool  LoadCommandDefinitions();
    // 0x78BEA0: a line starting with '/' whose first token (the '/' included) is a command of
    // config\command.txt: its id, a non-empty second token appended to *pArgs; -1 otherwise.
    // pnUnused is not touched.
    int   ResolveSlashCommand(const wchar_t* pszLine, int* pnUnused, LVector<LWString>::Type* pArgs);
    // 0x77BA50 (free): the two hour thresholds of the fatigue condition (a function-local pair, zero
    // until written).
    static BYTE* GetFatigueThresholds();
    // 0x77CB80 (ECX unused): the event music: mode 1 plays *pstrFile on music priority 1 (NULL: clears
    // it), any other mode clears the priority playing; nothing when the mode is already set.
    static void PlayEventMusic(int nMode, const LString* pstrFile);
    // 0x79A200: a window that is gone is no longer one the hide-all-windows mode restores (its id in
    // s_vecHiddenWindows is cleared).
    static void ForgetHiddenWindow(DWORD dwWindowId);
    // 0x79A620: bring the overlay windows to the top: 98 (and 32 while 98 is shown), 97, 20, 35, 42,
    // then every message box child.
    void  RaiseOverlayWindows();

    // 0x79A840: remember (x, y) as the saved position of window nControlId.
    void  SaveWndPosition(DWORD nControlId, int x, int y);
    // 0x79EB20: read Setting\wndpos.dat (version 3, written for the current resolution) and move the ten
    // movable windows to their saved positions; any other file is rewritten (SaveWindowPositions).
    void  LoadWindowPositions();
    // 0x79E620: write Setting\wndpos.dat: version 3, the window count, the resolution, then the position
    // of each movable window (a closed one: its saved position).
    void  SaveWindowPositions();

    // --- the panel windows (GInterfaceWndRelation.cpp of the original): layout sections of m_windows ---
    // 0x79A8D0: the saved position of window nId into *pPos (FALSE when none is saved); with bClamp and
    // the window present the position is kept inside the screen.
    BOOL  GetSavedWndPosition(int nId, POINT* pPos, BOOL bClamp);
    // 0x79AC50: centre the window nId (a child of pParent; NULL: of the interface) on the screen and
    // remember that position.
    void  CenterWndAndSavePosition(int nId, CGWnd* pParent);
    // 0x798BE0 (stdcall, this unused): centre the NIF window pWnd on the screen.
    static void CenterNifWndOnScreen(CNIFWnd* pWnd);
    // 0x798C50 (stdcall, this unused): centre the NIF interface dwNifId on the screen.
    static void CenterNifWnd(DWORD dwNifId);
    // 0x79ABE0: toggle the world map guide (NIF 28), loading res_ui\worldmapguide.2dt the first time.
    void  ToggleWorldMapGuide();
    // The main popup panels: show the popup on panel n, or hide it when it already shows panel n.
    void  ToggleInventoryPanel();                                           // 0x79B020 (70)
    void  ShowInventoryPanel();                                             // 0x79AF20 (70)
    void  ToggleWindow72();                                                 // 0x79AE90 (72)
    void  ToggleSkillPanel();                                               // 0x79AE00 (73)
    void  ToggleQuestPanel();                                               // 0x79ACE0 (75)
    void  ToggleWindow77();                                                 // 0x79B0B0 (77)
    void  ShowPanel77();                                                    // 0x79AF70 (77)
    void  ToggleMainPopupWnd();                                             // 0x79AFD0 (25)
    // The section windows: bOpen creates the section's controls (once) and shows the window; else the
    // window is hidden and its controls destroyed.
    void  ToggleGameGuideWnd(BYTE bOpen);                                   // 0x79B140 (32)
    void  ShowQuestInfo(BYTE bOpen);                                        // 0x79B270 (45)
    void  ToggleGuildNotifyWriteWnd(BYTE bOpen, int nNoticeType);           // 0x79B380 (47)
    void  ToggleGuildLevelUpWnd(BYTE bOpen);                                // 0x79B490 (49)
    void  ToggleNewItemMallWnd(int bShow);                                  // 0x79B580 (167)
    void  ToggleSkillWithdrawalWnd(BYTE bOpen, int nWithdrawalType);        // 0x79B690 (43)
    void  ShowPlayerModelChange(BYTE bOpen, int nInventorySlot);            // 0x79B790 (54)
    void  ShowWholeChat(BYTE bOpen, int nInventorySlot);                    // 0x79B8A0 (56)
    void  ToggleGuildMasterElectionWnd(BYTE bOpen, int nArg, int nIndex);   // 0x79B9B0 (57)
    void  ToggleGuildMasterLeaveWnd(BYTE bOpen);                            // 0x79BAD0 (58)
    void  ToggleRequestGuildWarWnd(BYTE bOpen, BYTE byDialogMode);          // 0x79BBB0 (59)
    void  ToggleGhachaWindow(BYTE bOpen);                                   // 0x79C060 (140)
    void  TogglePartyMatchReqJoinWnd(BYTE bOpen);                           // 0x79C330 (131)
    void  ToggleMentorMatchWnd(BYTE bOpen);                                 // 0x79C420 (153)
    void  ToggleGuildSummonReqWnd(BYTE bOpen);                              // 0x79C510 (132)
    void  ToggleAutoPotionWnd(BYTE bOpen);                                  // 0x79C750 (135)
    void  ToggleJobAliasWnd(BYTE bOpen, BYTE byMode, int nArg);             // 0x79C850 (63)
    void  ToggleJobActiveRankWnd(BYTE bOpen, int nJobType);                 // 0x79C930 (64)
    void  ToggleJobContributionRankWnd(BYTE bOpen, BYTE byJobType);         // 0x79CA10 (65)
    void  TogglePrevJobInfoWnd(BYTE bOpen, BYTE byA, int nA, BYTE byB, int nB, BYTE byC, int nC);  // 0x79CAF0 (66)
    void  ToggleTaxManagementWnd(BYTE bOpen);                               // 0x79CD80 (300)
    void  ToggleFortressMapWnd(BYTE bOpen);                                 // 0x79CF10 (301)
    void  ToggleFortressBusinessWnd(BYTE bOpen);                            // 0x79CBF0 (302)
    void  ToggleFortressWarApplyWnd(BYTE bOpen);                            // 0x79CCB0 (303)
    void  ToggleFortressMakeItemWnd(BYTE bOpen, int nMode);                 // 0x79CE40 (304)
    CIFWnd* ShowCheckConfirm(BYTE bOpen);                                   // 0x79CFD0 (101)
    CIFWnd* ShowSpecialtyDeal(BYTE bOpen);                                  // 0x79D0A0 (67)
    void  ToggleApprenticeShipHonorRankWnd(BYTE bOpen);                     // 0x79D180 (154)
    void  ShowApprenticeshipJudge(BYTE bOpen);                              // 0x79D290 (155)
    void  ToggleCompositeItemWnd(BYTE bOpen, int nArg);                     // 0x79D390 (36)
    void  ToggleGrantMagicAttributeWnd(BYTE bOpen);                         // 0x79D4A0 (156)
    void  ToggleWindow74();                                                 // 0x79D5B0 (panel 74)
    void  ToggleSystemMenu();                                               // 0x79DB50 (98)
    void  ToggleExtQuickSlotWnd(BYTE bOpen);                                // 0x79C600 (133)
    // 0x799330: the fortress war application window is shown (m_by7B7).
    void  SetFortressWarApplyShown(BYTE bShown) { m_by7B7 = bShown; }
private:
    // The shared body of CreateSimpleMsgBox / CreateSimpleMsgBoxEx (the original has two copies).
    CIFMessageBox* CreateSimpleMsgBoxUnder(CGWnd* pParent, LWString strText, LWString strTitleKey,
                                           BYTE byListButtons, CGWnd* pNotifyTarget, int nAssertLine);
    // The shared body of the three plain fortress toggles (300 / 301 / 302).
    void  ToggleFortressSectionWnd(BYTE bOpen, const char* pszSection, int nId);
public:

    // 0x77C8E0: an interface state that blocks opening another trade window: a pending input lock entry
    // (m_set4FC), the enchant window (NIF 168), a visible stall (33), the Ghacha window (140), the stall
    // network (NIF 150), a busy window 40, a visible exchange (26) or open market (NIF 190), and with
    // bCheckHiddenWindows the hide-all-windows mode (s_vecHiddenWindows not empty).
    BOOL  IsUiBlockingInput(BYTE bCheckHiddenWindows);
    // 0x77C9B0 (index IsActionLocked): no new action now: the interface blocks input, or m_by620 is 2 or
    // more. An action flag older than 20 s is dropped on the way.
    BOOL  IsActionLocked();
    // 0x798F60: with bShow, collect the quests the local player can take now into m_listQuestInfo (up to
    // level 40 only those of the player's country); while there are any the quest alarm icon (46) shows on the alarm guide manager, else it goes.
    void  UpdateQuestAlarmIcon(BYTE bShow);
    // 0x799020: open the stall network (NIF 150, res_ui\stallnetwork.2dt) in a town unless the interface
    // blocks it or a stall is open; close it (cancelling a pending stall network request first).
    void  ToggleStallNetworkWnd(BYTE bOpen);
    // 0x799170: show the open market (NIF 190) with its search, registration and balance pages reset and
    // centred; hide it (leaving the market mode) and tell the server.
    void  ShowOpenMarketWindow(BYTE bShow);
    // 0x799260 (stdcall, this unused): show (raised and centred) / hide the open market interface (NIF 197).
    static void ShowOpenMarketRegistration(BYTE bShow);
    // 0x799390: create the quest reward window (38) at m_nScreenX / m_nScreenY unless it exists; the window.
    CGWnd* EnsureQuestRewardWnd();
    // 0x799B10: load the server event window (NIF 180) the first time (placed at the screen's right),
    // then hand it the event progress.
    void  ShowServerEventWnd(int nEventId, int nProgress, int nMax);
    // 0x799EC0 (stdcall): window 99's text board texture.
    void  SetWindow99Texture(LString strTexture);
    // 0x799F70: show (created on first use, at the screen's right) the summoned-monster timer (151) with
    // nSeconds left; hide and destroy it.
    void  ShowSummonedMobTimer(BYTE bShow, int nSeconds);
    // 0x79A9B0: remember the current positions of the ten movable windows (s_anSavedWndIds).
    void  SaveCommonWndPositions();
    // 0x79BCD0: open the COS window (120) for the COS dwCosId; close it (saving its position).
    void  ToggleCOSWnd(BYTE bOpen, DWORD dwCosId, int nArg);
    // 0x79BE20: create the stall window (33, hidden; the stall network leaves its stall mode); close it.
    // FALSE when the interface blocks opening it.
    char  ToggleStallWnd(BYTE bOpen);
    // 0x79BF40: open the guild storage (145); close it and tell the server.
    void  ToggleGuildStorageRoomWnd(BYTE bOpen);
    // 0x79C170: open the party match window (130); close it unless a join request is in progress.
    void  TogglePartyMatchWnd(BYTE bOpen);
    // 0x79DF10: show the exchange window (26) beside the inventory panel of the main popup; hide it.
    void  ToggleExchangeWnd(BYTE bOpen);
    // 0x798E20: load the enchant window (NIF 168, res_ui\nifenchantwnd.2dt) unless the interface blocks
    // it; close it (and its socket window, NIF 172), cancelling a running operation.
    void  ToggleEnchantWnd(int bShow);
    // 0x79D620: the Escape key: drop a forced cursor; else hide the visible system menu (98); else close
    // a message box of type 30; else close the topmost open window in a fixed order (quest reward 38, game
    // guide 32, world map guide NIF 28, 43, item mall 167, the NPC store, guild storage 145, window 30,
    // stall 33, exchange 26, 23, enchant, main popup, COS, composite item, stall network, party match,
    // mentor match, NIF 189 / 188); with nothing open, show the system menu (98).
    void  HandleEscape();
    // 0x79DBD0 (index ToggleInventoryWnd): open the NPC trade window of the talk: the storage (19) for
    // nNpcKind 5, else the shop (15, titled with the NPC name; the trade COS is activated when the NPC
    // trades with it, else the inventory opens beside it); close: leave the COS trade and end the NPC
    // talk, unless a trade COS still trades there (then the trade-shop warning box, type 6).
    void  ToggleNpcTradeWnd(int nNpcKind, BYTE bOpen);

    // --- the input / packet paths (InterfaceNetwork of the original) ---
    // 0x787BD0 (index SetLocked): byLock joins m_set4FC (a "Lock : %d" trace; the NPC talk answer
    // 0xB046 adds the talk kind and the NPC functions 13 / 11).
    void  AddLock(BYTE byLock);
    // 0x787C10 (index AddEntryWithAutoId): give *pMessage the next chat sequence number and keep a copy in
    // m_mapPendingChats until the server answers; the number wraps after 250.
    void  QueueChatMessage(SChatMessage* pMessage);
    // 0x787DB0: take the pending chat line bySequence out of m_mapPendingChats (byChatType, the type the
    // server echoes, is not used). A sequence number not pending gives an empty line of type 1.
    SChatMessage TakePendingChat(BYTE byChatType, BYTE bySequence);
    // 0x78F4E0 (stdcall in the original, this passed through; CIFPlayerInfo's buttons): from the player
    // info window (75) nStat 1 raises STR (request 0x7050), 2 raises INT (0x7051), unless that request is
    // pending. The last two arguments are not used.
    void  SendStatIncrease(int nWindowId, int nStat, int nUnused3, int nUnused4);
    // 0x78F5F0: select the object dwTargetId (request 0x7045) unless the NPC window (30) already talks
    // with it; then only the action flag is dropped.
    void  SendSelectTargetPacket(DWORD dwTargetId);
    // 0x78F700 (stdcall in the original; index SendPacket7402Byte): request 0x7402 {byNameEffects}, the
    // name effect flags (the hotkey, CNIFOption).
    void  SendNameEffects(BYTE byNameEffects);
    // 0x78FF60 (stdcall in the original, this passed through): byKind 0 selects dwTargetId, 2 sends request
    // 0x70B3 for it.
    void  SelectTargetByKind(BYTE byKind, DWORD dwTargetId);
    // 0x78FC20 (index SendPacket704BTargetId): when the talk partner m_dwTalkNpcId still exists, request
    // 0x704B (end the NPC talk) for it.
    void  SendNpcCloseRequest();
    // 0x78FCF0 (index SendPetItemAction): the pet inventory requests: nAction 1 request 0x703E {COS, 1,
    // slot}, 2 request 0x703E {COS, 2}, 3 request 0x703F {COS, slot}; a slot of area 70 (the inventory)
    // is offset by the 13 equipment slots. The COS is m_dwTalkNpcId.
    void  SendPetItemAction(int nAction, int nArea, BYTE bySlot);
    // 0x78FF90 (index SendPacket7168, marked dead: its only call is CIFInventory's message-box code
    // 0x6B479B, which the analysis left outside a function): buy back the sold item byRestoreIndex from
    // the NPC m_dwTalkNpcId (request 0x7168 {npc, index}).
    void  SendItemBuyBack(BYTE byRestoreIndex);
    // 0x7901C0 (index SendNamedItemAction): use the global chatting item (consumable TypeID3 3, TypeID4 5) of
    // inventory slot nSlot with the text strMessage (request 0x704C); FALSE when the slot holds another
    // item. Called by the whole-chat window (0x7EF550).
    char  UseGlobalChatItem(int nSlot, LWString strMessage);
    // 0x7907D0: send the chat line strMessage (cut to 100 characters) of type byChatType (request 0x7025
    // {type, sequence, [receiver,] text}); types 1, 3, 4, 5, 6, 11 directly, 2 (whisper) only with a
    // receiver *pstrReceiver; other types are dropped.
    void  SendChatMessage(BYTE byChatType, const LWString& strMessage, const LWString* pstrReceiver);
    // 0x791D40 (index AttackTarget): attack dwTargetId. A user or a character with custom flag 5 (a
    // monster) is attacked through request 0x7074 {1, 1, 1, id}, or while riding through the ridden COS
    // (request 0x70C5 {COS, 2, id}); another character only when it is an attackable structure or a
    // guard (else it is selected). A sitting player stands up instead.
    void  AttackTarget(DWORD dwTargetId);
    // 0x792190: the double click of pMsg (its pt): attack the object under the cursor: another player
    // (not of the party, CanAttack with Alt, a PVP cape or level 20), a foreign COS (likewise), a monster
    // (a job monster only when selectable for the local job). The player target is selected first.
    void  HandleDoubleClick(const MSG* pMsg);
    // 0x792F00: the click on pObject: a player (selected or with Alt) or a foreign COS is attacked under
    // the PVP rules (a party member only in a fortress war, by guild relation); a monster, fortress
    // structure or guard is selected with Ctrl (or attacked when clicked again with the click option of
    // window 16), structures and guards only in a fortress war by guild relation. 1 when an attack
    // started.
    char  HandleObjectInteraction(CIGIDObject* pObject);
    // 0x793570: the left click of pMsg (its pt) in the world: the object under the cursor (a broken /
    // open structure or an untargetable job monster counts as none) is handled by
    // HandleObjectInteraction, then a teleport gate (walked to beyond 800), a dropped item (picked up
    // unless it belongs to another player outside the party), a stall (opened within 100, else walked to)
    // or an NPC (walked to beyond 240) is approached; another character is selected. A click on the
    // ground ends a pending item targeting and the NPC talk and moves the player there.
    void  HandleLeftClick(const MSG* pMsg);
    // 0x793B00: run the hotkey command dwCommandId (config\command.txt ids): 1000 sit, 1001 walk / run,
    // 1002 attack the selection, 1003 trace it, 1005 select the nearest monster, 1006 exchange, 1007 party
    // setting, 1008 pick up the nearest item, 1009 stall (asks first with a premium avatar shop state),
    // 1010 enchant, 1011 name effect, 1012 auto potion, 1014 panel 77, 1015 return to the guild's
    // fortress, 1016 party match, 1017 free PVP, 4000-4011 the emotions (request 0x3091), 5000 the pet
    // command (request 0x70C5 {COS, 11}). The first argument is unused.
    void  OnHotkeyCommand(int nUnused, DWORD dwCommandId);
    // 0x7950B0 (index SendItemMovePacket): move nQuantity (-1: the whole stack / one equipment item) of
    // the item in slot nSrcSlot of area nSrcArea to slot nDstSlot of area nDstArea through the item
    // operation request 0x7034 (areas: 0 ground, 15 NPC shop, 19 storage, 26 exchange, 70 inventory,
    // 71 equipment, 78 avatar, 122 COS, 145 guild storage). Refused while the exchange / stall /
    // enchant / ghacha / grant-magic / open-market windows lock the slots. The last argument is unused.
    void  SendItemMovePacket(int nSrcArea, int nSrcSlot, int nDstArea, int nDstSlot, int nQuantity, int nUnused);
    // 0x796660 (index SendUseItemPacket): use the inventory item of slot nSlot (request 0x704C), on the
    // item nTargetSlot of area nTargetArea (70 inventory, 71 equipment, 78 avatar; -1: no target). The
    // cooldowns, COS / pet checks and the non-stacking scrolls are tested first; a summon scroll goes
    // through the item operation request 0x7034. 0: refused with a message, 1: sent or ignored.
    char  SendUseItemPacket(int nSlot, int nTargetSlot, int nTargetArea);
    // 0x7978A0 (GInterfaceSend.cpp): buy nQuantity of the item mall item (shop dwShopId, tab byTab, slot
    // bySlot) for llPrice silk each, or llPointPrice silk points, through the item operation request
    // 0x7034 (operation 24, the item code strItemCode). Only nMallKind 12 is handled. 0 with the
    // inventory too small (text 0x1807) or both balances too low (text 0x1880); 1 when sent.
    char  SendBuyItemMallItem(int nMallKind, DWORD dwShopId, BYTE byTab, BYTE bySlot, __int64 llPrice,
                              int nQuantity, int nUnused, __int64 llPointPrice, LString strItemCode);
    // 0x797D90: the answer nAnswer (1 yes, 0 no, 2 / 3 the other buttons) of a message box of type
    // nMsgType (CIFMessageBox::MSGBOX_*): sends the request of the box (rebirth, party / guild / friend
    // answers, the crest registration, the reverse return scroll, ...). pName is the box's name argument,
    // dwParam its "default" parameter (the party-match join box itself, or the parameter count of the
    // multi-parameter boxes); the box's target object dwTargetId is unused.
    void  OnMessageBoxResult(int nMsgType, int nAnswer, LWString* pName, DWORD dwTargetId, DWORD_PTR dwParam);
    // 0x78DC50: unless camera flag 3CD / 3CE is set, aim the game camera at the local player (or the COS
    // it rides): the look-at point above the character by a lift that grows with the zoom, the yaw
    // behind the player in camera mode 1, the zoom limited by a low pitch; the result is kept in
    // m_afFollowLookAt / m_afFollowAngles.
    void  UpdateFollowCamera();

    // 0x00EEC038: the ids (CGWnd::GetWindowId) of the windows the hide-all-windows mode hid
    // (SetHideAllWndsMode 0x79DFF0 looks them up by id / ToggleAllWindows 0x79E1A0); empty while the mode is off.
    static LVector<DWORD>::Type s_vecHiddenWindows;

    // --- the input / camera / selection paths (address order) ---
    // 0x777A20: refresh the supporter chat window (161) when it exists.
    void  RefreshWnd161();
    // 0x777F00: the under-menu bar takes the pending quick slots.
    void  RefreshQuickSlotBar();
    // 0x7781B0
    void  ShowSystemMessageByType(int nType, const wchar_t* pszText);
    // 0x778310: the command code of the key *pnKey (the arrows as they are; a letter / digit key by its
    // scan code, bits 16..23 of *pdwKeyData, which also rewrites *pnKey) through the hotkey bindings
    // (m_adwPrimaryKeyBinding); -1 for no hotkey (also for the letter keys while m_bCameraFlag3CE is 1).
    int   TranslateHotkeyToCommand(int* pnKey, const DWORD* pdwKeyData);
    // 0x778B20: hide window 34 and refresh the equipment condition image (157).
    void  HideWnd34AndRefreshEquipState();
    // 0x778FF0: the mouse while targeting: a move with the turn button held turns the camera (and the
    // item targeting follows the cursor), a left click runs the targeting action. FALSE when not
    // targeting.
    BOOL  HandleTargetingMouseInput(const MSG* pMsg);
    // 0x7791A0: the wheel zoom while targeting; FALSE when not targeting.
    BOOL  HandleTargetingMouseWheel(int nKeys, int nDelta, int x, int y);
    // 0x77A220 (index ClassifyElapsedTime; thiscall on the threshold pair of GetFatigueThresholds): 0 up
    // to pbyHours[0] hours of wSeconds, 1 up to pbyHours[1] hours, 2 beyond.
    static int ClassifyFatigueTime(const BYTE* pbyHours, WORD wSeconds);
    // 0x7796D0: stop the free-PVP cape timers (27..31), reset the cape boxes, then show the local
    // player's cape (its box checked; with bShowEffect its effect) or, without one, its name effects.
    void  RefreshPlayerActionState(int bShowEffect);
    // 0x77B000: clear the magic states, the Hwan animation, the delay gauges, the COS controls and the
    // item reuse delays (a teleport / a new character).
    void  ResetInteractionWindows();
    // 0x77B540: close the message boxes, the enchant window and the stall network.
    void  CloseInteractionWindows();
    // 0x77B5E0: select the player under the cursor of pMsg (Shift: also an unpickable one); FALSE when
    // the local player is dead or no player is there.
    BOOL  SelectPlayerUnderCursor(const MSG* pMsg);
    // 0x77C9F0: the Tab target: the next player beyond the selection's distance, else the nearest one;
    // 0 for none.
    DWORD FindNextTarget();
    // 0x77D8D0 (message map, WM_KEYUP): the released arrows stop the movement, 'V' / 'Z' end the
    // capture mode / the item names; the debug camera keys (NumPad 1..4, F8) while m_bCameraFlag3CE.
    int   OnKeyUp(int nChar, int nRepCnt, DWORD dwFlags);
    // 0x77B660: start the item reuse delay and the skill cooldown of group byGroup.
    void  UpdateActionControllers(BYTE byGroup, int nRemainTime, int nTotalTime);
    // 0x77B7D0: turn the camera towards the object dwTargetId.
    void  TurnCameraToTarget(DWORD dwTargetId);
    // 0x77E730: clear the interface state set and hide the exchange, NPC store, storage and main popup.
    void  HideMainPopupWindows();
    // 0x77F150 (index ClearPendingActionAndNotify): stop the logout countdown with its notice.
    void  CancelLogoutCountdown();
    // 0x77F230 (stdcall in the original): the party hotkeys: '1' selects the local player, '2'.. the
    // party members of the quick party window; FALSE without such a member.
    BOOL  SelectPartyMemberByHotkey(int nKey);
    // 0x780420: camera mode nMode (0 free, 1 third person, 2 quarter view) with its notice.
    void  SetCameraMode(int nMode);
    // 0x780590: the next (-1) / previous (-2) camera mode, or nMode itself.
    void  CycleCameraMode(int nMode);
    // 0x780610 (message map, WM_KEYDOWN): the arrows move, F1 .. F4 page the quick bar, F9 / F10 / F12;
    // then the bound hotkey (TranslateHotkeyToCommand): the windows, COS commands, targets, the siege
    // filters, or (unbound) the quick bar digits and Ctrl + digit party members.
    int   OnKeyDown(int nChar, int nRepCnt, DWORD dwFlags);
    // 0x780EE0: dwTargetId is the selection of the target and quick party windows; the dead local player
    // selected opens the revive box.
    void  OnTargetChanged(DWORD dwTargetId);
    // 0x780FE0: the logout countdown (timer 9, every second): byMode at +0x39C, nSeconds at +0x3A0, the
    // remaining time as a notice and an error-type system message.
    void  StartLogoutCountdown(BYTE byMode, int nSeconds);
    // 0x781120: the fortress revive countdown (timer 22) from nCount with its notice.
    void  SetFortressReviveCount(int nCount);
    // 0x781250 (index StartTimer13): the guild war end countdown (timer 13) from bySeconds.
    void  StartGuildWarEndCountdown(BYTE bySeconds);
    // 0x782620 (index CreateMessageBox): replace window 31 by a new skill practice (kinds 0 / 3) or
    // skill removal box (1 / 4), raise and centre it; the window.
    CIFWnd* CreatePracticeBox(int nKind);
    // 0x783610: move the follow look-at point and the camera working positions by *pOffset; the region
    // title follows the local player's region.
    void  TranslateCameraTarget(const D3DXVECTOR3* pOffset);
    // 0x7836D0: the local player's abnormal states become dwMask (pSlots: the state of each bit): the
    // magic state board follows, a state that came or went is announced.
    void  ApplyOptionMask(DWORD dwMask, int nUnused, const LVector<SAbnormalState>::Type* pSlots);
    // 0x7851E0 (index ClearInterfaceOwnedTree): free every owned data block and empty the map.
    void  ClearOwnedData();
    // 0x786F30 (CPSMission, entering the game world): the in-game windows: the equipment / inventory
    // panels, the NIF panels, the layout of the under menu bar and the chat, the timers 1 / 2 / 3 / 12,
    // the selection marker, the buff icons, the region title, the event gates and the default quick bar.
    void  InitializeGameWindows();
    // 0x787860: leaving the game world: stop the music, close every game window and COS interface,
    // clear the drop items and the owned data.
    void  CloseInterfaceWindows();
    // 0x788180: the logout countdown ran out: save the window positions and the block list, then quit
    // (mode 1) or go back to the title (mode 2, a new session).
    void  LeaveGame();
    // 0x788FB0: remove the highlight entities of m_listTargetHighlights except dwKeepId.
    void  RemoveTargetHighlights(DWORD dwKeepId);
    // 0x7890C0 (index ClearPendingObjectList): remove every highlight entity and empty the list.
    void  ClearTargetHighlights();
    // 0x78AE00: a key released while targeting: Escape ends the targeting mode. FALSE when not targeting.
    BOOL  HandleTargetingKeyUp(int nChar, int nRepCnt, DWORD dwFlags);
    // 0x78B660 (message map, WM_CHAR): '~' toggles the console; Enter focuses the console or the chat
    // input, Escape runs HandleEscape (keys that are no hotkey).
    int   OnChar(int nChar, int nRepCnt, DWORD dwFlags);
    // 0x78B710 (index ClearItemListReturn): a copy of the transient item list.
    LList<CSOItem*>::Type GetTransientItemList();
    // 0x78D900: keep a copy of pItem with wQuantity in the transient (buy-back) list (at most five, the
    // oldest goes); byIndex 0xFF keeps it nowhere.
    void  AddTransientEffect(BYTE byIndex, const CSOItem* pItem, WORD wQuantity);
    // 0x78DEF0: pull the camera in front of the world geometry between the look-at point and the eye.
    void  UpdateCameraCollision(BYTE bUnused);
    // 0x78E0E0: the debug camera paths: m_bCameraFlag3CD plays the camera data scenario,
    // m_bCameraFlag3CE flies the camera with the keys.
    void  UpdateCameraMotion();
    // 0x78E5D0: the socket cursors (174 / 175) cancel the socket operation of the enchant window.
    void  CancelTargetMenuAction();
    // 0x78EAE0: the Tab key may select pTarget: alive, not selected, attackable (in a fortress war: a
    // player of a foreign, non-allied guild).
    BOOL  CanCycleToTarget(CICharactor* pTarget);
    // 0x78F7C0: stop the moving local character (request 0x7074 {2}), at most every 2 s.
    void  RequestStopMovement();
    // 0x78F8D0: the click of pMsg moves the player (the ride when riding): with bTarget it approaches
    // the object m_dw634 (byArrivalAction: what happens on arrival), else it walks to the ground point
    // under the cursor or, over the sky, along that heading. Stops the current action (m_by620) and the
    // restart countdown first; a sitting player only stands up.
    void  MovePlayerFromMouse(const MSG* pMsg, BYTE bTarget, BYTE byArrivalAction);
    // 0x79DFF0: bHide hides every visible child window (remembered in s_vecHiddenWindows, the target
    // window excepted); off shows the remembered ones again.
    void  SetHideAllWndsMode(BYTE bHide);
    // 0x79E1A0: flip the hide-all-windows mode.
    void  ToggleAllWindows();
    // 0x79E350: close the window an escape closes (target click mode, the talk's storage / store, the NPC
    // window, the skill withdrawal window), then end the interface state set.
    void  OnEscapeCloseWnds();
    // 0x79E490: open the game guide (created hidden the first time) at topic nTopic; bShow shows it.
    void  ShowGameGuideTopic(int nTopic, int bShow);
    // 0x79E510: create and show the trade information window (159, layout "TradeInfo"); close it.
    void  ToggleTradeInfoWnd(BYTE bOpen);
    // 0x79F030: place the HUD windows for the current screen size, centre the dialog windows and pull
    // every child window that left the screen back in.
    void  ArrangeWindows();
    // 0x79F690: the help key: close the game guide or open it.
    void  ToggleHelpWindow();
    // 0x79F6F0: create the game guide hidden when missing; a topic opens it there (game option 0x19) or
    // shows the event guide icon at that state.
    void  ShowGameGuideOrIcon(int nTopic, int nUnused);

public:
    CInterfaceResource m_windows;                 // +0x36C the panels (resinfo\ginterface.txt), by control id
    BYTE   m_bCountdownActive;                    // +0x39C StartCountdown 0x780FE0 / OnTimer
    BYTE   abyPad39D[3];
    DWORD  m_dwCountdownDeadline;                 // +0x3A0 0x7FFFFFFF when idle
    DWORD  m_dwCountdownValue;                    // +0x3A4 OnTimer / SetFortressReviveCount
    CGWnd* m_pWnd161;                             // +0x3A8 control 161 (OnCreate)
    CGWnd* m_pWnd410;                             // +0x3AC control 410 (OnCreate)
    CGWnd* m_pQuickStateWnd;                      // +0x3B0 CIFQuickStateWnd (420): HP / MP bars of a player
    CGWnd* m_pQuickStateHalfWnd;                  // +0x3B4 CIFQuickStateHalfWnd (421): HP bar of a monster / COS
    float  m_afCameraOffset[3];                   // +0x3B8
    int    m_nMouseX;                             // +0x3C4 HandleMouseInput
    int    m_nMouseY;                             // +0x3C8
    BYTE   m_by3CC;                               // +0x3CC 1
    BYTE   m_bCameraFlag3CD;                      // +0x3CD camera update flags
    BYTE   m_bCameraFlag3CE;                      // +0x3CE (CICharactor::ProcessActionFlagKind3)
    BYTE   m_bWheelEnabled;                       // +0x3CF 1: OnMouseWheel zooms
    float  m_afCameraMotion[5];                   // +0x3D0 UpdateCameraMotion 0x78E0E0
    int    m_nCameraMode;                         // +0x3E4 0..2 (SetCameraMode 0x780420 / CycleCameraMode 0x780590)
    float  m_fCameraDistance;                     // +0x3E8 the camera distance applied (OnCreate: the engine's)
    float  m_fCameraZoom;                         // +0x3EC the wheel's target distance (10 .. 150)
    float  m_f3F0;                                // +0x3F0
    BYTE   m_by3F4;                               // +0x3F4 UpdateCameraCollision
    BYTE   abyPad3F5[3];
    float  m_f3F8;                                // +0x3F8 50.0
    CCameraWorking* m_pCameraWorking;             // +0x3FC owned (operator new 0x118)
    CIFCameraDataWnd*     m_pCameraDataWnd;       // +0x400 the console's "Camera" key window
    CIFCameraDataMainWnd* m_pCameraDataMainWnd;   // +0x404 its main window
    DWORD  m_adwTimerState[4];                    // +0x408 .. +0x414 OnTimer
    float  m_f418;                                // +0x418
    float  m_f41C;                                // +0x41C
    DWORD  m_dw420;                               // +0x420
    BYTE   m_by424;                               // +0x424
    BYTE   abyPad425[3];
    float  m_afCameraTarget[3];                   // +0x428 copied from the engine camera (OnCreate)
    float  m_afFollowLookAt[3];                   // +0x434 the look-at point UpdateFollowCamera last set
    float  m_afFollowAngles[4];                   // +0x440 .. +0x44C the camera's pitch, yaw, roll and distance
                                                  //        UpdateFollowCamera last left
    CCameraSlid* m_pCameraSlid;                   // +0x450 OnCreate (operator new 0x30); deleted by OnDestroy
    BYTE   m_bTimer13Active;                      // +0x454 StartTimer13 0x781250 / OnTimer
    BYTE   abyPad455[3];
    LList<SGInterfaceTextRowA>::Type m_alistTextA[3];   // +0x458 / +0x464 / +0x470
    LList<SGInterfaceTextRowB>::Type m_alistTextB[3];   // +0x47C / +0x488 / +0x494
    LList<CSOItem*>::Type m_listTransientItems;   // +0x4A0 AddTransientEffect 0x78D900 (items deleted by the destructor)
    DWORD  m_dw4AC;                               // +0x4AC
    DWORD  m_dw4B0;                               // +0x4B0
    DWORD  m_dw4B4;                               // +0x4B4
    LList<SGInterfaceValuePair>::Type m_listQueuedActions;    // +0x4B8 UpdateQueuedAction 0x783CB0
    LList<SGInterfaceValuePair>::Type m_listPendingActions;   // +0x4C4 {nAction, nParam}
    LMap<DWORD, SGuildRecord*>::Type m_mapGuilds;   // +0x4D0 the guild records by guild id (shared through the
                                                  //        guild manager; GetGuildEmblem, ClearGuilds)
    LList<LWString>::Type m_listConquerStrings;   // +0x4DC the queued fortress conquest lines (OnTimer 24)
    DWORD  m_dwSubstituteRefObjId;                // +0x4E8 ref object a CICMonster of the substitute record takes
    int    m_nSlotFrame;                          // +0x4EC the slot warning frame 0..16 (OnTimer 3)
    DWORD  m_dwShownAbnormalMask;                 // +0x4F0 the abnormal states ApplyOptionMask last showed
    DWORD  m_dw4F4;                               // +0x4F4
    BYTE   m_by4F8;                               // +0x4F8
    BYTE   m_bInterfaceOption;                    // +0x4F9 Read/WriteInterfaceOptionByte
    BYTE   abyPad4FA[2];
    LSet<BYTE>::Type m_set4FC;                    // +0x4FC
    BYTE   m_by508;                               // +0x508 ToggleExchangeWnd: the exchange window is shown
    BYTE   m_by509;                               // +0x509 ToggleExchangeWnd clears it
    BYTE   m_bSelectRequested;                    // +0x50A SendSelectTargetPacket sets it (inline 0x7787B0)
    BYTE   abyPad50B;
    int    m_nCursorOverride;                     // +0x50C the cursor resource SetCursor forced (-1: the default)
    int    m_nDefaultCursor;                      // +0x510 the default cursor resource (SetBaseValue)
    DWORD  m_adwPrimaryKeyBinding[33];            // +0x514 FillDefaultHotkeyVKs, then LoadControlSettings
    DWORD  m_adwSecondaryKeyBinding[33];          // +0x598
    DWORD  m_dw61C;                               // +0x61C
    BYTE   m_by620;                               // +0x620
    BYTE   abyPad621[3];
    DWORD  m_dwHoverEntityId;                     // +0x624 the entity under the mouse (OnTimer 1 marks it)
    DWORD  m_dwSelectedObjectId;                  // +0x628 GID of the selected object
    DWORD  m_dwTalkNpcId;                         // +0x62C the NPC the player talks with (SendNpcCloseRequest)
    DWORD  m_dwPrevSelectedObjectId;              // +0x630 the previous selection (SetSelectedTarget; not
                                                  //        updated when an item is selected)
    DWORD  m_dw634;                               // +0x634
    float  m_f638;                                // +0x638 40.0
    float  m_f63C;                                // +0x63C 20.0
    CIODecal* m_pSelectionDecal;                  // +0x640 the selection marker under the selected object
                                                  //        (InitializeGameWindows 0x786F30 creates it)
    DWORD  m_dw644;                               // +0x644
    BYTE   m_by648;                               // +0x648 0xFF (CICPlayer::OnTimer's death message box)
    BYTE   m_by649;                               // +0x649
    BYTE   m_by64A;                               // +0x64A
    BYTE   m_by64B;                               // +0x64B
    SGInterfaceAutoMatchQueue m_autoMatchQueue;   // +0x64C the party-match auto-match queue (constructor 0x7897B0)
    BYTE   m_byChatSequence;                      // +0x664 the next chat sequence number (0..250, QueueChatMessage)
    BYTE   abyPad665[3];
    LMap<BYTE, SChatMessage>::Type m_mapPendingChats;         // +0x668 the sent chat lines by sequence number
    LHashMap<LWString, DWORD>::Type m_hashCommandIds;         // +0x674 config\command.txt: command name -> id
                                                              //        (LoadCommandDefinitions)
    LList<SGInterfaceChatLine>::Type m_listChatHistory;       // +0x69C
    DWORD  m_nChatHistoryCount;                   // +0x6A8
    CNavigationDeadreckon m_navDeadreckon;        // +0x6AC (ctor 0x9EB200, dtor 0x9EB110)
    CAutoPotion* m_pAutoPotion;                   // +0x6FC owned (operator new 0x3C)
    BYTE*  m_pCrestImage;                         // +0x700 the 256-byte crest image a crest item sends (SendUseItemPacket)
    BYTE   m_bEventGatesCreated;                  // +0x704 the event gates / mall notice exist (InitializeGameWindows)
    BYTE   abyPad705[3];
    int    m_nCapeBlinkTicks;                     // +0x708 the ticks left of a free-PVP cape timer (RestartTimer; OnTimer 27..31)
    DWORD  m_dw70C;                               // +0x70C
    LMap<DWORD, POINT>::Type m_mapWndPositions;   // +0x710 the saved position of a window by control id
                                                  //        (SaveWndPosition; Setting\wndpos.dat)
    BYTE   m_bHideStatusBars;                     // +0x71C no status bar is drawn over characters while set
    BYTE   abyPad71D[3];
    CGWnd* m_pRootWnd;                            // +0x720 the 1600x1200 root (OnCreate)
    CGWnd* m_pWnd30;                              // +0x724 control 30
    CGWnd* m_pMainPopupWnd;                       // +0x728 control 25
    CIFWnd* m_pMessageBox;                        // +0x72C control 31: the layout's box, replaced by a practice box (CreatePracticeBox 0x782620)
    CIFHelperBubbleWindow* m_pHelperBubble;       // +0x730 the tooltip bubble (control 97)
    CGWnd* m_pWnd103;                             // +0x734 control 103
    DWORD  m_dw738;                               // +0x738
    DWORD  m_dw73C;                               // +0x73C
    CGWnd* m_apWindowRef[2];                      // +0x740 SetWindowReference
    CMessageBoxManager m_msgBoxManager;           // +0x748 the open message boxes
    CMessageTipManager*     m_pMessageTip;        // +0x774 owned (operator new 0x30)
    CSkillCoolTimeManager*  m_pSkillCoolTime;     // +0x778 owned (operator new 0x14)
    CItemReuseDelayManager* m_pItemReuseDelay;    // +0x77C owned (operator new 0x28)
    CSkillRunTimeManager*   m_pSkillRunTime;      // +0x780 owned (operator new 0x24)
    LList<CGWndBase*>::Type m_listHoverWindows;   // +0x784 the windows under the mouse (OnCreate, OnTimer)
    DWORD  m_dw790;                               // +0x790
    int    m_nScreenX;                            // +0x794 200 (SetScreenCoordinates)
    int    m_nScreenY;                            // +0x798 200
    BYTE   m_by79C;                               // +0x79C
    BYTE   abyPad79D[3];
    int    m_n7A0;                                // +0x7A0 64
    DWORD  m_dw7A4;                               // +0x7A4
    DWORD  m_dw7A8;                               // +0x7A8
    DWORD  m_dw7AC;                               // +0x7AC
    int    m_n7B0;                                // +0x7B0 -1
    BYTE   m_by7B4;                               // +0x7B4 (0x7992E0) while set, CIFWnd::CloseWindow closes
                                                  //        the store through the inventory toggle
    BYTE   m_by7B5;                               // +0x7B5
    BYTE   m_by7B6;                               // +0x7B6
    BYTE   m_by7B7;                               // +0x7B7
    WORD   m_wPlaySeconds;                        // +0x7B8 the play time of the fatigue system (OnTimer 12; at most 60000)
    BYTE   m_bInputLock;                          // +0x7BA 1: key / wheel / mouse input ignored
    BYTE   abyPad7BB;
    LMap<DWORD, CGWnd*>::Type m_mapSimpleMsgBox;  // +0x7BC the simple message boxes by id (CreateSimpleMsgBox 0x788270)
    DWORD  m_dwLastSimpleMsgBoxId;                // +0x7C8 the id the next simple message box gets (0, 1, ...)
    BYTE   m_by7CC;                               // +0x7CC
    BYTE   m_by7CD;                               // +0x7CD
    BYTE   abyPad7CE[2];
    float  m_f7D0;                                // +0x7D0 100.0 (UpdateCameraMotion)
    BYTE   m_by7D4;                               // +0x7D4
    BYTE   abyPad7D5[3];
    DWORD  m_dw7D8;                               // +0x7D8
    BYTE   m_by7DC;                               // +0x7DC
    BYTE   abyPad7DD[3];
    DWORD  m_adwArrowKey[3];                      // +0x7E0 UpdateArrowKeyMovement 0x77B070
    int    m_nTargetingMode;                      // +0x7EC
    int    m_nTargetingContext;                   // +0x7F0 -1
    CPreUseItem* m_pTargetingObject;              // +0x7F4 owned (MemCacheAlloc 0x20, ctor 0x629ED0)
    LList<CQuestData*>::Type m_listQuestInfo;     // +0x7F8 GetQuestInfoEntries
    int    m_nQuestInfoCount;                     // +0x804
    LList<DWORD>::Type m_listTargetHighlights;    // +0x808 RemoveTargetHighlights 0x788FB0
    DWORD  m_dw814;                               // +0x814
    const SItemRecord* m_pPendingItemRecord;      // +0x818 the item record SetPendingResource keeps (the skill
                                                  //        withdrawal item; LoadPendingResource 0x779340)
    CBattleArenaMgr* m_pBattleArena;              // +0x81C GetOrCreateAuxiliaryObject 0x7793C0 (CICharactor::UpdateNameColor tests it)
    CNIFWnd* m_pOpenMarket;                       // +0x820 a CNIFOpenMarket (unported; GetOrCreateWindow520)
    CNIFWnd* m_pOpenMarketRegister;               // +0x824 a CNIFOpenMarketRegistrationWnd (GetOrCreateWindow521)
    CNIFWnd* m_pOpenMarketBalance;                // +0x828 a CNIFOpenMarketBalanceWnd (GetOrCreateWindow522)
    BYTE   m_bDragging;                           // +0x82C HandleMouseInput
    BYTE   m_bDragMoved;                          // +0x82D
    BYTE   abyPad82E[2];
    POINT  m_ptDragStart;                         // +0x830 the screen cursor where a camera drag began (GetCursorPos)
    LVector<DWORD>::Type m_vecTrackedQuestIds;    // +0x838 the mini quest list's quests kept over CloseInterfaceWindows
    LMap<DWORD, void*>::Type m_mapOwnedData;      // +0x848 Register / Find / RemoveOwnedData (malloc'ed blocks)

private:
    CGInterface(const CGInterface&);              // not defined
    CGInterface& operator=(const CGInterface&);   // not defined
};

C_ASSERT(sizeof(CGInterface) == 0x854);
C_ASSERT(offsetof(CGInterface, m_windows)              == 0x36C);
C_ASSERT(offsetof(CGInterface, m_dwCountdownDeadline)  == 0x3A0);
C_ASSERT(offsetof(CGInterface, m_pQuickStateWnd)       == 0x3B0);
C_ASSERT(offsetof(CGInterface, m_pQuickStateHalfWnd)   == 0x3B4);
C_ASSERT(offsetof(CGInterface, m_bCameraFlag3CE)       == 0x3CE);
C_ASSERT(offsetof(CGInterface, m_nCameraMode)          == 0x3E4);
C_ASSERT(offsetof(CGInterface, m_pCameraWorking)       == 0x3FC);
C_ASSERT(offsetof(CGInterface, m_afCameraTarget)       == 0x428);
C_ASSERT(offsetof(CGInterface, m_pCameraSlid)          == 0x450);
C_ASSERT(offsetof(CGInterface, m_alistTextA)           == 0x458);
C_ASSERT(offsetof(CGInterface, m_alistTextB)           == 0x47C);
C_ASSERT(offsetof(CGInterface, m_listTransientItems)   == 0x4A0);
C_ASSERT(offsetof(CGInterface, m_listQueuedActions)    == 0x4B8);
C_ASSERT(offsetof(CGInterface, m_listPendingActions)   == 0x4C4);
C_ASSERT(offsetof(CGInterface, m_mapGuilds)            == 0x4D0);
C_ASSERT(offsetof(CGInterface, m_listConquerStrings)              == 0x4DC);
C_ASSERT(offsetof(CGInterface, m_dwSubstituteRefObjId) == 0x4E8);
C_ASSERT(offsetof(CGInterface, m_bInterfaceOption)     == 0x4F9);
C_ASSERT(offsetof(CGInterface, m_set4FC)               == 0x4FC);
C_ASSERT(offsetof(CGInterface, m_nCursorOverride)      == 0x50C);
C_ASSERT(offsetof(CGInterface, m_nDefaultCursor)       == 0x510);
C_ASSERT(offsetof(CGInterface, m_adwPrimaryKeyBinding) == 0x514);
C_ASSERT(offsetof(CGInterface, m_adwSecondaryKeyBinding) == 0x598);
C_ASSERT(offsetof(CGInterface, m_dwSelectedObjectId)   == 0x628);
C_ASSERT(offsetof(CGInterface, m_dwPrevSelectedObjectId) == 0x630);
C_ASSERT(offsetof(CGInterface, m_f638)                 == 0x638);
C_ASSERT(offsetof(CGInterface, m_pSelectionDecal)      == 0x640);
C_ASSERT(offsetof(CGInterface, m_by648)                == 0x648);
C_ASSERT(offsetof(CGInterface, m_autoMatchQueue)       == 0x64C);
C_ASSERT(offsetof(CGInterface, m_byChatSequence)       == 0x664);
C_ASSERT(offsetof(CGInterface, m_mapPendingChats)      == 0x668);
C_ASSERT(offsetof(CGInterface, m_hashCommandIds)       == 0x674);
C_ASSERT(offsetof(CGInterface, m_listChatHistory)      == 0x69C);
C_ASSERT(offsetof(CGInterface, m_navDeadreckon)        == 0x6AC);
C_ASSERT(offsetof(CGInterface, m_pAutoPotion)          == 0x6FC);
C_ASSERT(offsetof(CGInterface, m_mapWndPositions)      == 0x710);
C_ASSERT(offsetof(CGInterface, m_bHideStatusBars)      == 0x71C);
C_ASSERT(offsetof(CGInterface, m_pRootWnd)             == 0x720);
C_ASSERT(offsetof(CGInterface, m_pHelperBubble)        == 0x730);
C_ASSERT(offsetof(CGInterface, m_apWindowRef)          == 0x740);
C_ASSERT(offsetof(CGInterface, m_msgBoxManager)        == 0x748);
C_ASSERT(offsetof(CGInterface, m_pMessageTip)          == 0x774);
C_ASSERT(offsetof(CGInterface, m_pSkillRunTime)        == 0x780);
C_ASSERT(offsetof(CGInterface, m_listHoverWindows)     == 0x784);
C_ASSERT(offsetof(CGInterface, m_n7B0)                 == 0x7B0);
C_ASSERT(offsetof(CGInterface, m_by7B4)                == 0x7B4);
C_ASSERT(offsetof(CGInterface, m_wPlaySeconds)          == 0x7B8);
C_ASSERT(offsetof(CGInterface, m_mapSimpleMsgBox)      == 0x7BC);
C_ASSERT(offsetof(CGInterface, m_f7D0)                 == 0x7D0);
C_ASSERT(offsetof(CGInterface, m_adwArrowKey)          == 0x7E0);
C_ASSERT(offsetof(CGInterface, m_pTargetingObject)     == 0x7F4);
C_ASSERT(offsetof(CGInterface, m_listQuestInfo)        == 0x7F8);
C_ASSERT(offsetof(CGInterface, m_nQuestInfoCount)      == 0x804);
C_ASSERT(offsetof(CGInterface, m_listTargetHighlights) == 0x808);
C_ASSERT(offsetof(CGInterface, m_nScreenX)             == 0x794);
C_ASSERT(offsetof(CGInterface, m_pPendingItemRecord)   == 0x818);
C_ASSERT(offsetof(CGInterface, m_pBattleArena)         == 0x81C);
C_ASSERT(offsetof(CGInterface, m_pOpenMarket)          == 0x820);
C_ASSERT(offsetof(CGInterface, m_ptDragStart)          == 0x830);
C_ASSERT(offsetof(CGInterface, m_vecTrackedQuestIds)               == 0x838);
C_ASSERT(offsetof(CGInterface, m_mapOwnedData)         == 0x848);

// 0x0110F80C: the interface (set by the constructor, cleared by the destructor).
extern CGInterface* g_pCGInterface;

struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CGInterfaceRuntimeClass;
