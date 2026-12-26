#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LSet, LList, LWString
#include "CIFFrame.h"
#include "SUIEventInfo.h"

struct SGWndRuntimeClass;
struct SNPCTalkOption;
class CIF_NPCWindow;
class CIFTextBox;
class CIFVerticalScroll;
class CIFMessageBox;
class CMsgStreamBuffer;

// CIF_NPCTalk (RTTI .?AVCIF_NPCTalk@@, IF_NPCTalk.cpp): the talk panel of the NPC window
// (CIF_NPCWindow control 10, resinfo\if_npctalk.txt). A text list (10) with its scroll bar (6): the
// dialog text of the NPC followed by the numbered menu lines; every line keeps its SNPCTalkOption
// as the row value, and selecting a line acts on it (OnSelectOption: requests to the server, the
// windows of the NPC's functions, sub menus). The server tells which functions the NPC offers (the
// byte set m_setNpcFunctions); the fortress NPCs keep their state in the interface request block
// m_request, which the fortress options fill and send. Simple message boxes (confirmations, the
// guild name input) report back through the message map. sizeof 0x8E8 (the factory CreateObject
// 0x703F20 allocates 2280 bytes). Runtime-class record 0xEEB19C (registered at 0xD6E5B0, deleter
// 0x6F7280), base CIFFrame.
//
// Primary vtable 0xDAEB54 (CIFFrame's 50 slots); overrides:
//   0 0x702090 GetClassMetadataAddress   1 0x7020B0 GetClassMetadataValue   2 0x703EF0 ~CIF_NPCTalk
//   3 0x6F7330 GetSharedDispatchMetadata 10 0x6FA110 OnCreate             19 0x6F7340 OnWndMessage
//  36 0x6F7350 OnMouseWheel
// Secondary (CTextBoard, 0xDAEB0C): only slot 0 (dtor thunk).
// Message map 0xDAC85C {base CIFWnd's 0xD9E6CC, entries 0xEBABB0, handlers filled by the dynamic
// initializer 0xD6E5C0}: control 10 notification 0x806D -> OnTalkListSelected (0x703F10),
// message 0x8075 -> OnInputMsgBoxResult (0x6FA250), message 0x8077 -> OnSimpleMsgBoxResult (0x6F79C0).
class CIF_NPCTalk : public CIFFrame
{
public:
    // --- CIFFrame slot overrides ---
    // slot 0 (0x702090): the CIF_NPCTalk runtime-class record (0xEEB19C).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7020B0): the record's +0x0C dword (0xEEB1A8, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x701FB0 (scalar deleting 0x703EF0 frees through MemCacheFree).
    virtual ~CIF_NPCTalk();
    // slot 3 (0x6F7330): the message map 0xDAC85C.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x6FA110): CIFFrame::OnCreate, the layout; controls 11 / 12 hidden, the text list (10,
    // rows of 18 pixels, 100 texts, 19 rows shown, hover tracking) linked to its scroll bar (6). AL=1.
    virtual char OnCreate(int nParam);
    // slot 19 (0x6F7340): empty (the window messages are not routed to the children).
    virtual void OnWndMessage(const MSG* pMsg);
    // slot 36 (0x6F7350): the wheel scrolls the text list one line up / down. 1.
    virtual int OnMouseWheel(int nKeys, int nDelta, int x, int y);

public:
    // 0x703DD0
    CIF_NPCTalk();

    // 0x703F20: factory create entry of the runtime-class record: MemCacheAlloc(0x8E8) + ctor; NULL
    // when the allocation fails.
    static CIF_NPCTalk* CreateObject();
    // 0x6F7280: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIF_NPCTalk* pObject);

    // --- message-map handlers ---
    // 0x703F10 (control 10, notification 0x806D): a line was picked: OnSelectOption.
    char OnTalkListSelected(int nParam1, int nParam2);
    // 0x6FA250 (message 0x8075): the input box answered; a guild name box (layout 4, input type 2)
    // goes to OnGuildNameEntered, any other box is closed. 1.
    int  OnInputMsgBoxResult(CIFMessageBox* pBox, int nResult);
    // 0x6F79C0 (message 0x8077): the simple message box dwBoxId answered nResult; OK (1) carries out
    // the box's "simple_msgbox_type" (guild master release / leave, guild war compensation, job
    // join / withdraw, training camp, fortress employ / buff). The box is closed. 1.
    int  OnSimpleMsgBoxResult(DWORD dwBoxId, int nResult);

