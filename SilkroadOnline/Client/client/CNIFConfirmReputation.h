#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LVector
#include "CNIFMainFrame.h"

class CNIFConfirmReputationSlot;
struct SGWndRuntimeClass;

// CNIFConfirmReputation (RTTI .?AVCNIFConfirmReputation@@, sriflib): the Egypt shrine reputation window:
// two CNIFConfirmReputationSlot rows (controls 4 / 20) filled from CGlobalDataManager's shrine table;
// while shown it asks the server for the state every 10 seconds (timer 1). sizeof 0x7A8 (factory
// CreateObject 0x5903D0 allocates 1960 bytes). Runtime-class record 0xEE8290 (registered at 0xD66D80),
// base CNIFMainFrame.
//
// Primary vtable 0xD8E774 (CNIFMainFrame's layout); overrides:
//   0 0x5901C0 GetClassMetadataAddress   1 0x5901E0 GetClassMetadataValue
//   2 0x590580 ~CNIFConfirmReputation    3 0x58F010 GetSharedDispatchMetadata
//   5 0x58F050 OnTimer                  10 0x58F020 OnCreate                 43 0x58F030 CloseWindow
// Message map 0xD8E71C (stored by its dynamic initializer, 0xD66D91..): OnKeyDown (0x58F070),
// OnBindControls (0x5905A0).
class CNIFConfirmReputation : public CNIFMainFrame
{
public:
    // --- CNIFMainFrame slot overrides ---
    // slot 0 (0x5901C0): the CNIFConfirmReputation runtime-class record (0xEE8290).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x5901E0): the record's +0x0C dword (0xEE829C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x590440 (scalar deleting 0x590580 frees through MemCacheFree).
    virtual ~CNIFConfirmReputation();
    // slot 3 (0x58F010): the message map 0xD8E71C.
    virtual void* GetSharedDispatchMetadata();
    // slot 5 (0x58F050): timer 1 while shown asks the server for the shrine state (request 0x74E0).
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x58F020): CNIFMainFrame::OnCreate; accept (1).
    virtual char OnCreate(int nParam);
    // slot 43 (0x58F030): the interface closes the window (ToggleReputationWnd(0)), the timer stops; 0.
    virtual char CloseWindow();

public:
    // 0x590160
    CNIFConfirmReputation();

    // 0x5903D0: factory create entry of the runtime-class record: MemCacheAlloc(0x7A8) + ctor; NULL
    // when the allocation fails.
    static CNIFConfirmReputation* CreateObject();
    // 0x58EFF0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFConfirmReputation* pObject);

    // --- message-map handlers ---
    // 0x58F070: Escape closes the window; 1 for Escape, else 0.
    int  OnKeyDown(int nKey, int nArg2, int nArg3);
    // 0x5905A0: the two rows and their shrine names, the rows' controls; shown, the timer starts. 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);

    // 0x5901F0 (the shrine packet handlers): fill the rows from CGlobalDataManager's shrine table
    // (keys 0 / 1).
    void RefreshReputation();

    enum { REFRESH_TIMER_ID = 1, REFRESH_INTERVAL_MS = 10000 };

private:
    enum { CONTROL_FIRST_SHRINE = 4, CONTROL_SECOND_SHRINE = 20, CONTROL_SHRINE_NAME = 6 };
    enum { SHRINE_COUNT = 2 };

public:
    LVector<CNIFConfirmReputationSlot*>::Type m_vecSlots;   // +0x798 the two rows

private:
    CNIFConfirmReputation(const CNIFConfirmReputation&);            // not defined
    CNIFConfirmReputation& operator=(const CNIFConfirmReputation&); // not defined
};

C_ASSERT(sizeof(CNIFConfirmReputation) == 0x7A8);
C_ASSERT(offsetof(CNIFConfirmReputation, m_vecSlots) == 0x798);

// 0x00EE8290: the CNIFConfirmReputation runtime-class record (defined in CNIFConfirmReputation.cpp).
extern SGWndRuntimeClass g_CNIFConfirmReputationRuntimeClass;
