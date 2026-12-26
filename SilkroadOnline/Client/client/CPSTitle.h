#pragma once

#include <windows.h>          // BYTE, DWORD, WORD, MSG
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LMap / LList / LWString
#include "CPSOuterInterface.h"
#include "BSNet/UdpPing.h"     // CUdpPingClient (m_pingClient)
#include "SShardInfo.h"

class CIFWnd;

// CPSTitle (RTTI .?AVCPSTitle@@, vftable 0xDD92BC, 41 slots, sizeof 0x1C8 -- the factory CreateObject
// 0x86D070 allocates 456 bytes). Direct base CPSOuterInterface at +0 (nonvirtual). The title / login
// screen (layout resinfo\pstitle.txt): the intro camera flies over the world region behind the title
// (CPSLogo prepared it), then the login form shows (state 1). The shard (server) list comes from the
// gateway (0x6101 -> 0xA101, delivered by the network layer as notification 0xFF2), the ping servers
// (0x6106 -> 0xA106) are probed over UDP and their latency shown in the list, the login result comes
// as notification 0xFF3; an accepted login switches to CPSCharacterSelect (entry mode 0).
//
// Vtable (slot: address name), inherited slots in brackets:
//   0 0x86CEF0 GetClassMetadataAddress      1 0x86CF00 GetClassMetadataValue    2 0x86D050 ~CPSTitle
//   3 0x864800 GetSharedDispatchMetadata (the message map 0xDD8A68)
//  [4 CObjChild]                            5 0x864D40 OnTimer (the block-detail popup timer)
//   6 0x86BFC0 ReturnZeroForArgument (ProcessPacket)
//  [7..9 CGWndBase]
//  10 0x86B190 OnCreate                    11 0x864810 OnDestroy (world option 23, intro movie)
//  12 0x8691B0 UpdateChildrenAndOrder (Update)
//  13 0x869430 DispatchEnabledPhases (Render: the base, then the world)
//  [14..16 CGWnd]
//  17 0x8658C0 DispatchInputTree (a click skips the intro camera)
//  [18..37 CGWndBase / CGWnd]  [38, 39 CProcess]  [40 CPSOuterInterface::ShowQuitDialog]
//
// Message map 0xDD8A68 {base 0xE08E2C, entries 0xEC34E0; filled by the dynamic initializer 0xD75890}:
//   command (control) 57 -> UpdateSelectedChannel     58 -> SelectFirstChannel      59 -> SelectSecondChannel
//   46 -> ShowChannelSelection   44 -> OnServerListOpen   55 -> OnServerListClose   11 -> SubmitLogin
//   12 -> OnQuitClicked          56 -> ConfirmServerSelection                        800 -> OnBlockDetailClicked
//   WM_CHAR -> HandleKey         0x8064 -> HandleLoginConfirmation
//   notify 0x806D from 51 -> OnServerListRowNotify   0x806E from 51 -> HandleServerSelection
//   notify 0x806B from 54 -> OnServerSliderScrolled  0x806B from 76 -> OnUnitySliderScrolled
//   (entry 16, command 41 code 2, has no handler)
class CPSTitle : public CPSOuterInterface
{
public:
    // A ping server of the gateway's 0xA106 list (value of m_pingServers, 40 bytes; key = its id, the
    // byFarmId of the shards it serves).
    struct SPingServer
    {
        WORD     wIndex;          // +0x00 position in the 0xA106 list (also the UDP endpoint id; the
                                  //       ping reply (window message 1174) names it)
        DWORD    dwUnused04;      // +0x04 never read: ProcessPacket copies an uninitialised temporary
        LWString strLatency;      // +0x08 latency text shown in the server list ("N/A" until a reply)
        DWORD    dwRefreshStamp;  // +0x24 m_dwPingStamp of the last ping round
    };

