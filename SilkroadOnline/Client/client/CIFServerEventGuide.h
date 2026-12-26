#pragma once

#include <windows.h>
#include "CIFDecoratedStatic.h"

struct SGWndRuntimeClass;

// CIFServerEventGuide (RTTI .?AVCIFServerEventGuide@@): the server-event icon of the alarm-guide bar. A
// CIFDecoratedStatic showing icon\etc\eventwinter_1.ddj under the pulsing eventwinter_2.ddj; a click
// brings the server-event window (interface control 180) to the front. No own members: sizeof 0x420
// (the factory CreateObject 0x7FA5E0 allocates 1056 bytes). Runtime-class record 0xEEC8C8 (registered
// at 0xD73B20, deleter 0x7FA520), base CIFDecoratedStatic.
//
// Primary vtable 0xDCF2C4 (CIFDecoratedStatic's 53 slots); overrides:
//   0 0x7FA560 GetClassMetadataAddress   1 0x7FA5D0 GetClassMetadataValue   2 0x7FA650 ~CIFServerEventGuide
//  10 0x7FA670 OnCreate                 29 0x7FA590 StubReturnZero29 (WM_LBUTTONUP)
//  41 0x7FA5B0 RebuildGeometry
// Secondary (CTextBoard, 0xDCF27C): only slot 0 0x7FA5C0 (dtor thunk).
class CIFServerEventGuide : public CIFDecoratedStatic
{
public:
    // --- CIFDecoratedStatic slot overrides ---
    // slot 0 (0x7FA560): the CIFServerEventGuide runtime-class record (0xEEC8C8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7FA5D0): the record's +0x0C dword (0xEEC8D4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7FA570 (scalar deleting 0x7FA650 frees through MemCacheFree).
    virtual ~CIFServerEventGuide();
    // slot 10 (0x7FA670): the icon, the pulsing decoration (500 ms). AL=1.
    virtual char OnCreate(int nParam);
    // slot 29 (0x7FA590): left button released: focus the server-event window. 1.
    virtual int StubReturnZero29(int nFlags, int x, int y);
    // slot 41 (0x7FA5B0): CIFDecoratedStatic's, then the decoration takes the label's quad.
    virtual void RebuildGeometry();

public:
    // 0x7FA540
    CIFServerEventGuide();

    // 0x7FA5E0: factory create entry of the runtime-class record: MemCacheAlloc(0x420) + ctor; NULL
    // when the allocation fails.
    static CIFServerEventGuide* CreateObject();
    // 0x7FA520: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFServerEventGuide* pObject);

private:
    CIFServerEventGuide(const CIFServerEventGuide&);            // not defined
    CIFServerEventGuide& operator=(const CIFServerEventGuide&); // not defined
};

C_ASSERT(sizeof(CIFServerEventGuide) == 0x420);

// 0x00EEC8C8: the CIFServerEventGuide runtime-class record (defined in CIFServerEventGuide.cpp).
extern SGWndRuntimeClass g_CIFServerEventGuideRuntimeClass;
