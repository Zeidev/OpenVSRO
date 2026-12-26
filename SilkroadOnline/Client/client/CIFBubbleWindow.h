#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "CIFStatic.h"
#include "CIFBubbleFrame.h"

// CIFBubbleWindow (RTTI .?AVCIFBubbleWindow@@): a static label drawn inside a nine-patch frame
// (CIFBubbleFrame at +0x380). Bases as CIFStatic (CGWnd at +0, CTextBoard at +0x84); sizeof 0x7D8
// (factory CreateObject 0x630450 allocates 2008 bytes). Runtime-class record 0xEE9498 (registered at
// 0xD6A590, base CIFStatic).
//
// The frame is never given textures or a position in the shipped client: the bubble's positioning
// members (SetTextAndResize 0x62F630, SetCenteredPosition 0x62F6C0, SetPosition 0x62FB10) and the
// frame's texture loaders have no callers.
//
// Primary vtable 0xD9A804 (CIFStatic's layout); overrides:
//   0 0x6303B0 GetClassMetadataAddress   1 0x6303D0 GetClassMetadataValue   2 0x6306E0 ~CIFBubbleWindow
//  10 0x62F620 OnCreate                 13 0x630D30 DispatchEnabledPhases  39 0x62FBA0 MoveToAlias
// Secondary (CTextBoard, 0xD9A7BC): only slot 0 0x6303C0 (dtor thunk).
class CIFBubbleWindow : public CIFStatic
{
public:
    // --- CIFStatic slot overrides ---
    // slot 0 (0x6303B0): the CIFBubbleWindow runtime-class record (0xEE9498).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6303D0): the record's +0x0C dword (0xEE94A4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6303E0 (scalar deleting 0x6306E0 frees through MemCacheFree).
    virtual ~CIFBubbleWindow();
    // slot 10 (0x62F620): AL=1, nothing else.
    virtual char OnCreate(int nParam);
    // slot 13 (0x630D30): CIFStatic's draw, then the frame at the window's current alpha.
    virtual int DispatchEnabledPhases();
    // slot 39 (0x62FBA0, through the jump 0x62F6B0): CIFWnd::MoveTo.
    virtual void MoveToAlias(int x, int y);

public:
    // 0x630340: CIFStatic(), then the frame.
    CIFBubbleWindow();

    // 0x630450: factory create entry of the runtime-class record: MemCacheAlloc(0x7D8) + ctor; NULL
    // when the allocation fails.
    static CIFBubbleWindow* CreateObject();
    // 0x630D50 (the record's delete entry 0x62EC90 is a folded copy): deleting destructor (slot 2,
    // flags 1) on a non-null object.
    static void DestroyObject(CIFBubbleWindow* pObject);

public:
    CIFBubbleFrame m_frame;   // +0x380 the nine-patch frame around the label

private:
    CIFBubbleWindow(const CIFBubbleWindow&);            // not defined
    CIFBubbleWindow& operator=(const CIFBubbleWindow&); // not defined
};

C_ASSERT(sizeof(CIFBubbleWindow) == 0x7D8);
C_ASSERT(offsetof(CIFBubbleWindow, m_frame) == 0x380);

// 0x00EE9498: the CIFBubbleWindow runtime-class record (defined in CIFBubbleWindow.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFBubbleWindowRuntimeClass;
