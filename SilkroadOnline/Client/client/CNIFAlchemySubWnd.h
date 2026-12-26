#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LMap, LWString
#include "CNIFWnd.h"

struct SGWndRuntimeClass;
class CIFWnd;
class CIFSlotWithHelp;
class CNIFGauge;

// CNIFAlchemySubWnd (RTTI .?AVCNIFAlchemySubWnd@@, sriflib): the base of the pages of the alchemy
// pane (CNIFAlchemyWnd): the help text (a CIF label hosted by control 18), the item slot hosts by
// slot index (CIFSlotWithHelpEx hosts, filled by the derived pages) and the progress gauge (control
// 21). sizeof 0x360 (the factory CreateObject 0x59E890 allocates 864 bytes). Runtime-class record
// 0xEE84E8 (registered at 0xD67090, deleter 0x5912C0), base CNIFWnd.
//
// Primary vtable 0xD90BEC (CNIFWnd's layout); overrides:
//   0 0x59E6D0 GetClassMetadataAddress   1 0x59E6F0 GetClassMetadataValue
//   2 0x59E700 ~CNIFAlchemySubWnd        3 0x591660 GetSharedDispatchMetadata
// Message map 0xD8ECEC (entries stored by the dynamic initializer 0xD670A0): OnBindControls
// (0x591670).
class CNIFAlchemySubWnd : public CNIFWnd
{
public:
    // --- CNIFWnd slot overrides ---
    // slot 0 (0x59E6D0): the CNIFAlchemySubWnd runtime-class record (0xEE84E8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x59E6F0): the record's +0x0C dword (0xEE84F4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x59E630 (scalar deleting 0x59E700 frees through MemCacheFree).
    virtual ~CNIFAlchemySubWnd();
    // slot 3 (0x591660): the message map 0xD8ECEC.
    virtual void* GetSharedDispatchMetadata();

public:
    // 0x59E800 (the derived pages' constructors call it)
    CNIFAlchemySubWnd();

    // 0x59E890: factory create entry of the runtime-class record: MemCacheAlloc(0x360) + ctor; NULL
    // when the allocation fails.
    static CNIFAlchemySubWnd* CreateObject();
    // 0x5912C0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFAlchemySubWnd* pObject);

    // --- message-map handler ---
    // 0x591670: the help host (18) and its label, the gauge (21). 1.
    int  OnBindControls(const int* pInfo, const void* pArgument);

    // 0x592810: the help label shows strText.
    void SetHelpText(const LWString& strText);

    // The item slot of the host of slot index byIndex (the host is created by the map when absent,
    // as the original's operator[] 0x5766E0 does).
    CIFSlotWithHelp* GetSlot(BYTE byIndex);

protected:
    enum
    {
        CONTROL_HELP_HOST = 18,
        CONTROL_GAUGE     = 21,
    };

public:
    CIFWnd*                         m_pHelpLabel;       // +0x348 the CIF label hosted by control 18
    CNIFWnd*                        m_pHelpHost;        // +0x34C control 18
    LMap<BYTE, CNIFWnd*>::Type      m_mapSlotHosts;     // +0x350 the CIFSlotWithHelpEx hosts by slot index
    CNIFGauge*                      m_pGauge;           // +0x35C control 21

private:
    CNIFAlchemySubWnd(const CNIFAlchemySubWnd&);            // not defined
    CNIFAlchemySubWnd& operator=(const CNIFAlchemySubWnd&); // not defined
};

C_ASSERT(sizeof(CNIFAlchemySubWnd) == 0x360);
C_ASSERT(offsetof(CNIFAlchemySubWnd, m_pHelpLabel)   == 0x348);
C_ASSERT(offsetof(CNIFAlchemySubWnd, m_pHelpHost)    == 0x34C);
C_ASSERT(offsetof(CNIFAlchemySubWnd, m_mapSlotHosts) == 0x350);
C_ASSERT(offsetof(CNIFAlchemySubWnd, m_pGauge)       == 0x35C);

// 0x00EE84E8: the CNIFAlchemySubWnd runtime-class record (defined in CNIFAlchemySubWnd.cpp).
extern SGWndRuntimeClass g_CNIFAlchemySubWndRuntimeClass;

// 0x00D8ECEC: the CNIFAlchemySubWnd message map (CNIFAlchemySubWnd.cpp), the base map of its derived classes' maps.
extern SMsgMap g_CNIFAlchemySubWndMessageMap;
