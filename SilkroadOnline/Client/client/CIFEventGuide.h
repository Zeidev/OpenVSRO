#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "CIFDecoratedStatic.h"

struct SGWndRuntimeClass;

// CIFEventGuide (RTTI .?AVCIFEventGuide@@): the event-guide icon of the alarm-guide bar. A
// CIFDecoratedStatic showing icon\etc\eventguide_1.ddj under the pulsing eventguide_2.ddj; it is shown
// for one guide state (a bit of the player's guide-state mask) and a click opens that game-guide topic
// and removes the icon from the alarm-guide bar. sizeof 0x424 (the factory CreateObject 0x765170
// allocates 1060 bytes). Runtime-class record 0xEEBE60 (registered at 0xD70C10, deleter 0x764FD0),
// base CIFDecoratedStatic.
//
// Primary vtable 0xDB777C (CIFDecoratedStatic's 53 slots); overrides:
//   0 0x765020 GetClassMetadataAddress   1 0x765160 GetClassMetadataValue   2 0x7651E0 ~CIFEventGuide
//  10 0x765200 OnCreate                 29 0x765050 StubReturnZero29 (WM_LBUTTONUP)
//  41 0x765090 RebuildGeometry
// Secondary (CTextBoard, 0xDB7734): only slot 0 0x765150 (dtor thunk).
class CIFEventGuide : public CIFDecoratedStatic
{
public:
    // --- CIFDecoratedStatic slot overrides ---
    // slot 0 (0x765020): the CIFEventGuide runtime-class record (0xEEBE60).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x765160): the record's +0x0C dword (0xEEBE6C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x765030 (scalar deleting 0x7651E0 frees through MemCacheFree).
    virtual ~CIFEventGuide();
    // slot 10 (0x765200): the icon, the pulsing decoration (500 ms). AL=1.
    virtual char OnCreate(int nParam);
    // slot 29 (0x765050): left button released: open the game-guide topic of the state, remove the
    // icon from the alarm-guide bar. 1.
    virtual int StubReturnZero29(int nFlags, int x, int y);
    // slot 41 (0x765090): CIFDecoratedStatic's, then the decoration takes the label's quad.
    virtual void RebuildGeometry();

public:
    // 0x764FF0: no state.
    CIFEventGuide();

    // 0x765170: factory create entry of the runtime-class record: MemCacheAlloc(0x424) + ctor; NULL
    // when the allocation fails.
    static CIFEventGuide* CreateObject();
    // 0x764FD0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFEventGuide* pObject);

    // 0x7650A0: show the icon for guide state nState (1-based bit of the player's guide-state mask);
    // a state whose bit is not set is logged and hides the icon. Showing a hidden icon plays
    // "snd_quest".
    int SetGuideState(int nState);

public:
    int m_nGuideState;   // +0x420 the guide state shown (0: none)

private:
    CIFEventGuide(const CIFEventGuide&);            // not defined
    CIFEventGuide& operator=(const CIFEventGuide&); // not defined
};

C_ASSERT(sizeof(CIFEventGuide) == 0x424);
C_ASSERT(offsetof(CIFEventGuide, m_nGuideState) == 0x420);

// 0x00EEBE60: the CIFEventGuide runtime-class record (defined in CIFEventGuide.cpp).
extern SGWndRuntimeClass g_CIFEventGuideRuntimeClass;
