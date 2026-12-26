#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include <d3d9.h>             // IDirect3DTexture9
#include "BSLib/PoolStl.h"    // LString
#include "CIFWnd.h"
#include "SIFVertex.h"

class CIFStatic;
struct SGWndRuntimeClass;

// CIFBarWnd (RTTI .?AVCIFBarWnd@@): a horizontal bar of three pictures - a left cap, a middle piece
// tiled across the width and a right cap ("<name>left.ddj" / "mid.ddj" / "right.ddj") - with a centred
// label (a CIFStatic child, control 0) on top. The base of the row slots of the guild, ranking and
// silk lists (CIFGuildWarSlot, CIFJobRankSlot, ...). sizeof 0x508 (the factory CreateObject 0x8147A0
// allocates 1288 bytes). Runtime-class record 0xEECAF4 (registered at 0xD74150, deleter 0x814440),
// base CIFWnd.
//
// Primary vtable 0xDD1BBC (49 slots, CIFWnd's layout); overrides:
//   0 0x814770 GetClassMetadataAddress   1 0x814790 GetClassMetadataValue   2 0x814CB0 ~CIFBarWnd
//  10 0x814BE0 OnCreate                 13 0x814DA0 DispatchEnabledPhases  40 0x814460 VirtualHook40
//  41 0x814470 RebuildGeometry          45 0x8145B0 SetText
// Secondary (CTextBoard, 0xDD1B74): 0 0x814780 dtor thunk, 13 0x814CD0 SetPrimaryTextureName.
class CIFBarWnd : public CIFWnd
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x814770): the CIFBarWnd runtime-class record (0xEECAF4).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x814790): the record's +0x0C dword (0xEECB00, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x814B60 (scalar deleting 0x814CB0 frees through MemCacheFree): the
    // pictures back to the texture cache.
    virtual ~CIFBarWnd();
    // slot 10 (0x814BE0): the parts reset; the label (control 0, 5 pixels in, 10 narrower) with no
    // margins, the default font, centred both ways. AL=1.
    virtual char OnCreate(int nParam);
    // slot 13 (0x814DA0): the left cap, the middle piece tiled across (the last tile cut to fit), the
    // right cap.
    virtual int DispatchEnabledPhases();
    // slot 40 (0x814460): RebuildGeometry.
    virtual void VirtualHook40();
    // slot 41 (0x814470): CIFWnd's, then the three quads over the window rect (the caps at their
    // picture widths, the middle in between).
    virtual void RebuildGeometry();
    // slot 45 (0x8145B0): the label's text.
    virtual char SetText(const wchar_t* pszText);

    // --- CTextBoard slot override (secondary vtable) ---
    // slot 13 (0x814CD0): the three pictures "<strName>left.ddj" / "mid.ddj" / "right.ddj".
    virtual void SetPrimaryTextureName(LString strName, int nOption1, int nOption2);

public:
    // 0x8146E0
    CIFBarWnd();

    // 0x8147A0: factory create entry of the runtime-class record: MemCacheAlloc(0x508) + ctor; NULL
    // when the allocation fails.
    static CIFBarWnd* CreateObject();
    // 0x814440: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFBarWnd* pObject);

    // 0x8145C0: the label's horizontal and vertical alignment (text-board layout values 1 / 2).
    void SetTextAlignment(int nHorizontal, int nVertical);
    // 0x814600: add style bits to the label text's current style (CGFontTexture slot 5).
    void AddTextStyle(DWORD dwStyle);
    // 0x814920: release the pictures, then load the three (a name no longer than its suffix, i.e.
    // without a folder prefix, leaves that part empty) and take their sizes; RebuildGeometry.
    void LoadTextures(LString strLeft, LString strMid, LString strRight);

    enum { PART_LEFT = 0, PART_MID = 1, PART_RIGHT = 2, PART_COUNT = 3 };
    enum { CONTROL_LABEL = 0 };

protected:
    // 0x814630: every quad's texture coordinates back to the full picture.
    void ResetTextureCoordinates();
    // 0x814810: no pictures, empty names, zero sizes, the quads at the origin (z 1, rhw 0.1).
    void ResetBarParts();
    // 0x8148D0: each loaded picture back to the texture cache, its name emptied.
    void ReleaseTextures();

public:
    IDirect3DTexture9* m_apPartTex[PART_COUNT];      // +0x36C left cap, middle piece, right cap
    LString            m_astrPartName[PART_COUNT];   // +0x378 their texture-cache names
    SIFVertex          m_aPartQuad[PART_COUNT][4];   // +0x3CC their quads (triangle fans)
    SIZE               m_aPartSize[PART_COUNT];      // +0x4EC their picture sizes (level 0)
    CIFStatic*         m_pLabel;                     // +0x504 control 0

private:
    CIFBarWnd(const CIFBarWnd&);            // not defined
    CIFBarWnd& operator=(const CIFBarWnd&); // not defined
};

C_ASSERT(sizeof(CIFBarWnd) == 0x508);
C_ASSERT(offsetof(CIFBarWnd, m_apPartTex)    == 0x36C);
C_ASSERT(offsetof(CIFBarWnd, m_astrPartName) == 0x378);
C_ASSERT(offsetof(CIFBarWnd, m_aPartQuad)    == 0x3CC);
C_ASSERT(offsetof(CIFBarWnd, m_aPartSize)    == 0x4EC);
C_ASSERT(offsetof(CIFBarWnd, m_pLabel)       == 0x504);

// 0x00EECAF4: the CIFBarWnd runtime-class record (defined in CIFBarWnd.cpp).
extern SGWndRuntimeClass g_CIFBarWndRuntimeClass;
