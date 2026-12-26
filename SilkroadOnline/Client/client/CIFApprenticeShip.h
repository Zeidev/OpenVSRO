#pragma once

#include <stddef.h>           // offsetof
#include "CIFWnd.h"
#include "CCObjCharacter.h"

struct SGWndRuntimeClass;
class CBufRender;
class CIFStatic;
class CIFButton;
class CIFSelectableArea;
class CIFApprenticeShipSlot;
class CMsgStreamBuffer;

// CIFApprenticeShip (RTTI .?AVCIFApprenticeShip@@, IFApprenticeShip.cpp): the training camp panel of
// the main popup (control 77, resinfo\ifapprenticeship.txt): the camp master (guardian) with a live 3D
// portrait (its own CCObjCharacter rendered into a 64 x 64 CBufRender texture), name, level, honor
// icon and offline mark; the camp notice; the seven member rows (CIFApprenticeShipSlot: two assistant
// guardians, then the students); the master's dissolve / invite / write-notice buttons and the mentor
// match button. sizeof 0x564 (the factory CreateObject 0x6E88A0 allocates 1380 bytes). Runtime-class
// record 0xEEAF58 (deleter 0x6E8640, factory 0x6E88A0), base CIFWnd.
//
// Primary vtable 0xDAA8A4 (CIFWnd's 49 slots); overrides:
//   0 0x6E8760 GetClassMetadataAddress   1 0x6E8890 GetClassMetadataValue   2 0x6E9750 ~CIFApprenticeShip
//   3 0x6E8680 GetSharedDispatchMetadata 10 0x6E9770 OnCreate              12 0x6EA510 UpdateChildrenAndOrder
// Secondary (CTextBoard, 0xDAA85C): the dtor thunk only.
// Message map 0xDAA840 (entries 0xEB9AE8, filled by 0xD6D8A0), message 1 (click) by control:
//   48 -> OnClickDissolve (0x6E8DA0), 20 -> OnClickInvite (0x6E89B0), 22 -> OnClickMentorMatch
//   (0x6E8770), 61 -> OnClickNotice (0x6E9690), 62 -> OnClickWriteNotice (0x6E8A90); 0x801 (device lost)
//   -> OnDeviceLost (0x6E8780), 0x802 (device reset) -> OnDeviceReset (0x6E87E0), 0x8077 (a simple message
//   box answered) -> OnMessageBoxResult (0x6E8830).
class CIFApprenticeShip : public CIFWnd
{
public:
    enum
    {
        CONTROL_HONOR_ICON      = 15,
        CONTROL_INVITE          = 20,
        CONTROL_MENTOR_MATCH    = 22,
        CONTROL_SLOT_FIRST      = 30,     // the member rows 30 .. 36
        CONTROL_FACE            = 41,     // CIFSelectableArea showing the portrait render buffer
        CONTROL_MASTER_NAME     = 42,
        CONTROL_MASTER_CAPTION  = 43,
        CONTROL_MASTER_LEVEL    = 44,
        CONTROL_GUARDIAN_TITLE  = 45,
        CONTROL_OFFLINE_MARK    = 46,
        CONTROL_DISSOLVE        = 48,
        CONTROL_NOTICE          = 61,     // CIFSelectableArea: the notice title
        CONTROL_WRITE_NOTICE    = 62,
        CONTROL_NOTICE_CONTENTS = 140,    // CIFGuildNotifyContents of the "NotifyContents" section
        SLOT_COUNT              = 7,
        ASSISTANT_SLOT_COUNT    = 2,      // the assistant guardians take the first two rows
        PORTRAIT_TEXTURE_SIZE   = 64,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x6E8760): the CIFApprenticeShip runtime-class record (0xEEAF58).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6E8890): the record's +0x0C dword (0xEEAF64, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6E8B40 (scalar deleting 0x6E9750 frees through MemCacheFree): the
    // portrait render buffer is deleted and the face frame picture released.
    virtual ~CIFApprenticeShip();
    // slot 3 (0x6E8680): the message map 0xDAA840.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x6E9770): the layout (the "Create", "NotifySubBox" and "NotifyContents" sections), the
    // portrait render buffer, the controls; the panel starts empty. AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x6EA510): while shown, the portrait is redrawn every update. The base update is not called.
    virtual void UpdateChildrenAndOrder();

