#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString
#include "CIFStatic.h"
#include "SIFVertex.h"

struct IDirect3DTexture9;
struct SGWndRuntimeClass;

// CIFDecoratedStatic (RTTI .?AVCIFDecoratedStatic@@): a static label with a decoration picture drawn
// over it - one frame of an animation sheet (16 x 16 pixel cells, 8 per row, or cells of a set size),
// drawn normally, additively or pulsing in and out. The base of the guide windows (CIFEventGuide,
// CIFQuestInfoGuide, CIFLetterAlarmGuide, ...) and the slot / icon decorations of many windows.
// sizeof 0x420 (the factory CreateObject 0x634400 allocates 1056 bytes; registration at 0xD6A6D0).
// Runtime-class record 0xEE94F8 (base CIFStatic).
//
// Primary vtable 0xD9ABC4 (53 slots: CIFStatic's 52 + new slot 52); overrides:
//   0 0x6343D0 GetClassMetadataAddress   1 0x6343F0 GetClassMetadataValue   2 0x634620 ~CIFDecoratedStatic
//   5 0x633930 OnTimer (empty)           10 0x633C80 OnCreate                 12 0x633920 UpdateChildrenAndOrder
//  13 0x634640 DispatchEnabledPhases    41 0x633BD0 RebuildGeometry
//   new: 52 0x633BB0 VirtualHook52
// Secondary (CTextBoard, 0xD9AB7C): only slot 0 0x6343E0 (dtor thunk).
class CIFDecoratedStatic : public CIFStatic
{
public:
    // --- CIFStatic slot overrides ---
    // slot 0 (0x6343D0): the CIFDecoratedStatic runtime-class record (0xEE94F8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6343F0): the record's +0x0C dword (0xEE9504, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x634550 (scalar deleting 0x634620 frees through MemCacheFree).
    virtual ~CIFDecoratedStatic();
    // slot 5 (0x633930): no timer handling.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x633C80): the decoration takes the label's quad, normal blending. AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x633920, a jump): CIFWnd::UpdateChildrenAndOrder.
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x634640): CIFStatic's draw, then the decoration in its blend mode.
    virtual int DispatchEnabledPhases();
    // slot 41 (0x633BD0): CIFWnd::RebuildGeometry; with m_bFollowGeometry the decoration's quad takes
    // the label's new position.
    virtual void RebuildGeometry();

    // --- new virtual slot 52 ---
    // 0x633BB0: 0 (the derived guides answer their own).
    virtual char VirtualHook52();

public:
    // 0x634350
    CIFDecoratedStatic();

    // 0x634400: factory create entry of the runtime-class record: MemCacheAlloc(0x420) + ctor; NULL
    // when the allocation fails.
    static CIFDecoratedStatic* CreateObject();
    // 0x6338F0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFDecoratedStatic* pObject);

    // 0x633990: the decoration's quad = the label's quad (positions and texture coordinates).
    void  CopyDecorationVertices();
    // 0x633CA0: the decoration's quad follows the label when it moved; the texture coordinates of
    // the current frame (a cell grid of m_cellSize, or 16 x 16 cells 8 per row; one frame: the whole
    // picture).
    void  UpdateDecorationUVs();
    // 0x634300: the next frame (wrapping), new texture coordinates.
    void  AdvanceFrame();
    // 0x634330: frame nFrame, new texture coordinates.
    void  SetDecorationProgress(DWORD dwFrame);
    // 0x634470: the decoration picture by cache name (an empty name: none); the previous one is
    // released.
    void  SetDecorationTexture(LString strName);

    // 0x633940
    LString* GetDecorationTextureName()       { return &m_strDecoTextureName; }
    // 0x633980
    DWORD GetCurrentFrame() const             { return m_dwFrame; }
    // 0x633910 (inlined): BLEND_*.
    BYTE  SetBlendMode(BYTE byMode)           { m_byBlendMode = byMode; return byMode; }
    // 0x633950 (inlined)
    BYTE  SetCellGrid(BYTE bCellGrid)         { m_bCellGrid = bCellGrid; return bCellGrid; }
    // 0x633960 (inlined)
    BYTE  SetFlag39D(BYTE byValue)            { m_by39D = byValue; return byValue; }
    // 0x633970 (inlined)
    DWORD SetFrameCount(DWORD dwCount)        { m_dwFrameCount = dwCount; return dwCount; }
    // 0x633B90
    void  SetDecorationCellSize(int cx, int cy) { m_cellSize.cx = cx; m_cellSize.cy = cy; }
    // 0x633BC0: the pulse period (milliseconds) of BLEND_PULSE.
    void  SetAnimationDuration(DWORD dwMs)    { m_dwPulsePeriod = dwMs; }
    // 0x633C70 (inlined)
    BYTE  SetFollowGeometry(BYTE bFollow)     { m_bFollowGeometry = bFollow; return bFollow; }

    enum
    {
        BLEND_NORMAL   = 0,   // texture alpha with the window's alpha
        BLEND_ADDITIVE = 1,   // texture colour added (SRCALPHA, ONE)
        BLEND_PULSE    = 2,   // alpha pulsing between 0 and 255 over m_dwPulsePeriod
    };

