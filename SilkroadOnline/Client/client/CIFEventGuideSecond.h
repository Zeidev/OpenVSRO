#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "CIFDecoratedStatic.h"

struct SGWndRuntimeClass;

// CIFEventGuideSecond (RTTI .?AVCIFEventGuideSecond@@): the winter-event icon of the alarm-guide bar.
// A CIFDecoratedStatic showing icon\etc\wintereventguide_1.ddj under the pulsing wintereventguide_2.ddj
// (created with "snd_quest"); a click opens the mentor matching window. sizeof 0x428 (the factory
// CreateObject 0x7653C0 allocates 1064 bytes; +0x420 .. +0x427 are never touched). Runtime-class
// record 0xEEBE80 (registered at 0xD70C40, deleter 0x765290), base CIFDecoratedStatic.
//
// Primary vtable 0xDB792C (CIFDecoratedStatic's 53 slots); overrides:
//   0 0x7652D0 GetClassMetadataAddress   1 0x7653B0 GetClassMetadataValue   2 0x765430 ~CIFEventGuideSecond
//  10 0x765450 OnCreate                 29 0x765300 StubReturnZero29 (WM_LBUTTONUP)
//  41 0x765320 RebuildGeometry
// Secondary (CTextBoard, 0xDB78E4): only slot 0 0x7653A0 (dtor thunk).
class CIFEventGuideSecond : public CIFDecoratedStatic
{
public:
    // --- CIFDecoratedStatic slot overrides ---
    // slot 0 (0x7652D0): the CIFEventGuideSecond runtime-class record (0xEEBE80).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7653B0): the record's +0x0C dword (0xEEBE8C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7652E0 (scalar deleting 0x765430 frees through MemCacheFree).
    virtual ~CIFEventGuideSecond();
    // slot 10 (0x765450): the icon, the pulsing decoration (500 ms), "snd_quest". AL=1.
    virtual char OnCreate(int nParam);
    // slot 29 (0x765300): left button released: open the mentor matching window. 1.
    virtual int StubReturnZero29(int nFlags, int x, int y);
    // slot 41 (0x765320): CIFDecoratedStatic's, then the decoration takes the label's quad.
    virtual void RebuildGeometry();

public:
    // 0x7652B0
    CIFEventGuideSecond();

    // 0x7653C0: factory create entry of the runtime-class record: MemCacheAlloc(0x428) + ctor; NULL
    // when the allocation fails.
    static CIFEventGuideSecond* CreateObject();
    // 0x765290: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFEventGuideSecond* pObject);

public:
    DWORD m_adwReserved420[2];   // +0x420 (never touched)

private:
    CIFEventGuideSecond(const CIFEventGuideSecond&);            // not defined
    CIFEventGuideSecond& operator=(const CIFEventGuideSecond&); // not defined
};

C_ASSERT(sizeof(CIFEventGuideSecond) == 0x428);

// 0x00EEBE80: the CIFEventGuideSecond runtime-class record (defined in CIFEventGuideSecond.cpp).
extern SGWndRuntimeClass g_CIFEventGuideSecondRuntimeClass;
