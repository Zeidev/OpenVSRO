#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LList, LWString
#include "CNIFMainFrame.h"

class CNIFBattleArenaGuildWnd;

// CNIFBattleArenaRuleWnd (RTTI .?AVCNIFBattleArenaRuleWnd@@, sriflib, NIFBattleArenaRuleWnd.cpp): the
// battle arena rule selection (NIF 162, res_ui\arena_rule_select.2dt): the rules the arena offers
// (score / flag) in seven bar rows (10..16) with a scroll bar (6), the selected rule's description (30);
// join asks for confirmation and sends the arena join request 0x74D3 (a guild arena with the members
// CNIFBattleArenaGuildWnd chose). sizeof 0x7EC (the factory CreateObject 0x583FC0 allocates 2028 bytes).
// Runtime-class record 0xEE8110 (registered at 0xD66540), base CNIFMainFrame.
//
// Primary vtable 0xD8D234 (CNIFMainFrame's 51-slot layout); overrides:
//   0 0x583F90 GetClassMetadataAddress   1 0x583FB0 GetClassMetadataValue   2 0x584C40 ~CNIFBattleArenaRuleWnd
//   3 0x583840 GetSharedDispatchMetadata 4 0x583850 ReturnMinusOneForArgument 43 0x5839E0 CloseWindow
// Secondary (CNIFTextBoard): only the destructor thunk (0x583FA0).
// Message map 0xD8D16C (base CNIFMainFrame's 0xE15F20, entries 0xEB0860), stored by the dynamic
// initializer 0xD66550: the shared stub 0x583870 (0), OnJoinClick (0x584030), CloseArenaWindows
// (0x5838A0), OnSelectRuleSlotClick (0x584AB0), OnConfirmationResult (0x584830).
class CNIFBattleArenaRuleWnd : public CNIFMainFrame
{
public:
    // One rule (0x3C, operator new / free).
    struct SRule
    {
        BYTE     bRandom;          // +0x00 1: a random arena
        BYTE     byType;           // +0x01 1 score, 2 flag (the join request's rule byte)
        LWString strName;          // +0x04
        LWString strDescription;   // +0x20
    };

    // A row: the rule it should show and the one it shows.
    struct SSlotView
    {
        SRule* pRule;
        SRule* pShown;
    };

    // --- CNIFMainFrame slot overrides ---
    // slot 0 (0x583F90): the CNIFBattleArenaRuleWnd runtime-class record (0xEE8110).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x583FB0): the record's +0x0C dword (0xEE811C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x584A20 (scalar deleting 0x584C40 frees through MemCacheFree).
    virtual ~CNIFBattleArenaRuleWnd();
    // slot 3 (0x583840): the message map 0xD8D16C.
    virtual void* GetSharedDispatchMetadata();
    // slot 4 (0x583850): the rows 10..16 share the message-map id 10; others -1.
    virtual int ReturnMinusOneForArgument(void* pId);
    // slot 43 (0x5839E0): CloseArenaWindows. 1.
    virtual char CloseWindow();

public:
    // 0x583EB0
    CNIFBattleArenaRuleWnd();

    // 0x583FC0: factory create entry of the runtime-class record: MemCacheAlloc(0x7EC) + ctor; NULL
    // when the allocation fails.
    static CNIFBattleArenaRuleWnd* CreateObject();
    // 0x583810: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFBattleArenaRuleWnd* pObject);

    // 0x583880 / 0x583890 (inlined): the guild window that opened the selection / the arena kind
    // (0 random match, 1 party, 2 guild, 3 job).
    void SetGuildWindow(CNIFBattleArenaGuildWnd* pGuildWnd)   { m_pGuildWnd = pGuildWnd; }
    void SetArenaType(BYTE byArenaType)                        { m_byArenaType = byArenaType; }
    // 0x584C60: the rules of the arena mask byMask (0x20 score, 0x40 flag), then the rows.
    void PopulateAvailableRules(BYTE byMask);
    // 0x584B40: the first seven rules into the rows, the scroll range, the rows shown.
    void InitializeRuleSlots();
    // 0x583BB0: every row whose rule changed shows it.
    void RefreshVisibleSlots();
    // 0x583AD0: the row nControlId shows the name of pRule (NULL: empty).
    void SetSlotData(int nControlId, SRule* pRule);
    // 0x583A70: the description box (30) shows strText.
    void SetDescription(const LWString& strText);
    // 0x584490: the bar of the row nControlId shows selected / plain.
    void SelectBarWnd(int nControlId, bool bSelected);
    // 0x584620: nCount rows from nFirstId on show plain.
    void ClearSlotSelection(int nFirstId, int nCount);
    // 0x5847E0 (free in the original): the rule nIndex of the list; NULL when out of range.
    SRule* GetRuleAtIndex(int nIndex);
    // 0x584740 (free in the original): delete every rule of the list.
    void DeleteRuleEntries();

