#pragma once

#include <stddef.h>           // offsetof
#include "CIFWnd.h"

struct SGWndRuntimeClass;
class CIFPartySlot;
class CIFStatic;
class CIFGauge;
class CIFButton;
class CIFSelectableArea;
class CIFSetPartyMode;

// CIFParty (RTTI .?AVCIFParty@@, IFParty.cpp): the party panel of the main popup (panel 72,
// resinfo\ifparty.txt): the leader's head (face, kindred icon, name, guild, level, HP / MP gauges),
// the seven member rows (CIFPartySlot, controls 30..36), the settings texts (49 experience, 50 items,
// 1 the party information), the invite (20), settings (21), party-match (22) and dissolve / leave (48)
// buttons and the party-mode dialog (CIFSetPartyMode). sizeof 0x3B4 (the factory CreateObject 0x6D5B40
// allocates 948 bytes). Runtime-class record 0xEEADD0 (registered at 0xD6D150, deleter 0x6D58A0),
// base CIFWnd.
//
// Primary vtable 0xDA8EE4 (CIFWnd's 49 slots); overrides:
//   0 0x6D5950 GetClassMetadataAddress   1 0x6D5B30 GetClassMetadataValue   2 0x6D6FA0 ~CIFParty
//   3 0x6D58D0 GetSharedDispatchMetadata 4 0x6D58E0 ReturnMinusOneForArgument (the member rows)
//  10 0x6D6FC0 OnCreate                 12 0x6D5CA0 UpdateChildrenAndOrder
//  (slot 13 0x6D5960 is a compiler thunk straight into CIFWnd::DispatchEnabledPhases: inherited here.)
// Secondary (CTextBoard, 0xDA8E9C): only slot 0 0x6D5B20 (dtor thunk).
// Message map 0xDA8E90 (entries 0xEB9200, handlers filled by the dynamic initializer 0xD6D160):
//   control 20 -> OnInviteButton (0x6D5970), 21 -> OnSettingsButton (0x6D6620), 22 ->
//   OnPartyMatchButton (0x6D59F0), 48 -> OnLeaveButton (0x6D5A00), 30 (any member row) ->
//   OnMemberButton (0x6D5A40), message 200 (the closed party-mode dialog) -> OnSettingsDialogClosed
//   (0x6D6470).
class CIFParty : public CIFWnd
{
public:
    enum
    {
        CONTROL_INFO          = 1,     // the party information text
        CONTROL_ICON_FRAME    = 14,
        CONTROL_KINDRED       = 15,
        CONTROL_INVITE        = 20,
        CONTROL_SETTINGS      = 21,
        CONTROL_PARTY_MATCH   = 22,
        CONTROL_MEMBER_ROW    = 30,    // 30..36, all map to 30 (slot 4)
        CONTROL_FACE          = 41,
        CONTROL_NAME          = 42,
        CONTROL_FRAME         = 43,
        CONTROL_LEVEL         = 44,
        CONTROL_GUILD         = 45,
        CONTROL_HP            = 46,
        CONTROL_MP            = 47,
        CONTROL_LEAVE         = 48,
        CONTROL_EXP_MODE      = 49,
        CONTROL_ITEM_MODE     = 50,
        CONTROL_MODE_FRAME1   = 52,
        CONTROL_MODE_FRAME2   = 53,
        CONTROL_SETTINGS_DLG  = 70,    // the CIFSetPartyMode window
        MEMBER_ROW_COUNT      = 7,
        MSG_SETTINGS_CLOSED   = 200,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x6D5950): the CIFParty runtime-class record (0xEEADD0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6D5B30): the record's +0x0C dword (0xEEADDC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6D6560 (scalar deleting 0x6D6FA0 frees through MemCacheFree): the
    // shared face picture is released.
    virtual ~CIFParty();
    // slot 3 (0x6D58D0): the message map 0xDA8E90.
    virtual void* GetSharedDispatchMetadata();
    // slot 4 (0x6D58E0): the control ids of the member rows share the message-map id 30; others -1.
    virtual int ReturnMinusOneForArgument(void* pId);
    // slot 10 (0x6D6FC0): the layout, the controls and rows, the face picture, the texts; the panel
    // starts empty. AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x6D5CA0): while shown: the head follows the leader (the local character's HP / MP and
    // portrait when it leads, else the leader's quick party face); the party-match button's tooltip.
    virtual void UpdateChildrenAndOrder();

public:
    // 0x6D5920
    CIFParty();

