#pragma once

#include <stddef.h>           // offsetof
#include "CIFFrame.h"

struct SGWndRuntimeClass;
class CIFCheckBox;

// CIFOption_Camera (RTTI .?AVCIFOption_Camera@@, IFOption_Camera.cpp): the camera page of the option
// window (CIFOption, resinfo\ifoption_camera.txt): three exclusive boxes (10..12) for the camera modes
// 0..2 of the interface. sizeof 0x7BC (the factory CreateObject 0x6EFC10 allocates 1980 bytes).
// Runtime-class record 0xEEB078 (registered at 0xD6DF50, deleter 0x6EF930), base CIFFrame.
//
// Primary vtable 0xDABA2C (CIFFrame's 50 slots); overrides:
//   0 0x6EF980 GetClassMetadataAddress   1 0x6EFC00 GetClassMetadataValue   2 0x6EFC80 ~CIFOption_Camera
//   3 0x6EF950 GetSharedDispatchMetadata 10 0x6EFCA0 OnCreate   23 0x6EF9B0 SetVisible (CIFWnd's, a jump)
// Message map 0xDAB9D8: OnKeyUp 0x6EFB10, the boxes SelectMode0 0x6EFB60 / SelectMode1 0x6EFB90 /
// SelectMode2 0x6EFBC0.
class CIFOption_Camera : public CIFFrame
{
public:
    enum
    {
        CONTROL_MODE_FIRST = 10,        // 10..12
        MODE_COUNT         = 3,
    };

    // --- CIFFrame slot overrides ---
    // slot 0 (0x6EF980): the CIFOption_Camera runtime-class record (0xEEB078).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6EFC00): the record's +0x0C dword (0xEEB084, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6EF990 (scalar deleting 0x6EFC80 frees through MemCacheFree).
    virtual ~CIFOption_Camera();
    // slot 3 (0x6EF950): the message map 0xDAB9D8.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x6EFCA0): CIFFrame's, the layout, the boxes. AL=1.
    virtual char OnCreate(int nParam);
    // slot 23 (0x6EF9B0): CIFWnd's.
    virtual int SetVisible(unsigned char bVisible);

public:
    // 0x6EF960
    CIFOption_Camera();

    // 0x6EFC10: factory create entry of the runtime-class record: MemCacheAlloc(0x7BC) + ctor; NULL
    // when the allocation fails.
    static CIFOption_Camera* CreateObject();
    // 0x6EF930: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFOption_Camera* pObject);

    // 0x6EF9C0: the box of the interface's camera mode checked, the others not.
    void LoadSettings();
    // 0x6EFA40 (CIFOption button 50 on this page): box 0 checked, the others not; the interface's camera
    // cycled with mode 0 (CGInterface::CycleCameraMode).
    void ResetDefaults();
    // 0x6EFA80: the checked box's mode (box 1, else box 2, else 0) set unless it is current.
    void ApplySettings();

    // --- message-map handlers ---
    // 0x6EFB10: Esc closes the option window (the parent, when it is a CIFOption). 1 for Esc, else 0.
    int  OnKeyUp(int nKey, int nParam2, int nParam3);
    // 0x6EFB60 / 0x6EFB90 / 0x6EFBC0: only box n checked.
    void SelectMode0();
    void SelectMode1();
    void SelectMode2();

private:
    void CheckOnly(int nMode);

public:
    CIFCheckBox*    m_apMode[MODE_COUNT];   // +0x7B0 controls 10..12

private:
    CIFOption_Camera(const CIFOption_Camera&);            // not defined
    CIFOption_Camera& operator=(const CIFOption_Camera&); // not defined
};

C_ASSERT(sizeof(CIFOption_Camera) == 0x7BC);
C_ASSERT(offsetof(CIFOption_Camera, m_apMode) == 0x7B0);

// 0x00EEB078: the CIFOption_Camera runtime-class record (defined in CIFOption_Camera.cpp).
extern SGWndRuntimeClass g_CIFOption_CameraRuntimeClass;
