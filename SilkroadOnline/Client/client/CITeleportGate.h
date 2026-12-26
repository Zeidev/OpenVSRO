#pragma once

#include <stddef.h>               // offsetof
#include <d3dx9math.h>            // D3DXVECTOR3, D3DXMATRIX
#include "BSLib/PoolStl.h"        // LVector, LWString
#include "CCompoundObj.h"         // SCompoundBounds
#include "CIRuntimeStruct.h"
#include "STeleportGateEntry.h"
#include "STeleportGateTexts.h"

class CMsgStreamBuffer;

// CITeleportGate (RTTI .?AVCITeleportGate@@; original Silkroad\Client\client): a teleport gate
// structure (a teleport-building ref object). Its spawn data can limit it to one character or one
// party, and can name an item whose level range and class the tooltip shows. Base CIRuntimeStruct @0
// (ctor 0x9EA6B0 calls 0x56DE60, dtor 0x9EA610 ends in 0x56DEC0). sizeof 0x364: the factory
// CreateObject (0x9EA810) allocates 868 bytes.
//
// Primary vftable 0xDE46B4 (34 slots), CAnimationCallback table 0xDE46A4 (not overridden). Overrides
// slots 0-2, 25 ReadSpawnData (0x9E9EB0) and 33 IntersectRay (0x9E9B60). Runtime-class record
// 0xEF1DAC (its registration names CIRuntimeStruct's record 0xEE7C44 as the base), class id 0xEF1DB8.
class CITeleportGate : public CIRuntimeStruct
{
public:
    // 0x9EA690 (slot 0): the runtime-class record 0x00EF1DAC. No object access.
    virtual void* GetClassMetadataAddress();
    // 0x9EA6A0 (slot 1): the class id dword 0x00EF1DB8. No object access.
    virtual INT_PTR GetClassMetadataValue();
    // 0x9EA610; scalar deleting dtor 0x9EA7F0 (slot 2, frees via MemCacheFree 0xB96130).
    virtual ~CITeleportGate();

    // 0x9E9EB0 (slot 25): the structure block (CIRuntimeStruct); a gate of another party / character
    // stops there (no model). Then the tooltip lines of the required item, the pick box from the
    // building's BC radius / height, the model, the position and an identity world matrix.
    virtual void ReadSpawnData(CMsgStreamBuffer* pMsg);
    // 0x9E9B60 (slot 33): move the world matrix to the world position, then the distance along the
    // ray to the pick box (-1 = no hit).
    virtual float IntersectRay(const D3DXVECTOR3* pOrigin, const D3DXVECTOR3* pDir);

public:
    // 0x9EA6B0: CIRuntimeStruct base; an empty (inverted) pick box, an identity world matrix, empty
    // tooltip lines and entries.
    CITeleportGate();

    // 0x9EA810: factory create entry: MemCacheAlloc(0x364) + ctor; NULL when the allocation fails.
    static CITeleportGate* CreateObject();
    // 0x9E9AD0: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CITeleportGate* pObject);

    // 0x9EA880: the tooltip (CIFNPCTalk::AppendTalkOptionsFromPacket 0x6FAC20): the gate title, a
    // blank line, every non-empty line of m_texts, a blank line and the second gate text.
    void BuildTooltip(LVector<LWString>::Type* pLines);
    // 0x9E9AF0 (inlined by most callers; CIFNPCTalk calls it): the spawn data named a required item.
    bool HasRequiredItem() const { return m_dwRequiredItemId != 0; }

public:
    SCompoundBounds                        m_pickBounds;     // +0x280 model-space pick box (BC radius / height)
    DWORD                                  m_dwUnknown298;   // +0x298 not touched by the class
    float                                  m_fBCRadius;      // +0x29C the building's BCRadius
    float                                  m_fBCHeight;      // +0x2A0 the building's BCHeight
    D3DXMATRIX                             m_matWorld;       // +0x2A4 pick-box transform (translation = world position)
    STeleportGateTexts                     m_texts;          // +0x2E4 tooltip lines
    LVector<STeleportGateEntry>::Type      m_entries;        // +0x354

private:
    CITeleportGate(const CITeleportGate&);              // not defined
    CITeleportGate& operator=(const CITeleportGate&);   // not defined
};

C_ASSERT(sizeof(LVector<STeleportGateEntry>::Type) == 0x10);
C_ASSERT(offsetof(CITeleportGate, m_pickBounds)   == 0x280);
C_ASSERT(offsetof(CITeleportGate, m_dwUnknown298) == 0x298);
C_ASSERT(offsetof(CITeleportGate, m_fBCRadius)    == 0x29C);
C_ASSERT(offsetof(CITeleportGate, m_fBCHeight)    == 0x2A0);
C_ASSERT(offsetof(CITeleportGate, m_matWorld)     == 0x2A4);
C_ASSERT(offsetof(CITeleportGate, m_texts)        == 0x2E4);
C_ASSERT(offsetof(CITeleportGate, m_entries)      == 0x354);
C_ASSERT(sizeof(CITeleportGate) == 0x364);

// 0x00EF1DAC: the CITeleportGate runtime-class record (defined in CITeleportGate.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CITeleportGateRuntimeClass;
