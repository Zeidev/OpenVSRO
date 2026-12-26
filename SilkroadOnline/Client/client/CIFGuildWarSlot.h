#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString
#include "CIFBarWnd.h"

struct SGWndRuntimeClass;

// CIFGuildWarSlot (RTTI .?AVCIFGuildWarSlot@@): one row of the guild-war window's guild list: a
// CIFBarWnd row whose label (103 x 15, moved 7 / 6 in, left-aligned) shows a guild name, with the
// guild's id behind it. A left release reports command 0; selection switches the row picture.
// sizeof 0x50C (the factory CreateObject 0x71A360 allocates 1292 bytes). Runtime-class record
// 0xEEB510 (registered at 0xD6F240, deleter 0x71A220), base CIFBarWnd.
//
// Primary vtable 0xDB1764 (CIFBarWnd's 49 slots); overrides:
//   0 0x71A270 GetClassMetadataAddress   1 0x71A350 GetClassMetadataValue   2 0x71A3D0 ~CIFGuildWarSlot
//  10 0x71A2A0 OnCreate                 29 0x71A320 StubReturnZero29 (left release)
// Secondary (CTextBoard, 0xDB171C): only slot 0 0x71A340 (dtor thunk).
class CIFGuildWarSlot : public CIFBarWnd
{
public:
    // --- CIFBarWnd slot overrides ---
    // slot 0 (0x71A270): the CIFGuildWarSlot runtime-class record (0xEEB510).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x71A350): the record's +0x0C dword (0xEEB51C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x71A280 (scalar deleting 0x71A3D0 frees through MemCacheFree).
    virtual ~CIFGuildWarSlot();
    // slot 10 (0x71A2A0): CIFBarWnd's; the label resized to 103 x 15, moved by (7, 6), left-aligned.
    // AL=1.
    virtual char OnCreate(int nParam);
    // slot 29 (0x71A320): left button released over the row: report command 0 with the row's control
    // id. Handled (1).
    virtual int StubReturnZero29(int nFlags, int x, int y);

public:
    // 0x71A240
    CIFGuildWarSlot();

    // 0x71A360: factory create entry of the runtime-class record: MemCacheAlloc(0x50C) + ctor; NULL
    // when the allocation fails.
    static CIFGuildWarSlot* CreateObject();
    // 0x71A220: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFGuildWarSlot* pObject);

    // 0x71A3F0: the row's guild id and its name (the label's text).
    void SetGuild(DWORD dwGuildId, LWString strName);
    // 0x71A470: the row picture of the selected state ("interface\ifcommon\com_bar01select_") or none.
    void SetSelected(bool bSelected);

public:
    DWORD m_dwGuildId;   // +0x508 the row's guild (SetGuild)

private:
    CIFGuildWarSlot(const CIFGuildWarSlot&);            // not defined
    CIFGuildWarSlot& operator=(const CIFGuildWarSlot&); // not defined
};

C_ASSERT(sizeof(CIFGuildWarSlot) == 0x50C);
C_ASSERT(offsetof(CIFGuildWarSlot, m_dwGuildId) == 0x508);

// 0x00EEB510: the CIFGuildWarSlot runtime-class record (defined in CIFGuildWarSlot.cpp).
extern SGWndRuntimeClass g_CIFGuildWarSlotRuntimeClass;
