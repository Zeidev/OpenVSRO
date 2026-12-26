#pragma once

#include <stddef.h>               // offsetof
#include <d3dx9math.h>            // D3DXVECTOR3
#include "BSLib/PoolStl.h"        // LString
#include "EngineCommon/EngineMath.h"   // Matrix44
#include "CCompoundObj.h"         // SCompoundBounds
#include "CIGIDObject.h"

struct SEventZoneRecord;

// CImitationObj (RTTI .?AVCImitationObj@@): a static copy of a model placed in the world (the preview
// figure of the interface, created by the window code 0x674B90). Base CIGIDObject @0. It keeps its own
// bounding box and placement matrix for picking (IntersectRay) and, while it is selected, pulses the
// opacity of the model between two values by a timer. sizeof 0x2C4 (the factory CreateObject 0x9C3FB0
// allocates 708 bytes). Runtime-class record 0xEEF64C, class id 0xEEF658.
//
// Primary vftable 0xDE1E24 (36 slots = CIGIDObject's 34 + 2 new); overrides:
//   0 0x9C3B60 GetClassMetadataAddress  1 0x9C3D30 GetClassMetadataValue  2 0x9C3D40 ~CImitationObj
//   5 0x9C3B70 OnTimer  9 0x9C3D60 Update  15 0x9C3BC0 OnTransformChanged  27 0x9C3D90 ApplySpawnPosition
//   33 0x9C3C30 IntersectRay
//   new: 34 0x9C3CC0 StopSelectionPulse  35 0x9C3D00 StartSelectionPulse
// Secondary (CAnimationCallback) vftable: only the destructor thunk.
class CImitationObj : public CIGIDObject
{
public:
    // Timer id of the pulse (OnTimer / SetPulseTimer).
    enum { TIMER_PULSE = 20 };
    // Kind of OnTransformChanged this class answers: the selection of the object changed (the callers
    // pass m_dwDisplayFlags as the parameter: non-zero starts the pulse, zero stops it).
    enum { MESSAGE_SELECTION = 1 };
    // Bits of m_dwPulseFlags.
    enum { PULSE_ACTIVE = 1 };

    // slot 0 (0x9C3B60): the CImitationObj runtime-class record (0xEEF64C).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x9C3D30): the class id dword 0xEEF658.
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x9C3B40 (ends in ~CIGIDObject 0x9C2460; scalar deleting 0x9C3D40 frees
    // through MemCacheFree).
    virtual ~CImitationObj();
    // slot 5 (0x9C3B70): TIMER_PULSE: step the pulse value, wrap it to the lower bound at the upper
    // one, and apply it as the opacity of the model.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 9 (0x9C3D60): CIObject::Update, then, when the selection state differs from the pulse
    // flag, MESSAGE_SELECTION with the display flags.
    virtual void Update();
    // slot 15 (0x9C3BC0): MESSAGE_SELECTION: non-zero parameter starts the pulse, zero stops it.
    virtual void OnTransformChanged(int nKind, INT_PTR nParam);
    // slot 27 (0x9C3D90): stop the pulse, recompute the world position and model height, set the
    // placement matrix (the yaw and the world position) and take over the model's bounding box.
    virtual void ApplySpawnPosition();
    // slot 33 (0x9C3C30): the distance along the pick ray to the own bounding box in the placement
    // matrix (-1 = not hit).
    virtual float IntersectRay(const D3DXVECTOR3* pOrigin, const D3DXVECTOR3* pDir);

    // --- new virtual slots 34-35 ---
    // slot 34 (0x9C3CC0): clear PULSE_ACTIVE, reset the pulse values to 120 (0x78), stop the timer and
    // apply the value as the model's opacity.
    virtual void StopSelectionPulse();
    // slot 35 (0x9C3D00): set PULSE_ACTIVE, start the timer (m_dwPulseInterval) and set the pulse range
    // 140 .. 200 starting at 140.
    virtual void StartSelectionPulse();

public:
    // 0x9C3E50: CIGIDObject base, both vptrs, empty bounds, identity matrix, the pulse reset to 255, and
    // a fresh plain model.
    CImitationObj();

    // 0x9C3FB0: factory create entry of the runtime-class record: MemCacheAlloc(0x2C4) + ctor; NULL
    // when the allocation fails.
    static CImitationObj* CreateObject();
    // 0x9C3B20: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CImitationObj* pObject);

    // 0x9C3BF0: load the model pPath, set the yaw and the region position, then ApplySpawnPosition.
    void InitializeModelAndPosition(LString* pPath, float fYaw, WORD wRegionId, const D3DXVECTOR3* pLocalPos);
    // 0x9C3C80: with a non-zero display flag (selected), start the timer dwTimerId; for TIMER_PULSE
    // remember the step and the interval of the pulse.
    void SetPulseTimer(DWORD dwTimerId, DWORD dwIntervalMs, BYTE byStep);
    // 0x9C3C60: the display flags differ from the pulse flag (the pulse state is out of date).
    BOOL NeedsSelectionUpdate() const;

public:
    SCompoundBounds m_bounds;           // +0x254 own bounding box (+/-1e38 until ApplySpawnPosition)
    Matrix44        m_matTransform;     // +0x26C placement matrix: yaw rotation and world position
    DWORD           m_dwPulseFlags;     // +0x2AC PULSE_* bits
    DWORD           m_dwUnknown2B0;     // +0x2B0 not touched
    DWORD           m_dwPulseInterval;  // +0x2B4 timer interval of the pulse (SetPulseTimer)
    BYTE            m_byPulseValue;     // +0x2B8 current opacity of the pulse (255 after construction)
    BYTE            m_byPulseMax;       // +0x2B9 the value at which the pulse wraps
    BYTE            m_byPulseMin;       // +0x2BA the value it wraps to
    BYTE            m_byPulseStep;      // +0x2BB added to the value on each tick (SetPulseTimer)
    SEventZoneRecord* m_pEventZone;     // +0x2BC the fortress zone it previews (CIFSlotWithHelp::UseItem)
    int             m_nItemSlot;        // +0x2C0 the inventory slot of the manual that placed it (ctor 0)

private:
    CImitationObj(const CImitationObj&);            // not defined
    CImitationObj& operator=(const CImitationObj&); // not defined
};

C_ASSERT(sizeof(CImitationObj) == 0x2C4);
C_ASSERT(offsetof(CImitationObj, m_bounds)          == 0x254);
C_ASSERT(offsetof(CImitationObj, m_matTransform)    == 0x26C);
C_ASSERT(offsetof(CImitationObj, m_dwPulseFlags)    == 0x2AC);
C_ASSERT(offsetof(CImitationObj, m_dwUnknown2B0)    == 0x2B0);
C_ASSERT(offsetof(CImitationObj, m_dwPulseInterval) == 0x2B4);
C_ASSERT(offsetof(CImitationObj, m_byPulseValue)    == 0x2B8);
C_ASSERT(offsetof(CImitationObj, m_byPulseMax)      == 0x2B9);
C_ASSERT(offsetof(CImitationObj, m_byPulseMin)      == 0x2BA);
C_ASSERT(offsetof(CImitationObj, m_byPulseStep)     == 0x2BB);
C_ASSERT(offsetof(CImitationObj, m_pEventZone)      == 0x2BC);
C_ASSERT(offsetof(CImitationObj, m_nItemSlot)       == 0x2C0);

// 0x00EEF64C: the CImitationObj runtime-class record (defined in CImitationObj.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CImitationObjRuntimeClass;