    // A row of the server list (element of m_servers, 72 bytes, 80-byte list nodes): a shard of the
    // gateway's list plus its display name. Implicit members: copy constructor 0x866B50, assignment
    // 0x866BD0, destructor 0x866070.
    struct SServerEntry : public SShardInfo
    {
        BYTE     bTaggedServer;   // +0x28 the server name ended in the "#$T" tag (yellow row; the
                                  //       login copies it into the settings, see RequestLogin)
        BYTE     reserved_29[3];  // +0x29
        LWString strDisplayName;  // +0x2C the server name (wide) without the tag; the list's column 0

        // The zeroed temporaries of PopulateServerList (inline).
        SServerEntry() : bTaggedServer(0) {}
        // 0x867830: copy the shard and derive the display name (the "#$T" tag cut off).
        void AssignShard(const SShardInfo& shard);
    };

    // The notification parameter of the list / slider messages (0x806B / 0x806D): +0x0C the row or the
    // position.
    struct SControlNotify
    {
        DWORD reserved_00[3];     // +0x00
        int   nValue;             // +0x0C
    };

public:
    // slot 0 (0x86CEF0): return the CPSTitle runtime-class record (0x00EEDBC4).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x86CF00): return the record's +0x0C dword (0x00EEDBD0, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor body 0x86CD60; scalar deleting thunk 0x86D050 is compiler-emitted and
    // frees through MemCacheFree.
    virtual ~CPSTitle();
    // slot 3 (0x864800): the CPSTitle message map (0xDD8A68).
    virtual void* GetSharedDispatchMetadata();
    // slot 5 (0x864D40): CPSOuterInterface::OnTimer, then TIMER_BLOCK_DETAIL hides the block-detail
    // popup and stops.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 6 (0x86BFC0): ProcessPacket: the gateway notifications 0xFF1 (connect result), 0xFF2 (shard
    // list), 0xFF3 (login result), 0xFFC (notice), 0x1002 / 0x1003 (the confirmation code box), and the
    // ping server list 0xA106 (the ping endpoints on UDP 15850). 0.
    virtual int ReturnZeroForArgument(void* pMsg);
    // slot 10 (0x86B190): build the screen (layouts Title / Login / Server / Slider / Channel /
    // ChannelList / Validate [/ UnityServer / Unity_Slider]), request the lists, start the intro
    // camera (or the login form directly for entry mode 1). 1.
    virtual char OnCreate(int nParam);
    // slot 11 (0x864810): world option 23 back on, release the intro movie; 1.
    virtual char OnDestroy();
    // slot 12 (0x8691B0): Update: the base update; the ping rounds (every 3 s while connected); the
    // shard list refresh (every 5 s while the server list is shown); the login cooldown; the intro
    // camera into the main frame's camera; the world around it; the login form once the intro
    // camera finished; the unity-server slider; the intro movie.
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x869430): Render: the base render, z-buffer on, the world.
    virtual int DispatchEnabledPhases();
    // slot 17 (0x8658C0): a left click during the intro camera (state 0) shows the login form at once.
    virtual char DispatchInputTree(MSG* pMsg);

