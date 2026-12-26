#pragma once

#include <stddef.h>               // offsetof
#include "BSLib/PoolStl.h"        // LSet, LMap
#include "CGWnd.h"

class CCharacterData;

// CEScript (RTTI .?AVCEScript@@): the window object of the effect script commands: it creates script
// objects (a character model with an effect, optionally removed again by a timer) and keeps their
// bookkeeping. Base CGWnd @0. sizeof 0xB8 (the factory CreateObject 0x4F6DF0 allocates 184 bytes).
// Runtime-class record 0xEE74A0 (registered under CGWnd's record), class id 0xEE74AC.
//
// Primary vftable 0xD823A4; overrides slots 0 GetClassMetadataAddress, 1 GetClassMetadataValue, 2
// ~CEScript, 3 GetSharedDispatchMetadata (message map 0xD82394) and 5 OnTimer. The effect creation
// (CreateEffect 0x4F6420) and removal (RemoveEffect 0x4F66B0) members are dead in the client and are
// not ported; they are what fills the containers below.
class CEScript : public CGWnd
{
public:
    // slot 0 (0x4F6C90): the CEScript runtime-class record (0xEE74A0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x4F6CB0): the record's +0x0C dword (0xEE74AC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x4F6B50 (scalar deleting 0x4F6DD0 frees through MemCacheFree): ClearObjects,
    // then the four containers and ~CGWnd.
    virtual ~CEScript();
    // slot 3 (0x4F51D0): the CEScript message map (0xD82394).
    virtual void* GetSharedDispatchMetadata();
    // slot 5 (0x4F6840, index RemoveTimedEffect): the timer dwTimerId of a timed effect fired: remove
    // the script object, its character data and both timer links, and stop the timer.
    virtual void OnTimer(DWORD dwTimerId);

public:
    // 0x4F6CC0: CGWnd base, empty containers, the next timer id 1.
    CEScript();

    // 0x4F6DF0: factory create entry: MemCacheAlloc(0xB8) + ctor; NULL when the allocation fails.
    static CEScript* CreateObject();
    // 0x4F51B0: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CEScript* pObject);

    // 0x4F6250: remove every script object, delete every character data, stop every effect timer and
    // empty the four containers.
    void ClearObjects();

public:
    DWORD                           m_dwNextTimerId;        // +0x84 the id of the next timed effect (1 at start)
    LSet<DWORD>::Type               m_setScriptObjects;     // +0x88 the keys of the script objects created
    LMap<DWORD, CCharacterData*>::Type m_mapCharacterData;  // +0x94 object key -> its character data (owned)
    LMap<DWORD, DWORD>::Type        m_mapTimerToObject;     // +0xA0 effect timer id -> object key
    LMap<DWORD, DWORD>::Type        m_mapObjectToTimer;     // +0xAC object key -> effect timer id

private:
    CEScript(const CEScript&);              // not defined
    CEScript& operator=(const CEScript&);   // not defined
};

C_ASSERT(sizeof(CEScript) == 0xB8);
C_ASSERT(offsetof(CEScript, m_dwNextTimerId)    == 0x84);
C_ASSERT(offsetof(CEScript, m_setScriptObjects) == 0x88);
C_ASSERT(offsetof(CEScript, m_mapCharacterData) == 0x94);
C_ASSERT(offsetof(CEScript, m_mapTimerToObject) == 0xA0);
C_ASSERT(offsetof(CEScript, m_mapObjectToTimer) == 0xAC);

// 0x00EE74A0: the CEScript runtime-class record (defined in CEScript.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CEScriptRuntimeClass;
