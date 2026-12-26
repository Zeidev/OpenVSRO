#pragma once

#include <stddef.h>   // offsetof
#include "BSLib/PoolStl.h"   // LList : the client's pooled (allocator_nonthread) std::list
#include "CObj.h"
#include "STimerEntry.h"
#include "STimerListNode.h"
#include "SMsgMap.h"
#include "EngineCommon/MemPoolManager.h"   // MemCacheAlloc / MemCacheFree (class operator new / delete)

// CObjChild (RTTI .?AVCObjChild@@, vftable 0xD949F8, 7 slots). Direct base CObj at +0 (nonvirtual);
// base chain CObjChild(+0) -> CObj(+0), no further base. sizeof 0x20: the factory CreateObject
// (0xB92D00) allocates 32 bytes, and CIEntity's first own member (its CClassLink) sits at +0x20.
//
// CObjChild is the per-object TIMER owner of the engine: m_timers is the object's timer table and
// m_timerNode links the object into the global list of timer owners (CObjChild::s_pTimerObjects),
// which CObjChild::UpdateAllObjectTimers walks once per frame. A due timer calls the virtual
// OnTimer (slot 5) with its id.
//
// The vftable overrides CObj's three slots and adds four. Declaration order is slot order:
//   slot 0 GetClassMetadataAddress (override)   slot 4 ReturnMinusOneForArgument
//   slot 1 GetClassMetadataValue   (override)   slot 5 OnTimer (default no-op, 0x46FD90)
//   slot 2 ~CObjChild / scalar dtor (override)  slot 6 ReturnZeroForArgument
//   slot 3 GetSharedDispatchMetadata
class CObjChild : public CObj
{
public:
    // 0x5D2910 (slot 0): return the fixed metadata address 0x0110F818. No object access.
    virtual void* GetClassMetadataAddress();
    // 0x5D2920 (slot 1): return the global metadata dword at 0x0110F824. No object access.
    virtual INT_PTR GetClassMetadataValue();
    // 0xB92B80 nondeleting dtor; 0x5D2930 scalar deleting thunk (slot 2). Empties the timer table and
    // unlinks the object from the timer-owner list when the table was non-empty; the thunk frees this
    // via MemCacheFree (0xB96130) when its flags bit 0 is set and returns the original this.
    virtual ~CObjChild();

    // The scalar deleting destructors of the whole CObjChild family free through MemCacheFree (the
    // factories allocate through MemCacheAlloc), so a plain delete / new pairs with the cache too.
    static void* operator new(size_t nSize)            { return MemCacheAlloc(nSize); }
    static void  operator delete(void* p)              { if ( p ) MemCacheFree(p); }
    static void* operator new(size_t, void* pPlace)    { return pPlace; }   // placement (factories, pools)
    static void  operator delete(void*, void*)         {}
    // 0xB924F0 (slot 3): return the fixed shared dispatch-metadata address 0x00E08E2C. No object access.
    virtual void* GetSharedDispatchMetadata();
    // 0x46FDA0 (slot 4): ignore the argument, return -1.
    virtual int ReturnMinusOneForArgument(void* arg);
    // 0x46FD90 (slot 5, body C2 04 00 = `ret 4`): timer callback, called by UpdateTimers with the id
    // of each due timer. The default ignores it. The original leaves EAX untouched; void return.
    virtual void OnTimer(DWORD dwTimerId);
    // 0x46FD80 (slot 6): ignore the argument, return 0.
    virtual int ReturnZeroForArgument(void* arg);

public:
    // 0xB92C90: construct the empty timer table and zero m_timerNode.pOwner. The node links
    // (pPrev/pNext/ppHead) stay uninitialized until the first AddTimer links the node (exact).
    CObjChild();
    // 0x5D2890: copy ctor. Shallow-copies the 16-byte timer node, then copy-constructs the timer
    // table from the source. See the shallow-link note in the .cpp.
    CObjChild(const CObjChild& src);

    // 0xB92D00: factory create entry of the runtime-class record: MemCacheAlloc(0x20) + ctor; NULL
    // when the allocation fails.
    static CObjChild* CreateObject();
    // 0xB92880: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CObjChild* pObject);