public:
    // 0x86CF10: CPSOuterInterface ctor, the empty containers and strings, the ping client, ping stamp 1,
    // world option 8 = 2, no popup.
    CPSTitle();

    // 0x86D070: factory create entry: MemCacheAlloc(0x1C8) + ctor; NULL when the allocation fails.
    static CPSTitle* CreateObject();
    // 0x864720: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CPSTitle* pObject);

    // 0x864840: remember bRequested, send the shard list request (0x6101) and restart the 5 s refresh
    // timer.
    void RequestServerList(BYTE bRequested);

    // --- message-map handlers ---
    // 0x864C80 (command 44): SetServerListVisible(1, 0).
    void OnServerListOpen();
    // 0x864CA0 (command 55): SetServerListVisible(0, 0).
    void OnServerListClose();
    // 0x864C90 (command 12): switch to CPSQuit.
    void OnQuitClicked();
    // 0x869460 (command 11): RequestLogin when the login form is up (state 1) and no login is pending.
    void SubmitLogin();
    // 0x865210 (message 0x8064): in state 3 a confirmation from control 13 enters CPSCharacterSelect
    // (entry mode 0); one input lock is released either way. 0.
    int HandleLoginConfirmation(int wParam, int lParam);
    // 0x864CB0 (notify 0x806D from the server list 51): select the row.
    int OnServerListRowNotify(const SControlNotify* pNotify, int nUnused);
    // 0x864CE0 (notify 0x806B from the slider 54): scroll the server list 51 to the row.
    int OnServerSliderScrolled(const SControlNotify* pNotify, int nUnused);
    // 0x864D10 (notify 0x806B from the slider 76): move the unity-server scroll bar 71.
    int OnUnitySliderScrolled(const SControlNotify* pNotify, int nUnused);

    // 0x864870: show / hide the server list window (10 with the buttons 56 / 55 and the unity window
    // 70) against the login form (8 / 9 / 11 / 12), 0.5 s fades. Nothing while the channel list is
    // open. A pending open request (m_bServerListPending) forces bShow. Acts on a change, or always
    // with bQuiet (which also skips the window sound). Opening requests the shard list and selects the
    // row of the current server name.
    void SetServerListVisible(BYTE bShow, BYTE bQuiet);
    // 0x865490 (command 57): the chosen channel into the channel text (45) and the explanation (15);
    // the channel list (14) fades out.
    void UpdateSelectedChannel();
    // 0x865630: the login form: the title pictures (3 / 4 / 7) fade out, the form background (5) in,
    // the server list opens when no server name is known, focus to the account edit (41); state 1.
    void ShowLoginForm();
    // 0x865750 (command 46): open the channel list (14) with the marker (81) on the chosen channel.
    void ShowChannelSelection();
    // 0x865B10: login accepted (0xFF3 result 1): remember the server (window title, screenshot tag,
    // registry RECENTSERVER), tell the hooker the account, state 3 and the confirmation fade (13).
    void SelectServer();
    // 0x865CC0 (command 800, the "[Block Detail]" button; index OpenRegistrationPage): open the block
    // detail link in Internet Explorer once.
    void OnBlockDetailClicked();
    // 0x866760: place the login form, the server list window, the log box and the unity window
    // around the screen centre and the title pictures 1 / 2.
    void LayoutLoginControls();
    // 0x866C30: select the list row of pszName (its server name text, the settings' recent server);
    // a row without the operating flag (column 2 data) clears the selection.
    void SelectServerByName(const wchar_t* pszName);
    // 0x866D90 (command 58) / 0x866E20 (command 59): the marker (81) to channel button 58 / 59 and
    // the channel UILM_STT_CHANNEL_01 / _02 chosen.
    void SelectFirstChannel();
    void SelectSecondChannel();
    // 0x866EB0 (command 56, the OK button): take the selected row and close the server list.
    void ConfirmServerSelection();
    // 0x866F80 (notify 0x806E from 51, a double click): as ConfirmServerSelection in the login state,
    // with the click sound.
    int  HandleServerSelection(int wParam, int lParam);
    // 0x867930: read the unity-server file (wide text): "Open" <0|1> and the ServerID = <id> "<name>"
    // entries into the global data manager. False when the file is missing or "Open" is 0.
    bool LoadServerList(const char* pszPath);
    // 0x8688F0: send the login request for the shard of the chosen server name (not within 3 s of the
    // last one; nothing without account, password, a known server).
    void RequestLogin();
    // 0x869480 (window message 1174 from the ping client, routed here by the window procedure):
    // LOWORD(wParam) is the ping server index, HIWORD(wParam) nonzero a failure, lParam the latency
    // in ms: the latency text of that ping server ("%d ms" / "N/A").
    int  UpdateServerStatus(int wParam, int lParam);
    // 0x869B50: the intro: hide the login form, fade in the title (7) over 3 s, load the intro camera
    // path; state 0; request the shard list.
    void ResetLoginView();
    // 0x869CD0 (notification 0xFF2): rebuild the server list from the gateway's shard list: the first
    // time ordered by load with the recent server first, later in the shown order; the ping latency
    // (column 1) and the load status (column 2) of every row.
    void PopulateServerList();
    // 0x86AE50 (WM_CHAR): any key ends the intro; Tab moves between the account and password edits,
    // Enter submits the login. 1 when handled.
    int  HandleKey(UINT nChar, UINT nRepeat, UINT nFlags);

    // 0x866A00 (free function of the original): the "no account" message box's button: hide the game
    // window, quit, and open UIO_MSG_GOTO_URL in Internet Explorer.
    static void OpenUrlInBrowser();
    // 0x864790 (free function of the original): the string's last character position starts
    // pszSuffix (wcsncmp over the suffix length); false for an empty string.
    static bool EndsWithWideSubstring(const wchar_t* psz, const wchar_t* pszSuffix);

    enum
    {
        TIMER_BLOCK_DETAIL          = 801,      // hides the block-detail popup after 15 s
        BLOCK_DETAIL_SHOW_MS        = 15000,
        PING_INTERVAL_SEC           = 3,
        SERVER_LIST_REFRESH_SEC     = 5,
        PING_ALL_ENDPOINTS          = 0xFFFF,
        PING_SERVER_PORT            = 15850,    // UDP port of the ping servers (0x3DEA)
        WM_PING_REPLY               = 1174,     // window message of the ping client (0x496)

        // Notifications of the network layer (ProcessPacket; all but 0xA106 start with two dwords).
        MSG_CONNECT_RESULT          = 0x0FF1,   // gateway connection result
        MSG_SHARD_LIST              = 0x0FF2,   // the shard list (0xA101) arrived
        MSG_LOGIN_RESULT            = 0x0FF3,   // login result (second dword), sub-result (first dword)
        MSG_SERVER_NOTICE           = 0x0FFC,   // a server notice (HandleDisconnect)
        MSG_CONFIRM_CODE            = 0x1002,   // the confirmation-code picture arrived
        MSG_CONFIRM_CODE_RESULT     = 0x1003,   // the confirmation-code answer was checked
        MSG_PING_SERVER_LIST        = 0xA106,   // the gateway's ping server list (the packet itself)

        // Controls of the pstitle.txt layouts (m_resource ids).
        CONTROL_TITLE_TOP           = 1,        // title picture (top)
        CONTROL_TITLE_BOTTOM        = 2,        // title picture (bottom; the intel centrino logo's parent)
        CONTROL_TITLE_FADE_1        = 3,        // CIFStatic black overlays faded out by ShowLoginForm
        CONTROL_TITLE_FADE_2        = 4,
        CONTROL_LOGIN_BACKGROUND    = 5,
        CONTROL_TITLE_LOGO          = 7,
        CONTROL_LOGIN_FRAME         = 8,
        CONTROL_LOGIN_WINDOW        = 9,        // the "Login" layout
        CONTROL_SERVER_LIST_WINDOW  = 10,       // the "Server" layout (shard list window)
        CONTROL_LOGIN_BUTTON        = 11,
        CONTROL_QUIT_BUTTON         = 12,
        CONTROL_LOGIN_CONFIRM       = 13,       // CIFStatic black overlay of the accepted login
        CONTROL_CHANNEL_LIST        = 14,       // the "Channel" layout
        CONTROL_CHANNEL_EXPLANATION = 15,       // CIFStatic
        CONTROL_ACCOUNT_EDIT        = 41,       // CIFEdit
        CONTROL_PASSWORD_EDIT       = 42,       // CIFEdit
        CONTROL_SERVER_NAME         = 43,       // the chosen server name
        CONTROL_CHANNEL_TEXT        = 45,
        CONTROL_CHANNEL_BUTTON      = 46,
        CONTROL_CONFIRM_CODE_BOX    = 47,       // CIFConfirmbox
        CONTROL_SERVER_LIST         = 51,       // CIFOListCtrl
        CONTROL_SERVER_SLIDER       = 54,       // CIFSliderCtrl (the "Slider" layout)
        CONTROL_SERVER_LIST_CANCEL  = 55,
        CONTROL_SERVER_LIST_OK      = 56,
        CONTROL_CHANNEL_1           = 58,
        CONTROL_CHANNEL_2           = 59,
        CONTROL_CHANNEL_LIST_FRAME  = 60,       // the "ChannelList" layout's parent
        CONTROL_SERVER_SLIDER_UP    = 61,       // the slider's three parts
        CONTROL_SERVER_SLIDER_DOWN  = 62,
        CONTROL_SERVER_SLIDER_THUMB = 63,
        CONTROL_UNITY_WINDOW        = 70,       // the "UnityServer" layout
        CONTROL_UNITY_SCROLL        = 71,       // CIFScrollBar of the unity-server window
        CONTROL_UNITY_TEXT          = 72,       // CIFTextBox linked to 71
        CONTROL_UNITY_SLIDER_UP     = 73,       // the unity slider's three parts
        CONTROL_UNITY_SLIDER_DOWN   = 74,
        CONTROL_UNITY_SLIDER_THUMB  = 75,
        CONTROL_UNITY_SLIDER        = 76,       // CIFSliderCtrl (the "Unity_Slider" layout)
        CONTROL_CHANNEL_MARKER      = 81,
        CONTROL_HIDDEN_104          = 104,
        CONTROL_LOG_TEXTBOX         = 500,      // CIFTextBox (CPSOuterInterface's log)
        CONTROL_BLOCK_DETAIL        = 800,      // the "[Block Detail]" button (created here)
        CONTROL_NO_ACCOUNT_BOX      = 30000,    // CIFMessageBox of 0xFF3 result 3 / 3

        // Server list columns.
        COLUMN_NAME                 = 0,
        COLUMN_PING                 = 1,
        COLUMN_STATUS               = 2,        // the cell data is the operating flag

        WORLD_OPTION_TITLE          = 8,
        WORLD_OPTION_LOD            = 23,
        STATE_INTRO                 = 0,
        STATE_LOGIN                 = 1,
        STATE_NO_ACCOUNT            = 2,
        STATE_LOGIN_CONFIRM         = 3,
    };

