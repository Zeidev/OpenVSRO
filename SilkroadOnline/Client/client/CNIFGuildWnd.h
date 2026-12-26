#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LList, LVector, LWString
#include "CNIFMainFrame.h"

class CNIFButton;
class CNIFGauge;
class CNIFStatic;
class CNIFScrollBar;
class CNIFGuildUserSlot;
class CNIFGuildNotifyView;
class CNIFAllianceGuild;
class CNIFHostileGuild;
class CNIFGuildWar;
class CIFMessageBox;
class CMsgStreamBuffer;
struct SGWndRuntimeClass;

// CNIFGuildWnd (RTTI .?AVCNIFGuildWnd@@, sriflib): the guild window (interface 176, the window
// CGInterface::GetCommunityWnd returns): the guild page (layouts res_ui\guild_r.2dt / guild_w.2dt under
// control 47: name, level, master, member count, guild points with a gauge, the notice toggle (222) and
// view (1200), the member list (CNIFGuildUserSlot rows, scroll bar 21, sort headers 400..403) and the
// member buttons 37..41), the alliance (164 -> 86, CNIFAllianceGuild), hostile-guild (164 -> 2000,
// CNIFHostileGuild) and guild-war (548, CNIFGuildWar) pages, and the community view
// (res_ui\cumunity_friend.2dt) shown instead of the guild page. Own members +0x798..+0x83F, sizeof 0x840
// (factory CreateObject 0x5B9580 allocates 2112 bytes). Runtime-class record 0xEE8750 (registered at
// 0xD67CF0), base CNIFMainFrame.
//
// Primary vtable 0xD9285C (CNIFMainFrame's layout); overrides:
//   0 0x5B5790 GetClassMetadataAddress   1 0x5B57B0 GetClassMetadataValue
//   2 0x5B5DE0 ~CNIFGuildWnd             3 0x5B3B50 GetSharedDispatchMetadata
//  23 0x5BB150 SetVisible               36 0x5B8740 OnMouseWheel            43 0x5B4CC0 CloseWindow
// Message map 0xD92350 (entries 0xEB2660.., stored by the dynamic initializer 0xD67D00): OnKeyDown
// (0x5B3CC0), OnBindControls (0x5B57C0), ShowGuildView (0x5B48E0), ShowCommunityView (0x5B4930),
// OnMemberButtonClicked (0x5B63E0, five entries), OnSortButtonClicked (0x5BAAE0, four entries),
// OnNameColumnClicked (0x5BA970), OpenGuildPointUpWnd (0x5B68A0), OpenNoticeWriteWnd (0x5B3CB0),
// OnScrollChanged (0x5B8720), OnNicknameBoxResult (0x5B69B0), OnExpelBoxResult (0x5B4630).
class CNIFGuildWnd : public CNIFMainFrame
{
public:
    // --- CNIFMainFrame slot overrides ---
    // slot 0 (0x5B5790): the CNIFGuildWnd runtime-class record (0xEE8750).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x5B57B0): the record's +0x0C dword (0xEE875C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5B56B0 (scalar deleting 0x5B5DE0 frees through MemCacheFree).
    virtual ~CNIFGuildWnd();
    // slot 3 (0x5B3B50): the message map 0xD92350.
    virtual void* GetSharedDispatchMetadata();
    // slot 23 (0x5BB150): on show, refresh every page, centre the window (CenterNifWnd(176)), hide the
    // member buttons while the grant-power panel is open and bring the window to the front; then
    // CNIFWnd::SetVisible.
    virtual int SetVisible(unsigned char bVisible);
    // slot 36 (0x5B8740): the wheel scrolls the member list by one step and refills the rows; handled.
    virtual int OnMouseWheel(int nKeys, int nDelta, int x, int y);
    // slot 43 (0x5B4CC0): back to the guild view, hide; 1.
    virtual char CloseWindow();

public:
    // 0x5B91D0
    CNIFGuildWnd();

    // 0x5B9580: factory create entry of the runtime-class record: MemCacheAlloc(0x840) + ctor; NULL
    // when the allocation fails.
    static CNIFGuildWnd* CreateObject();
    // 0x5B3AA0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFGuildWnd* pObject);

    // --- message-map handlers ---
    // 0x5B3CC0: Escape closes the letter detail (177 -> 700) when it is open, else the window. 1 for
    // Escape, 0 for any other key.
    int  OnKeyDown(int nKey, int nArg2, int nArg3);
    // 0x5B57C0: load the guild layouts and the community view, bind the controls, set the texts, the
    // guild tab; hide. 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x5B48E0: hide the community view, caption "UIIT_STT_GUILDVIEW".
    void ShowGuildView();
    // 0x5B4930: show the community view, caption "UIIT_STT_COMMUNITY".
    void ShowCommunityView();
    // 0x5B63E0 (buttons 37..41): invite / grant powers / expel / nickname / position grant.
    void OnMemberButtonClicked();
    // 0x5BAAE0 (headers 400..403): sort by that column.
    void OnSortButtonClicked();
    // 0x5BA970 (the name header; not a function in IDA): cycle the name column name -> nickname ->
    // fortress title, re-label the header, refill the rows' name column and sort again.
    void OnNameColumnClicked();
    // 0x5B68A0: open the guild point donation window (CIFGuildPointUp, control 1500 under 47) centred
    // on the screen, when in a guild and not open yet.
    void OpenGuildPointUpWnd();
    // 0x5B3CB0: open the notice writing window (CGInterface::ToggleGuildNotifyWriteWnd(1, 1)).
    void OpenNoticeWriteWnd();
    // 0x5B8720: the scroll bar moved: refill the rows (when it is bound). 0.
    int  OnScrollChanged(int nArg1, int nArg2);
    // 0x5B69B0: the nickname input box closed; "ok" with an allowed name of at most 12 bytes opens
    // the nickname confirmation (message box type 23) for the selected member. The box is dropped. 1.
    int  OnNicknameBoxResult(CIFMessageBox* pBox, int nResult);
    // 0x5B4630: the expel confirmation closed; "yes" sends the expel request for the selected member.
    // The box is dropped. 1.
    int  OnExpelBoxResult(CIFMessageBox* pBox, int nResult);

    // --- called by other windows / the packet handlers ---
    // 0x5B3BA0 (CNIFCommunityWnd::SetVisible): show or hide the alliance tab (164), the war page (548)
    // and the guild page (47); shown, the tab buttons 72 / 73 / 74 start on 72.
    void ShowGuildPages(BYTE bShow);
    // 0x5B3C80 (CNIFGuildNotifySlot): show or hide the notice view, bring it to the front.
    void ShowGuildNotice(BYTE bShow);
    // 0x5B4980 (CGInterface): toggle the window, opened in the guild view.
    void ToggleGuildWindow();
    // 0x5B49C0 (CIFLetterAlarmGuide): toggle the window, opened in the community view.
    void ToggleCommunityWindow();
    // 0x5B5460: switch to tab nTab (0 keeps the current one) and refresh the member buttons.
    void SetGuildTab(int nTab);
    // 0x5B5480 (CNIFGuildGrantPow): show or hide the five member buttons; shown, their states are
    // refreshed.
    void ShowMemberButtons(BYTE bShow);
    // 0x5B5150: the member buttons by the local member's granted rights (master: all; level 4 guilds
    // get the nickname button); the notice write button by right 0x10. Hidden while the grant-power
    // panel is open.
    void RefreshMemberButtons();
    // 0x5B5EB0: the guild data (name, level, master and its kindred icon, members, points, notice).
    void RefreshGuildInfo();
    // 0x5B6390: the guild name text from strName (in a guild only).
    void SetGuildName(const LWString& strName);
    // 0x5B7B80: a guild data update from the server (flags byte, then the changed fields).
    void OnGuildUpdate(CMsgStreamBuffer* pMsg);
    // 0x5B80A0 (CNIFGuildNotifyView): check or uncheck the notice toggle.
    void SetGuildNotificationChecked(BYTE bChecked);
    // 0x5B8580: fill the rows from the sorted member ids at the scroll position, mark the selection.
    void RefreshMemberRows();
    // 0x5B86C0 (CNIFGuildUserSlot): select member dwMemberId; each row is told the new selection.
    void SelectGuildUser(DWORD dwMemberId);
    // 0x5B9760 (CNIFGuildUserSlot): take pSlot as one of the list's rows (the row vector is rebuilt
    // from the row list).
    void RegisterUserSlot(CNIFGuildUserSlot* pSlot);
    // 0x5BA310: order the member ids by the column bySortMode (SORT_*), refill the rows.
    void SortMemberList(BYTE bySortMode);
    // 0x5BAB70: re-read the member ids, sort, refresh the buttons and the scroll range.
    void RebuildMemberList();
    // 0x5BADB0: a member joined: add it to the guild data, recompute the ranks, refresh; an alliance
    // member guild's count and the war page follow.
    void AddMember(DWORD dwMemberId, const LWString& strName, DWORD dwRefObjId, BYTE byLevel,
                   BYTE byPosition, DWORD dw28, DWORD dwGrantRights, BYTE byStatus, DWORD dwDonatedPoints,
                   DWORD dwWarKills, DWORD dwWarDeaths, LWString strNickName, BYTE byAuthority);
    // 0x5BAF30: member dwMemberId left: remove it, recompute the ranks, refresh; the grant-power panel,
    // the alliance and the war page follow.
    void RemoveMember(DWORD dwMemberId);
    // 0x5BB0A0: refresh every page (guild, alliance, hostile guilds, war).
    void RefreshGuildPanels();
    // 0x5BB1B0: a member update from the server (flags, then the changed fields).
    void OnMemberUpdate(DWORD dwMemberId, BYTE byFlags, CMsgStreamBuffer* pMsg);
    // 0x5BBD60: the guild was left / disbanded: drop the guild data, refresh.
    void ResetGuild();

