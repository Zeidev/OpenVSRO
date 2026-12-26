#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LList, LMap
#include "CIFWnd.h"

struct SGWndRuntimeClass;
class CIFCOSStatus;
class CIFCOSCommand;
class CMsgStreamBuffer;

// CIFCOSManager (RTTI .?AVCIFCOSManager@@): the COS (pet / transport / mercenary) panel host
// (interface window 39, CGInterface::GetCosManagerWnd). For every COS of the local player it keeps a
// status panel (CIFCOSStatus, a row along the top right) and a command bar (CIFCOSCommand, by COS id);
// one COS is the active one (CCOSDataMgr::m_dwCurrentCosId) whose command bar shows and whose status
// panel shows its details frame. sizeof 0x38C (the factory CreateObject 0x811AC0 allocates 908 bytes).
// Runtime-class record 0xEECA94 (registered at 0xD74070, deleter 0x80F010, code-folded), base CIFWnd.
//
// Primary vtable 0xDD1804 (CIFWnd's 49 slots); overrides:
//   0 0x8119C0 GetClassMetadataAddress   1 0x8119E0 GetClassMetadataValue   2 0x811AA0 ~CIFCOSManager
//  10 0x80F050 OnCreate                  12 0x810560 UpdateChildrenAndOrder
class CIFCOSManager : public CIFWnd
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x8119C0): the CIFCOSManager runtime-class record (0xEECA94).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x8119E0): the record's +0x0C dword (0xEECAA0, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x811900 (scalar deleting 0x811AA0 frees through MemCacheFree).
    virtual ~CIFCOSManager();
    // slot 10 (0x80F050): nothing to create. AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x810560): a pending reset clears the panels; the attack pets' hunger decays (the COS
    // window's info page follows). (No CIFWnd update.)
    virtual void UpdateChildrenAndOrder();

public:
    // 0x8119F0
    CIFCOSManager();

    // 0x811AC0: factory create entry of the runtime-class record: MemCacheAlloc(0x38C) + ctor; NULL
    // when the allocation fails.
    static CIFCOSManager* CreateObject();
    // 0x80F010 (folded): deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFCOSManager* pObject);

    // 0x8103E0: every command bar and status panel deleted, the player's COS list emptied.
    void  ClearCOSInterfaces();
    // 0x810660: the status panels in a row from the top right (48 pixels apart).
    void  ArrangeStatusWindows();
    // 0x8106C0: the status panel of dwCosId; NULL when none.
    CIFCOSStatus*  FindCOSWindowByCOSId(DWORD dwCosId);
    // 0x810C90: a new status panel for dwCosId (deleted again when it cannot show the COS).
    bool  CreateCOSStatusWindow(DWORD dwCosId);
    // 0x810D50: the status panel of dwCosId deleted.
    void  RemoveCOSStatusWindow(DWORD dwCosId);
    // 0x810DF0: a new command bar for dwCosId (deleted again when it cannot take the COS).
    bool  CreateCOSControlWindow(DWORD dwCosId);
    // 0x810E80: the command bar of dwCosId deleted.
    void  RemoveCOSControlWindow(DWORD dwCosId);
    // 0x810EF0: the command bar of dwCosId; NULL when none.
    CIFCOSCommand* FindCOSControlWindow(DWORD dwCosId);
    // 0x810F50: the active COS's command bar is expanded.
    BYTE  GetActiveCOSControlState();
    // 0x810FD0: dwCosId becomes the active COS (tooltips, details frames, command bars, the COS
    // window). 0 when the COS does not exist.
    BYTE  SetActiveCOS(DWORD dwCosId);
    // 0x811130: the first COS of type byType becomes the active one (1 when it already is).
    BYTE  SelectCOSByType(BYTE byType);
    // 0x811200: the COS after the active one (in panel order, wrapping) becomes the active one.
    void  SelectNextCOS();
    // 0x811310: the active COS's command bar runs byCommand.
    void  RelayToActiveCOSControl(BYTE byCommand, BYTE byArg);
    // 0x811350: the active COS's toggle action (command 4 when its state is 2 or 3, else 5).
    void  ToggleActiveCOSAction();
    // 0x8113D0: the active COS's command bar refreshes its buttons for byCommand.
    void  RelayFlagToActiveCOSControl(BYTE byCommand);
    // 0x811410: every command bar arranges its buttons.
    void  RefreshCOSControls();
    // 0x811500: the COS of the spawn packet pMsg gets its panels (a second mercenary only its record).
    void  AddCOS(CMsgStreamBuffer* pMsg);
    // 0x8116F0: the COS dwCosId and its panels go; the last one clears and hides the host.
    void  RemoveCOS(DWORD dwCosId);

public:
    typedef LList<CIFCOSStatus*>::Type              StatusList;
    typedef LMap<DWORD, CIFCOSCommand*>::Type       CommandMap;

    BYTE        m_bCleared;             // +0x36C the panels are reset (ctor 1; Update clears when 0)
    BYTE        m_ab36D[3];             // +0x36D
    StatusList  m_lstStatus;            // +0x370 the status panels in creation order
    CommandMap  m_mapCommand;           // +0x37C COS id -> command bar
    int         m_nNextControlId;       // +0x388 the last child control id handed out

private:
    CIFCOSManager(const CIFCOSManager&);            // not defined
    CIFCOSManager& operator=(const CIFCOSManager&); // not defined
};

C_ASSERT(sizeof(CIFCOSManager) == 0x38C);
C_ASSERT(offsetof(CIFCOSManager, m_bCleared)       == 0x36C);
C_ASSERT(offsetof(CIFCOSManager, m_lstStatus)      == 0x370);
C_ASSERT(offsetof(CIFCOSManager, m_mapCommand)     == 0x37C);
C_ASSERT(offsetof(CIFCOSManager, m_nNextControlId) == 0x388);

// 0x00EECA94: the CIFCOSManager runtime-class record (defined in CIFCOSManager.cpp).
extern SGWndRuntimeClass g_CIFCOSManagerRuntimeClass;
