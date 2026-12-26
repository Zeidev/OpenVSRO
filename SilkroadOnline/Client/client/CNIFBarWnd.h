#pragma once

#include <windows.h>          // SIZE
#include <d3d9.h>             // IDirect3DTexture9
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString
#include "CNIFWnd.h"
#include "SIFVertex.h"

class CNIFStatic;

// CNIFBarWnd (RTTI .?AVCNIFBarWnd@@, sriflib): a horizontal bar of three pictures - the left cap, the
// middle piece tiled across the width, the right cap ("<name>left.ddj" / "mid.ddj" / "right.ddj") - with
// a centred caption label (a CNIFStatic child 5 pixels in from either side) that takes the window text.
// The base of the list-row windows (CNIFFriendSlot, CNIFGuildUserSlot, CNIFLetterSlot, ...). sizeof
// 0x4E4 (the factory CreateObject 0x4723F0 allocates 1252 bytes; registration at 0xD64650 records
// 0x4E4). Runtime-class record 0x115DF08 (registered under CNIFWnd's 0x115DEA0).
//
// Primary vtable 0xE17664 (50 slots = CNIFWnd's); overrides:
//   0 0x4723D0 GetClassMetadataAddress   1 0x4723E0 GetClassMetadataValue   2 0x472520 ~CNIFBarWnd
//  10 0x4725D0 OnCreate                 13 0x472EB0 DispatchEnabledPhases  21 0x472690 SetExtentAlias
//  40 0x472730 VirtualHook40            41 0x472900 RebuildGeometry        47 0x472EA0 SetText
// Secondary (CNIFTextBoard, 0xE17734): 0 0x473530 (dtor thunk), 13 0x472A40 SetPrimaryTextureName.
// No message map of its own (slot 3 is CNIFWnd's).
class CNIFBarWnd : public CNIFWnd
{
public:
    // --- CNIFWnd slot overrides ---
    // slot 0 (0x4723D0): the CNIFBarWnd runtime-class record (0x115DF08).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x4723E0): the record's +0x0C dword (its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x472540 (scalar deleting 0x472520 frees through MemCacheFree): the
    // pictures are released.
    virtual ~CNIFBarWnd();
    // slot 10 (0x4725D0): reset the pictures and the quads, then create the caption label (a CNIFStatic,
    // {5, 0, cx - 10, cy}, no margins, centred both ways). 1 (CNIFWnd's hook is not called).
    virtual char OnCreate(int nParam);
    // slot 13 (0x472EB0): draw the three parts (the middle piece repeated across the width, the last
    // copy cut); not CNIFWnd's quad, overlays or text.
    virtual int DispatchEnabledPhases();
    // slot 21 (0x472690): resize (CGWnd's), RebuildGeometry, the border handles, then the caption to
    // {cx - 10, cy}.
    virtual int SetExtentAlias(int cx, int cy);
    // slot 40 (0x472730): RebuildGeometry.
    virtual void VirtualHook40();
    // slot 41 (0x472900): CNIFWnd's, then place the three quads in the window rect.
    virtual void RebuildGeometry();
    // slot 47 (0x472EA0): the caption's text.
    virtual char SetText(const wchar_t* pszText);

    // --- CNIFTextBoard slot override (secondary vtable) ---
    // slot 13 (0x472A40): the three pictures from strName: a name ending in ".ddj" is cut after its last
    // '_' ("bar_mid.ddj" -> "bar_"), then "left.ddj" / "mid.ddj" / "right.ddj" are appended. The options
    // are not used.
    virtual void SetPrimaryTextureName(LString strName, int nOption1, int nOption2);

public:
    // 0x472480
    CNIFBarWnd();

    // 0x4723F0: factory create entry of the runtime-class record: MemCacheAlloc(0x4E4) + ctor; NULL
    // when the allocation fails.
    static CNIFBarWnd* CreateObject();
    // 0x472460: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFBarWnd* pObject);

    // 0x472C30: load the three pictures (a name no longer than its suffix - "left.ddj", "mid.ddj",
    // "right.ddj" - is skipped), keep their sizes, then RebuildGeometry.
    void LoadPartTextures(LString strLeft, LString strMid, LString strRight);

    enum { PART_LEFT = 0, PART_MID = 1, PART_RIGHT = 2, PART_COUNT = 3 };

private:
    // 0x472740: no pictures, empty names and sizes, every quad vertex at 0 with depth 1 / rhw 0.1 and
    // the full texture.
    void ResetParts();
    // 0x472800: release the pictures (through the texture cache) and empty their names.
    void ReleasePartTextures();
    // 0x472850: the texture coordinates of the three quads to the full picture.
    void ResetPartUVs();
    // Append one quad to the interface vertex ring and draw it as a triangle fan.
    void DrawQuad(const SIFVertex* pQuad);

public:
    IDirect3DTexture9* m_apPartTexture[PART_COUNT];   // +0x348 left, middle, right picture
    LString            m_astrPartTexture[PART_COUNT]; // +0x354 their texture file names
    SIFVertex          m_aQuad[PART_COUNT][4];        // +0x3A8 their quads (fans: top-left, top-right,
                                                      //        bottom-right, bottom-left)
    SIZE               m_aPartSize[PART_COUNT];       // +0x4C8 the picture sizes (level 0)
    CNIFStatic*        m_pCaption;                    // +0x4E0 the caption label

private:
    CNIFBarWnd(const CNIFBarWnd&);            // not defined
    CNIFBarWnd& operator=(const CNIFBarWnd&); // not defined
};

C_ASSERT(sizeof(CNIFBarWnd) == 0x4E4);
C_ASSERT(offsetof(CNIFBarWnd, m_apPartTexture)   == 0x348);
C_ASSERT(offsetof(CNIFBarWnd, m_astrPartTexture) == 0x354);
C_ASSERT(offsetof(CNIFBarWnd, m_aQuad)           == 0x3A8);
C_ASSERT(offsetof(CNIFBarWnd, m_aPartSize)       == 0x4C8);
C_ASSERT(offsetof(CNIFBarWnd, m_pCaption)        == 0x4E0);

// 0x0115DF08: the CNIFBarWnd runtime-class record (defined in CNIFBarWnd.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFBarWndRuntimeClass;
