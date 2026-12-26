#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString
#include "CIFWnd.h"
#include "CCObjCharacter.h"
#include "CIFBuffViewer.h"    // CIFBuffViewer::EffectVector

struct SGWndRuntimeClass;
class CBufRender;
class CIFStatic;
class CIFGauge;
class CIFSelectableArea;

// CIFQuickPartySlot (RTTI .?AVCIFQuickPartySlot@@, IFQuickPartySlot.cpp): one member of the quick
// party bar (resinfo\ifquickpartyslot.txt): a live 3D face of the member (its own CCObjCharacter
// rendered into a 64 x 64 CBufRender texture), the HP / MP gauges with their low-value warnings, the
// name, the party-leader mark, the distance overlay, the two mastery icons and the member's buffs.
// sizeof 0x584 (the factory CreateObject 0x6D8290 allocates 1412 bytes). Runtime-class record
// 0xEEAE10 (deleter 0x6D7D80, factory 0x6D8290), base CIFWnd.
//
// Primary vtable 0xDA93BC (CIFWnd's 49 slots); overrides:
//   0 0x6D8260 GetClassMetadataAddress   1 0x6D8280 GetClassMetadataValue   2 0x6D8870 ~CIFQuickPartySlot
//   3 0x6D7DA0 GetSharedDispatchMetadata 5 0x6D8B20 OnTimer               10 0x6D8890 OnCreate
//  12 0x6D90E0 UpdateChildrenAndOrder   28 0x6D8420 DefaultReject         30 0x6D8500 StubReturnZero30
// Secondary (CTextBoard, 0xDA9374): only slot 0 0x6D8270 (dtor thunk).
// Message map 0xDA9314 (entries 0xEB93E0): message 0x809 -> OnMessage809 (0x6D7F60, shared "return 1"
// stub), 0x801 (device lost) -> OnDeviceLost (0x6D7E60), 0x802 (device reset) -> OnDeviceReset
// (0x6D7ED0).
class CIFQuickPartySlot : public CIFWnd
{
public:
    enum
    {
        CONTROL_FACE          = 1,
        CONTROL_HP            = 2,
        CONTROL_MP            = 3,
        CONTROL_NAME          = 4,
        CONTROL_DISTANCE      = 5,      // the "far away" overlay over the face
        CONTROL_KINDRED       = 6,
        CONTROL_LEADER        = 7,
        CONTROL_BUFFS         = 10,     // CIFBuffViewer
        CONTROL_HP_WARNING    = 20,
        CONTROL_MP_WARNING    = 21,
        CONTROL_SELECTED      = 100,    // the selection frame
        CONTROL_MASTERY1      = 101,    // created by OnCreate
        CONTROL_MASTERY2      = 102,
        // The distance overlay levels (SetDistanceLevel): 0 none, 1..5 the 60 / 70 / 80 / 90 / 100 %
        // pictures; at 5 the HP / MP warnings stay hidden.
        DISTANCE_LEVEL_MAX    = 5,
        TIMER_BUFFS           = 1,      // OnTimer: the buff icons follow the member every second
        FACE_TEXTURE_SIZE     = 64,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x6D8260): the CIFQuickPartySlot runtime-class record (0xEEAE10).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6D8280): the record's +0x0C dword (0xEEAE1C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6D8300 (scalar deleting 0x6D8870 frees through MemCacheFree): the
    // face render buffer is deleted and the face frame picture released.
    virtual ~CIFQuickPartySlot();
    // slot 3 (0x6D7DA0): the message map 0xDA9314.
    virtual void* GetSharedDispatchMetadata();
    // slot 5 (0x6D8B20): timer 1 refreshes the buff icons from the member's character (when it is in
    // sight), else they are cleared.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x6D8890): the layout, the face render buffer, the controls, the two mastery icons. AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x6D90E0): a dirty face is redrawn; the HP / MP warnings blink in step with the player
    // mini info while the value is below 30 % (not when dead or far away). The base update is not called.
    virtual void UpdateChildrenAndOrder();
    // slot 28 (0x6D8420): plays the window-close sound and passes the drop on to the parent
    // (DefaultReject(pSource, this, nDepth + 1)).
    virtual char DefaultReject(CGWnd* pSource, INT_PTR arg2, int nDepth);
    // slot 30 (0x6D8500): a click selects the member's character as the target (when it is in sight)
    // and plays the window-open sound. 1.
    virtual int StubReturnZero30(int arg1, int arg2, int arg3);

public:
    // 0x6D8160
    CIFQuickPartySlot();

    // 0x6D8290: factory create entry of the runtime-class record: MemCacheAlloc(0x584) + ctor; NULL
    // when the allocation fails.
    static CIFQuickPartySlot* CreateObject();
    // 0x6D7D80: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFQuickPartySlot* pObject);

    // --- message-map handlers ---
    // 0x6D7F60 (message 0x809): handled, nothing to do.
    int  OnMessage809(int wParam, int lParam);
    // 0x6D7E60 (message 0x801): the face render buffer and the face model drop their device objects.
    int  OnDeviceLost(int wParam, int lParam);
    // 0x6D7ED0 (message 0x802): the face render buffer is created again and the face redrawn.
    int  OnDeviceReset(int wParam, int lParam);

    // 0x6D9250: the slot shows the party member in window slot nPartySlotIndex: kindred icon, name,
    // gauges, face model, mastery icons; bShowBuffs starts the per-second buff refresh, else the
    // buffs are cleared.
    void SetMember(int nPartySlotIndex, BYTE bShowBuffs);
    // 0x6D8630: the slot is emptied (name, gauges, member, mastery icons).
    void Clear();
    // 0x6D7DB0: the dead flag, the gauges and the leader mark follow the member record.
    void RefreshVitals();
    // 0x6D86E0: the distance overlay (0 .. 5, see DISTANCE_LEVEL_MAX).
    void SetDistanceLevel(BYTE byLevel);
    // 0x6D7F70: the selection frame shown / hidden.
    void SetSelected(BYTE bSelected);
    // 0x6D7E40
    void SetSlotNumber(int nSlotNumber)         { m_nSlotNumber = nSlotNumber; }
    // 0x6D7F50: the member shown (0: none).
    DWORD GetPlayerId() const                   { return m_dwPlayerId; }
    // 0x6D7F40: the member's name.
    LWString* GetName()                         { return &m_strName; }
    // 0x6D7F30: the face render buffer (its texture is the member's face picture).
    CBufRender* GetBufRender() const            { return m_pBufRender; }
    // 0x6D7F20: the face is redrawn on the next update.
    void SetFaceDirty()                         { m_bFaceDirty = 1; }