    // 0xB92970: the current process (when there is one) takes this object into its message handlers
    // (CProcess::RegisterHandler; CNetProcessSecond / CNetProcessThird pass 1).
    void RegisterWithCurrentProcess(int nArg);
    // 0xB92990: the current process (when there is one) drops this object from its handlers.
    void UnregisterFromCurrentProcess();
    // 0xB93320: add timer dwTimerId firing every dwIntervalMs (0 -> 1) ms, enabled. Returns the id,
    // or 0 for id 0 or an id already in the table. Links the object into the timer-owner list when
    // the table was empty.
    DWORD AddTimer(DWORD dwTimerId, DWORD dwIntervalMs);
    // 0xB93170: kill the first timer with this id (flags and id zeroed; purged by the next
    // UpdateTimers). 1 when found, else 0.
    int KillTimer(DWORD dwTimerId);
    // 0xB931C0: kill every timer whose flags are not already 0.
    void ClearAllTimers();
    // 0xB93200: 1 when a timer with this id is in the table (alive or not), else 0.
    int HasTimer(DWORD dwTimerId);
    // 0xB93240: set TIMER_ENABLED on the first timer with this id. 0 for id 0 or no match, else 1.
    int EnableTimer(DWORD dwTimerId);
    // 0xB93290: clear TIMER_ENABLED on the first timer with this id. 0 for id 0 or no match, else 1.
    int DisableTimer(DWORD dwTimerId);
    // 0xB933D0: fire every alive+enabled timer whose interval has elapsed (OnTimer), purge the
    // killed ones, and unlink from the timer-owner list once the table is empty.
    void UpdateTimers();
    // 0xB934D0: run UpdateTimers on every object in the timer-owner list.
    static void UpdateAllObjectTimers();

    // 0xB92790: the message-map dispatcher of every CObjChild-family message map (CGWnd::BubbleMessage
    // calls it). Fails when *pDepth (optional) is already <= 0, else decrements it. dwMessage holds the
    // command (low word) and its notify code (high word; 1 when it is 0 or dwMessage is -1, which also
    // keeps the whole -1 as the command); slot 4 may translate nId. Walks the map of slot 3 and its
    // base maps for the first entry of the command and code whose id range holds nId and calls its
    // handler (InvokeMessageHandler). 0 when no entry matches, else the handler's result.
    int DispatchMessageToHandlers(UINT nId, DWORD dwMessage, const MSG* pMsg, int* pDepth);

public:
    STimerListNode             m_timerNode;   // +0x04  link in the timer-owner list (s_pTimerObjects)
    // +0x14  the timer table. std::list over std::allocator_nonthread: under _SECURE_SCL=1 its
    // control block is 12 bytes (proxy + head + size), filling +0x14..+0x1F.
    LList<STimerEntry>::Type   m_timers;

    static STimerListNode* s_pTimerObjects;   // 0x0110F7C0  head of the timer-owner list
    static STimerEntry*    s_pCurrentTimer;   // 0x0110F808  timer whose OnTimer is running (else NULL)

    // The copy assignment is the implicit one (0x579CE0, reached from CSOItem's 0x579DA0): it copies
    // the timer-owner link m_timerNode verbatim and assigns the timer list.
};

C_ASSERT(sizeof(CObjChild) == 0x20);

// 0xB92500 (cdecl): the first entry of pEntries for (nCode, nCommand) whose id range holds nId; NULL
// when the table (ended by nSig 0) has none.
const SMsgMapEntry* FindMessageMapEntry(const SMsgMapEntry* pEntries, UINT nCode, UINT nCommand, UINT nId);
// 0xB92540 (cdecl): call pEntry's handler on pTarget (adjusted by nThisAdjust) with the arguments of
// its signature, taken from nId and pMsg. 1 when the entry has no handler; for the void signatures 1
// (44 / 45: 1 unless the handler set the field at MSG +0x14, which is cleared); else the handler's
// result; 0 for an unknown signature. The original also receives the command (not used).
int InvokeMessageHandler(CObjChild* pTarget, UINT nId, const SMsgMapEntry* pEntry, const MSG* pMsg);

// 0x0110F818: the CObjChild runtime-class record (defined in CObjChild.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CObjChildRuntimeClass;

// 0x00E08E2C: the root message map, the base map of every CObjChild-family map (CObjChild.cpp).
extern SMsgMap g_CObjChildMessageMap;
C_ASSERT(offsetof(CObjChild, m_timerNode) == 0x04);
C_ASSERT(offsetof(CObjChild, m_timers)    == 0x14);