public:
    LMap<LWString, DWORD>::Type m_unusedNameMap;   // +0x10C  only constructed / destroyed (48-byte nodes)
    BYTE                 m_bChannelListShown;      // +0x118  ShowChannelSelection 1, UpdateSelectedChannel 0
    BYTE                 reserved_119[3];          // +0x119
    LWString             m_strSelectedChannel;     // +0x11C  (OnCreate: UILM_STT_CHANNEL_01; text of control 45)
    BYTE                 m_bServerListReceived;    // +0x138  PopulateServerList sets it
    BYTE                 m_bServerListRequested;   // +0x139  RequestServerList; PopulateServerList clears it
    BYTE                 m_bServerListPending;     // +0x13A  SetServerListVisible tests / clears it
    BYTE                 reserved_13B;             // +0x13B
    float                m_fServerListRefresh;     // +0x13C  seconds to the next shard list request
    float                m_fPingTimer;             // +0x140  seconds to the next ping round
    float                m_fLoginCooldown;         // +0x144  > 0 blocks RequestLogin
    CUdpPingClient       m_pingClient;             // +0x148  the ping servers' latency probe (sizeof 0x38)
    BYTE                 reserved_180[4];          // +0x180  (not touched by CPSTitle or its ping client)
    LMap<DWORD, SPingServer>::Type m_pingServers;  // +0x184  ping servers by id (60-byte nodes)
    DWORD                m_dwPingStamp;            // +0x190  ping round counter (starts at 1)
    LWString             m_strBlockLink;           // +0x194  UIO_MSG_ERROR_ACCOUNT_BLOCK_LINK (the block-detail link)
    LList<SServerEntry>::Type m_servers;           // +0x1B0  the shard list (80-byte nodes)
    CIFWnd*              m_pBlockDetailWnd;        // +0x1BC  "[Block Detail]" popup (control 800)
    BYTE                 m_bBlockLinkOpened;       // +0x1C0  OnBlockDetailClicked ran
    BYTE                 m_bLoginPending;          // +0x1C1  the confirmation-code box is up (0x1002 .. 0x1003);
                                                   //         SubmitLogin waits
    BYTE                 reserved_1C2[6];          // +0x1C2

    // 0x00EEDBC0: the title screen that opened the "no account" message box (OpenUrlInBrowser).
    static CPSTitle* s_pNoAccountBoxOwner;