    // --- the server's NPC data (network handlers) ---
    // 0x5B9180: the NPC offers the function byFunction (one of the server's NPC function ids).
    BOOL HasFunction(BYTE byFunction);
    // 0x6F7460 (inlined accessor): the interface request block (the fortress state of the NPC).
    SUIEventInfo* GetRequest()                    { return &m_request; }
    // 0x703D70 (the block by value): the request block becomes info.
    void SetRequest(SUIEventInfo info);
    // 0x6F74A0 (inlined): the two user counts of the desert gate (merchant + hunter / thief side).
    void SetGateUserCounts(WORD wHunterSide, WORD wThiefSide)
    {
        m_wGateUsersHunterSide = wHunterSide;
        m_wGateUsersThiefSide  = wThiefSide;
    }
    // 0x6F74C0 (inlined): the entrance numbers of the Seth shrine (current / next).
    void SetShrineEntrance(BYTE byCurrent, BYTE byNext)
    {
        m_byShrineEntranceCurrent = byCurrent;
        m_byShrineEntranceNext    = byNext;
    }
    // 0x6F7470: open the fortress map window (301) with the request block (the fortress state).
    void OpenFortressMap();
    // 0x6FAC20: the teleport options of the packet pMsg (count byte; per entry a kind byte: 0 the
    // instance dungeon, 1 a text key, 2 a region name / dungeon (word region + position)), numbered
    // from nIndex (each an option 0x2A line). A teleport gate first lists its tooltip lines, the Seth
    // shrine gate its entrance numbers. Returns the next number.
    int  AppendTeleportOptions(CMsgStreamBuffer* pMsg, int nIndex);
    // 0x6FC1C0: the talk of a quest / script: the text of the key *pTextKey (byKind 5: formatted with
    // the item *pItemCodeName's name) and the answers of byKind: 1 confirm, 2 a placeholder, 3 yes /
    // no, 4 / 5 the quest list *pQuests (text keys; "SN_TALK_COMMON_MAXQUEST" ends it). nUnused is
    // not read.
    void SetupTalkMenu(const LWString* pTextKey, BYTE byKind, LList<LWString>::Type* pQuests,
                       const LWString* pItemCodeName, int nUnused);
    // 0x701540: the NPC's dialog text, then the menu of its functions.
    void ShowNpcMenu();
    // 0x701560: the guild soldier ability menu (the four abilities and the reset) after the text of
    // the abilities the guild has; numbered from *pIndex.
    void ShowGuildSoldierAbilityMenu(int* pIndex);
    // 0x6F9370: the guild master leave confirmation for the master dwMasterId named strName (an
    // unknown master: the box closes with "user does not exist").
    void ShowGuildMasterLeaveConfirmation(DWORD dwMasterId, LWString strName);
    // 0x6F9510: the guild war compensation box (nGold).
    void ShowGuildWarCompensation(int nGold);

    // --- prices ---
    // 0x6FC910: n64Price raised (bIncrease) or lowered by the fortress tax / discount percent of the
    // NPC (m_request.wField0C); a member of the fortress' owner guild or of its alliance pays no tax
    // (a positive percent is cleared).
    __int64 GetDiscountedPrice(__int64 n64Price, bool bIncrease);

