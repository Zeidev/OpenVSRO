#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "CNIFBarWnd.h"

struct SCollectionBookTheme;
struct SGWndRuntimeClass;

// CNIFCollectionThemeSlot (RTTI .?AVCNIFCollectionThemeSlot@@, sriflib layout): one row of the
// collection book's theme list (CNIFCollectionWnd, the row's grandparent): the theme's name in the
// child static control 1082. A left press on a filled row selects it. sizeof 0x4E8 (the factory
// CreateObject 0x589F40 allocates 1256 bytes). Runtime-class record 0xEE81F0 (registered at 0xD66AF0),
// base CNIFBarWnd.
//
// Primary vtable 0xD8DEE4 (CNIFBarWnd's layout); overrides:
//   0 0x5893D0 GetClassMetadataAddress   1 0x589F30 GetClassMetadataValue
//   2 0x589FC0 ~CNIFCollectionThemeSlot  3 0x589390 GetSharedDispatchMetadata 17 0x58DCC0 DispatchInputTree
// Secondary (CNIFTextBoard, 0xD8DE9C): 0 0x589E20 dtor thunk.
// Message map 0xD8DE78 (base CNIFWnd's 0xE15F38; entries 0xEB0FE0): one handler, OnBindControls,
// stored by the dynamic initializer 0xD66B00.
class CNIFCollectionThemeSlot : public CNIFBarWnd
{
public:
    // --- CNIFBarWnd slot overrides ---
    // slot 0 (0x5893D0): the CNIFCollectionThemeSlot runtime-class record (0xEE81F0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x589F30): the record's +0x0C dword (0xEE81FC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5893E0 (scalar deleting 0x589FC0 frees through MemCacheFree).
    virtual ~CNIFCollectionThemeSlot();
    // slot 3 (0x589390): the CNIFCollectionThemeSlot message map (0xD8DE78).
    virtual void* GetSharedDispatchMetadata();
    // slot 17 (0x58DCC0): a left press on a filled row selects it in the collection window
    // (CNIFCollectionWnd::SelectThemeSlot). Always taken (1).
    virtual char DispatchInputTree(MSG* pMsg);

public:
    // 0x5893A0
    CNIFCollectionThemeSlot();

    // 0x589F40: factory create entry of the runtime-class record: MemCacheAlloc(0x4E8) + ctor; NULL
    // when the allocation fails.
    static CNIFCollectionThemeSlot* CreateObject();
    // 0x589280: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFCollectionThemeSlot* pObject);

    // 0x58E890 (message-map handler): register the row with the collection window
    // (CNIFCollectionWnd::RegisterThemeSlot). 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x58B790: show the theme pTheme (its name text, the str20 key) in control 1082; NULL empties it.
    void SetTheme(const SCollectionBookTheme* pTheme);

public:
    const SCollectionBookTheme* m_pTheme;   // +0x4E4 NULL: an empty row

private:
    CNIFCollectionThemeSlot(const CNIFCollectionThemeSlot&);            // not defined
    CNIFCollectionThemeSlot& operator=(const CNIFCollectionThemeSlot&); // not defined
};

C_ASSERT(sizeof(CNIFCollectionThemeSlot) == 0x4E8);
C_ASSERT(offsetof(CNIFCollectionThemeSlot, m_pTheme) == 0x4E4);

// 0x00EE81F0: the CNIFCollectionThemeSlot runtime-class record (defined in CNIFCollectionThemeSlot.cpp).
extern SGWndRuntimeClass g_CNIFCollectionThemeSlotRuntimeClass;
