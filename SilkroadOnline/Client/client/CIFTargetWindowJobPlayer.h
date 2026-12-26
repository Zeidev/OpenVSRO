#pragma once

#include <stddef.h>           // offsetof
#include "CIFWnd.h"

struct SGWndRuntimeClass;

// CIFTargetWindowJobPlayer (RTTI .?AVCIFTargetWindowJobPlayer@@): the target window page of a player in
// a job suit (layout resinfo\iftw_jobplayer_trijob2.txt): the kindred icon (control 20), "*name"
// (control 1), the job picture (control 10), the job name (control 11) and the job grade (control 12).
// Filled by CIFTargetWindow::SetTarget. sizeof 0x370 (the factory CreateObject 0x69ABB0 allocates 880
// bytes). Runtime-class record 0xEEA5BC (registered at 0xD6C0C0, deleter 0x69AB20), base CIFWnd.
//
// Primary vtable 0xDA54C4 (CIFWnd's layout); overrides: 0 0x69AB60 GetClassMetadataAddress,
// 1 0x69ABA0 GetClassMetadataValue, 2 0x69AC20 ~CIFTargetWindowJobPlayer, 10 0x69AC40 OnCreate.
class CIFTargetWindowJobPlayer : public CIFWnd
{
public:
    enum
    {
        CONTROL_NAME      = 1,
        CONTROL_JOB_ICON  = 10,
        CONTROL_JOB_NAME  = 11,
        CONTROL_JOB_GRADE = 12,
        CONTROL_KINDRED   = 20,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x69AB60): the CIFTargetWindowJobPlayer runtime-class record (0xEEA5BC).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x69ABA0): the record's +0x0C dword (0xEEA5C8, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x69AB70 (scalar deleting 0x69AC20 frees through MemCacheFree).
    virtual ~CIFTargetWindowJobPlayer();
    // slot 10 (0x69AC40): the layout. AL=1 (CIFWnd's is not called).
    virtual char OnCreate(int nParam);

public:
    // 0x69AB40
    CIFTargetWindowJobPlayer();

    // 0x69ABB0: factory create entry of the runtime-class record: MemCacheAlloc(0x370) + ctor; NULL
    // when the allocation fails.
    static CIFTargetWindowJobPlayer* CreateObject();
    // 0x69AB20: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFTargetWindowJobPlayer* pObject);

    // 0x69AC90 (CIFTargetWindow::SetTarget): show the job player dwTargetId (when it exists; a job
    // kind other than merchant / thief / hunter leaves the job lines as they were).
    void SetTarget(DWORD dwTargetId);

public:
    DWORD               m_dwTargetId;           // +0x36C the target's GID (SetTarget; not set by the ctor)

private:
    CIFTargetWindowJobPlayer(const CIFTargetWindowJobPlayer&);            // not defined
    CIFTargetWindowJobPlayer& operator=(const CIFTargetWindowJobPlayer&); // not defined
};

C_ASSERT(sizeof(CIFTargetWindowJobPlayer) == 0x370);
C_ASSERT(offsetof(CIFTargetWindowJobPlayer, m_dwTargetId) == 0x36C);

// 0x00EEA5BC: the CIFTargetWindowJobPlayer runtime-class record (defined in CIFTargetWindowJobPlayer.cpp).
extern SGWndRuntimeClass g_CIFTargetWindowJobPlayerRuntimeClass;
