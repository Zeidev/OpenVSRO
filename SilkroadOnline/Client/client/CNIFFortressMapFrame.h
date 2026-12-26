#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LMap
#include "CNIFWorldMap.h"

struct SGWndRuntimeClass;

// CNIFFortressMapFrame (RTTI .?AVCNIFFortressMapFrame@@, sriflib): the fortress war map, a world map
// embedded in the fortress window (its parent): the large view is 608 x 386 at (3, 2); control 6
// stays hidden; a changed marker selection refreshes the parent's selected info. sizeof 0x22A08 (the
// factory CreateObject 0x5A4CA0 allocates 141832 bytes). Runtime-class record 0xEE85C8 (registered
// at 0xD674C0, deleter 0x5A3A20), base CNIFWorldMap (the record names CNIFFrame).
//
// Primary vtable 0xD911FC (CNIFWorldMap's layout); overrides:
//   0 0x5A4BB0 GetClassMetadataAddress   1 0x5A4BD0 GetClassMetadataValue
//   2 0x5A4C80 ~CNIFFortressMapFrame     3 0x5A3A40 GetSharedDispatchMetadata
//  10 0x5A3A50 OnCreate                 12 0x5A3A70 UpdateChildrenAndOrder
//  13 0x5A3AD0 DispatchEnabledPhases    17 0x5A3B50 DispatchInputTree
//  23 0x5A3A90 SetVisible               51 0x5A3B00 UpdateViewport
//  (slots 5 0x5A3AF0 / 40 0x5A3A60 are jump thunks to CNIFWorldMap's OnTimer / VirtualHook40.)
// Message map 0xD91174 (filled by the dynamic initializer 0xD674D0, no handler of its own).
class CNIFFortressMapFrame : public CNIFWorldMap
{
public:
    // --- CNIFWorldMap slot overrides ---
    // slot 0 (0x5A4BB0): the CNIFFortressMapFrame runtime-class record (0xEE85C8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x5A4BD0): the record's +0x0C dword (0xEE85D4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5A4B10 (scalar deleting 0x5A4C80 frees through MemCacheFree).
    virtual ~CNIFFortressMapFrame();
    // slot 3 (0x5A3A40): the message map 0xD91174.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x5A3A50): CNIFWorldMap::OnCreate; 1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x5A3A70): the world map's update; control 6 hidden.
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x5A3AD0): the player marker follows, then the world map's draw.
    virtual int DispatchEnabledPhases();
    // slot 17 (0x5A3B50): the world map's input; a changed marker selection (+0x9808) refreshes the
    // parent window's selected info (0x75CB60). 1.
    virtual char DispatchInputTree(MSG* pMsg);
    // slot 23 (0x5A3A90): the world map's show / hide; hidden: the refresh timer stops; shown with
    // +0x7B5 set: it runs.
    virtual int SetVisible(unsigned char bVisible);
    // slot 51 (0x5A3B00): in the large size the view is 608 x 386 at (3, 2) inside the window.
    virtual void UpdateViewport();

public:
    // 0x5A4BE0
    CNIFFortressMapFrame();

    // 0x5A4CA0: factory create entry of the runtime-class record: MemCacheAlloc(0x22A08) + ctor; NULL
    // when the allocation fails.
    static CNIFFortressMapFrame* CreateObject();
    // 0x5A3A20: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFFortressMapFrame* pObject);

private:
    enum
    {
        CONTROL_HIDDEN = 6,
    };

public:
    DWORD                       m_adw229EC[2];          // +0x229EC .. +0x229F3 not touched
    LMap<DWORD, DWORD>::Type    m_map229F4;             // +0x229F4 (24-byte nodes; no reader in the class)
    SMapMarker*                 m_pLastSelection;       // +0x22A00 the marker selection last reported (ctor NULL)
    DWORD                       m_dw22A04;              // +0x22A04 not touched

private:
    CNIFFortressMapFrame(const CNIFFortressMapFrame&);            // not defined
    CNIFFortressMapFrame& operator=(const CNIFFortressMapFrame&); // not defined
};

C_ASSERT(sizeof(CNIFFortressMapFrame) == 0x22A08);
C_ASSERT(offsetof(CNIFFortressMapFrame, m_map229F4)        == 0x229F4);
C_ASSERT(offsetof(CNIFFortressMapFrame, m_pLastSelection) == 0x22A00);

// 0x00EE85C8: the CNIFFortressMapFrame runtime-class record (defined in CNIFFortressMapFrame.cpp).
extern SGWndRuntimeClass g_CNIFFortressMapFrameRuntimeClass;
