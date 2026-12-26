#pragma once

#include <stddef.h>           // offsetof
#include "CIFWnd.h"
#include "BSLib/PoolStl.h"    // LMap, LWString
#include "SAlchemyProcessSlot.h"
#include "SAlchemyMaterial.h"

struct SGWndRuntimeClass;
struct SItemRecord;
class CIFSlotWithHelp;
class CIFDecoratedStatic;

// CIFAlchemyProcess (RTTI .?AVCIFAlchemyProcess@@): the alchemy processing pane (layout
// resinfo\ifalchemyprocess.txt): a "Rondo" in slot 0 (control 38) and the materials in slots 1 .. 8
// (controls 39 .. 46). Three modes (m_nMode): 1 dissolve materials with a Rondo 01 (several at once,
// the quantity edit 34 / the page buttons), 2 dissolve one equipment piece with a Rondo 02, 3
// manufacture with a recipe (TypeID 3/3/11/3) whose four params name the materials (m_mapMaterials).
// The process requests go out through g_InterfaceNetSender; the effect picture (control 50) plays
// while the server answers. sizeof 0x444 (the factory CreateObject 0x7268C0 allocates 1092 bytes).
// Runtime-class record 0xEEB630 (registered at 0xD6F7F0, deleter 0x723850), base CIFWnd.
//
// Primary vtable 0xDB2CAC (CIFWnd's 49 slots); overrides:
//   0 0x7267C0 GetClassMetadataAddress   1 0x7267E0 GetClassMetadataValue   2 0x7268A0 ~CIFAlchemyProcess
//   3 0x723870 GetSharedDispatchMetadata 5 0x725580 OnTimer   10 0x724AC0 OnCreate   23 0x725740 SetVisible
//   28 0x726930 DefaultReject (an item dropped on the pane)
// Secondary (CTextBoard) 0xDB2C64. Message map 0xDB2AE4 (entries 0xEBC2D8, filled by 0xD6F800): keys
// OnKeyTabEnter 0x723C70, the buttons OnProcessAllClicked 0x724750 / OnStartClicked 0x7250B0 /
// OnPrevPage 0x723EA0 / OnNextPage 0x723ED0 / OnStopClicked 0x726650.
class CIFAlchemyProcess : public CIFWnd
{
public:
    enum
    {
        SLOT_COUNT          = 9,
        MATERIAL_SLOT_COUNT = 4,        // mode 3: slots 1 .. 4
        CONTROL_FIRST_SLOT  = 38,       // slots 38 .. 46
        CONTROL_EFFECT      = 50,       // CIFDecoratedStatic
        CONTROL_BUTTON_30   = 30,       // shown with the quantity controls (Enter focuses it)
        CONTROL_BUTTON_31   = 31,
        CONTROL_QUANTITY    = 34,       // CIFEdit
        CONTROL_START       = 35,       // CIFButton
    };

    // m_nMode.
    enum
    {
        MODE_NONE           = 0,
        MODE_DISSOLVE       = 1,        // Rondo 01 + materials
        MODE_EQUIPMENT      = 2,        // Rondo 02 + one equipment piece
        MODE_MANUFACTURE    = 3,        // a recipe + its materials
    };

    // Timers.
    enum
    {
        TIMER_EFFECT        = 10,       // the effect picture's frames
        TIMER_REFRESH       = 11,       // the slots and the count again (200 ms)
        TIMER_EDIT_FOCUS    = 12,       // the quantity edit got the focus (300 ms)
        TIMER_EDIT_BLUR     = 13,       // the quantity edit lost the focus (300 ms)
        TIMER_START_ENABLE  = 14,       // the start button usable again (2 s after a request)
    };

    typedef LMap<LWString, SAlchemyMaterial*>::Type MaterialMap;

    // --- CIFWnd slot overrides ---
    // slot 0 (0x7267C0): the CIFAlchemyProcess runtime-class record (0xEEB630).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7267E0): the record's +0x0C dword (0xEEB63C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x726720 (scalar deleting 0x7268A0 frees through MemCacheFree).
    virtual ~CIFAlchemyProcess();
    // slot 3 (0x723870): the message map 0xDB2AE4.
    virtual void* GetSharedDispatchMetadata();
    // slot 5 (0x725580): TIMER_*.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x724AC0): the layout, the nine slots (kind 110), the effect picture, the quantity edit.
    virtual char OnCreate(int nParam);
    // slot 23 (0x725740): shown: the start button hidden, the slots emptied, the counts 0.
    virtual int SetVisible(unsigned char bVisible);
    // slot 28 (0x726930): an inventory item dropped on the pane goes into its slot (the Rondo /
    // recipe into slot 0, a material into the next free slot); other slots are given back.
    virtual char DefaultReject(CGWnd* pSource, INT_PTR arg2, int nDepth);

public:
    // 0x7267F0
    CIFAlchemyProcess();

    // 0x7268C0: factory create entry of the runtime-class record: MemCacheAlloc(0x444) + ctor; NULL
    // when the allocation fails.
    static CIFAlchemyProcess* CreateObject();
    // 0x723850: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFAlchemyProcess* pObject);

