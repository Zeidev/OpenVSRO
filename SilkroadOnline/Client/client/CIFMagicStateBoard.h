#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LList, LMap, LString
#include "CIFWnd.h"
#include "SMagicState.h"
#include "SMagicItemState.h"
#include "SMagicSkillState.h"

struct SGWndRuntimeClass;
struct SAbnormalState;
class CSkillData;
class CIFHelperBubbleWindow;

// CIFMagicStateBoard (RTTI .?AVCIFMagicStateBoard@@, interface window 22): the local player's buff
// board: the timed states (skill buffs, premium items, special timers) in rows of eight 20 x 20
// CIFStateSlot icons (23 x 27 cells), the debuffs and abnormal states in rows under them. Each icon
// shows its remaining time in a gauge; a left click on some opens their dialog, a right click cancels
// a skill buff. sizeof 0x3A0 (the factory CreateObject 0x806460 allocates 928 bytes). Runtime-class
// record 0xEEC928 (registered at 0xD73C50, deleter 0x7FD9B0), base CIFWnd.
//
// Primary vtable 0xDD0564 (CIFWnd's 49 slots + 1); overrides:
//   0 0x806320 GetClassMetadataAddress   1 0x806340 GetClassMetadataValue   2 0x806440 ~CIFMagicStateBoard
//   5 0x8050A0 OnTimer                  10 0x7FEDA0 OnCreate                11 0x7FEE40 OnDestroy
//  12 0x8056A0 UpdateChildrenAndOrder   29 0x800430 StubReturnZero29 (left button up)
//  32 0x7FDA40 StubReturnZero32         33 0x800820 StubReturnZero33 (right button up)
//  new 49 0x8051A0 ShowStateTooltip
class CIFMagicStateBoard : public CIFWnd
{
public:
    enum
    {
        TIMER_REFRESH  = 10,    // 1 s: the hovered tooltip and the admittance overlays
        COLUMN_COUNT   = 8,
        CELL_WIDTH     = 23,
        CELL_HEIGHT    = 27,
        ICON_SIZE      = 20,
        BOARD_WIDTH    = 184,
    };
    typedef LList<SMagicState>::Type                StateList;
    typedef LMap<DWORD, SMagicSkillState*>::Type    SkillStateMap;
    typedef LMap<DWORD, SMagicItemState*>::Type     ItemStateMap;

    // --- CIFWnd slot overrides ---
    // slot 0 (0x806320): the CIFMagicStateBoard runtime-class record (0xEEC928).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x806340): the record's +0x0C dword (0xEEC934, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x806210 (scalar deleting 0x806440 frees through MemCacheFree).
    virtual ~CIFMagicStateBoard();
    // slot 5 (0x8050A0): timer 10: the tooltip of a hovered icon; the admittance overlays from the
    // player's attached effects.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x7FEDA0): timer 10 every second, the buff effect picture cached. AL=1.
    virtual char OnCreate(int nParam);
    // slot 11 (0x7FEE40): empty both lists and maps (the icons stay), release the effect picture. AL=1.
    virtual char OnDestroy();
    // slot 12 (0x8056A0): CIFWnd's update, then the times and gauges of every icon; ended effects and
    // timed events leave the board.
    virtual void UpdateChildrenAndOrder();
    // slot 29 (0x800430): a left click on a composite item state opens its window; on a TC buff older
    // than an hour or an unflagged premium item it opens the confirmation box. 1.
    virtual int StubReturnZero29(int nFlags, int x, int y);
    // slot 32 (0x7FDA40): take the mouse capture. 1.
    virtual int StubReturnZero32(int nFlags, int x, int y);
    // slot 33 (0x800820): with the capture: a right click on a skill buff (not a disappearing one)
    // cancels it (or asks first). 1.
    virtual int StubReturnZero33(int nFlags, int x, int y);
    // new slot 49 (0x8051A0): the bubble tooltip of the hovered icon.
    virtual void ShowStateTooltip();

public:
    // 0x806350
    CIFMagicStateBoard();

    // 0x806460: factory create entry of the runtime-class record: MemCacheAlloc(0x3A0) + ctor; NULL
    // when the allocation fails.
    static CIFMagicStateBoard* CreateObject();
    // 0x7FD9B0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFMagicStateBoard* pObject);

    // 0x7FDA20: the cached skill (m_pSkillData) has no 'dura' parameter or a non-zero one.
    bool CanDisplaySkill(DWORD dwSkillId);
    // 0x7FDA90 / 0x7FDAA0 (inline)
    SkillStateMap* GetSkillStateMap() { return &m_mapSkillStates; }
    ItemStateMap*  GetItemStateMap()  { return &m_mapItemStates; }