    // 0x6D5B40: factory create entry of the runtime-class record: MemCacheAlloc(0x3B4) + ctor; NULL
    // when the allocation fails.
    static CIFParty* CreateObject();
    // 0x6D58A0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFParty* pObject);

    // --- message-map handlers ---
    // 0x6D5970 (control 20): without a party a party is made with the selected character; the leader
    // (or anyone in an open party) invites it.
    void OnInviteButton();
    // 0x6D59F0 (control 22): the party-match window opens.
    void OnPartyMatchButton();
    // 0x6D5A00 (control 48): the party is left.
    void OnLeaveButton();
    // 0x6D5A40 (control 30): the leader bans the member of the clicked row; a member leaves.
    void OnMemberButton();
    // 0x6D6620 (control 21): without a party the party-mode dialog opens.
    void OnSettingsButton();
    // 0x6D6470 (message 200): the party-mode dialog closed; with lParam 1 (OK) its modes become the
    // party settings. The dialog is deleted. Returns 1.
    int  OnSettingsDialogClosed(int wParam, int lParam);

    // 0x6D5AB0: the settings button (control 21) enabled or not.
    void SetSettingsButtonEnabled(BYTE bEnabled);
    // 0x6D5AF0: the party-mode dialog (if open) is deleted.
    void DestroySettingsDialog();
    // 0x6D5EF0: the experience / item mode texts and the party information text from the settings.
    void UpdatePartySettingText();
    // 0x6D61E0: the party-mode dialog opens with the current settings.
    void OpenSettingsDialog();
    // 0x6D6640: the panel shows the current party: the head shows the leader, the rows the others.
    void RefreshParty();
    // 0x6D6D00: the panel shows no party.
    void ClearParty();

private:
    // The party information text (control 1): " (anyone may join)" appended for an open party.
    void UpdatePartyInfoText();

public:
    CIFPartySlot*       m_apMemberSlots[MEMBER_ROW_COUNT];  // +0x36C controls 30..36
    // +0x388 control 41. Its type is inferred from the +0x380 picture slot OnCreate fills directly
    // (CIFSelectableArea::m_pSelectedTexture).
    CIFSelectableArea*  m_pFace;
    CIFButton*          m_pLeaveButton;     // +0x38C control 48 (the dissolve text)
    CIFWnd*             m_pFrame;           // +0x390 control 43
    CIFStatic*          m_pLevel;           // +0x394 control 44
    CIFStatic*          m_pName;            // +0x398 control 42
    CIFStatic*          m_pGuildName;       // +0x39C control 45
    CIFGauge*           m_pHPGauge;         // +0x3A0 control 46
    CIFGauge*           m_pMPGauge;         // +0x3A4 control 47
    CIFWnd*             m_pIconFrame;       // +0x3A8 control 14
    CIFWnd*             m_pKindred;         // +0x3AC control 15
    CIFSetPartyMode*    m_pSettingsDlg;     // +0x3B0 the open CIFSetPartyMode dialog (NULL: none)

private:
    CIFParty(const CIFParty&);              // not defined
    CIFParty& operator=(const CIFParty&);   // not defined
};

C_ASSERT(sizeof(CIFParty) == 0x3B4);
C_ASSERT(offsetof(CIFParty, m_apMemberSlots) == 0x36C);
C_ASSERT(offsetof(CIFParty, m_pFace)         == 0x388);
C_ASSERT(offsetof(CIFParty, m_pLeaveButton)  == 0x38C);
C_ASSERT(offsetof(CIFParty, m_pHPGauge)      == 0x3A0);
C_ASSERT(offsetof(CIFParty, m_pKindred)      == 0x3AC);
C_ASSERT(offsetof(CIFParty, m_pSettingsDlg)  == 0x3B0);

// 0x00EEADD0: the CIFParty runtime-class record (defined in CIFParty.cpp).
extern SGWndRuntimeClass g_CIFPartyRuntimeClass;