private:
    // 0x6D80D0: the face model takes the character model dwRefObjId, idling at the origin.
    void LoadFaceModel(DWORD dwRefObjId);
    // 0x6D8BF0: the face model is rendered into the face buffer, the camera on its head; a model
    // whose buffers are not ready keeps the face dirty.
    void RenderFace();
    // 0x6D9010: the buff icons show the effects *pEffects and the abnormal-state bits dwStateMask.
    void ShowBuffs(const CIFBuffViewer::EffectVector* pEffects, DWORD dwStateMask);

public:
    LWString            m_strName;          // +0x36C the member's name
    // +0x388 control 1. Its +0x380 picture slot is set directly (CIFSelectableArea::m_pSelectedTexture).
    CIFSelectableArea*  m_pFace;
    CIFWnd*             m_pDistanceMark;    // +0x38C control 5
    CIFGauge*           m_pHPGauge;         // +0x390 control 2
    CIFGauge*           m_pMPGauge;         // +0x394 control 3
    CIFStatic*          m_pName;            // +0x398 control 4
    CIFWnd*             m_pLeaderMark;      // +0x39C control 7
    CIFBuffViewer*      m_pBuffViewer;      // +0x3A0 control 10
    BOOL                m_bHPWarning;       // +0x3A4 the HP warning blinks
    BOOL                m_bMPWarning;       // +0x3A8 the MP warning blinks
    BYTE                m_bDead;            // +0x3AC the member record's dead flag
    BYTE                m_byDistanceLevel;  // +0x3AD SetDistanceLevel
    BYTE                m_pad3AE[2];        // +0x3AE
    int                 m_nPartySlotIndex;  // +0x3B0 the member's window slot (-1)
    CIFWnd*             m_pHPWarning;       // +0x3B4 control 20
    CIFWnd*             m_pMPWarning;       // +0x3B8 control 21
    CIFWnd*             m_pSelectedFrame;   // +0x3BC control 100
    CIFStatic*          m_pMastery1;        // +0x3C0 control 101
    CIFStatic*          m_pMastery2;        // +0x3C4 control 102
    DWORD               m_bSelected;        // +0x3C8 SetSelected
    int                 m_nSlotNumber;      // +0x3CC SetSlotNumber (-1)
    DWORD               m_dwModelId;        // +0x3D0 the face model's character model
    DWORD               m_dwPlayerId;       // +0x3D4 the member shown (0: none)
    CBufRender*         m_pBufRender;       // +0x3D8 the face texture (owned)
    BYTE                m_bFaceDirty;       // +0x3DC RenderFace on the next update
    BYTE                m_pad3DD[3];        // +0x3DD
    CCObjCharacter      m_faceModel;        // +0x3E0 the member's model for the face (no owner)

private:
    CIFQuickPartySlot(const CIFQuickPartySlot&);            // not defined
    CIFQuickPartySlot& operator=(const CIFQuickPartySlot&); // not defined
};

C_ASSERT(sizeof(CIFQuickPartySlot) == 0x584);
C_ASSERT(offsetof(CIFQuickPartySlot, m_strName)         == 0x36C);
C_ASSERT(offsetof(CIFQuickPartySlot, m_pFace)           == 0x388);
C_ASSERT(offsetof(CIFQuickPartySlot, m_pBuffViewer)     == 0x3A0);
C_ASSERT(offsetof(CIFQuickPartySlot, m_bDead)           == 0x3AC);
C_ASSERT(offsetof(CIFQuickPartySlot, m_byDistanceLevel) == 0x3AD);
C_ASSERT(offsetof(CIFQuickPartySlot, m_nPartySlotIndex) == 0x3B0);
C_ASSERT(offsetof(CIFQuickPartySlot, m_pMastery2)       == 0x3C4);
C_ASSERT(offsetof(CIFQuickPartySlot, m_nSlotNumber)     == 0x3CC);
C_ASSERT(offsetof(CIFQuickPartySlot, m_dwPlayerId)      == 0x3D4);
C_ASSERT(offsetof(CIFQuickPartySlot, m_pBufRender)      == 0x3D8);
C_ASSERT(offsetof(CIFQuickPartySlot, m_bFaceDirty)      == 0x3DC);
C_ASSERT(offsetof(CIFQuickPartySlot, m_faceModel)       == 0x3E0);

// 0x00EEAE10: the CIFQuickPartySlot runtime-class record (defined in CIFQuickPartySlot.cpp).
extern SGWndRuntimeClass g_CIFQuickPartySlotRuntimeClass;
