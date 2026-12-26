#pragma once

#include <stddef.h>           // offsetof
#include "CIFWnd.h"
#include "CCObjCharacter.h"

struct SGWndRuntimeClass;
struct STrainingCampMember;
class CBufRender;
class CIFStatic;
class CIFButton;
class CIFSelectableArea;

// CIFApprenticeShipSlot (RTTI .?AVCIFApprenticeShipSlot@@, IFApprenticeShipSlot.cpp): one member row of
// the training camp panel (CIFApprenticeShip, resinfo\ifapprenticeshipslot.txt): a live 3D face of the
// member (its own CCObjCharacter rendered into a 64 x 64 CBufRender texture), the offline mark, the
// name, the rank icon and title, the level and the action button (ban / graduate for the camp master,
// leave / graduate for the member himself). sizeof 0x544 (the factory CreateObject 0x6EA820 allocates
// 1348 bytes). Runtime-class record 0xEEAF78 (deleter 0x6EA530, factory 0x6EA820), base CIFWnd.
//
// Primary vtable 0xDAAC44 (CIFWnd's 49 slots); overrides:
//   0 0x6EA610 GetClassMetadataAddress   1 0x6EA810 GetClassMetadataValue   2 0x6EB570 ~CIFApprenticeShipSlot
//   3 0x6EA550 GetSharedDispatchMetadata 10 0x6EB590 OnCreate              12 0x6EBB60 UpdateChildrenAndOrder
// Secondary (CTextBoard, 0xDAABFC): the dtor thunk only.
// Message map 0xDAABF0 (entries 0xEB9C90, filled by 0xD6D9E0): 0x801 (device lost) -> OnDeviceLost
// (0x6EA670), 0x802 (device reset) -> OnDeviceReset (0x6EA620), 0x8077 (a simple message box answered)
// -> OnMessageBoxResult (0x6EA6F0), message 1 control 18 -> OnClickAction (0x6EB0F0).
class CIFApprenticeShipSlot : public CIFWnd
{
public:
    enum
    {
        CONTROL_FACE            = 9,      // CIFSelectableArea showing the face render buffer
        CONTROL_RANK_ICON       = 10,
        CONTROL_NAME            = 11,
        CONTROL_LEVEL_CAPTION   = 12,
        CONTROL_LEVEL           = 13,
        CONTROL_RANK            = 14,
        CONTROL_ACTION          = 18,     // ban / graduate / leave (CIFButton)
        CONTROL_OFFLINE_MARK    = 20,
        FACE_TEXTURE_SIZE       = 64,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x6EA610): the CIFApprenticeShipSlot runtime-class record (0xEEAF78).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6EA810): the record's +0x0C dword (0xEEAF84, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6EA920 (scalar deleting 0x6EB570 frees through MemCacheFree): the face
    // render buffer is deleted and the face frame picture released.
    virtual ~CIFApprenticeShipSlot();
    // slot 3 (0x6EA550): the message map 0xDAABF0.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x6EB590): the layout, the face render buffer, the controls; the slot starts empty. AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x6EBB60): a dirty face is redrawn. The base update is not called.
    virtual void UpdateChildrenAndOrder();

public:
    // 0x6EA560
    CIFApprenticeShipSlot();

    // 0x6EA820: factory create entry of the runtime-class record: MemCacheAlloc(0x544) + ctor; NULL
    // when the allocation fails.
    static CIFApprenticeShipSlot* CreateObject();
    // 0x6EA530: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFApprenticeShipSlot* pObject);

    // --- message-map handlers ---
    // 0x6EA670 (message 0x801): the face render buffer and the face model drop their device objects.
    int  OnDeviceLost(int wParam, int lParam);
    // 0x6EA620 (message 0x802): the face render buffer is created again and the face redrawn.
    int  OnDeviceReset(int wParam, int lParam);
    // 0x6EA6F0 (message 0x8077): the answer nResult of the simple message box nBoxId opened by
    // OnClickAction is sent (on OK) and the box closed. 1.
    int  OnMessageBoxResult(int nBoxId, int nResult);
    // 0x6EB0F0 (control 18): the confirmation box of the action button.
    void OnClickAction();

    // 0x6EAB30: the slot shows the training camp member *pMember.
    void SetMember(STrainingCampMember* pMember);
    // 0x6EAA10: the slot is emptied (no member, the controls hidden).
    void Clear();
    // inline 0x6EA6E0: the face is redrawn on the next update.
    void SetFaceDirty()                         { m_bFaceDirty = 1; }
    // The member shown (NULL: none).
    STrainingCampMember* GetMember() const      { return m_pMember; }
    // The member's face shows him online (SetMember: not offline).
    BYTE IsOnline() const                       { return m_bOnline; }

