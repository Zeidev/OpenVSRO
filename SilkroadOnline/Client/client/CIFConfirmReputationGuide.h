#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "CIFDecoratedStatic.h"

class CIFButton;
struct SGWndRuntimeClass;

// CIFConfirmReputationGuide (RTTI .?AVCIFConfirmReputationGuide@@): the Egypt reputation icon of the
// alarm-guide bar. A CIFDecoratedStatic without a picture of its own holding a 40 x 40 button (control
// 1, interface\ifcommon\com_grad_icon.ddj, tooltip UIIT_STT_EGYPT_REPUTATION_ICON_TOOLTIP); pressing it
// asks the server for the reputation confirmation (request 0x74DF). sizeof 0x424 (the factory
// CreateObject 0x537720 allocates 1060 bytes). Runtime-class record 0xEE7838 (registered at 0xD65870,
// deleter 0x537650), base CIFDecoratedStatic.
//
// Primary vtable 0xD87654 (CIFDecoratedStatic's 53 slots); overrides:
//   0 0x5376A0 GetClassMetadataAddress   1 0x537710 GetClassMetadataValue   2 0x537790 ~CIFConfirmReputationGuide
//   3 0x537670 GetSharedDispatchMetadata 10 0x5377B0 OnCreate               41 0x5376E0 RebuildGeometry
//  43 0x5376D0 CloseWindow
// Secondary (CTextBoard, 0xD8760C): only slot 0 0x537700 (dtor thunk).
//
// Message map 0xD87600 {entries 0xEAF6B8, handler stored by the dynamic initializer 0xD65880}: control
// 1 (the button) MSGSIG 0xC: OnReputationButton; then the end entry.
class CIFConfirmReputationGuide : public CIFDecoratedStatic
{
public:
    // --- CIFDecoratedStatic slot overrides ---
    // slot 0 (0x5376A0): the CIFConfirmReputationGuide runtime-class record (0xEE7838).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x537710): the record's +0x0C dword (0xEE7844, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5376B0 (scalar deleting 0x537790 frees through MemCacheFree).
    virtual ~CIFConfirmReputationGuide();
    // slot 3 (0x537670): the message map 0xD87600.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x5377B0): no picture, normal blending, the button with its picture and tooltip. AL=1.
    virtual char OnCreate(int nParam);
    // slot 41 (0x5376E0): CIFDecoratedStatic's, then the decoration takes the label's quad.
    virtual void RebuildGeometry();
    // slot 43 (0x5376D0): CIFWnd's close. AL=1.
    virtual char CloseWindow();

public:
    // 0x537680
    CIFConfirmReputationGuide();

    // 0x537720: factory create entry of the runtime-class record: MemCacheAlloc(0x424) + ctor; NULL
    // when the allocation fails.
    static CIFConfirmReputationGuide* CreateObject();
    // 0x537650: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFConfirmReputationGuide* pObject);

    // 0x5376F0 (message-map handler, control 1): request 0x74DF (1, 0).
    void OnReputationButton();

    enum { CONTROL_BUTTON = 1 };

public:
    CIFButton* m_pButton;   // +0x420 control 1 (not initialised by the constructor)

private:
    CIFConfirmReputationGuide(const CIFConfirmReputationGuide&);            // not defined
    CIFConfirmReputationGuide& operator=(const CIFConfirmReputationGuide&); // not defined
};

C_ASSERT(sizeof(CIFConfirmReputationGuide) == 0x424);
C_ASSERT(offsetof(CIFConfirmReputationGuide, m_pButton) == 0x420);

// 0x00EE7838: the CIFConfirmReputationGuide runtime-class record (defined in CIFConfirmReputationGuide.cpp).
extern SGWndRuntimeClass g_CIFConfirmReputationGuideRuntimeClass;