    // --- the icons ---
    // 0x7FFC10: place the timed icons, then the lower ones 2 pixels under them; pictures and gauges.
    void LayoutStateIcons();
    // 0x800030: a timed state of kind byKind and id dwId is on the board.
    bool HasState(BYTE byKind, DWORD dwId);
    // 0x800100: the admittance overlay of the skill buff dwSkillId.
    void SetSkillAdmittanceState(DWORD dwSkillId, BYTE bAdmittance);
    // 0x800160: the skill buffs with a 'hste' / 'hst2' parameter show the overlay, but the last whose
    // parameter is set.
    void RefreshAdmittanceStates();
    // 0x800210: the abnormal state dwStateBit of the lower list; NULL when none.
    SMagicState* FindAbnormalState(DWORD dwStateBit);
    // 0x800380: the skill buff dwSkillId / dwToken (timed list, then the lower one); NULL when none.
    SMagicState* FindSkillState(DWORD dwSkillId, DWORD dwToken);
    // 0x800A10: fill pBubble with the tooltip of the hovered icon; the icon, or NULL when none is
    // hovered.
    CIFWnd* BuildHoveredStateTooltip(CIFHelperBubbleWindow* pBubble);
    // 0x803C10: the control id after the first gap of the used ids (or after the last one).
    int  FindAvailableSlotId();
    // 0x803CD0: a new icon for *pState (the old one deleted): the gauge, a second gauge for a premium
    // item, the frame for a linked skill (bOwn picks the frame cell), the overlay pictures for a skill.
    void CreateStateSlot(SMagicState* pState, BYTE bOwn);
    // 0x803E00: ask the server for every item state (request 0x7160 {item id, kind}).
    void RefreshItemStateData();
    // 0x803E70: the premium flag of the timed state byCategory / dwId.
    void SetPremiumStateFlag(BYTE byCategory, DWORD dwId, DWORD dwFlag);

    // --- the states ---
    // 0x8048C0: a skill buff (bOwn: cast by the player; a server debuff goes to the lower list); its
    // icon unless bNoSlot. Shown only when CanDisplaySkill.
    void AddSkillState(DWORD dwSkillId, DWORD dwToken, BYTE bOwn, DWORD dwStartTime, DWORD dwNow,
                       LString strName, BYTE bNoSlot);
    // 0x804AB0: restart the time of the skill buff dwSkillId / dwToken at dwNow.
    void UpdateSkillStateTime(DWORD dwSkillId, DWORD dwToken, DWORD dwNow);
    // 0x804B30: the timed skill buff starts its disappear effect (sound, token cleared); a lower one is
    // removed at once.
    void RemoveSkillState(DWORD dwSkillId, DWORD dwToken);
    // 0x804CF0: bAdd: refresh the times of the matching state, or add it with an icon; else remove it.
    void UpdateState(const SMagicState* pState, BYTE bAdd);
    // 0x804E20: bKeepTimed: only the removable skill buffs leave the timed list; the lower list is
    // emptied. Else both lists are emptied (icons deleted).
    void ClearMagicStates(BYTE bKeepTimed);
    // 0x805A40: a special state (kinds 3..14) is added / refreshed (bAdd) or removed, its times from
    // dwRemaining / dwParam (seconds, kind 7 / 8 milliseconds).
    void UpdateSpecialState(BYTE byKind, DWORD dwId, BYTE bAdd, DWORD dwRemaining, DWORD dwParam,
                            BYTE bPaused, BYTE byCategory);
    // 0x805EA0: the abnormal state dwStateBit (pState: its value) is added / refreshed or removed.
    void UpdateAbnormalState(DWORD dwStateBit, BYTE bAdd, const SAbnormalState* pState);

    // --- the maps ---
    // 0x805230 / 0x805290
    void AddSkillStateMapping(DWORD dwValue, DWORD dwKey, BYTE byCount);
    void AddItemStateMapping(DWORD dwKind, DWORD dwRefItemId);
    // 0x8052F0 / 0x805360
    void RemoveSkillStateMapping(DWORD dwKey);
    void RemoveItemStateMapping(DWORD dwRefItemId);
    // 0x805430: one use less.
    void DecrementSkillStateCount(DWORD dwKey);
    // 0x805480: the uses of dwKey from the buff-status entry named after the item dwKeyItemId (when the
    // item dwRefItemId has extra data).
    void RefreshSkillStateCount(DWORD dwRefItemId, DWORD dwKeyItemId);

private:
    // 0x7FDA70 (free in the original): delete the icon of *pState.
    static void ReleaseStateSlot(SMagicState* pState);
    // 0x803DB0 (free in the original): delete every icon of list, empty it.
    static void ClearStateList(StateList& list);

public:
    CSkillData*     m_pSkillData;       // +0x36C the skill of the last AddSkillState / UpdateSkillStateTime
    StateList       m_listTimed;        // +0x370
    StateList       m_listLower;        // +0x37C debuffs, abnormal states
    SkillStateMap   m_mapSkillStates;   // +0x388
    ItemStateMap    m_mapItemStates;    // +0x394

private:
    CIFMagicStateBoard(const CIFMagicStateBoard&);            // not defined
    CIFMagicStateBoard& operator=(const CIFMagicStateBoard&); // not defined
};

C_ASSERT(sizeof(CIFMagicStateBoard) == 0x3A0);
C_ASSERT(offsetof(CIFMagicStateBoard, m_pSkillData)     == 0x36C);
C_ASSERT(offsetof(CIFMagicStateBoard, m_listTimed)      == 0x370);
C_ASSERT(offsetof(CIFMagicStateBoard, m_listLower)      == 0x37C);
C_ASSERT(offsetof(CIFMagicStateBoard, m_mapSkillStates) == 0x388);
C_ASSERT(offsetof(CIFMagicStateBoard, m_mapItemStates)  == 0x394);

// 0x7FDAB0 (IFMagicStateBoard.cpp range): the icon file (nField 0), the name key (1) or the parameter
// group key (2) of the abnormal-state bit dwStateBit; NULL for an unknown bit.
const char* GetAbnormalStateInfo(DWORD dwStateBit, int nField);

// 0x00EEC928: the CIFMagicStateBoard runtime-class record (defined in CIFMagicStateBoard.cpp).
extern SGWndRuntimeClass g_CIFMagicStateBoardRuntimeClass;
