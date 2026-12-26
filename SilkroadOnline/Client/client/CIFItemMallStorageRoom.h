#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "CIFWnd.h"

struct SGWndRuntimeClass;
class CIFStatic;
class CIFItemMallTrunkExpandBar;

// CIFItemMallStorageRoom (RTTI .?AVCIFItemMallStorageRoom@@): the "storage room" pane of the item mall
// trunk (resinfo\ifitemmallstorageroom.txt): a page label with previous / next buttons and the six
// "expand storage room" bars (CIFItemMallTrunkExpandBar, controls 51..56). sizeof 0x39C (the factory
// CreateObject 0x7D3100 allocates 924 bytes).
// Runtime-class record 0xEEC528 (registered at 0xD72890), base CIFWnd.
//
// Primary vtable 0xDCB3D4 (CIFWnd's 49 slots); overrides:
//   0 0x7D3070 GetClassMetadataAddress   1 0x7D30F0 GetClassMetadataValue   2 0x7D3170 ~CIFItemMallStorageRoom
//   3 0x7D3000 GetSharedDispatchMetadata (message map 0xDCB37C: the handlers PreviousPage / NextPage,
//     through the thunks 0x7D31F0 / 0x7D3200)
//  10 0x7D3210 OnCreate
class CIFItemMallStorageRoom : public CIFWnd
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x7D3070): the CIFItemMallStorageRoom runtime-class record (0xEEC528).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7D30F0): the record's +0x0C dword (0xEEC534, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7D3080 (scalar deleting 0x7D3170 frees through MemCacheFree).
    virtual ~CIFItemMallStorageRoom();
    // slot 3 (0x7D3000): the message map 0xDCB37C.
    virtual void* GetSharedDispatchMetadata();

    // --- message-map handlers ---
    // 0x7D31F0: control 13: PreviousPage.
    void OnPreviousPageClicked();
    // 0x7D3200: control 14: NextPage.
    void OnNextPageClicked();
    // slot 10 (0x7D3210): the layout ("Create", "ExpandStorageRoom"), the controls and the six expand
    // bars (the first one expanded with 30 slots); page 0. AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x7D3010
    CIFItemMallStorageRoom();

    // 0x7D3100: factory create entry of the runtime-class record: MemCacheAlloc(0x39C) + ctor; NULL
    // when the allocation fails.
    static CIFItemMallStorageRoom* CreateObject();
    // 0x7D2FE0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFItemMallStorageRoom* pObject);

    // 0x7D30A0: the page label shows byPage ("%d").
    void SetPageLabel(BYTE byPage);
    // 0x7D3190: message-map handler, the previous page (not below 0).
    void PreviousPage();
    // 0x7D31C0: message-map handler, the next page (not above m_nMaxPage).
    void NextPage();

public:
    int                         m_nMaxPage;            // +0x36C last page index (5 after OnCreate)
    int                         m_nPage;               // +0x370 the page shown (0 based)
    CIFWnd*                     m_pControl11;          // +0x374 control 11
    CIFStatic*                  m_pPageLabel;          // +0x378 control 12
    CIFWnd*                     m_pControl13;          // +0x37C control 13
    CIFWnd*                     m_pControl14;          // +0x380 control 14
    CIFItemMallTrunkExpandBar*  m_apExpandBars[6];     // +0x384 controls 51..56

private:
    CIFItemMallStorageRoom(const CIFItemMallStorageRoom&);            // not defined
    CIFItemMallStorageRoom& operator=(const CIFItemMallStorageRoom&); // not defined
};

C_ASSERT(sizeof(CIFItemMallStorageRoom) == 0x39C);
C_ASSERT(offsetof(CIFItemMallStorageRoom, m_nMaxPage)     == 0x36C);
C_ASSERT(offsetof(CIFItemMallStorageRoom, m_nPage)        == 0x370);
C_ASSERT(offsetof(CIFItemMallStorageRoom, m_pControl11)   == 0x374);
C_ASSERT(offsetof(CIFItemMallStorageRoom, m_pPageLabel)   == 0x378);
C_ASSERT(offsetof(CIFItemMallStorageRoom, m_pControl13)   == 0x37C);
C_ASSERT(offsetof(CIFItemMallStorageRoom, m_pControl14)   == 0x380);
C_ASSERT(offsetof(CIFItemMallStorageRoom, m_apExpandBars) == 0x384);

// 0x00EEC528: the CIFItemMallStorageRoom runtime-class record (defined in CIFItemMallStorageRoom.cpp).
extern SGWndRuntimeClass g_CIFItemMallStorageRoomRuntimeClass;