public:
    BYTE                 m_bFollowGeometry;      // +0x380 RebuildGeometry moves the decoration (ctor 0)
    BYTE                 m_byPulseAlpha;         // +0x381 the pulse's current alpha (ctor 0)
    BYTE                 m_bPulseRising;         // +0x382 the pulse is fading in (ctor 1)
    BYTE                 m_by383;                // +0x383
    DWORD                m_dwPulsePeriod;        // +0x384 milliseconds from 0 to 255 (SetAnimationDuration)
    BYTE                 m_byBlendMode;          // +0x388 BLEND_* (OnCreate: BLEND_NORMAL)
    BYTE                 m_ab389[3];             // +0x389
    SIZE                 m_cellSize;             // +0x38C cell of the m_bCellGrid sheet (ctor 32 x 32)
    DWORD                m_dwFrameCount;         // +0x394 frames of the animation
    DWORD                m_dwFrame;              // +0x398 current frame (ctor -1)
    BYTE                 m_bCellGrid;            // +0x39C frames are m_cellSize cells (else 16 x 16, 8 per row)
    BYTE                 m_by39D;                // +0x39D (ctor 0; no reader here)
    BYTE                 m_ab39E[2];             // +0x39E
    SIFVertex            m_aDecoVertices[4];     // +0x3A0 the decoration's quad (TL, TR, BR, BL)
    IDirect3DTexture9*   m_pDecoTexture;         // +0x400 the decoration picture (texture cache)
    LString              m_strDecoTextureName;   // +0x404 its cache name

private:
    CIFDecoratedStatic(const CIFDecoratedStatic&);            // not defined
    CIFDecoratedStatic& operator=(const CIFDecoratedStatic&); // not defined
};

C_ASSERT(sizeof(CIFDecoratedStatic) == 0x420);
C_ASSERT(offsetof(CIFDecoratedStatic, m_bFollowGeometry)    == 0x380);
C_ASSERT(offsetof(CIFDecoratedStatic, m_byPulseAlpha)       == 0x381);
C_ASSERT(offsetof(CIFDecoratedStatic, m_bPulseRising)       == 0x382);
C_ASSERT(offsetof(CIFDecoratedStatic, m_dwPulsePeriod)      == 0x384);
C_ASSERT(offsetof(CIFDecoratedStatic, m_byBlendMode)        == 0x388);
C_ASSERT(offsetof(CIFDecoratedStatic, m_cellSize)           == 0x38C);
C_ASSERT(offsetof(CIFDecoratedStatic, m_dwFrameCount)       == 0x394);
C_ASSERT(offsetof(CIFDecoratedStatic, m_dwFrame)            == 0x398);
C_ASSERT(offsetof(CIFDecoratedStatic, m_bCellGrid)          == 0x39C);
C_ASSERT(offsetof(CIFDecoratedStatic, m_by39D)              == 0x39D);
C_ASSERT(offsetof(CIFDecoratedStatic, m_aDecoVertices)      == 0x3A0);
C_ASSERT(offsetof(CIFDecoratedStatic, m_pDecoTexture)       == 0x400);
C_ASSERT(offsetof(CIFDecoratedStatic, m_strDecoTextureName) == 0x404);

// 0x00EE94F8: the CIFDecoratedStatic runtime-class record (defined in CIFDecoratedStatic.cpp).
extern SGWndRuntimeClass g_CIFDecoratedStaticRuntimeClass;