    // 0x5B3C30 / 0x5B3C50 / 0x5B3C70 (inlined helpers): the alliance page (164 -> 86), the hostile
    // guild page (164 -> 2000) and the guild-war page (548).
    CNIFAllianceGuild* GetAllianceGuildWnd();
    CNIFHostileGuild*  GetHostileGuildWnd();
    CNIFGuildWar*      GetGuildWarWnd();

    enum
    {
        TAB_GUILD = 1,
        MEMBER_BUTTON_COUNT = 5,
        SORT_BUTTON_COUNT = 4,
    };
    // The sort columns (m_bySortMode; headers 400..403).
    enum
    {
        SORT_BY_NAME = 0,       // the shown name column (m_byNameColumn), ascending
        SORT_BY_LEVEL = 1,      // descending
        SORT_BY_POSITION = 2,   // master, staff, members
        SORT_BY_POINTS = 3,     // SGuildMember::dw28, descending
    };
    // The name column (m_byNameColumn): the member name, the nickname or the fortress title.
    enum { NAME_COLUMN_NAME = 0, NAME_COLUMN_NICKNAME = 1, NAME_COLUMN_FORTRESS_TITLE = 2, NAME_COLUMN_COUNT = 3 };

private:
    enum
    {
        CONTROL_GUILD_PAGE         = 47,
        CONTROL_SCROLL_BAR         = 21,
        CONTROL_ALLIANCE_TAB       = 164,
        CONTROL_ALLIANCE_PAGE      = 86,
        CONTROL_HOSTILE_PAGE       = 2000,
        CONTROL_WAR_PAGE           = 548,
        CONTROL_TAB_GUILD          = 72,
        CONTROL_TAB_RESPECT        = 73,
        CONTROL_TAB_WAR            = 74,
        CONTROL_GRANT_POW          = 1000,
        CONTROL_NOTIFY_VIEW        = 1200,
        CONTROL_NOTICE_TOGGLE      = 222,
        CONTROL_GUILD_POINT_UP     = 1500,
        CONTROL_POSITION_GRANT     = 1600,
        CONTROL_SORT_FIRST         = 400,
        CONTROL_MEMBER_BUTTON_FIRST = 37,
    };
    enum { NICKNAME_MAX_BYTES = 12 };