private:
    CIFWnd* FindControl(int nControlId);   // m_resource.FindValueByKey(nControlId, 1) (inline)
    // The repeated inline fade of the original: control nControlId from its current alpha to
    // byEndAlpha in 0.5 s, fade mode 1 (a fade to 0 hides it).
    void FadeControl(int nControlId, unsigned char byEndAlpha);

    CPSTitle(const CPSTitle&);              // not defined
    CPSTitle& operator=(const CPSTitle&);   // not defined
};

// 0x00EEDBC4: the CPSTitle runtime-class record (registered at 0xD75880: "CPSTitle", sizeof 0x1C8, base
// CPSOuterInterface; defined in CPSTitle.cpp).
extern SGWndRuntimeClass g_CPSTitleRuntimeClass;

C_ASSERT(sizeof(CPSTitle::SPingServer) == 0x28);
C_ASSERT(offsetof(CPSTitle::SPingServer, strLatency)     == 0x08);
C_ASSERT(offsetof(CPSTitle::SPingServer, dwRefreshStamp) == 0x24);
C_ASSERT(sizeof(CPSTitle::SServerEntry) == 0x48);
C_ASSERT(offsetof(CPSTitle::SServerEntry, bTaggedServer)  == 0x28);
C_ASSERT(offsetof(CPSTitle::SServerEntry, strDisplayName) == 0x2C);
C_ASSERT(offsetof(CPSTitle::SControlNotify, nValue) == 0x0C);

