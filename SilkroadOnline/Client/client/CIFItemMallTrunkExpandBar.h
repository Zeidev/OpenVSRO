#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString
#include "CIFWnd.h"

struct SGWndRuntimeClass;
class CIFStatic;

// CIFItemMallTrunkExpandBar (RTTI .?AVCIFItemMallTrunkExpandBar@@): one "expand trunk" bar of the item
// mall (resinfo\ifitemmalltrunkexpbar.txt): an icon (control 2) and a caption (control 3) that shows how
// many slots remain. CIFItemMallInventory owns three of them (controls 51..53), CIFItemMallStorageRoom six.
// sizeof 0x3B0 (the factory CreateObject 0x7D3AE0 allocates 944 bytes).
// Runtime-class record 0xEEC568 (registered at 0xD72950), base CIFWnd.
//
// Primary vtable (CIFWnd's 49 slots); overrides:
//   0 0x7D3760 GetClassMetadataAddress   1 0x7D3780 GetClassMetadataValue   2 0x7D3790 ~CIFItemMallTrunkExpandBar
//  10 0x7D3950 OnCreate
class CIFItemMallTrunkExpandBar : public CIFWnd
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x7D3760): the CIFItemMallTrunkExpandBar runtime-class record (0xEEC568).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7D3780): the record's +0x0C dword (0xEEC574, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7D36D0 (scalar deleting 0x7D3790 frees through MemCacheFree).
    virtual ~CIFItemMallTrunkExpandBar();
    // slot 10 (0x7D3950): the layout ("Create"), the icon and the caption; no slots remaining. AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x7D3890
    CIFItemMallTrunkExpandBar();

    // 0x7D3AE0: factory create entry of the runtime-class record: MemCacheAlloc(0x3B0) + ctor; NULL
    // when the allocation fails.
    static CIFItemMallTrunkExpandBar* CreateObject();
    // 0x7D3B60: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFItemMallTrunkExpandBar* pObject);

    // 0x7D3640: the caption shows "slots remaining: byRemaining" (UIIT_STT_SILKMALL_REMAIN_INVENTORY);
    // 0 shows the empty text (UIIT_STT_NONE).
    void SetRemainingSlots(BYTE byRemaining);
    // 0x7D37B0: bExpanded: the bar picture is the enabled state and the icon m_strIcon, the caption shows
    // byRemaining; else the disabled state, the icon m_strIconDisabled and no remaining slots.
    void SetExpanded(BYTE bExpanded, BYTE byRemaining);
    // 0x7D39D0: set the two icon pictures (by value, like the original).
    void SetIconTextures(LString strIcon, LString strIconDisabled);

public:
    CIFWnd*     m_pIcon;               // +0x36C control 2
    CIFStatic*  m_pCaption;            // +0x370 control 3
    LString     m_strIcon;             // +0x374 the enabled icon texture
    LString     m_strIconDisabled;     // +0x390 the disabled icon texture
    BYTE        m_bExpanded;           // +0x3AC
    BYTE        m_bHasRemaining;       // +0x3AD the caption shows the remaining slots
    BYTE        m_abyPadding3AE[2];

private:
    CIFItemMallTrunkExpandBar(const CIFItemMallTrunkExpandBar&);            // not defined
    CIFItemMallTrunkExpandBar& operator=(const CIFItemMallTrunkExpandBar&); // not defined
};

C_ASSERT(sizeof(CIFItemMallTrunkExpandBar) == 0x3B0);
C_ASSERT(offsetof(CIFItemMallTrunkExpandBar, m_pIcon)           == 0x36C);
C_ASSERT(offsetof(CIFItemMallTrunkExpandBar, m_pCaption)        == 0x370);
C_ASSERT(offsetof(CIFItemMallTrunkExpandBar, m_strIcon)         == 0x374);
C_ASSERT(offsetof(CIFItemMallTrunkExpandBar, m_strIconDisabled) == 0x390);
C_ASSERT(offsetof(CIFItemMallTrunkExpandBar, m_bExpanded)       == 0x3AC);
C_ASSERT(offsetof(CIFItemMallTrunkExpandBar, m_bHasRemaining)   == 0x3AD);

// 0x00EEC568: the CIFItemMallTrunkExpandBar runtime-class record (defined in CIFItemMallTrunkExpandBar.cpp).
extern SGWndRuntimeClass g_CIFItemMallTrunkExpandBarRuntimeClass;
