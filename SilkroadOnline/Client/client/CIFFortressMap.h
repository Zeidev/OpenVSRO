#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LVector, LWString
#include "CIFMainFrame.h"
#include "SUIEventInfo.h"

struct SGWndRuntimeClass;
class CIFWorldMap;
class CIFMessageBox;

// CIFFortressMap (RTTI .?AVCIFFortressMap@@): the fortress map window (interface window 301,
// CGInterface::ToggleFortressMapWnd; layout resinfo\iffortressmap.txt sections "Create" and
// "StructureInfo"). A world map (control 100) of the player's siege fortress; the structure marker
// clicked last shows its name, state, rank, HP and option (controls 50..60) and, for a guild member of
// role 1 or 4, the construct / repair / upgrade buttons (61..63) that open the confirmation boxes of the
// structure requests (SUIEventInfo, types 11 / 12). The structures' counters tick every minute (timer
// 10). sizeof 0x8D8 (the factory CreateObject 0x75D470 allocates 2264 bytes). Runtime-class record
// 0xEEBD98 (registered at 0xD708D0, deleter 0x75BE60), base CIFMainFrame.
//
// Primary vtable 0xDB6924 (CIFTileWnd's 50 slots); overrides:
//   0 0x75D280 GetClassMetadataAddress   1 0x75D2A0 GetClassMetadataValue   2 0x75D340 ~CIFFortressMap
//   3 0x75BE80 GetSharedDispatchMetadata 5 0x75D360 OnTimer                 10 0x75D4E0 OnCreate
//  23 0x75BFE0 SetVisible               38 0x75BE90 MoveTo                  39 0x75C100 MoveToAlias
//  43 0x75BF00 CloseWindow
// Secondary (CTextBoard, 0xDB68DC).
// Message map 0xDB683C (entries built by the dynamic initializer near 0xD708D0): OnConstructClicked
// 0x75C3B0, OnRepairClicked 0x75C530, OnUpgradeClicked 0x75C750, OnUpgradeTypeSelected 0x75C990,
// OnMessageBoxAnswer 0x75BF70.
class CIFFortressMap : public CIFMainFrame
{
public:
    enum
    {
        CONTROL_STRUCT_NAME     = 50,
        CONTROL_STRUCT_STATE    = 52,
        CONTROL_STRUCT_RANK     = 54,
        CONTROL_STRUCT_COUNTER  = 56,
        CONTROL_STRUCT_HP       = 58,
        CONTROL_OPTION_FRAME    = 59,
        CONTROL_STRUCT_OPTION   = 60,
        CONTROL_CONSTRUCT       = 61,   // CIFButton
        CONTROL_REPAIR          = 62,   // CIFButton
        CONTROL_UPGRADE         = 63,   // CIFButton
        CONTROL_WORLD_MAP       = 100,  // CIFWorldMap
    };
    enum
    {
        TIMER_STRUCT_COUNTER    = 10,
        STRUCT_COUNTER_TICK_MS  = 60000,
        UI_EVENT_STRUCT_BUILD   = 11,   // construction and upgrade requests
        UI_EVENT_STRUCT_REPAIR  = 12,
        UPGRADE_TYPE_COUNT      = 4,    // lightning, blaze, freezing, dark
    };

    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x75D280): the CIFFortressMap runtime-class record (0xEEBD98).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x75D2A0): the record's +0x0C dword (0xEEBDA4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x75D240 (scalar deleting 0x75D340 frees through MemCacheFree).
    virtual ~CIFFortressMap();
    // slot 3 (0x75BE80): the message map 0xDB683C.
    virtual void* GetSharedDispatchMetadata();
    // slot 5 (0x75D360): timer 10 counts every structure's counter down.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x75D4E0): the layout, the world map, the fortress of the player's area, the upgrade
    // type names and the buttons. AL=1.
    virtual char OnCreate(int nParam);
    // slot 23 (0x75BFE0): the helper bubble hides; shown, the counter timer runs; hidden, the open box
    // closes and the timer stops.
    virtual int SetVisible(unsigned char bVisible);
    // slot 38 (0x75BE90): the move, then the world map scrolls along.
    virtual void MoveTo(int x, int y);
    // slot 39 (0x75C100): MoveTo (direct call).
    virtual void MoveToAlias(int x, int y);
    // slot 43 (0x75BF00): CIFWnd's close, the interface closes the window, the open box closes, the
    // helper bubble hides and the timer stops. 0.
    virtual char CloseWindow();

