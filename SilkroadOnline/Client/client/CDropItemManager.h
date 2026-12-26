#pragma once

#include <windows.h>
#include <stddef.h>
#include "BSLib/PoolStl.h"          // LMap<K,V>::Type : the client's pooled std::map
#include "EngineCommon/MemPool.h"   // CMemPool<tag,T,count,flag>

// CDropItemManager (RTTI .?AVCDropItemManager@@, vftable 0xDDF074 - 1 slot). True leaf, no base.
// Tracks the dropped items visible to the local client: their world position, ownership/pickup flags
// and lifetime, plus the pet auto-pickup state machine. One global instance g_DropItemManager
// (0xEEDD14). sizeof 0x10 = vptr + one pooled std::map.

// stDropItemData (0x1C) - the pooled per-drop record (pool tag "S10001"). POD: the pool allocates it
// raw and AddItem fills the fields explicitly (dwPickupLockMs is deliberately left stale until a lock
// timer arms it - see quirk in the .cpp).
struct stDropItemData
{
    DWORD dwLifeTimeMs;    // +0x00  remaining lifetime (server timer + 60000 ms grace); counted down
    DWORD dwFlags;         // +0x04  0x1 owned-by-me/party, 0x2 pet-pickup requested, 0x4 pickup lock
                           //        timer active, 0x8 item is gold, 0x10 item is typeID(3,1)
    WORD  wRegionID;       // +0x08  world region
    WORD  wPad0A;          // +0x0A  padding (not written)
    float fPosX;           // +0x0C
    float fPosY;           // +0x10
    float fPosZ;           // +0x14
    DWORD dwPickupLockMs;  // +0x18  pickup-lock countdown (only meaningful while flag 0x4 is set)
};

C_ASSERT(sizeof(stDropItemData) == 0x1C);
C_ASSERT(offsetof(stDropItemData, dwFlags) == 0x04);
C_ASSERT(offsetof(stDropItemData, wRegionID) == 0x08);
C_ASSERT(offsetof(stDropItemData, fPosX) == 0x0C);
C_ASSERT(offsetof(stDropItemData, dwPickupLockMs) == 0x18);

// The spawn-position argument passed by the item-spawn callers (NetProcessInObject,
// CIItem::ReadSpawnData): the region id sits at +0x08 and the world xyz at +0x0C.
struct SDropSpawnPos
{
    DWORD_PTR reserved00;   // +0x00  (not read here)
    DWORD_PTR reserved04;   // +0x04  (not read here)
    WORD  wRegionID;    // +0x08
    WORD  reserved0A;   // +0x0A
    float fPosX;        // +0x0C
    float fPosY;        // +0x10
    float fPosZ;        // +0x14
};

class CDropItemManager
{
public:
    typedef LMap<DWORD, stDropItemData*>::Type DropItemMap;   // key = item GID, value = pooled record

    // 0x8B0010: install the vftable and default-construct the map.
    CDropItemManager();
    // 0x8AFF80 (scalar deleting dtor 0x8B0050, slot 0): ClearAll() then destroy the map.
    virtual ~CDropItemManager();

    // 0x8AF2E0: pool-delete every record and clear the map.
    void ClearAll();
    // 0x8AF420: register (or refresh) a dropped item. Skips non-positive timers and the one skipped
    // type category; resolves ownership against the active party or the local player's UID.
    void AddItem(DWORD dwGID, int nTimerMs, const SDropSpawnPos* pPos, WORD wTypeId, DWORD dwOwnerId);
    // 0x8AF620: clear the given flag bits on dwGID's record (no-op if absent).
    void ClearItemFlags(DWORD dwGID, DWORD dwMask);
    // 0x8AF680: age the pickup-lock and lifetime timers; expire items whose lifetime elapsed.
    void UpdateItemTimers(int nDtMs);
    // 0x8AF7F0: pick the nearest eligible pickup item for the given mask/position; writes its GID.
    bool FindNearestPickupItem(BYTE byPickupMask, WORD wRegion, const float* pPos, DWORD* pdwOutGid);
    // 0x8AF960: apply a server pickup result for a COS to the drop it was picking up.
    void HandlePickupResult(DWORD dwCosId, WORD wResult, DWORD dwGID);
    // 0x8AFB50: drive the pet auto-pickup state machine; may send the pickup-request packet (0x70C5).
    bool UpdatePetPickup(int nDtMs);
    // 0x8AFEC0: per-frame update = UpdateItemTimers then UpdatePetPickup.
    bool Update(int nDtMs);

public:
    DropItemMap m_mapDropItems;   // +0x04  (0x0C) item GID -> stDropItemData*
};

C_ASSERT(sizeof(CDropItemManager) == 0x10);
C_ASSERT(offsetof(CDropItemManager, m_mapDropItems) == 0x04);

// The pooled record store (pool tag 0x5331303030310000 = "S10001", 100 per block). 0xEEDCC0.
extern CMemPool<0x5331303030310000ui64, stDropItemData, 100, 1> g_poolDropItemData;
// The sole manager instance. 0xEEDD14.
extern CDropItemManager g_DropItemManager;