public:
    // 0x6E8690
    CIFApprenticeShip();

    // 0x6E88A0: factory create entry of the runtime-class record: MemCacheAlloc(0x564) + ctor; NULL
    // when the allocation fails.
    static CIFApprenticeShip* CreateObject();
    // 0x6E8640: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFApprenticeShip* pObject);

    // --- message-map handlers ---
    // 0x6E8DA0 (control 48): the camp master is asked to confirm the dissolution.
    void OnClickDissolve();
    // 0x6E89B0 (control 20): the camp master invites the selected character.
    void OnClickInvite();
    // inline 0x6E8770 (control 22): the mentor match window opens.
    void OnClickMentorMatch();
    // 0x6E9690 (control 61): the notice contents (section "NotifyContents") open / close.
    void OnClickNotice();
    // 0x6E8A90 (control 62): the camp master opens the notice editor.
    void OnClickWriteNotice();
    // 0x6E8780 (message 0x801): the portrait render buffer drops its device objects.
    int  OnDeviceLost(int wParam, int lParam);
    // 0x6E87E0 (message 0x802): the portrait render buffer is created again.
    int  OnDeviceReset(int wParam, int lParam);
    // 0x6E8830 (message 0x8077): the dissolution box answered OK sends the dissolution; the box closes. 1.
    int  OnMessageBoxResult(int nBoxId, int nResult);

    // 0x6E8C30: the panel is emptied (no master, no members, the master's buttons disabled).
    void ClearMembers();
    // 0x6E8ED0: the server changed the member dwMemberId: byUpdateType 1 its online state (with the
    // connect / disconnect system messages), 2 its level, 3 its +0x5C value, 6 its +0x58 value, 7 its
    // character model; the value is read from pMsg.
    void OnMemberUpdate(DWORD dwMemberId, BYTE byUpdateType, CMsgStreamBuffer* pMsg);
    // 0x6E9B00 (inline caller CIFMainPopup 0x6A1EB0): the panel shows the local training camp.
    void RefreshMembers();

private:
    // 0x6E8910: the portrait model takes the character model dwRefObjId, idling at the origin.
    void LoadPortraitModel(DWORD dwRefObjId);
    // 0x6EA0C0: the portrait model is rendered into the portrait buffer, the camera on its head.
    void RenderPortrait();

public:
    DWORD                   m_dwModelId;            // +0x36C the portrait model's character model
    // +0x370 control 41. Its +0x380 picture slot is set directly (CIFSelectableArea::m_pSelectedTexture).
    CIFSelectableArea*      m_pFace;
    CIFApprenticeShipSlot*  m_apSlots[SLOT_COUNT];  // +0x374 controls 30 .. 36
    CIFStatic*              m_pHonorIcon;           // +0x390 control 15 the camp's honor level
    CIFStatic*              m_pGuardianTitle;       // +0x394 control 45
    CIFStatic*              m_pMasterName;          // +0x398 control 42
    CIFStatic*              m_pMasterCaption;       // +0x39C control 43
    CIFStatic*              m_pMasterLevel;         // +0x3A0 control 44 "level(max level)"
    CIFStatic*              m_pOfflineMark;         // +0x3A4 control 46 ("no face" while the master is offline)
    CIFButton*              m_pDissolveButton;      // +0x3A8 control 48
    CIFButton*              m_pInviteButton;        // +0x3AC control 20
    CIFButton*              m_pWriteNoticeButton;   // +0x3B0 control 62
    CIFSelectableArea*      m_pNotice;              // +0x3B4 control 61
    CBufRender*             m_pBufRender;           // +0x3B8 the portrait texture (owned)
    CCObjCharacter          m_portraitModel;        // +0x3BC the master's model for the portrait
    BYTE                    m_bGuardianConnectShown; // +0x560 the master's connect message was shown
    BYTE                    m_pad561[3];            // +0x561

private:
    CIFApprenticeShip(const CIFApprenticeShip&);            // not defined
    CIFApprenticeShip& operator=(const CIFApprenticeShip&); // not defined
};

C_ASSERT(sizeof(CIFApprenticeShip) == 0x564);
C_ASSERT(offsetof(CIFApprenticeShip, m_dwModelId)            == 0x36C);
C_ASSERT(offsetof(CIFApprenticeShip, m_pFace)                == 0x370);
C_ASSERT(offsetof(CIFApprenticeShip, m_apSlots)              == 0x374);
C_ASSERT(offsetof(CIFApprenticeShip, m_pHonorIcon)           == 0x390);
C_ASSERT(offsetof(CIFApprenticeShip, m_pOfflineMark)         == 0x3A4);
C_ASSERT(offsetof(CIFApprenticeShip, m_pDissolveButton)      == 0x3A8);
C_ASSERT(offsetof(CIFApprenticeShip, m_pNotice)              == 0x3B4);
C_ASSERT(offsetof(CIFApprenticeShip, m_pBufRender)           == 0x3B8);
C_ASSERT(offsetof(CIFApprenticeShip, m_portraitModel)        == 0x3BC);
C_ASSERT(offsetof(CIFApprenticeShip, m_bGuardianConnectShown) == 0x560);

// 0x00EEAF58: the CIFApprenticeShip runtime-class record (defined in CIFApprenticeShip.cpp).
extern SGWndRuntimeClass g_CIFApprenticeShipRuntimeClass;
