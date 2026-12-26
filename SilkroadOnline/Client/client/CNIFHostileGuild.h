#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LVector, LList
#include "CNIFFrame.h"

class CNIFWnd;
class CNIFButton;
class CNIFScrollBar;
class CNIFHostileSlot;

// CNIFHostileGuild (RTTI .?AVCNIFHostileGuild@@, sriflib, NIFHostileGuild.cpp): the hostile-guild
// tab of the community window: a page of CNIFHostileSlot rows over the local guild's guild wars
// (SGuildInfo::mapHostileGuilds), sortable by name (button 56) or in war order (button 60), with a
// scroll bar (61), a "declare war" button (52, opens the request window) and an "end war" button (53,
// asks for confirmation, then sends the end request). Own members +0x78C..+0x807, sizeof 0x808
// (factory CreateObject 0x5BE400 allocates 2056 bytes). Runtime-class record 0xEE87F0 (registered at
// 0xD68180), base CNIFFrame.
//
// Primary vtable 0xD93804 (CNIFFrame's 51-slot layout); overrides:
//   0 0x5BCF50 GetClassMetadataAddress   1 0x5BCF70 GetClassMetadataValue   2 0x5BCFA0 ~CNIFHostileGuild
//   3 0x5BBDC0 GetSharedDispatchMetadata 4 0x5BBDD0 ReturnMinusOneForArgument
//  23 0x5BEB00 SetVisible               36 0x5BDE90 OnMouseWheel
// Secondary (CNIFTextBoard, 0xD937BC): only slot 0 0x5BCF60 (dtor thunk).
// Message map 0xD9361C (base CNIFWnd's 0xE15F38, entries 0xEB2BD0), stored by the dynamic
// initializer 0xD68190: OnBindControls (0x5BBDE0), OnSortButtonClicked (0x5BE930, two entries),
// OnButtonClicked (0x5BD180, two entries), OnSimpleMsgBoxResult (0x5BBF80).
class CNIFHostileGuild : public CNIFFrame
{
public:
    // --- CNIFFrame slot overrides ---
    // slot 0 (0x5BCF50): the CNIFHostileGuild runtime-class record (0xEE87F0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x5BCF70): the record's +0x0C dword (0xEE87FC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5BCE70 (scalar deleting 0x5BCFA0 frees through MemCacheFree).
    virtual ~CNIFHostileGuild();
    // slot 3 (0x5BBDC0): the message map 0xD9361C.
    virtual void* GetSharedDispatchMetadata();
    // slot 4 (0x5BBDD0, `retn 4`): -1.
    virtual int ReturnMinusOneForArgument(void* arg);
    // slot 23 (0x5BEB00): on show, rebuild the war list and refresh the panel for no selection.
    virtual int SetVisible(unsigned char bVisible);
    // slot 36 (0x5BDE90): the wheel scrolls the list by one step; the rows and the selection are
    // refreshed; handled.
    virtual int OnMouseWheel(int nKeys, int nDelta, int x, int y);

public:
    // 0x5BE260
    CNIFHostileGuild();

    // 0x5BE400: factory create entry of the runtime-class record: MemCacheAlloc(0x808) + ctor; NULL
    // when the allocation fails.
    static CNIFHostileGuild* CreateObject();
    // 0x5BBD80: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFHostileGuild* pObject);

    // 0x5BDD40: select the war dwWarId (the rows update their highlight), refresh the panel.
    void SelectGuild(DWORD dwWarId);
    // 0x5BE4E0: take pSlot as one of the list's rows (the row vector is rebuilt from the row list).
    void RegisterGuildSlot(CNIFHostileSlot* pSlot);

    // 0x5BCA80: enable "declare war" for the guild master, "end war" when there are wars and it is
    // not locked.
    void UpdateActionButtons();
    // 0x5BCB80: show the details of war dwWarId (0: the selected one), or the "no selection" text.
    void RefreshHostileGuildPanel(DWORD dwWarId);
    // 0x5BE960: collect the local guild's war ids, feed the community window's guild-war tab, set the
    // scroll range and sort.
    void RebuildHostileGuildList();
    // 0x5BBEF0: enable (or disable) "end war"; disabled it stays locked against UpdateActionButtons.
    void SetEndWarEnabled(BYTE bEnable);

    // --- message-map handlers ---
    // 0x5BBDE0: bind the child controls, bold the four buttons, reset the scroll bar; 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x5BE930: button 56 sorts by name, button 60 in war order.
    void OnSortButtonClicked();
    // 0x5BD180: button 52 opens the guild-war request window, button 53 asks to end the selected war.
    void OnButtonClicked();
    // 0x5BBF80: the end-war confirmation box closed; "yes" sends the end request.
    int  OnSimpleMsgBoxResult(DWORD wParam, int nResult);

private:
    enum
    {
        CONTROL_LABEL_161       = 161,
        CONTROL_GUILD_NAME      = 155,
        CONTROL_LABEL_148       = 148,
        CONTROL_LABEL_160       = 160,
        CONTROL_SORT_BY_NAME    = 56,
        CONTROL_SORT_BY_WAR     = 60,
        CONTROL_DECLARE_WAR     = 52,
        CONTROL_END_WAR         = 53,
        CONTROL_SCROLL_BAR      = 61,
        CONTROL_PANEL_156       = 156,
        CONTROL_PANEL_153       = 153,
        CONTROL_PANEL_159       = 159,
        CONTROL_NO_SELECTION    = 135,
        CONTROL_COMMUNITY_WAR   = 548      // the guild-war tab of the community window (CNIFGuildWar)
    };
    enum { SORT_BY_NAME = 0, SORT_BY_WAR = 1, SORT_UNSORTED = 2 };
    enum { MSGBOX_KIND_END_WAR = 102 };