public:
    // 0x75D3D0
    CIFFortressMap();

    // 0x75D470: factory create entry of the runtime-class record: MemCacheAlloc(0x8D8) + ctor; NULL
    // when the allocation fails.
    static CIFFortressMap* CreateObject();
    // 0x75BE60: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFFortressMap* pObject);

    // 0x75C070 (not in the index): the world map follows the region (CIFWorldMap::OnRegionChanged).
    void RefreshWorldMap();
    // 0x75C130: the construct / repair / upgrade buttons for the selected structure.
    void RefreshStructureActions();
    // 0x75CB60: the selected structure's name, state, rank, HP, counter and option; then the buttons.
    void RefreshSelectedInfo();
    // 0x75D740: the fortress answer (0xB05E) block: its NPC and the whole block.
    void OnFortressInfoReceived(const SUIEventInfo* pInfo);

    // --- message-map handlers ---
    // 0x75C3B0: the construction box (MSGBOX_FORT_STRUCTURE) of the selected structure.
    void OnConstructClicked();
    // 0x75C530: the repair box (MSGBOX_FORT_AIDE_REPAIR) with the repair cost of the selected structure.
    void OnRepairClicked();
    // 0x75C750: a guard tower already built chooses its upgrade type first (check-confirm window);
    // any other structure gets the upgrade box (MSGBOX_FORT_STRUCTURE2).
    void OnUpgradeClicked();
    // 0x75C990: the chosen upgrade type, then the upgrade box. 0.
    int  OnUpgradeTypeSelected(int nType, int nParam2);
    // 0x75BF70: a structure box answered: "yes" sends the request; the box closes. 1.
    int  OnMessageBoxAnswer(int nParam1, int nAnswer);

private:
    // The box of nMsgType for the selected structure with its name and the two costs (construction /
    // upgrade boxes: the structure's NPC costs adwExt264[0] / [1]).
    void ShowStructureBox(int nMsgType);
    // The open box closes (CGInterface::ExecuteActionAndClose).
    void CloseMessageBox();

public:
    DWORD                   m_dw7BC;                    // +0x7BC (not written)
    DWORD                   m_dw7C0;                    // +0x7C0 (not written)
    DWORD                   m_dw7C4;                    // +0x7C4 (ctor 0)
    CIFWorldMap*            m_pWorldMap;                // +0x7C8 control 100
    DWORD                   m_dw7CC;                    // +0x7CC (ctor 0; OnUpgradeTypeSelected 0)
    CIFMessageBox*          m_pMessageBox;              // +0x7D0 the open structure box
    DWORD                   m_dw7D4;                    // +0x7D4 (not written)
    SUIEventInfo            m_info;                     // +0x7D8 the request (byType 11 / 12, dwSenderId the
                                                        //        fortress, byField98 the upgrade type,
                                                        //        dwFieldB8 the structure)
    DWORD                   m_dwFortressNpcId;          // +0x8C0 OnFortressInfoReceived (dwField00)
    LVector<LWString>::Type m_vecUpgradeTypeNames;      // +0x8C4 the check-confirm options
    DWORD                   m_dw8D4;                    // +0x8D4 (not written)

private:
    CIFFortressMap(const CIFFortressMap&);            // not defined
    CIFFortressMap& operator=(const CIFFortressMap&); // not defined
};

C_ASSERT(sizeof(CIFFortressMap) == 0x8D8);
C_ASSERT(offsetof(CIFFortressMap, m_pWorldMap)           == 0x7C8);
C_ASSERT(offsetof(CIFFortressMap, m_pMessageBox)         == 0x7D0);
C_ASSERT(offsetof(CIFFortressMap, m_info)                == 0x7D8);
C_ASSERT(offsetof(CIFFortressMap, m_dwFortressNpcId)     == 0x8C0);
C_ASSERT(offsetof(CIFFortressMap, m_vecUpgradeTypeNames) == 0x8C4);
C_ASSERT(offsetof(CIFFortressMap, m_dw8D4)               == 0x8D4);

// 0x00EEBD98: the CIFFortressMap runtime-class record (defined in CIFFortressMap.cpp).
extern SGWndRuntimeClass g_CIFFortressMapRuntimeClass;
