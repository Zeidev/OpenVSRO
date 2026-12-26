#pragma once

#include <windows.h>
#include "CIFDecoratedStatic.h"

struct SGWndRuntimeClass;

// CIFQuestInfoGuide (RTTI .?AVCIFQuestInfoGuide@@): the quest-information icon of the alarm-guide bar.
// A CIFDecoratedStatic showing icon\etc\qstinfoic_1.ddj under the pulsing qstinfoic_2.ddj; a click
// opens the quest information window, hides the icon and removes it from the alarm-guide bar. No own
// members: sizeof 0x420 (the factory CreateObject 0x731AC0 allocates 1056 bytes). Runtime-class record
// 0xEEB868 (registered at 0xD6F9E0, deleter 0x7319E0), base CIFDecoratedStatic.
//
// Primary vtable 0xDB32B4 (CIFDecoratedStatic's 53 slots); overrides:
//   0 0x731A20 GetClassMetadataAddress   1 0x731AB0 GetClassMetadataValue   2 0x731B30 ~CIFQuestInfoGuide
//  10 0x731B50 OnCreate                 29 0x731A60 StubReturnZero29 (WM_LBUTTONUP)
//  41 0x731A50 RebuildGeometry
// Secondary (CTextBoard, 0xDB326C): only slot 0 0x731AA0 (dtor thunk).
class CIFQuestInfoGuide : public CIFDecoratedStatic
{
public:
    // --- CIFDecoratedStatic slot overrides ---
    // slot 0 (0x731A20): the CIFQuestInfoGuide runtime-class record (0xEEB868).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x731AB0): the record's +0x0C dword (0xEEB874, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x731A30 (scalar deleting 0x731B30 frees through MemCacheFree).
    virtual ~CIFQuestInfoGuide();
    // slot 10 (0x731B50): the icon, the pulsing decoration (500 ms). AL=1.
    virtual char OnCreate(int nParam);
    // slot 29 (0x731A60): left button released: open the quest information window, hide the icon and
    // remove it from the alarm-guide bar. 1.
    virtual int StubReturnZero29(int nFlags, int x, int y);
    // slot 41 (0x731A50): CIFDecoratedStatic's, then the decoration takes the label's quad.
    virtual void RebuildGeometry();

public:
    // 0x731A00
    CIFQuestInfoGuide();

    // 0x731AC0: factory create entry of the runtime-class record: MemCacheAlloc(0x420) + ctor; NULL
    // when the allocation fails.
    static CIFQuestInfoGuide* CreateObject();
    // 0x7319E0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFQuestInfoGuide* pObject);

private:
    CIFQuestInfoGuide(const CIFQuestInfoGuide&);            // not defined
    CIFQuestInfoGuide& operator=(const CIFQuestInfoGuide&); // not defined
};

C_ASSERT(sizeof(CIFQuestInfoGuide) == 0x420);

// 0x00EEB868: the CIFQuestInfoGuide runtime-class record (defined in CIFQuestInfoGuide.cpp).
extern SGWndRuntimeClass g_CIFQuestInfoGuideRuntimeClass;
