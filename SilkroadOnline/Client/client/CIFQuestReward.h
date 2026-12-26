#pragma once

#include <stddef.h>           // offsetof
#include "CIFWnd.h"

class CIFPML;
class CIFVerticalScroll;

// CIFQuestReward (RTTI .?AVCIFQuestReward@@): the quest give-up / reward window (layout
// resinfo\ifquestreward.txt): the quest title (control 17), its text as PML (18) with a scroll bar
// (15), and the action button (16): "give up" (modes 1, 7, 8: asks in a simple message box first,
// request 0x70D9) or "reward" (mode 2: request 0x70D8). Hidden, the window deletes itself. sizeof 0x390
// (the factory CreateObject 0x6E4B50 allocates 912 bytes; registration call 0xD6D620, deleter 0x6E4910).
// Runtime-class record 0xEEAEB4, base CIFWnd.
//
// Primary vtable 0xDA9ECC (CIFWnd's 49 slots); overrides:
//   0 0x6E4980 GetClassMetadataAddress   1 0x6E4B40 GetClassMetadataValue   2 0x6E4BC0 ~CIFQuestReward
//   3 0x6E4930 GetSharedDispatchMetadata 10 0x6E4F20 OnCreate   23 0x6E49F0 SetVisible
//   36 0x6E49B0 OnMouseWheel   38 0x6E4A20 MoveTo   39 0x6E4BE0 MoveToAlias
// Secondary (CTextBoard) 0xDA9E84: only the dtor thunk 0x6E4B30. Message map 0xDA9E78 (handlers stored
// by 0xD6D630): OnActionClick 0x6E4EC0, Close 0x6E4A70, OnConfirmationResult 0x6E4A80.
class CIFQuestReward : public CIFWnd
{
public:
    enum
    {
        CONTROL_SCROLL  = 15,       // CIFVerticalScroll
        CONTROL_ACTION  = 16,
        CONTROL_TITLE   = 17,
        CONTROL_TEXT    = 18,       // CIFPML
    };

    // m_byMode.
    enum
    {
        MODE_GIVE_UP    = 1,
        MODE_REWARD     = 2,
        MODE_GIVE_UP_7  = 7,
        MODE_GIVE_UP_8  = 8,
    };

    // The confirmation box types ("type" of the simple message box).
    enum
    {
        CONFIRM_GIVE_UP         = 100,
        CONFIRM_GIVE_UP_SPECIAL = 101,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x6E4980): the CIFQuestReward runtime-class record (0xEEAEB4).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6E4B40): the record's +0x0C dword (0xEEAEC0, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6E4990 (scalar deleting 0x6E4BC0 frees through MemCacheFree).
    virtual ~CIFQuestReward();
    // slot 3 (0x6E4930): the CIFQuestReward message map (0xDA9E78).
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x6E4F20): the layout, the scroll bar linked to the text. AL=1.
    virtual char OnCreate(int nParam);
    // slot 23 (0x6E49F0): CIFWnd's; hidden, the window is deleted.
    virtual int SetVisible(unsigned char bVisible);
    // slot 36 (0x6E49B0): the wheel scrolls the text. 1.
    virtual int OnMouseWheel(int nKeys, int nDelta, int x, int y);
    // slot 38 (0x6E4A20): CIFWnd's move; the interface keeps the position for the next window.
    virtual void MoveTo(int x, int y);
    // slot 39 (0x6E4BE0): CIFQuestReward::MoveTo.
    virtual void MoveToAlias(int x, int y);

public:
    // 0x6E4940
    CIFQuestReward();

    // 0x6E4B50: factory create entry of the runtime-class record: MemCacheAlloc(0x390) + ctor; NULL
    // when the allocation fails.
    static CIFQuestReward* CreateObject();
    // 0x6E4910: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFQuestReward* pObject);

    // 0x6E4A60
    BYTE IsOpen() const     { return m_bOpen; }
    // 0x6E4C00: show quest dwQuestId in mode byMode (the action button's caption by mode).
    void SetQuest(DWORD dwQuestId, BYTE byMode);
    // 0x6E4D10: the give-up confirmation of type nType (CONFIRM_*) in a simple message box.
    void ShowAbandonConfirmation(int nType);

    // --- message-map handlers ---
    // 0x6E4EC0: the action button: give up (after the confirmation) or take the reward.
    void OnActionClick();
    // 0x6E4A70: CloseWindow (slot 43).
    void Close();
    // 0x6E4A80: the confirmation box dwBoxId answered nAnswer: a yes gives the quest up; the box
    // closes. 1.
    int  OnConfirmationResult(DWORD dwBoxId, int nAnswer);

public:
    BYTE                m_byMode;           // +0x36C MODE_* (ctor 0)
    BYTE                m_pad36D[3];        // +0x36D
    DWORD               m_dwQuestId;        // +0x370
    BYTE                m_bOpen;            // +0x374 shown (ctor 0)
    BYTE                m_pad375[3];        // +0x375
    DWORD               m_bSpecialGiveUp;   // +0x378 the quest's flag B: the second give-up text (ctor 0)
    CIFWnd*             m_pAction;          // +0x37C control 16
    CIFWnd*             m_pTitle;           // +0x380 control 17
    CIFPML*             m_pText;            // +0x384 control 18
    CIFVerticalScroll*  m_pScroll;          // +0x388 control 15
    DWORD               m_dwSimpleMsgBoxID; // +0x38C the open confirmation box (ctor 0)

private:
    CIFQuestReward(const CIFQuestReward&);            // not defined
    CIFQuestReward& operator=(const CIFQuestReward&); // not defined
};

C_ASSERT(sizeof(CIFQuestReward) == 0x390);
C_ASSERT(offsetof(CIFQuestReward, m_dwQuestId) == 0x370);
C_ASSERT(offsetof(CIFQuestReward, m_bOpen) == 0x374);
C_ASSERT(offsetof(CIFQuestReward, m_bSpecialGiveUp) == 0x378);
C_ASSERT(offsetof(CIFQuestReward, m_pAction) == 0x37C);
C_ASSERT(offsetof(CIFQuestReward, m_pScroll) == 0x388);
C_ASSERT(offsetof(CIFQuestReward, m_dwSimpleMsgBoxID) == 0x38C);

// 0x00EEAEB4: the CIFQuestReward runtime-class record (defined in CIFQuestReward.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFQuestRewardRuntimeClass;
