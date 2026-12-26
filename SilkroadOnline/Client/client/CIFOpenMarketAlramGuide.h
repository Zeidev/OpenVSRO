#pragma once

#include <windows.h>
#include "CIFDecoratedStatic.h"

struct SGWndRuntimeClass;

// CIFOpenMarketAlramGuide (RTTI .?AVCIFOpenMarketAlramGuide@@, the original's spelling): the open-market
// icon of the alarm-guide bar. A CIFDecoratedStatic showing icon\etc\sell_icon_1.ddj under the pulsing
// sell_icon_2.ddj; a click opens the open-market window, a close request closes it again. No own
// members: sizeof 0x420 (the factory CreateObject 0x55D910 allocates 1056 bytes). Runtime-class record
// 0xEE7960 (registered at 0xD65B20, deleter 0x55D820), base CIFDecoratedStatic.
//
// Primary vtable 0xD8965C (CIFDecoratedStatic's 53 slots); overrides:
//   0 0x55D860 GetClassMetadataAddress   1 0x55D900 GetClassMetadataValue   2 0x55D980 ~CIFOpenMarketAlramGuide
//  10 0x55D9A0 OnCreate                 29 0x55D890 StubReturnZero29 (WM_LBUTTONUP)
//  41 0x55D8D0 RebuildGeometry          43 0x55D8E0 CloseWindow
// Secondary (CTextBoard, 0xD89614): only slot 0 0x55D8F0 (dtor thunk).
class CIFOpenMarketAlramGuide : public CIFDecoratedStatic
{
public:
    // --- CIFDecoratedStatic slot overrides ---
    // slot 0 (0x55D860): the CIFOpenMarketAlramGuide runtime-class record (0xEE7960).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x55D900): the record's +0x0C dword (0xEE796C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x55D870 (scalar deleting 0x55D980 frees through MemCacheFree).
    virtual ~CIFOpenMarketAlramGuide();
    // slot 10 (0x55D9A0): the icon, the pulsing decoration (500 ms). AL=1.
    virtual char OnCreate(int nParam);
    // slot 29 (0x55D890): left button released: open the open-market window and flag it opened from
    // the guide. 1.
    virtual int StubReturnZero29(int nFlags, int x, int y);
    // slot 41 (0x55D8D0): CIFDecoratedStatic's, then the decoration takes the label's quad.
    virtual void RebuildGeometry();
    // slot 43 (0x55D8E0): close the open-market window (the icon itself stays). AL=1.
    virtual char CloseWindow();

public:
    // 0x55D840
    CIFOpenMarketAlramGuide();

    // 0x55D910: factory create entry of the runtime-class record: MemCacheAlloc(0x420) + ctor; NULL
    // when the allocation fails.
    static CIFOpenMarketAlramGuide* CreateObject();
    // 0x55D820: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFOpenMarketAlramGuide* pObject);

private:
    CIFOpenMarketAlramGuide(const CIFOpenMarketAlramGuide&);            // not defined
    CIFOpenMarketAlramGuide& operator=(const CIFOpenMarketAlramGuide&); // not defined
};

C_ASSERT(sizeof(CIFOpenMarketAlramGuide) == 0x420);

// 0x00EE7960: the CIFOpenMarketAlramGuide runtime-class record (defined in CIFOpenMarketAlramGuide.cpp).
extern SGWndRuntimeClass g_CIFOpenMarketAlramGuideRuntimeClass;
