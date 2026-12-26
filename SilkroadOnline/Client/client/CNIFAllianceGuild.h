#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LVector, LList, LWString
#include "CNIFFrame.h"

class CNIFWnd;
class CNIFStatic;
class CNIFButton;
class CNIFScrollBar;
class CNIFAllianceSlot;

// CNIFAllianceGuild (RTTI .?AVCNIFAllianceGuild@@, sriflib, NIFAllianceGuild.cpp): the alliance tab
// of the community window: the alliance master guild (name, master, kindred icon, "guilds/8"), a page
// of CNIFAllianceSlot rows over the local guild's alliance (SGuildInfo::mapAllianceGuilds), sortable by
// name (button 56) or by level (button 60), with a scroll bar (61), the details of the selected guild
// (name, master, kindred icon, "members/cap") and three buttons: 51 invite a guild, 52 leave the
// alliance, 53 expel the selected guild (both ask first). Own members +0x78C..+0x80B, sizeof 0x80C
// (factory CreateObject 0x57FB10 allocates 2060 bytes). Runtime-class record 0xEE8070 (registered at
// 0xD66110), base CNIFFrame.
//
// Primary vtable 0xD8C624 (CNIFFrame's 51-slot layout); overrides:
//   0 0x57C420 GetClassMetadataAddress   1 0x57C440 GetClassMetadataValue   2 0x57C520 ~CNIFAllianceGuild
//   3 0x57ABA0 GetSharedDispatchMetadata 4 0x57ABB0 ReturnMinusOneForArgument
//  23 0x580600 SetVisible               36 0x57E7D0 OnMouseWheel
// Secondary (CNIFTextBoard, 0xD8C5DC): only the destructor thunk.
// Message map 0xD8C428 (base CNIFWnd's 0xE15F38, entries 0xEB0340), stored by the dynamic
// initializer 0xD66140: OnBindControls (0x57DD10), OnSortButtonClicked (0x580470, two entries),
// OnButtonClicked (0x57D060, three entries), OnSimpleMsgBoxResult (0x57AC10).
class CNIFAllianceGuild : public CNIFFrame
{
public:
    // --- CNIFFrame slot overrides ---
    // slot 0 (0x57C420): the CNIFAllianceGuild runtime-class record (0xEE8070).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x57C440): the record's +0x0C dword (0xEE807C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x57C340 (scalar deleting 0x57C520 frees through MemCacheFree).
    virtual ~CNIFAllianceGuild();
    // slot 3 (0x57ABA0): the message map 0xD8C428.
    virtual void* GetSharedDispatchMetadata();
    // slot 4 (0x57ABB0, `retn 4`): -1.
    virtual int ReturnMinusOneForArgument(void* arg);
    // slot 23 (0x580600): on show, rebuild the guild list and refresh the panel for the selection.
    virtual int SetVisible(unsigned char bVisible);
    // slot 36 (0x57E7D0): the wheel scrolls the list by one step; the rows and the selection are
    // refreshed; handled.
    virtual int OnMouseWheel(int nKeys, int nDelta, int x, int y);

public:
    // 0x57F810
    CNIFAllianceGuild();

    // 0x57FB10: factory create entry of the runtime-class record: MemCacheAlloc(0x80C) + ctor; NULL
    // when the allocation fails.
    static CNIFAllianceGuild* CreateObject();
    // 0x57AB60: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFAllianceGuild* pObject);

    // 0x57E680: select the guild dwGuildId (the rows update their highlight), refresh the panel.
    void SelectGuild(DWORD dwGuildId);
    // 0x57FC70: take pSlot as one of the list's rows (the row vector is rebuilt from the row list).
    void RegisterSlot(CNIFAllianceSlot* pSlot);

    // 0x57C6F0: show the alliance master guild (or the "no alliance" text 137) and the details of the
    // guild dwGuildId (0: the selected one; or the "no selection" text 136), then the buttons.
    void UpdateAllianceInfo(DWORD dwGuildId);
    // 0x57BFC0: 51 for a guild master; 52 / 53 for the alliance master, else 52 only (51 off).
    void UpdateActionButtons();
    // 0x57CCE0 (packet handler 0x887330): the guild dwGuildId changed; refresh when it is selected.
    void OnAllianceGuildChanged(DWORD dwGuildId, int nUnused);
    // 0x57CD00 (packet handler 0x887330): the alliance master changed: its name and kindred icon.
    void SetAllianceMaster(LWString strMasterName, DWORD dwMasterRefObjId);
    // 0x5804A0: collect the alliance guild ids, set the scroll range and sort.
    void RebuildGuildIdList();
    // 0x580630 (packet handler): the alliance was dissolved.
    void OnAllianceCleared();
    // 0x580650 (packet handler): a guild joined: add it, refresh, and print the join message.
    void OnAllianceGuildAdded(DWORD dwGuildId, BYTE byLevel, const LWString& strName,
                              const LWString& strMasterName, DWORD dwMasterRefObjId, BYTE byMemberCount);
    // 0x580720 (packet handler): the guild dwGuildId left the alliance.
    void OnAllianceGuildRemoved(DWORD dwGuildId);

    // --- message-map handlers ---
    // 0x57DD10: bind the child controls, bold the five buttons, reset the scroll bar, refresh; 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x580470: button 56 sorts by name, button 60 by level.
    void OnSortButtonClicked();
    // 0x57D060: button 51 sends the invite, 52 asks to leave, 53 asks to expel the selected guild.
    void OnButtonClicked();
    // 0x57AC10: the confirmation box closed; "yes" sends the leave / expel request.
    int  OnSimpleMsgBoxResult(DWORD wParam, int nResult);

private:
    enum
    {
        CONTROL_MASTER_NAME       = 158,
        CONTROL_MASTER_ICON       = 149,
        CONTROL_MASTER_LEADER     = 179,
        CONTROL_MASTER_COUNT      = 151,
        CONTROL_GUILD_NAME        = 155,
        CONTROL_GUILD_ICON        = 162,
        CONTROL_GUILD_LEADER      = 148,
        CONTROL_GUILD_COUNT       = 160,
        CONTROL_SORT_BY_NAME      = 56,
        CONTROL_SORT_BY_LEVEL     = 60,
        CONTROL_INVITE            = 51,
        CONTROL_LEAVE             = 52,
        CONTROL_EXPEL             = 53,
        CONTROL_SCROLL_BAR        = 61,
        CONTROL_MASTER_PANEL_175  = 175,
        CONTROL_MASTER_PANEL_176  = 176,
        CONTROL_MASTER_PANEL_177  = 177,
        CONTROL_MASTER_PANEL_178  = 178,
        CONTROL_NO_ALLIANCE       = 137,
        CONTROL_GUILD_PANEL_156   = 156,
        CONTROL_GUILD_PANEL_153   = 153,
        CONTROL_GUILD_PANEL_159   = 159,
        CONTROL_GUILD_PANEL_161   = 161,
        CONTROL_NO_SELECTION      = 136
    };
    enum { SORT_BY_NAME = 0, SORT_BY_LEVEL = 1, SORT_UNSORTED = 2 };
    enum { MSGBOX_LEAVE = 1, MSGBOX_EXPEL = 2 };
    enum { MAX_ALLIANCE_GUILDS = 8 };

    // 0x57E6F0: fill the rows from the sorted guild ids, starting at the scroll position.
    void RefreshVisibleGuilds();
    // 0x57FFF0: sort the guild ids (SORT_BY_NAME: by name; SORT_BY_LEVEL: highest level first; else in
    // map order), then refresh the rows.
    void SortGuilds(BYTE bySortMode);
    // 0x57CE70: open the leave (MSGBOX_LEAVE) or expel (MSGBOX_EXPEL) confirmation box, one at a time.
    void ShowQuestionMsgBox(BYTE byKind);

public:
    CNIFWnd*                           m_pMasterName;        // +0x78C control 158
    CNIFWnd*                           m_pMasterIcon;        // +0x790 control 149: the master's kindred icon
    CNIFWnd*                           m_pMasterLeader;      // +0x794 control 179: the master guild's master
    CNIFStatic*                        m_pMasterCount;       // +0x798 control 151: "guilds/8"
    CNIFWnd*                           m_pGuildName;         // +0x79C control 155
    CNIFWnd*                           m_pGuildIcon;         // +0x7A0 control 162
    CNIFWnd*                           m_pGuildLeader;       // +0x7A4 control 148
    CNIFStatic*                        m_pGuildCount;        // +0x7A8 control 160: "members/cap"
    CNIFWnd*                           m_pSortByName;        // +0x7AC control 56
    CNIFWnd*                           m_pSortByLevel;       // +0x7B0 control 60
    CNIFButton*                        m_pInvite;            // +0x7B4 control 51
    CNIFButton*                        m_pLeave;             // +0x7B8 control 52
    CNIFButton*                        m_pExpel;             // +0x7BC control 53
    CNIFScrollBar*                     m_pScrollBar;         // +0x7C0 control 61
    DWORD                              m_dwSelectedGuildId;  // +0x7C4
    BYTE                               m_bySortMode;         // +0x7C8 (ctor SORT_UNSORTED)
    BYTE                               abyReserved7C9[3];
    DWORD                              m_dwSimpleMsgBoxId;   // +0x7CC the open confirmation box
    LVector<CNIFAllianceSlot*>::Type   m_vecSlots;           // +0x7D0 the rows, last registered first
    LList<CNIFAllianceSlot*>::Type     m_listSlots;          // +0x7E0 the registered rows
    LVector<DWORD>::Type               m_vecSortedGuildIds;  // +0x7EC m_vecGuildIds in the shown order
    LVector<DWORD>::Type               m_vecGuildIds;        // +0x7FC the alliance guild ids

private:
    CNIFAllianceGuild(const CNIFAllianceGuild&);            // not defined
    CNIFAllianceGuild& operator=(const CNIFAllianceGuild&); // not defined
};

C_ASSERT(sizeof(CNIFAllianceGuild) == 0x80C);
C_ASSERT(offsetof(CNIFAllianceGuild, m_pMasterName)       == 0x78C);
C_ASSERT(offsetof(CNIFAllianceGuild, m_pGuildCount)       == 0x7A8);
C_ASSERT(offsetof(CNIFAllianceGuild, m_pInvite)           == 0x7B4);
C_ASSERT(offsetof(CNIFAllianceGuild, m_pScrollBar)        == 0x7C0);
C_ASSERT(offsetof(CNIFAllianceGuild, m_dwSelectedGuildId) == 0x7C4);
C_ASSERT(offsetof(CNIFAllianceGuild, m_bySortMode)        == 0x7C8);
C_ASSERT(offsetof(CNIFAllianceGuild, m_dwSimpleMsgBoxId)  == 0x7CC);
C_ASSERT(offsetof(CNIFAllianceGuild, m_vecSlots)          == 0x7D0);
C_ASSERT(offsetof(CNIFAllianceGuild, m_listSlots)         == 0x7E0);
C_ASSERT(offsetof(CNIFAllianceGuild, m_vecSortedGuildIds) == 0x7EC);
C_ASSERT(offsetof(CNIFAllianceGuild, m_vecGuildIds)       == 0x7FC);

// 0x00EE8070: the CNIFAllianceGuild runtime-class record (defined in CNIFAllianceGuild.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFAllianceGuildRuntimeClass;
