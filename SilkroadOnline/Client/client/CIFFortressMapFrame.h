#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LMap
#include "CIFWorldMap.h"

class CIFHelperBubbleWindow;
struct SMapMarker;
struct SGWndRuntimeClass;

// CIFFortressMapFrame (RTTI .?AVCIFFortressMapFrame@@): the fortress war map, a world map embedded in
// the fortress window (CIFFortressMap, its parent): no caption, the large view is 608 x 386 at (3, 2),
// controls 6 / 7 / 20 stay hidden, the guild that holds the area's fortress sees the selected marker
// and the strut effect; a changed marker selection refreshes the parent's selected info. The client's
// twin of CNIFFortressMapFrame. sizeof 0x99DC (the factory CreateObject 0x75EA00 allocates 39388
// bytes). Runtime-class record 0xEEBDB8 (registered at 0xD709C0, deleter 0x75D760), base CIFWorldMap
// (the record names CIFFrame).
//
// Primary vtable 0xDB6BE4 (CIFWorldMap's 51 slots); overrides:
//   0 0x75E910 GetClassMetadataAddress   1 0x75E930 GetClassMetadataValue
//   2 0x75E9E0 ~CIFFortressMapFrame      3 0x75D780 GetSharedDispatchMetadata
//  10 0x75DD50 OnCreate                 12 0x75D7A0 UpdateChildrenAndOrder
//  13 0x75D810 DispatchEnabledPhases    17 0x75D890 DispatchInputTree
//  23 0x75D7D0 SetVisible               50 0x75D840 UpdateViewport
//  (slots 5 0x75D830 / 40 0x75D790 are jump thunks to CIFWorldMap's OnTimer / VirtualHook40.)
// Secondary (CTextBoard) vtable 0xDB6B9C: the dtor thunk 0x75E920.
class CIFFortressMapFrame : public CIFWorldMap
{
public:
    // --- CIFWorldMap slot overrides ---
    // slot 0 (0x75E910): the CIFFortressMapFrame runtime-class record (0xEEBDB8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x75E930): the record's +0x0C dword (0xEEBDC4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x75E870 (scalar deleting 0x75E9E0 frees through MemCacheFree).
    virtual ~CIFFortressMapFrame();
    // slot 3 (0x75D780): the message map 0xDB6B8C.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x75DD50): CIFWorldMap::OnCreate; the caption controls and controls 6 / 7 / 20 hidden,
    // the helper bubble taken; the local player's guild holds the area's fortress: the union flag and
    // the selected marker on. 1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x75D7A0): the world map's update; control 6 hidden.
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x75D810): the player marker follows, then the world map's draw.
    virtual int DispatchEnabledPhases();
    // slot 17 (0x75D890): the world map's input; a changed marker selection refreshes the parent
    // window's selected info (0x75CB60). 1.
    virtual char DispatchInputTree(MSG* pMsg);
    // slot 23 (0x75D7D0): the world map's show / hide; hidden: the refresh timer stops; shown with the
    // selected marker on: it runs.
    virtual int SetVisible(unsigned char bVisible);
    // slot 50 (0x75D840): in the large size the view is 608 x 386 at (3, 2) inside the window.
    virtual void UpdateViewport();

public:
    // 0x75E940
    CIFFortressMapFrame();

    // 0x75EA00: factory create entry of the runtime-class record: MemCacheAlloc(0x99DC) + ctor; NULL
    // when the allocation fails.
    static CIFFortressMapFrame* CreateObject();
    // 0x75D760: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFFortressMapFrame* pObject);

private:
    enum
    {
        CONTROL_HIDDEN_A = 6,
        CONTROL_HIDDEN_B = 7,
        CONTROL_HIDDEN_C = 20,
    };

public:
    DWORD                       m_adw99C0[2];       // +0x99C0 .. +0x99C7 not touched
    LMap<DWORD, DWORD>::Type    m_map99C8;          // +0x99C8 (24-byte nodes; no reader in the class)
    SMapMarker*                 m_pLastSelection;   // +0x99D4 the marker selection last reported (ctor NULL)
    CIFHelperBubbleWindow*      m_pHelperBubble;    // +0x99D8 the interface's helper bubble (OnCreate)

private:
    CIFFortressMapFrame(const CIFFortressMapFrame&);            // not defined
    CIFFortressMapFrame& operator=(const CIFFortressMapFrame&); // not defined
};

C_ASSERT(sizeof(CIFFortressMapFrame) == 0x99DC);
C_ASSERT(offsetof(CIFFortressMapFrame, m_map99C8)        == 0x99C8);
C_ASSERT(offsetof(CIFFortressMapFrame, m_pLastSelection) == 0x99D4);
C_ASSERT(offsetof(CIFFortressMapFrame, m_pHelperBubble)  == 0x99D8);

// 0x00EEBDB8: the CIFFortressMapFrame runtime-class record (defined in CIFFortressMapFrame.cpp).
extern SGWndRuntimeClass g_CIFFortressMapFrameRuntimeClass;