private:
    // 0x6EA890: the face model takes the character model dwRefObjId, idling at the origin.
    void LoadFaceModel(DWORD dwRefObjId);
    // 0x6EB740: the face model is rendered into the face buffer, the camera on its head; a model
    // whose buffers are not ready keeps the face dirty.
    void RenderFace();

public:
    DWORD               m_dwModelId;        // +0x36C the face model's character model
    CIFStatic*          m_pOfflineMark;     // +0x370 control 20 ("no face" picture while offline)
    CIFStatic*          m_pName;            // +0x374 control 11
    CIFStatic*          m_pRank;            // +0x378 control 14 the rank title
    CIFStatic*          m_pRankIcon;        // +0x37C control 10
    CIFWnd*             m_pLevelCaption;    // +0x380 control 12
    CIFStatic*          m_pLevel;           // +0x384 control 13 "level(max level)"
    // +0x388 control 9. Its +0x380 picture slot is set directly (CIFSelectableArea::m_pSelectedTexture).
    CIFSelectableArea*  m_pFace;
    CIFButton*          m_pActionButton;    // +0x38C control 18
    CBufRender*         m_pBufRender;       // +0x390 the face texture (owned)
    BYTE                m_bFaceDirty;       // +0x394 RenderFace on the next update
    BYTE                m_pad395[3];        // +0x395
    CCObjCharacter      m_faceModel;        // +0x398 the member's model for the face (no owner)
    STrainingCampMember* m_pMember;         // +0x53C the member shown (owned by g_charDependentData)
    BYTE                m_bOnline;          // +0x540 SetMember: the member is not offline
    BYTE                m_pad541[3];        // +0x541

private:
    CIFApprenticeShipSlot(const CIFApprenticeShipSlot&);            // not defined
    CIFApprenticeShipSlot& operator=(const CIFApprenticeShipSlot&); // not defined
};

C_ASSERT(sizeof(CIFApprenticeShipSlot) == 0x544);
C_ASSERT(offsetof(CIFApprenticeShipSlot, m_dwModelId)     == 0x36C);
C_ASSERT(offsetof(CIFApprenticeShipSlot, m_pOfflineMark)  == 0x370);
C_ASSERT(offsetof(CIFApprenticeShipSlot, m_pLevel)        == 0x384);
C_ASSERT(offsetof(CIFApprenticeShipSlot, m_pFace)         == 0x388);
C_ASSERT(offsetof(CIFApprenticeShipSlot, m_pActionButton) == 0x38C);
C_ASSERT(offsetof(CIFApprenticeShipSlot, m_pBufRender)    == 0x390);
C_ASSERT(offsetof(CIFApprenticeShipSlot, m_bFaceDirty)    == 0x394);
C_ASSERT(offsetof(CIFApprenticeShipSlot, m_faceModel)     == 0x398);
C_ASSERT(offsetof(CIFApprenticeShipSlot, m_pMember)       == 0x53C);
C_ASSERT(offsetof(CIFApprenticeShipSlot, m_bOnline)       == 0x540);

// 0x00EEAF78: the CIFApprenticeShipSlot runtime-class record (defined in CIFApprenticeShipSlot.cpp).
extern SGWndRuntimeClass g_CIFApprenticeShipSlotRuntimeClass;