    // 0x723880 (nUnused not read): "requested/maximum" into the quantity edit.
    void UpdatePageText(int nUnused);
    // 0x723910: the processable count (m_dwMaxCount) of the current mode from the slots.
    void UpdateProcessableCount();
    // 0x723BB0: the stop / page controls (bShow) or the start button; the quantity edit read-only
    // while the controls are hidden.
    void SetQuantityControlsVisible(BYTE bShow);
    // 0x723C70 (message map, a key): Tab moves into the quantity edit (emptied), Enter out of it.
    char OnKeyTabEnter(int nKey, int nArg2, int nArg3);
    // 0x723EA0 / 0x723ED0 (message map): one less / more to request.
    void OnPrevPage();
    void OnNextPage();
    // 0x724080: mode 2: the inventory has the free slots the dissolved equipment piece gives (a system
    // message when not).
    bool CheckInventorySpace();
    // 0x724420: the process request of the current mode (the slots, the requested count).
    void SendProcessRequest();
    // 0x724750 (message map): request everything that can be processed.
    void OnProcessAllClicked();
    // 0x724E60: the requested count from the quantity edit (at most the maximum).
    void ReadProcessQuantity();
    // 0x724FC0: slots whose inventory item is gone are emptied; with slot 0 empty the material slots
    // show the closed picture and are disabled.
    void RefreshItemSlots();
    // 0x7250B0 (message map): request the count of the quantity edit.
    void OnStartClicked();
    // 0x726130: free the material table.
    void ClearItemCache();
    // 0x7263F0: cancel the running process (the request of the mode), stop the effect.
    void ResetProcess();
    // 0x726650 (message map): stop the processing.
    void OnStopClicked();

private:
    // (inlined in DefaultReject) every slot entry empty.
    void ResetSlotEntries();
    // (inlined in DefaultReject) the material table of the recipe pRecord: its four params.
    void FillMaterialTable(const SItemRecord* pRecord);
    // (inlined in DefaultReject) the dropped inventory slot pSource shown in the pane slot pTarget.
    void MoveIntoSlot(CIFSlotWithHelp* pTarget, CIFSlotWithHelp* pSource);

public:
    int                     m_nMode;                // +0x36C MODE_*
    DWORD                   m_dwRemaining;          // +0x370 mode 1: the tablets left (the Rondo stack)
    DWORD                   m_dwMaxCount;           // +0x374 the processable count
    DWORD                   m_dwRequested;          // +0x378 the count to request
    DWORD                   m_dwSent;               // +0x37C the count of the last request
    BYTE                    m_by380;                // +0x380
    BYTE                    m_abySendSlots[SLOT_COUNT];  // +0x381 mode 2: the inventory slots sent
    BYTE                    m_abyPad38A[2];         // +0x38A
    SAlchemyProcessSlot     m_aSlots[SLOT_COUNT];   // +0x38C
    BYTE                    m_abyPad41C[4];         // +0x41C (+0x41F + slot: m_abyMaterialOps)
    BYTE                    m_abyMaterialOps[MATERIAL_SLOT_COUNT];  // +0x420 mode 3: operations per material slot 1 .. 4
    BYTE                    m_byMinMaterialOps;     // +0x424 mode 3: the smallest of them
    BYTE                    m_abyPad425[3];         // +0x425
    MaterialMap             m_mapMaterials;         // +0x428 mode 3: code name -> material
    BYTE                    m_bProcessing;          // +0x434 a request runs (drops refused)
    BYTE                    m_bRequestPending;      // +0x435 a request was sent
    BYTE                    m_abyPad436[2];         // +0x436
    CIFDecoratedStatic*     m_pEffect;              // +0x438 control 50
    CIFSlotWithHelp**       m_ppSlots;              // +0x43C the nine slots (operator new 0x24)
    CIFWnd*                 m_pButton30;            // +0x440 control 30

private:
    CIFAlchemyProcess(const CIFAlchemyProcess&);            // not defined
    CIFAlchemyProcess& operator=(const CIFAlchemyProcess&); // not defined
};

C_ASSERT(offsetof(CIFAlchemyProcess, m_nMode)            == 0x36C);
C_ASSERT(offsetof(CIFAlchemyProcess, m_dwRequested)      == 0x378);
C_ASSERT(offsetof(CIFAlchemyProcess, m_abySendSlots)     == 0x381);
C_ASSERT(offsetof(CIFAlchemyProcess, m_aSlots)           == 0x38C);
C_ASSERT(offsetof(CIFAlchemyProcess, m_abyMaterialOps)   == 0x420);
C_ASSERT(offsetof(CIFAlchemyProcess, m_byMinMaterialOps) == 0x424);
C_ASSERT(offsetof(CIFAlchemyProcess, m_mapMaterials)     == 0x428);
C_ASSERT(offsetof(CIFAlchemyProcess, m_bProcessing)      == 0x434);
C_ASSERT(offsetof(CIFAlchemyProcess, m_pEffect)          == 0x438);
C_ASSERT(offsetof(CIFAlchemyProcess, m_ppSlots)          == 0x43C);
C_ASSERT(offsetof(CIFAlchemyProcess, m_pButton30)        == 0x440);
C_ASSERT(sizeof(CIFAlchemyProcess) == 0x444);

// 0x00EEB630: the CIFAlchemyProcess runtime-class record (defined in CIFAlchemyProcess.cpp).
extern SGWndRuntimeClass g_CIFAlchemyProcessRuntimeClass;