C_ASSERT(sizeof(CPSTitle) == 0x1C8);
C_ASSERT(offsetof(CPSTitle, m_unusedNameMap)        == 0x10C);
C_ASSERT(offsetof(CPSTitle, m_bChannelListShown)    == 0x118);
C_ASSERT(offsetof(CPSTitle, m_strSelectedChannel)   == 0x11C);
C_ASSERT(offsetof(CPSTitle, m_bServerListReceived)  == 0x138);
C_ASSERT(offsetof(CPSTitle, m_bServerListRequested) == 0x139);
C_ASSERT(offsetof(CPSTitle, m_bServerListPending)   == 0x13A);
C_ASSERT(offsetof(CPSTitle, m_fServerListRefresh)   == 0x13C);
C_ASSERT(offsetof(CPSTitle, m_fPingTimer)           == 0x140);
C_ASSERT(offsetof(CPSTitle, m_fLoginCooldown)       == 0x144);
C_ASSERT(offsetof(CPSTitle, m_pingClient)           == 0x148);
C_ASSERT(offsetof(CPSTitle, reserved_180)         == 0x180);
C_ASSERT(offsetof(CPSTitle, m_pingServers)          == 0x184);
C_ASSERT(offsetof(CPSTitle, m_dwPingStamp)          == 0x190);
C_ASSERT(offsetof(CPSTitle, m_strBlockLink)         == 0x194);
C_ASSERT(offsetof(CPSTitle, m_servers)              == 0x1B0);
C_ASSERT(offsetof(CPSTitle, m_pBlockDetailWnd)      == 0x1BC);
C_ASSERT(offsetof(CPSTitle, m_bBlockLinkOpened)     == 0x1C0);
C_ASSERT(offsetof(CPSTitle, m_bLoginPending)        == 0x1C1);

// 0x00EED9BC: the shard of the last login request (CPSTitle::RequestLogin, CPSQuickStart).
extern int g_nSelectedShardId;