    // 0x5BDDB0: fill the rows from the sorted war ids, starting at the scroll position.
    void RefreshVisibleGuilds();
    // 0x5BE660: sort the war ids (SORT_BY_NAME: by the hostile guild name; else in war order), then
    // refresh the rows.
    void SortGuilds(BYTE bySortMode);
    // 0x5BCFE0: open the end-war confirmation box for war dwWarId (one at a time).
    void ShowEndWarConfirmMsgBox(DWORD dwWarId);
public:
    // 0x5BBF10: drop the confirmation box.
    void DestroyMsgBox();
    // 0x5BBF40: the open confirmation box (NULL when none).
    CGWnd* GetMsgBox();

public:
    BYTE                               m_by78C;              // +0x78C (ctor 0)
    BYTE                               abyReserved78D[3];
    CNIFWnd*                           m_pLabel161;          // +0x790 control 161
    CNIFWnd*                           m_pGuildName;         // +0x794 control 155: the hostile guild name
    DWORD                              m_dw798;              // +0x798 (not touched)
    CNIFWnd*                           m_pLabel148;          // +0x79C control 148
    CNIFWnd*                           m_pLabel160;          // +0x7A0 control 160
    CNIFWnd*                           m_pSortByName;        // +0x7A4 control 56
    CNIFWnd*                           m_pSortByWar;         // +0x7A8 control 60
    CNIFButton*                        m_pDeclareWar;        // +0x7AC control 52
    CNIFButton*                        m_pEndWar;            // +0x7B0 control 53
    CNIFScrollBar*                     m_pScrollBar;         // +0x7B4 control 61
    DWORD                              m_dwSelectedWarId;    // +0x7B8
    BYTE                               m_bySortMode;         // +0x7BC (ctor SORT_UNSORTED)
    BYTE                               abyReserved7BD[3];
    DWORD                              m_dw7C0;              // +0x7C0 (not touched)
    DWORD                              m_dwSimpleMsgBoxId;   // +0x7C4 the open confirmation box
    BYTE                               m_bEndWarLocked;      // +0x7C8 (ctor 0) keeps "end war" disabled
    BYTE                               abyReserved7C9[3];
    LVector<CNIFHostileSlot*>::Type    m_vecSlots;           // +0x7CC the rows, last registered first
    LList<CNIFHostileSlot*>::Type      m_listSlots;          // +0x7DC the registered rows
    LVector<DWORD>::Type               m_vecSortedWarIds;    // +0x7E8 m_vecWarIds in the shown order
    LVector<DWORD>::Type               m_vecWarIds;          // +0x7F8 the local guild's war ids

private:
    CNIFHostileGuild(const CNIFHostileGuild&);            // not defined
    CNIFHostileGuild& operator=(const CNIFHostileGuild&); // not defined
};

C_ASSERT(sizeof(CNIFHostileGuild) == 0x808);
C_ASSERT(offsetof(CNIFHostileGuild, m_by78C)            == 0x78C);
C_ASSERT(offsetof(CNIFHostileGuild, m_pLabel161)        == 0x790);
C_ASSERT(offsetof(CNIFHostileGuild, m_pLabel148)        == 0x79C);
C_ASSERT(offsetof(CNIFHostileGuild, m_pScrollBar)       == 0x7B4);
C_ASSERT(offsetof(CNIFHostileGuild, m_dwSelectedWarId)  == 0x7B8);
C_ASSERT(offsetof(CNIFHostileGuild, m_bySortMode)       == 0x7BC);
C_ASSERT(offsetof(CNIFHostileGuild, m_dwSimpleMsgBoxId) == 0x7C4);
C_ASSERT(offsetof(CNIFHostileGuild, m_bEndWarLocked)    == 0x7C8);
C_ASSERT(offsetof(CNIFHostileGuild, m_vecSlots)         == 0x7CC);
C_ASSERT(offsetof(CNIFHostileGuild, m_listSlots)        == 0x7DC);
C_ASSERT(offsetof(CNIFHostileGuild, m_vecSortedWarIds)  == 0x7E8);
C_ASSERT(offsetof(CNIFHostileGuild, m_vecWarIds)        == 0x7F8);

// 0x00EE87F0: the CNIFHostileGuild runtime-class record (defined in CNIFHostileGuild.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFHostileGuildRuntimeClass;
