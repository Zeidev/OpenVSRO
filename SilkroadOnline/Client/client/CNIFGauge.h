#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString
#include "CNIFStatic.h"

struct IDirect3DTexture9;

// CNIFGauge (RTTI .?AVCNIFGauge@@, sriflib): the NIF twin of CIFGauge, a horizontal fill bar.
// A CNIFStatic whose fill (m_fCurrent, 0..1) eases toward m_fTarget each update; the draw shows the
// leading part of a change half transparent, an optional base bar (m_fBase, alpha 64) and an
// optional background texture under the bar. sizeof 0x3A0 (the factory CreateObject 0x498580
// allocates 928 bytes). Runtime-class record 0x115E280 (registered under CNIFStatic's).
//
// Primary vtable 0xE1946C (52 slots = CNIFStatic's); overrides:
//   0 0x498560 GetClassMetadataAddress   1 0x498570 GetClassMetadataValue   2 0x4986D0 ~CNIFGauge
//  10 0x498840 OnCreate (accept)                12 0x498850 UpdateChildrenAndOrder
//  13 0x498960 DispatchEnabledPhases            17 0x498C20 DispatchInputTree
// Secondary (CNIFTextBoard): only slot 0 0x498D50 (dtor thunk).
class CNIFGauge : public CNIFStatic
{
public:
    // --- CNIFStatic slot overrides ---
    // slot 0 (0x498560): the CNIFGauge runtime-class record (0x115E280).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x498570): the record's +0x0C dword (0x115E28C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x4986F0 (scalar deleting 0x4986D0 frees through MemCacheFree): the
    // background texture is released (SetBackgroundTexture with an empty name).
    virtual ~CNIFGauge();
    // slot 10 (0x498840): creation hook, accept (AL=1).
    virtual char OnCreate(int nParam);
    // slot 12 (0x498850): ease m_fCurrent toward m_fTarget by ten times the distance times
    // m_fEaseSpeed (snapping when it would pass), then clamp both to 1.0. The CNIFWnd update (the
    // text-board fade) is not called.
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x498960): the background texture over the whole window, the base bar (alpha 64)
    // when m_bShowBase, then the bar: at m_fCurrent (alpha 255) when settled, otherwise the larger of
    // the two fills at alpha 96 and the smaller at alpha 255.
    virtual int DispatchEnabledPhases();
    // slot 17 (0x498C20): debug keys: '9' fills the target, '0' sets it to 0.1; then CNIFWnd's input.
    virtual char DispatchInputTree(MSG* pMsg);

public:
    // 0x498610
    CNIFGauge();

    // 0x498580: factory create entry of the runtime-class record: MemCacheAlloc(0x3A0) + ctor; NULL
    // when the allocation fails.
    static CNIFGauge* CreateObject();
    // The record's delete entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFGauge* pObject);

    // 0x498C60: the background texture by media-texture name (the cached texture of the old name, or
    // a texture without a name, is released first); an empty name leaves none.
    void SetBackgroundTexture(LString strName);
    // Inline: show the base bar (m_fBase) under the fill.
    char SetDisplayMode(char bShowBase) { m_bShowBase = bShowBase; return bShowBase; }

public:
    float               m_fCurrent;         // +0x368 the drawn fill, 0..1 (1.0)
    float               m_fTarget;          // +0x36C the fill m_fCurrent eases toward (1.0)
    float               m_fBase;            // +0x370 the base bar's fill (1.0)
    float               m_fEaseSpeed;       // +0x374 0.01
    DWORD               m_dwReserved378;    // +0x378 0
    char                m_bShowBase;        // +0x37C SetDisplayMode (0)
    BYTE                abReserved37D[3];
    IDirect3DTexture9*  m_pTexture;         // +0x380 background texture (NULL)
    LString             m_strTextureName;   // +0x384 its media-texture name; empty: not cached

private:
    CNIFGauge(const CNIFGauge&);              // not defined
    CNIFGauge& operator=(const CNIFGauge&);   // not defined
};

C_ASSERT(offsetof(CNIFGauge, m_fCurrent)       == 0x368);
C_ASSERT(offsetof(CNIFGauge, m_fEaseSpeed)     == 0x374);
C_ASSERT(offsetof(CNIFGauge, m_bShowBase)      == 0x37C);
C_ASSERT(offsetof(CNIFGauge, m_pTexture)       == 0x380);
C_ASSERT(offsetof(CNIFGauge, m_strTextureName) == 0x384);
C_ASSERT(sizeof(CNIFGauge) == 0x3A0);

extern SGWndRuntimeClass g_CNIFGaugeRuntimeClass;
