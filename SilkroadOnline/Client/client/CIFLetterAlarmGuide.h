#pragma once

#include <windows.h>
#include "CIFDecoratedStatic.h"

struct SGWndRuntimeClass;

// CIFLetterAlarmGuide (RTTI .?AVCIFLetterAlarmGuide@@): the new-letter icon of the alarm-guide bar. A
// CIFDecoratedStatic showing icon\etc\letteralarm_1.ddj under the pulsing letteralarm_2.ddj; a click
// opens the community window at its letter tab and closes the icon. No own members: sizeof 0x420 (the
// factory CreateObject 0x7119B0 allocates 1056 bytes). Runtime-class record 0xEEB448 (registered at
// 0xD6F0A0, deleter 0x711890), base CIFDecoratedStatic.
//
// Primary vtable 0xDB10AC (CIFDecoratedStatic's 53 slots); overrides:
//   0 0x7118D0 GetClassMetadataAddress   1 0x7119A0 GetClassMetadataValue   2 0x711A20 ~CIFLetterAlarmGuide
//  10 0x711A40 OnCreate                 29 0x711930 StubReturnZero29 (WM_LBUTTONUP)
//  41 0x711920 RebuildGeometry          43 0x711900 CloseWindow
// Secondary (CTextBoard, 0xDB1064): only slot 0 0x711990 (dtor thunk).
class CIFLetterAlarmGuide : public CIFDecoratedStatic
{
public:
    // --- CIFDecoratedStatic slot overrides ---
    // slot 0 (0x7118D0): the CIFLetterAlarmGuide runtime-class record (0xEEB448).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7119A0): the record's +0x0C dword (0xEEB454, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7118E0 (scalar deleting 0x711A20 frees through MemCacheFree).
    virtual ~CIFLetterAlarmGuide();
    // slot 10 (0x711A40): the icon, the pulsing decoration (500 ms). AL=1.
    virtual char OnCreate(int nParam);
    // slot 29 (0x711930): left button released: open the community window (when hidden) at the letter
    // tab (5), then CloseWindow. Its result.
    virtual int StubReturnZero29(int nFlags, int x, int y);
    // slot 41 (0x711920): CIFDecoratedStatic's, then the decoration takes the label's quad.
    virtual void RebuildGeometry();
    // slot 43 (0x711900): CIFWnd's close, then the letter icon (55) of the alarm-guide bar off. AL=1.
    virtual char CloseWindow();

public:
    // 0x7118B0
    CIFLetterAlarmGuide();

    // 0x7119B0: factory create entry of the runtime-class record: MemCacheAlloc(0x420) + ctor; NULL
    // when the allocation fails.
    static CIFLetterAlarmGuide* CreateObject();
    // 0x711890: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFLetterAlarmGuide* pObject);

private:
    CIFLetterAlarmGuide(const CIFLetterAlarmGuide&);            // not defined
    CIFLetterAlarmGuide& operator=(const CIFLetterAlarmGuide&); // not defined
};

C_ASSERT(sizeof(CIFLetterAlarmGuide) == 0x420);

// 0x00EEB448: the CIFLetterAlarmGuide runtime-class record (defined in CIFLetterAlarmGuide.cpp).
extern SGWndRuntimeClass g_CIFLetterAlarmGuideRuntimeClass;
