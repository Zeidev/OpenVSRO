#pragma once

#include <stddef.h>               // offsetof
#include "BSLib/PoolStl.h"        // LString
#include "CIGIDObject.h"

class CMsgStreamBuffer;

// CIRuntimeStruct (RTTI .?AVCIRuntimeStruct@@): a server-spawned structure whose spawn data can tie it
// to an owner (a named character or a party master). Base CIGIDObject @0 (ctor 0x56DE60 calls
// CIGIDObject's 0x9C2340, dtor 0x56DEC0 ends in CIGIDObject's 0x9C2460). sizeof 0x280: the factory
// CreateObject (0x56DF10) allocates 640 bytes. Direct base of CITeleportGate and CIEventRuntimeObj.
//
// Primary vftable 0xD8AE4C (34 slots, CIGIDObject's layout); CAnimationCallback table 0xD8AE3C (not
// overridden). Overrides slots 0-2 and 25 ReadSpawnData. Runtime-class record 0xEE7C44 (its
// registration names CIGIDObject's record 0xEEF62C as the base), class id 0xEE7C50.
class CIRuntimeStruct : public CIGIDObject
{
public:
    // Values of m_byOwnerKind (with m_bHasOwner set).
    enum
    {
        OWNER_NAMED        = 6,   // m_strOwnerName is the owning character
        OWNER_PARTY_MASTER = 7,   // m_dwOwnerId is the owning party's id
    };

    // 0x56DEA0 (slot 0): the runtime-class record 0x00EE7C44. No object access.
    virtual void* GetClassMetadataAddress();
    // 0x56DEB0 (slot 1): the class id dword 0x00EE7C50. No object access.
    virtual INT_PTR GetClassMetadataValue();
    // 0x56DEC0; scalar deleting dtor 0x56DF80 (slot 2, frees via MemCacheFree 0xB96130).
    virtual ~CIRuntimeStruct();

    // 0x56DFA0 (slot 25): the spawn position (slot 23), then the structure block: two bytes, the
    // owner flag and kind, the owner (a name for OWNER_NAMED, else an id) and the required item id.
    virtual void ReadSpawnData(CMsgStreamBuffer* pMsg);

public:
    // 0x56DE60: CIGIDObject base and an empty owner name; the other own fields stay unset.
    CIRuntimeStruct();

    // 0x56DF10: factory create entry: MemCacheAlloc(0x280) + ctor; NULL when the allocation fails.
    static CIRuntimeStruct* CreateObject();
    // 0x56DE40: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIRuntimeStruct* pObject);

public:
    BYTE        m_bHasOwner;          // +0x254 the structure belongs to m_strOwnerName / m_dwOwnerId
    BYTE        m_byOwnerKind;        // +0x255 OWNER_*
    BYTE        m_abPad256[2];        // +0x256
    DWORD       m_dwOwnerId;          // +0x258 owner id (kinds other than OWNER_NAMED)
    DWORD       m_dwRequiredItemId;   // +0x25C ref item whose level range / class the gate tooltip shows (0 = none)
    BYTE        m_byUnknown260;       // +0x260 first byte of the block (no reader in the class)
    BYTE        m_byUnknown261;       // +0x261 second byte of the block (no reader in the class)
    BYTE        m_abPad262[2];        // +0x262
    LString     m_strOwnerName;       // +0x264 owner character name (OWNER_NAMED)

private:
    CIRuntimeStruct(const CIRuntimeStruct&);              // not defined
    CIRuntimeStruct& operator=(const CIRuntimeStruct&);   // not defined
};

C_ASSERT(offsetof(CIRuntimeStruct, m_bHasOwner)        == 0x254);
C_ASSERT(offsetof(CIRuntimeStruct, m_byOwnerKind)      == 0x255);
C_ASSERT(offsetof(CIRuntimeStruct, m_dwOwnerId)        == 0x258);
C_ASSERT(offsetof(CIRuntimeStruct, m_dwRequiredItemId) == 0x25C);
C_ASSERT(offsetof(CIRuntimeStruct, m_byUnknown260)     == 0x260);
C_ASSERT(offsetof(CIRuntimeStruct, m_byUnknown261)     == 0x261);
C_ASSERT(offsetof(CIRuntimeStruct, m_strOwnerName)     == 0x264);
C_ASSERT(sizeof(CIRuntimeStruct) == 0x280);

// 0x00EE7C44: the CIRuntimeStruct runtime-class record (defined in CIRuntimeStruct.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIRuntimeStructRuntimeClass;
