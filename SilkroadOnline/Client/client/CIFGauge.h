#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString
#include "CIFStatic.h"

struct IDirect3DTexture9;

// CIFGauge (RTTI .?AVCIFGauge@@): a horizontal fill bar (HP / MP / experience bars of the interface).
// A CIFStatic whose fill (m_fCurrent, 0..1) eases toward m_fTarget each update; the draw shows the
// leading part of a change half transparent, an optional base bar (m_fBase, alpha 64) and an
// optional background texture under the bar. sizeof 0x3B8 (the factory CreateObject 0x638620
// allocates 952 bytes). Runtime-class record 0xEE9560 (registered under CIFStatic's 0xEE9720).
//
// Primary vtable 0xD9AF64 (52 slots = CIFStatic's); overrides:
//   0 0x638510 GetClassMetadataAddress   1 0x638530 GetClassMetadataValue   2 0x6387B0 ~CIFGauge
//  10 0x638300 OnCreate (jump to CIFStatic's)   12 0x638310 UpdateChildrenAndOrder
//  13 0x6387D0 DispatchEnabledPhases            17 0x638410 DispatchInputTree
// Secondary (CTextBoard, 0xD9AF1C): only slot 0 0x638520 (dtor thunk).
class CIFGauge : public CIFStatic
{
public:
    // --- CIFStatic slot overrides ---
    // slot 0 (0x638510): the CIFGauge runtime-class record (0xEE9560).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x638530): the record's +0x0C dword (0xEE956C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x638690 (scalar deleting 0x6387B0 frees through MemCacheFree): the
    // background texture is released (SetBackgroundTexture with an empty name).
    virtual ~CIFGauge();
    // slot 10 (0x638300): CIFStatic's creation hook.
    virtual char OnCreate(int nParam);
    // slot 12 (0x638310): ease m_fCurrent toward m_fTarget by ten times the distance times
    // m_fEaseSpeed (snapping when it would pass), then clamp both to 1.0. The CIFWnd update (the
    // text-board fade) is not called.
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x6387D0): the background texture over the whole window, the base bar (alpha 64)
    // when m_bShowBase, then the bar: at m_fCurrent (alpha 255) when settled, otherwise the larger of
    // the two fills at alpha 96 and the smaller at alpha 255.
    virtual int DispatchEnabledPhases();
    // slot 17 (0x638410): debug keys: '9' fills the target, '0' sets it to 0.1; then CIFWnd's input.
    virtual char DispatchInputTree(MSG* pMsg);

public:
    // 0x638460
    CIFGauge();

    // 0x638620: factory create entry of the runtime-class record: MemCacheAlloc(0x3B8) + ctor; NULL
    // when the allocation fails.
    static CIFGauge* CreateObject();
    // 0x638AD0 (one body with CIFListCtrl::DestroyObject): deleting destructor (slot 2, flags 1) on a
    // non-null object.
    static void DestroyObject(CIFGauge* pObject);

    // 0x638540: the background texture by media-texture name (the cached texture of the old name, or
    // a texture without a name, is released first); an empty name leaves none.
    void SetBackgroundTexture(LString strName);
    // 0x638450: show the base bar (m_fBase) under the fill.
    char SetDisplayMode(char bShowBase) { m_bShowBase = bShowBase; return bShowBase; }

public:
    float               m_fCurrent;         // +0x380 the drawn fill, 0..1 (1.0)
    float               m_fTarget;          // +0x384 the fill m_fCurrent eases toward (1.0)
    float               m_fBase;            // +0x388 the base bar's fill (1.0)
    float               m_fEaseSpeed;       // +0x38C 0.01
    DWORD               m_dwReserved390;    // +0x390 0
    char                m_bShowBase;        // +0x394 SetDisplayMode (0)
    BYTE                abReserved395[3];
    IDirect3DTexture9*  m_pTexture;         // +0x398 background texture (NULL)
    LString             m_strTextureName;   // +0x39C its media-texture name; empty: not cached

private:
    CIFGauge(const CIFGauge&);              // not defined
    CIFGauge& operator=(const CIFGauge&);   // not defined
};

C_ASSERT(offsetof(CIFGauge, m_fCurrent)       == 0x380);
C_ASSERT(offsetof(CIFGauge, m_fEaseSpeed)     == 0x38C);
C_ASSERT(offsetof(CIFGauge, m_bShowBase)      == 0x394);
C_ASSERT(offsetof(CIFGauge, m_pTexture)       == 0x398);
C_ASSERT(offsetof(CIFGauge, m_strTextureName) == 0x39C);
C_ASSERT(sizeof(CIFGauge) == 0x3B8);

extern SGWndRuntimeClass g_CIFGaugeRuntimeClass;