    // 0x5B3D30: drop the open message box.
    void DestroyMsgBox();

public:
    int                                 m_nTab;                // +0x798 TAB_GUILD shows the member buttons (ctor 0)
    DWORD                               m_dwSelectedMemberId;  // +0x79C (ctor 0)
    BYTE                                m_bySortMode;          // +0x7A0 SORT_* (ctor SORT_BY_POSITION)
    BYTE                                m_byNameColumn;        // +0x7A1 NAME_COLUMN_* the rows and the name sort use
    BYTE                                m_by7A2;               // +0x7A2 ctor 1, never read
    BYTE                                m_byNameColumnCycle;   // +0x7A3 OnNameColumnClicked's counter (ctor 0)
    CNIFWnd*                            m_pCommunityView;      // +0x7A4 res_ui\cumunity_friend.2dt
    CNIFGuildNotifyView*                m_pNotifyView;         // +0x7A8 control 1200 under 47
    DWORD                               m_dw7AC;               // +0x7AC (not touched)
    CNIFGauge*                          m_pPointGauge;         // +0x7B0 control 120: the guild points to the next level
    CNIFStatic*                         m_pControl130;         // +0x7B4 control 130 (bound only)
    CNIFStatic*                         m_pGuildName;          // +0x7B8 control 66
    CNIFStatic*                         m_pLevel;              // +0x7BC control 115 "Level %d"
    CNIFStatic*                         m_pMasterKindredIcon;  // +0x7C0 control 150
    CNIFStatic*                         m_pMasterName;         // +0x7C4 control 124
    CNIFStatic*                         m_pMemberCount;        // +0x7C8 control 126 "%d / %d"
    CNIFStatic*                         m_pPointPercent;       // +0x7CC control 121 "%d%%"
    CNIFScrollBar*                      m_pScrollBar;          // +0x7D0 control 21 (ctor NULL)
    CNIFStatic*                         m_pGuildPoints;        // +0x7D4 control 116 "%d / %d"
    CNIFWnd*                            m_apSortButton[SORT_BUTTON_COUNT];     // +0x7D8 controls 400..403
    CNIFButton*                         m_apMemberButton[MEMBER_BUTTON_COUNT]; // +0x7E8 controls 37..41
    CNIFButton*                         m_pNoticeWriteButton;  // +0x7FC control 81 under 222
    CIFMessageBox*                      m_pMsgBox;             // +0x800 the expel / nickname box (ctor NULL)
    LVector<CNIFGuildUserSlot*>::Type   m_vecSlots;            // +0x804 the rows, last registered first
    LList<CNIFGuildUserSlot*>::Type     m_listSlots;           // +0x814 the registered rows
    LVector<DWORD>::Type                m_vecMemberIds;        // +0x820 the member ids (map order)
    LVector<DWORD>::Type                m_vecSortedMemberIds;  // +0x830 m_vecMemberIds in the shown order

private:
    CNIFGuildWnd(const CNIFGuildWnd&);            // not defined
    CNIFGuildWnd& operator=(const CNIFGuildWnd&); // not defined
};

C_ASSERT(sizeof(CNIFGuildWnd) == 0x840);
C_ASSERT(offsetof(CNIFGuildWnd, m_nTab)               == 0x798);
C_ASSERT(offsetof(CNIFGuildWnd, m_dwSelectedMemberId) == 0x79C);
C_ASSERT(offsetof(CNIFGuildWnd, m_bySortMode)         == 0x7A0);
C_ASSERT(offsetof(CNIFGuildWnd, m_byNameColumnCycle)  == 0x7A3);
C_ASSERT(offsetof(CNIFGuildWnd, m_pCommunityView)     == 0x7A4);
C_ASSERT(offsetof(CNIFGuildWnd, m_pPointGauge)        == 0x7B0);
C_ASSERT(offsetof(CNIFGuildWnd, m_pScrollBar)         == 0x7D0);
C_ASSERT(offsetof(CNIFGuildWnd, m_apSortButton)       == 0x7D8);
C_ASSERT(offsetof(CNIFGuildWnd, m_apMemberButton)     == 0x7E8);
C_ASSERT(offsetof(CNIFGuildWnd, m_pNoticeWriteButton) == 0x7FC);
C_ASSERT(offsetof(CNIFGuildWnd, m_pMsgBox)            == 0x800);
C_ASSERT(offsetof(CNIFGuildWnd, m_vecSlots)           == 0x804);
C_ASSERT(offsetof(CNIFGuildWnd, m_listSlots)          == 0x814);
C_ASSERT(offsetof(CNIFGuildWnd, m_vecMemberIds)       == 0x820);
C_ASSERT(offsetof(CNIFGuildWnd, m_vecSortedMemberIds) == 0x830);

// 0x00EE8750: the CNIFGuildWnd runtime-class record (defined in CNIFGuildWnd.cpp).
extern SGWndRuntimeClass g_CNIFGuildWndRuntimeClass;
