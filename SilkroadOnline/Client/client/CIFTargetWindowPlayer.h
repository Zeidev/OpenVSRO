#pragma once

#include <stddef.h>           // offsetof
#include "CIFWnd.h"

struct SGWndRuntimeClass;

// CIFTargetWindowPlayer (RTTI .?AVCIFTargetWindowPlayer@@): the target window page of another player
// (layout resinfo\iftw_player.txt): the name (control 1) and the kindred icon (control 10). Filled by
// CIFTargetWindow::SetTarget. sizeof 0x370 (the factory CreateObject 0x69B040 allocates 880 bytes).
// Runtime-class record 0xEEA5DC (registered at 0xD6C0F0, deleter 0x69AFB0), base CIFWnd.
//
// Primary vtable 0xDA569C (CIFWnd's layout); overrides: 0 0x69AFF0 GetClassMetadataAddress,
// 1 0x69B030 GetClassMetadataValue, 2 0x69B0B0 ~CIFTargetWindowPlayer, 10 0x69B180 OnCreate.
class CIFTargetWindowPlayer : public CIFWnd
{
public:
    enum
    {
        CONTROL_NAME    = 1,
        CONTROL_KINDRED = 10,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x69AFF0): the CIFTargetWindowPlayer runtime-class record (0xEEA5DC).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x69B030): the record's +0x0C dword (0xEEA5E8, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x69B000 (scalar deleting 0x69B0B0 frees through MemCacheFree).
    virtual ~CIFTargetWindowPlayer();
    // slot 10 (0x69B180): the layout. AL=1 (CIFWnd's is not called).
    virtual char OnCreate(int nParam);

public:
    // 0x69AFD0
    CIFTargetWindowPlayer();

    // 0x69B040: factory create entry of the runtime-class record: MemCacheAlloc(0x370) + ctor; NULL
    // when the allocation fails.
    static CIFTargetWindowPlayer* CreateObject();
    // 0x69AFB0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFTargetWindowPlayer* pObject);

    // 0x69B0D0 (CIFTargetWindow::SetTarget): show the player dwTargetId (when it exists).
    void SetTarget(DWORD dwTargetId);

public:
    DWORD               m_dwTargetId;           // +0x36C the target's GID (SetTarget; not set by the ctor)

private:
    CIFTargetWindowPlayer(const CIFTargetWindowPlayer&);            // not defined
    CIFTargetWindowPlayer& operator=(const CIFTargetWindowPlayer&); // not defined
};

C_ASSERT(sizeof(CIFTargetWindowPlayer) == 0x370);
C_ASSERT(offsetof(CIFTargetWindowPlayer, m_dwTargetId) == 0x36C);

// 0x00EEA5DC: the CIFTargetWindowPlayer runtime-class record (defined in CIFTargetWindowPlayer.cpp).
extern SGWndRuntimeClass g_CIFTargetWindowPlayerRuntimeClass;
