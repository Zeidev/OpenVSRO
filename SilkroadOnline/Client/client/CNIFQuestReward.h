#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString
#include "CNIFMainFrame.h"

class CNIFEdit;
class CNIFQuestReward_ConfirmWnd;
class CNIFQuestReward_GoldWnd;
class CNIFQuestReward_ItemWnd;
class CMsgStreamBuffer;

// CNIFQuestReward (RTTI .?AVCNIFQuestReward@@, sriflib): the quest reward window an NPC talk opens
// over the NPC window: the NPC's text (CNIFEdit 96), the experience / gold / skill-point rewards
// (CNIFQuestReward_GoldWnd 121) and the reward items to choose from (CNIFQuestReward_ItemWnd 120); the
// choice is confirmed in a CNIFQuestReward_ConfirmWnd (NIF 189, res_ui\corfim.2dt). sizeof 0x7AC (the
// factory CreateObject 0x600C60 allocates 1964 bytes). Runtime-class record 0xEE91D8 (registered at
// 0xD697E0), base CNIFMainFrame.
//
// Primary vtable 0xD9777C (CNIFMainFrame's 51-slot layout); overrides:
//   0 0x6009A0 GetClassMetadataAddress   1 0x600C50 GetClassMetadataValue   2 0x600CD0 ~CNIFQuestReward
//   3 0x600950 GetSharedDispatchMetadata 43 0x6009F0 CloseWindow
// Secondary (CNIFTextBoard) 0xD97734.
// Message map 0xD9770C, stored by the dynamic initializer 0xD697F0: OnCreate (0x600CF0).
class CNIFQuestReward : public CNIFMainFrame
{
public:
    // --- CNIFMainFrame slot overrides ---
    // slot 0 (0x6009A0): the CNIFQuestReward runtime-class record (0xEE91D8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x600C50): the record's +0x0C dword (0xEE91E4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6009B0 (scalar deleting 0x600CD0 frees through MemCacheFree).
    virtual ~CNIFQuestReward();
    // slot 3 (0x600950): the message map 0xD9770C.
    virtual void* GetSharedDispatchMetadata();
    // slot 43 (0x6009F0): refused (0) while the confirmation is open; else the NPC talk is closed on
    // the server (request 0x7046 allowed), the window hidden and the quest reward mode left. 1.
    virtual char CloseWindow();

public:
    // 0x600960
    CNIFQuestReward();

    // 0x600C60: factory create entry of the runtime-class record: MemCacheAlloc(0x7AC) + ctor; NULL
    // when the allocation fails.
    static CNIFQuestReward* CreateObject();
    // 0x6008D0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFQuestReward* pObject);

    // 0x6011F0 (the quest reward talk packet): place the window over the NPC window, show the NPC text
    // strTextKey and the rewards of dwRewardId: the values (byValueCount {kind, value} pairs read from
    // pMsg, else the record's) and the items to choose from.
    void SetQuestRewards(CMsgStreamBuffer* pMsg, DWORD dwRewardId, LWString strTextKey, BYTE byValueCount);
    // 0x601E40: open (bShow: load NIF 189 with the chosen items, centred) / close the confirmation.
    void ShowConfirmation(bool bShow);
    // 0x6020A0 (CNIFQuestReward_ConfirmWnd::OnAccept): send the chosen items, close the confirmation
    // and the window, leave the quest reward mode.
    void AcceptRewards();
    // 0x6009D0 / 0x6009E0 (inlined): show / hide the value and the item part.
    void ShowGoldWnd(bool bShow);
    void ShowItemWnd(bool bShow);

    // --- message-map handler ---
    // 0x602050: the OK button (38): with items to choose, a valid choice opens the confirmation; else the rewards are taken and the window closes.
    void OnOkClicked();
    // 0x600CF0: the talk text (96: style 0xE0, no scroll bar, its own width), the item (120) and the
    // value part (121), both hidden. 0.
    int  OnCreate(const int* pInfo, const void* pArgument);

    CNIFQuestReward_ConfirmWnd* GetConfirmWnd() const   { return m_pConfirmWnd; }

private:
    enum
    {
        CONTROL_TALK_TEXT    = 96,
        CONTROL_ITEM_WND     = 120,
        CONTROL_GOLD_WND     = 121,
        CONTROL_TITLE        = 16,
        CONTROL_FRAME        = 17,
        NIF_CONFIRM          = 189,
        TALK_EDIT_STYLE      = 0xE0,
        NO_REWARD_EXTRA_CY   = 147,   // the text grows by this without rewards
        ITEM_WND_RAISE       = 61,    // the item part moves up by this without values
    };

    CNIFQuestReward(const CNIFQuestReward&);            // not defined
    CNIFQuestReward& operator=(const CNIFQuestReward&); // not defined

public:
    CNIFQuestReward_ConfirmWnd* m_pConfirmWnd;   // +0x798 NIF 189 while open (ctor NULL)
    CNIFQuestReward_ItemWnd*    m_pItemWnd;      // +0x79C control 120
    CNIFQuestReward_GoldWnd*    m_pGoldWnd;      // +0x7A0 control 121
    CNIFEdit*                   m_pTalkEdit;     // +0x7A4 control 96
    DWORD                       m_dwRewardId;    // +0x7A8 the reward shown (SetQuestRewards)
};

C_ASSERT(sizeof(CNIFQuestReward) == 0x7AC);
C_ASSERT(offsetof(CNIFQuestReward, m_pConfirmWnd) == 0x798);
C_ASSERT(offsetof(CNIFQuestReward, m_pItemWnd)    == 0x79C);
C_ASSERT(offsetof(CNIFQuestReward, m_pGoldWnd)    == 0x7A0);
C_ASSERT(offsetof(CNIFQuestReward, m_pTalkEdit)   == 0x7A4);
C_ASSERT(offsetof(CNIFQuestReward, m_dwRewardId)  == 0x7A8);

// 0x00EE91D8: the CNIFQuestReward runtime-class record (defined in CNIFQuestReward.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFQuestRewardRuntimeClass;
