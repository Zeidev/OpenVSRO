#pragma once

#include <stddef.h>               // offsetof
#include <d3dx9math.h>            // D3DXVECTOR3
#include "BSLib/PoolStl.h"        // LVector, LWString
#include "CICUser.h"
#include "SMoveCommand.h"

class CCharacterData;

// CICScriptObj (RTTI .?AVCICScriptObj@@; original D:\vss-od\Silkroad\Client\client\icscriptobj.cpp): a
// character a client script (CGScript) spawns - a user-looking actor that walks a queue of move
// commands, can follow another script object and can ride one. The objects live in
// g_ICScriptObjManager (ICScriptObjManager.h) by id. Base CICUser @0 (ctor 0x9E4520 calls CICUser's
// 0x9DBF50, dtor 0x9E4AC0 ends in CICUser's 0x9DC120). sizeof 0x84C: the factory CreateObject
// (0x9E4A50) allocates 2124 bytes.
//
// Primary vftable 0xDE33E4 (55 slots, CICUser's layout), CAnimationCallback table 0xDE33D8. Overrides
// slots 0-2, 7 OnCreate (0x9E2300, a jump thunk to CICUser's), 9 Update (0x9E5130), 10 Render
// (0x9E2340), 19 Despawn (0x9E45D0) and the CAnimationCallback slot 0 (0x9E2320). Runtime-class record
// 0xEF1D8C, class id 0xEF1D98.
class CICScriptObj : public CICUser
{
public:
    // Values of m_byMoveState (from the active character states each frame; UpdateMoveCommands).
    enum
    {
        MOVESTATE_READY   = 1,    // standing: the next command runs after its delay
        MOVESTATE_SITTING = 2,    // state 6 (sit) active
        MOVESTATE_MOVING  = 3,    // state 9 (moving) active
        MOVESTATE_BUSY    = 4,    // state 2 or 11 active
        MOVESTATE_HELD    = 5,    // set from outside; not left for READY / MOVING by the frame update
    };

    // 0x9E45B0 (slot 0): the runtime-class record 0x00EF1D8C. No object access.
    virtual void* GetClassMetadataAddress();
    // 0x9E45C0 (slot 1): the class id dword 0x00EF1D98. No object access.
    virtual INT_PTR GetClassMetadataValue();
    // 0x9E4AC0; scalar deleting dtor 0x9E4D80 (slot 2, frees via MemCacheFree 0xB96130).
    virtual ~CICScriptObj();

    // 0x9E2300 (slot 7): CICUser::OnCreate (the table entry is a jump thunk to it).
    virtual void OnCreate(void* pCreateParam);
    // 0x9E5130 (slot 9): the move queue, CICUser's update, the model LOD, and the follow target.
    virtual void Update();
    // 0x9E2340 (slot 10): CICUser's render within 600 units of the camera, or always with
    // m_bAlwaysRender.
    virtual void Render();
    // 0x9E45D0 (slot 19, Release): a 1.5 s fade-out of a loaded model, else the entity manager's
    // deferred removal. The GID and the labels are not touched.
    virtual void Despawn(int bImmediate);
    // CAnimationCallback slot 0 (0x9E2320, `retn 0Ch`): 0 - a script character ignores the animation
    // events (no sounds, lights or state handlers).
    virtual int OnAnimationEvent(int nKind, INT_PTR nParam, int nExtra);

public:
    // 0x9E4520: CICUser base, an empty move queue; no GID, CICharactor::m_dwUnknown464 = 2.
    CICScriptObj();

    // 0x9E4A50: factory create entry: MemCacheAlloc(0x84C) + ctor; NULL when the allocation fails.
    static CICScriptObj* CreateObject();
    // 0x9E2240: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CICScriptObj* pObject);

    // 0x9E2590 (asserts icscriptobj.cpp:616): place the character of pData (a script-built record) at
    // wRegion / *pPos with heading fAngle and scale fScale; without bKeepFlags it also sets bit 2 of
    // CICharactor::m_dwUnknown464. 0 without pData.
    int InitializeScriptCharacter(CCharacterData* pData, WORD wRegion, const D3DXVECTOR3* pPos, float fAngle,
                                  float fScale, int bKeepFlags);
    // 0x9E4E30 (asserts icscriptobj.cpp:679): the same for the character data of the code name
    // strCodeName, named from the name table, idling (ANI_STAND1) at a random animation time. 0 when the
    // code name is unknown.
    int SetupScriptCharacter(const LWString& strCodeName, WORD wRegion, const D3DXVECTOR3* pPos, float fAngle,
                             float fScale);

    // 0x9E2330 (inline): the script object to follow (key in g_ICScriptObjManager; 0 = none).
    int SetFollowTarget(int nTarget) { m_nFollowTarget = nTarget; return nTarget; }
    // 0x9E4C80: ride the script object nTarget (it carries this one as its rider).
    void AttachToScriptObject(int nTarget);

    // 0x9E4C20: queue a walk to *pPos in wRegion, started dwDelayMs after the previous one ended.
    void QueueMoveCommand(BYTE byFlags, WORD wRegion, const D3DXVECTOR3* pPos, DWORD dwDelayMs);
    // 0x9E4640: return every queued command to the pool and empty the queue.
    void ClearMoveCommands();
    // 0x9E4B70: start the first queued command (a MOVE_REPEAT one goes back to the end of the queue).
    void ExecuteNextMoveCommand();
    // 0x9E3670: switch m_byMoveState; entering MOVESTATE_READY arms the delay of the next command.
    void SetMovementState(BYTE byState);
    // 0x9E4DA0: the move state of the active character states, then the delay countdown.
    void UpdateMoveCommands();

public:
    BYTE                            m_byMoveState;         // +0x82C MOVESTATE_*; 0 after construction
    BYTE                            m_abyPad82D[3];        // +0x82D
    LVector<SMoveCommand*>::Type    m_moveCommands;        // +0x830 queued walks (pool g_poolMoveCommand)
    DWORD                           m_dwNextCommandDelay;  // +0x840 ms until the next command; 0 = none armed
    int                             m_nFollowTarget;       // +0x844 script object to follow (SetFollowTarget)
    DWORD                           m_bAlwaysRender;       // +0x848 drawn at any distance (Render)

private:
    CICScriptObj(const CICScriptObj&);              // not defined
    CICScriptObj& operator=(const CICScriptObj&);   // not defined
};

C_ASSERT(sizeof(LVector<SMoveCommand*>::Type) == 0x10);
C_ASSERT(offsetof(CICScriptObj, m_byMoveState)        == 0x82C);
C_ASSERT(offsetof(CICScriptObj, m_moveCommands)       == 0x830);
C_ASSERT(offsetof(CICScriptObj, m_dwNextCommandDelay) == 0x840);
C_ASSERT(offsetof(CICScriptObj, m_nFollowTarget)      == 0x844);
C_ASSERT(offsetof(CICScriptObj, m_bAlwaysRender)      == 0x848);
C_ASSERT(sizeof(CICScriptObj) == 0x84C);

// 0x00EF1D8C: the CICScriptObj runtime-class record (defined in CICScriptObj.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CICScriptObjRuntimeClass;
