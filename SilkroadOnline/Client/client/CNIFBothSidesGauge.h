#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString
#include "SIFVertex.h"
#include "CNIFGauge.h"

struct IDirect3DTexture9;
struct SGWndRuntimeClass;

// CNIFBothSidesGauge (RTTI .?AVCNIFBothSidesGauge@@, sriflib): a two-sided ratio bar (the HP / MP
// split of the character window). The window's own texture ("chr_hp.ddj") fills the left part up to
// the ratio m_fTarget (of the bar width, clamped to [m_fMinRatio, 1 - m_fMaxRatio]); a second texture
// ("chr_mp.ddj") is drawn under it over the whole bar from its own five-vertex quad. A CNIFGauge
// without the easing (the drawn fill follows the target at once). sizeof 0x440 (the factory
// CreateObject 0x47F850 allocates 1088 bytes). Runtime-class record 0x115E050 (registered at
// 0xD64980), base CNIFGauge.
//
// Primary vtable 0xE18304 (52 slots = CNIFGauge's 51 + 1 new); overrides:
//   0 0x47F830 GetClassMetadataAddress   1 0x47F840 GetClassMetadataValue   2 0x47F960 ~CNIFBothSidesGauge
//  10 0x47FAC0 OnCreate   12 0x47FC40 UpdateChildrenAndOrder   13 0x47FC50 DispatchEnabledPhases
//  41 0x47FEA0 RebuildGeometry          new: 51 0x47FBB0 InitBarVertices
// Secondary (CNIFTextBoard, 0xE183DC): only slot 0 0x480160 (dtor thunk).
class CNIFBothSidesGauge : public CNIFGauge
{
public:
    // --- CNIFGauge slot overrides ---
    // slot 0 (0x47F830): the CNIFBothSidesGauge runtime-class record (0x115E050).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x47F840): the record's +0x0C dword (0x115E05C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x47F980 (scalar deleting 0x47F960 frees through MemCacheFree): the
    // second texture is released (SetRightTexture with an empty name).
    virtual ~CNIFBothSidesGauge();
    // slot 10 (0x47FAC0): the default textures "interface\character\chr_hp.ddj" (the window's) and
    // "interface\character\chr_mp.ddj" (the second), the bar vertices, the limits 10 % / 10 % and the
    // ratio 0.5. AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x47FC40): CNIFGauge's (a jump).
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x47FC50): the window's primary texture, the clamped ratio (the drawn fill follows it at
    // once) into the right edge of the textured quad's texture coordinates, the second texture over
    // the bar quad, then RebuildGeometry and CNIFGauge's draw.
    virtual int DispatchEnabledPhases();
    // slot 41 (0x47FEA0): CNIFWnd's geometry, then the bar quad to the window rect.
    virtual void RebuildGeometry();

    // --- new virtual slot 51 ---
    // slot 51 (0x47FBB0): CNIFWnd's texture coordinates, then the bar quad's depth 1.0, rhw 0.1 and
    // texture corners.
    virtual void InitBarVertices();

public:
    // (inlined into 0x47F850, the 0x47F8E0 body): CNIFGauge() (0x498610), the empty name.
    CNIFBothSidesGauge();

    // 0x47F850: factory create entry of the runtime-class record: MemCacheAlloc(0x440) + ctor; NULL
    // when the allocation fails.
    static CNIFBothSidesGauge* CreateObject();
    // 0x47F8C0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFBothSidesGauge* pObject);

    // 0x47FF50: the window's own (left) texture by name.
    void SetLeftTexture(LString strName);
    // 0x480000: the second (right) texture by media-texture name (the cached texture of the old name,
    // or a texture without a name, is released first); an empty name leaves none.
    void SetRightTexture(LString strName);
    // 0x4800F0: the ratio nLeft / (nLeft + nRight); 0.5 when both are equal.
    void SetValues(int nLeft, int nRight);
    // 0x480130: the smallest share of each side in percent (the ratio stays within
    // [nLeftPercent / 100, 1 - nRightPercent / 100]).
    void SetRatioLimits(int nLeftPercent, int nRightPercent);

    enum { BAR_VERTICES = 5 };

public:
    IDirect3DTexture9*  m_pRightTexture;            // +0x3A0 the second texture (OnCreate NULL)
    LString             m_strRightTextureName;      // +0x3A4 its media-texture name; empty: not cached
    SIFVertex           m_aBarVertices[BAR_VERTICES]; // +0x3C0 the bar quad (top-left, top-right,
                                                    //        bottom-right, bottom-left; 4 = a copy of 3)
    float               m_fMinRatio;                // +0x438 the left side's smallest share (0.1)
    float               m_fMaxRatio;                // +0x43C the right side's smallest share (0.1)

private:
    CNIFBothSidesGauge(const CNIFBothSidesGauge&);            // not defined
    CNIFBothSidesGauge& operator=(const CNIFBothSidesGauge&); // not defined
};

C_ASSERT(sizeof(CNIFBothSidesGauge) == 0x440);
C_ASSERT(offsetof(CNIFBothSidesGauge, m_pRightTexture)       == 0x3A0);
C_ASSERT(offsetof(CNIFBothSidesGauge, m_strRightTextureName) == 0x3A4);
C_ASSERT(offsetof(CNIFBothSidesGauge, m_aBarVertices)        == 0x3C0);
C_ASSERT(offsetof(CNIFBothSidesGauge, m_fMinRatio)           == 0x438);
C_ASSERT(offsetof(CNIFBothSidesGauge, m_fMaxRatio)           == 0x43C);

// 0x0115E050: the CNIFBothSidesGauge runtime-class record (defined in CNIFBothSidesGauge.cpp).
extern SGWndRuntimeClass g_CNIFBothSidesGaugeRuntimeClass;