    // The menu options (SNPCTalkOption::dwType).
    enum
    {
        OPTION_END_TALK               = 0x00,
        OPTION_SHOP                   = 0x01,
        OPTION_STORAGE                = 0x03,
        OPTION_TALK                   = 0x04,
        OPTION_QUEST                  = 0x05,
        OPTION_GAMBLE                 = 0x06,
        OPTION_HIRE                   = 0x07,
        OPTION_TUTORIAL               = 0x08,
        OPTION_RECALL_POSITION        = 0x09,
        OPTION_TELEPORT               = 0x0A,
        OPTION_BLANK                  = 0x0B,
        OPTION_SKILL_RECOVER          = 0x0C,
        OPTION_STAT_RECOVER           = 0x0D,
        OPTION_SCRIPT_ANSWER          = 0x0F,
        OPTION_RESURRECT_POSITION     = 0x10,
        OPTION_GUILD_CREATE           = 0x12,
        OPTION_GUILD_BREAK            = 0x14,
        OPTION_XMAS_EVENT_CHANGE      = 0x15,
        OPTION_WITHDRAW_SKILL         = 0x16,
        OPTION_GUILD_LEVEL_UP         = 0x17,
        OPTION_MASTER_LEAVE           = 0x18,
        OPTION_MASTER_RELEASE         = 0x19,
        OPTION_MASTER_RELEASE_VOTE    = 0x1A,
        OPTION_GUILD_COMPENSATION     = 0x1B,
        OPTION_GUILD_SECESSION        = 0x1C,
        OPTION_GUILD_WAREHOUSE        = 0x1D,
        OPTION_JOB_JOIN               = 0x1E,
        OPTION_JOB_WITHDRAW           = 0x1F,
        OPTION_JOB_ALIAS_CREATE       = 0x20,
        OPTION_JOB_ALIAS_MODIFY       = 0x21,
        OPTION_JOB_RANK               = 0x22,
        OPTION_JOB_CONTRIBUTION_RANK  = 0x23,
        OPTION_JOB_OUTCOME_HUNTER     = 0x24,
        OPTION_JOB_OUTCOME            = 0x25,
        OPTION_JOB_INFO_OLD           = 0x26,
        OPTION_GACHA_MACHINE          = 0x27,
        OPTION_GACHA_OPERATOR         = 0x28,
        OPTION_GUILD_SOLDIER          = 0x29,
        OPTION_RUNTIME_TELEPORT       = 0x2A,
        OPTION_REVERSE_PORTAL         = 0x2B,
        OPTION_TRAINING_CAMP_OPEN     = 0x2D,
        OPTION_TRAINING_CAMP_RANKING  = 0x2E,
        OPTION_MAGIC_OPTION_ENCHANT   = 0x2F,
        OPTION_FORTRESS_BATTLEAIDE    = 0x32,
        OPTION_FORTRESS_MANAGER       = 0x33,
        OPTION_FORTRESS_OFFICIAL      = 0x34,
        OPTION_FORTRESS_STRUCTURE     = 0x35,
        OPTION_FORTRESS_SMITH         = 0x36,
        OPTION_FORTRESS_TRAINING      = 0x37,
        OPTION_FLAG_WAR               = 0x38,
        OPTION_SPECIAL_PRICE_INFO     = 0x39,
        OPTION_ARENA                  = 0x3A,
        OPTION_ARENA_RULE             = 0x3B,
        OPTION_SHRINE_REPUTATION      = 0x3C,
        OPTION_PARTY_SUMMON           = 0x3D,
        OPTION_DUNGEON_EXIT           = 0x3E,
        OPTION_OPEN_MARKET            = 0x3F,
        OPTION_FORTRESS_DUNGEON_EXIT  = 0x42,   // 'B': leave the fortress dungeon
        OPTION_GUILD_GP_HISTORY       = 0x43,
    };

    // The server's NPC function ids (m_setNpcFunctions).
    enum
    {
        FUNC_SHOP              = 1,
        FUNC_TALK              = 2,
        FUNC_STORAGE           = 3,
        FUNC_4                 = 4,
        FUNC_5                 = 5,
        FUNC_BLANK             = 6,
        FUNC_RECALL_POSITION   = 7,
        FUNC_TELEPORT          = 8,
        FUNC_RESURRECT_POS     = 9,
        FUNC_WITHDRAW_SKILL    = 10,
        FUNC_SPECIAL_PRICE     = 12,
        FUNC_GUILD             = 15,
        FUNC_GACHA_MACHINE     = 17,
        FUNC_GACHA_OPERATOR    = 18,
        FUNC_XMAS_EVENT        = 19,
        FUNC_JOB_TRADER        = 20,
        FUNC_JOB_THIEF         = 21,
        FUNC_JOB_HUNTER        = 22,
        FUNC_FORTRESS_MANAGER  = 23,
        FUNC_FORTRESS_OFFICIAL = 24,
        FUNC_FORTRESS_AIDE     = 25,
        FUNC_FORTRESS_SMITH    = 26,
        FUNC_FORTRESS_TRAINING = 27,
        FUNC_RUNTIME_TELEPORT  = 28,
        FUNC_REVERSE_PORTAL    = 30,
        FUNC_FORTRESS_STRUCT   = 31,
        FUNC_MAGIC_OPTION      = 32,
        FUNC_OPEN_MARKET       = 35,
        FUNC_PARTY_SUMMON      = 39,
        FUNC_FORTRESS_DUNGEON  = 40,
        FUNC_DUNGEON_EXIT      = 41,
    };

    enum
    {
        CONTROL_SCROLL = 6,
        CONTROL_TALK_LIST = 10,
        CONTROL_11 = 11,
        CONTROL_12 = 12,
    };

private:
    // --- the simple message boxes ---
    // 0x6F73D0: close the simple message box (the interface's, or the input box this panel created).
    void CloseSimpleMsgBox();
    // 0x6F77C0: the input box (CIFMessageBox layout 4, input type byInputType 2 / 5) over the panel.
    void OpenInputMsgBox(BYTE byInputType);
    // 0x6F8CB0: a simple message box of the type byType (CONFIRM title; the text by the type) with
    // OK / cancel, typed "simple_msgbox_type"; its id is kept. Returns the box (NULL: none).
    CIFMessageBox* CreateSimpleMsgBoxByType(BYTE byType);
    // 0x6F91B0: the typed guild name (the box's "string" parameter): 2..12 narrow characters and
    // allowed by the abuse filter -> the guild creation confirmation box (17); else a message.
    // Returns 0 (the box stays) when the length is wrong, else 1.
    int  OnGuildNameEntered(CIFMessageBox* pBox, int nResult);

    // --- the text list ---
    // 0x6FAA70: every row whose value is pOption loses it.
    void ClearRowOption(SNPCTalkOption* pOption);
public:
    // 0x6FABC0 (also CNetProcessIn::OnNpcSelected): free the options of the rows, then delete every row.
    void ClearTalkLines();
    // 0x6FB530: the panel shows only the text strText (kept in m_strDialogText) and an empty line.
    void SetDialogText(const LWString& strText);
private:
    // 0x6F7FC0 / 0x6F8080: a numbered answer line strText (option OPTION_SCRIPT_ANSWER with the value
    // byValue / OPTION_END_TALK) in dwColor; *pIndex counts it.
    void AddScriptAnswer(int* pIndex, BYTE byValue, LWString strText, DWORD dwColor);
    void AddScriptEnd(int* pIndex, LWString strText, DWORD dwColor);
    // 0x6F84D0: the colour of the quest named strCodeName by its level against the player's: red
    // when above, grey 10 or more below, else white (white also for an unknown quest).
    static DWORD GetQuestColor(LWString strCodeName);

    // --- the menu builders ---
public:
    // 0x6FCD60 (also CNetProcessIn::OnXmasEventResult): the menu line of the option dwOption (bySub:
    // the job / kind) numbered nIndex. Returns the next number.
    int  AddMenuOption(int nIndex, DWORD dwOption, BYTE bySub);
private:
    // 0x6FB630: the shop tabs of the NPC's shop group, numbered from *pIndex (the guild / union shop
    // lines are red unless the guild may use them).
    void AddShopEntries(int* pIndex);
    // 0x6FD3E0: the teleport targets of the NPC's teleport, each with its fee (taxed), numbered from
    // *pIndex; then the "end" line.
    void ShowTeleportList(int* pIndex);
public:   // the network handlers show the job answers
    // 0x6FDD40: the job outcome text (nValue gold) and its lines.
    void ShowJobOutcome(int* pIndex, int nValue);
private:
    // 0x6FDEB0: the job menu of the job byJobType from nIndex. Returns the next number.
    int  AddJobMenuOptions(int nIndex, BYTE byJobType);
public:
    // 0x6FE030: the fortress lines of the option nOption ('2'..'7', 'B'; bySub: the sub menu).
    void AddFortressOptions(int* pIndex, int nOption, BYTE bySub);
private:
    // 0x6FF8D0 (code outside a function in the IDA database): the fortress options act on pOption
    // (request block, boxes). FALSE when pOption is not a fortress option or the player has no
    // fortress.
    BOOL HandleFortressOption(const SNPCTalkOption* pOption);
public:
    // (FinishMenu .. AddArenaOption: also CNetProcessIn::OnNpcSelected)
    // 0x7001A0: the menu ends: the "end" line when m_bAppendEndLine; the panel is shown when the NPC
    // has functions (or the player is in area 0x10001); the scroll bar to the top.
    void FinishMenu(int nIndex);
    // 0x700200: the fortress lines of the NPC's fortress functions.
    void AddFortressMenuOptions(int* pIndex);
    // 0x700440: the NPC's message tip (title / text) and the lines of its functions. Returns the next
    // number (1 when the NPC has no function and no tip).
    int  BuildNpcMenu();
    // 0x6F8560: the flag war join / cancel line (byKind 1 / 2) numbered nIndex (nUnused not read).
    // Returns the next one.
    int  AddFlagWarOption(int nIndex, int nUnused, BYTE byKind);
    // 0x6F87B0: the arena line of the option dwOption (wArena: bit 15 cancel, low nibble the arena
    // kind, bits 4..7 the rule mask) numbered nIndex. Returns the next one.
    int  AddArenaOption(int nIndex, DWORD dwOption, short wArena);
    // 0x6F73C0 (inlined; also the NPC talk answer 0xB046): the option of the selected line; NULL.
    SNPCTalkOption* GetSelectedOption();
private:
    // 0x6F98D0: the two reverse portal lines (last return point / last death point).
    void AddReversePortalOptions(int* pIndex);

    // 0x7020C0: act on the selected line's option. 0 without a selection, else 1.
    char OnSelectOption();

    // The parent NPC window.
    CIF_NPCWindow* GetNpcWindow() const;

public:
    CIFTextBox*         m_pTalkList;            // +0x7B0 control 10
    CIFVerticalScroll*  m_pScroll;              // +0x7B4 control 6
    CIFMessageBox*      m_pSimpleMsgBox;        // +0x7B8 the open simple / input box
    DWORD               m_dwSimpleMsgBoxId;     // +0x7BC its id (CIFMessageBox::m_dwPayloadWndId)
    LSet<BYTE>::Type    m_setNpcFunctions;      // +0x7C0 the NPC's functions (FUNC_*)
    DWORD               m_dw7CC;                // +0x7CC (not set, not read)
    DWORD               m_dw7D0;                // +0x7D0 (0; not read)
    LWString            m_strDialogText;        // +0x7D4 the dialog text shown
    BYTE                m_bRequestSent;         // +0x7F0 the script answer request is pending
    BYTE                m_bAppendEndLine;       // +0x7F1 BuildNpcMenu: FinishMenu adds the end line
    BYTE                pad7F2[6];              // +0x7F2
    SUIEventInfo        m_request;              // +0x7F8 the fortress request block (see the .cpp)
    WORD                m_wGateUsersHunterSide; // +0x8E0 SetGateUserCounts
    WORD                m_wGateUsersThiefSide;  // +0x8E2
    BYTE                m_byShrineEntranceCurrent; // +0x8E4 SetShrineEntrance
    BYTE                m_byShrineEntranceNext;    // +0x8E5
    BYTE                pad8E6[2];              // +0x8E6

private:
    CIF_NPCTalk(const CIF_NPCTalk&);            // not defined
    CIF_NPCTalk& operator=(const CIF_NPCTalk&); // not defined
};

C_ASSERT(sizeof(CIF_NPCTalk) == 0x8E8);
C_ASSERT(offsetof(CIF_NPCTalk, m_pTalkList)              == 0x7B0);
C_ASSERT(offsetof(CIF_NPCTalk, m_pSimpleMsgBox)          == 0x7B8);
C_ASSERT(offsetof(CIF_NPCTalk, m_dwSimpleMsgBoxId)       == 0x7BC);
C_ASSERT(offsetof(CIF_NPCTalk, m_setNpcFunctions)        == 0x7C0);
C_ASSERT(offsetof(CIF_NPCTalk, m_dw7D0)                  == 0x7D0);
C_ASSERT(offsetof(CIF_NPCTalk, m_strDialogText)          == 0x7D4);
C_ASSERT(offsetof(CIF_NPCTalk, m_bRequestSent)           == 0x7F0);
C_ASSERT(offsetof(CIF_NPCTalk, m_bAppendEndLine)         == 0x7F1);
C_ASSERT(offsetof(CIF_NPCTalk, m_request)                == 0x7F8);
C_ASSERT(offsetof(CIF_NPCTalk, m_wGateUsersHunterSide)   == 0x8E0);
C_ASSERT(offsetof(CIF_NPCTalk, m_byShrineEntranceCurrent) == 0x8E4);

// 0x00EEB19C: the CIF_NPCTalk runtime-class record (defined in CIF_NPCTalk.cpp).
extern SGWndRuntimeClass g_CIF_NPCTalkRuntimeClass;