    // --- message-map handlers ---
    // 0x583870: command 0x8065 (the layout is loaded): nothing to bind. 0.
    int OnBindControls(const int* pInfo, const void* pArgument);
    // 0x5838A0 (also CloseWindow): close the guild window that opened the selection and this one.
    void CloseArenaWindows();
    // 0x584030: with a rule selected, ask "join <arena> with <rule>?" (simple message box "type" 100).
    void OnJoinClick();
    // 0x584AB0: a row was clicked: it is selected and its rule's description shown.
    void OnSelectRuleSlotClick();
    // 0x584830: the answer of the join box dwBoxId: yes sends the join request 0x74D3 and closes the
    // windows; the box is closed. 1.
    int  OnConfirmationResult(DWORD dwBoxId, int nResult);

private:
    enum
    {
        SLOT_COUNT          = 7,
        CONTROL_SLOT_FIRST  = 10,
        CONTROL_SCROLL_BAR  = 6,
        CONTROL_DESCRIPTION = 30,
        CONTROL_SLOT_NAME   = 29,
        CONTROL_SLOT_BAR    = 27,
        NIF_RULE_SELECT     = 162,
        MSGBOX_TYPE_JOIN    = 100,
        RULE_MASK_SCORE     = 0x20,
        RULE_MASK_FLAG      = 0x40,
        RULE_TYPE_SCORE     = 1,
        RULE_TYPE_FLAG      = 2,
    };

    CNIFBattleArenaRuleWnd(const CNIFBattleArenaRuleWnd&);            // not defined
    CNIFBattleArenaRuleWnd& operator=(const CNIFBattleArenaRuleWnd&); // not defined

public:
    DWORD                     m_dw798;                  // +0x798 (not touched by the class)
    BYTE                      m_byArenaType;            // +0x79C (ctor 0)
    BYTE                      m_pad79D[3];
    CNIFBattleArenaGuildWnd*  m_pGuildWnd;              // +0x7A0 (ctor NULL)
    LList<SRule*>::Type       m_listRules;              // +0x7A4 the rules (owned)
    SSlotView                 m_aSlots[SLOT_COUNT];     // +0x7B0 the rows 10..16
    SRule*                    m_pSelectedRule;          // +0x7E8 (ctor NULL)
};

C_ASSERT(sizeof(CNIFBattleArenaRuleWnd::SRule) == 0x3C);
C_ASSERT(offsetof(CNIFBattleArenaRuleWnd::SRule, strName)        == 0x04);
C_ASSERT(offsetof(CNIFBattleArenaRuleWnd::SRule, strDescription) == 0x20);
C_ASSERT(sizeof(CNIFBattleArenaRuleWnd) == 0x7EC);
C_ASSERT(offsetof(CNIFBattleArenaRuleWnd, m_byArenaType)   == 0x79C);
C_ASSERT(offsetof(CNIFBattleArenaRuleWnd, m_pGuildWnd)     == 0x7A0);
C_ASSERT(offsetof(CNIFBattleArenaRuleWnd, m_listRules)     == 0x7A4);
C_ASSERT(offsetof(CNIFBattleArenaRuleWnd, m_aSlots)        == 0x7B0);
C_ASSERT(offsetof(CNIFBattleArenaRuleWnd, m_pSelectedRule) == 0x7E8);

// 0x00EE8110: the CNIFBattleArenaRuleWnd runtime-class record (defined in CNIFBattleArenaRuleWnd.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFBattleArenaRuleWndRuntimeClass;
