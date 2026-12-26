#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString
#include "CIFBarWnd.h"

struct SGWndRuntimeClass;

// CIFApprenticeShipHonorSlot (RTTI .?AVCIFApprenticeShipHonorSlot@@): one row of the apprenticeship
// honor ranking (CIFApprenticeShipHonorRanking): a CIFBarWnd row with the layout
// resinfo\ifapprenticeshiphonorslot.txt (section "Create"): the rank (control 1), the honor level icon
// (control 2, "interface\ifcommon\com_honor_level_<n>.ddj"), the character name (3), two levels with
// the "LV" text (4), a number (5) and the guild name or the no-guild text (6). sizeof 0x50C (the factory
// CreateObject 0x808000 allocates 1292 bytes). Runtime-class record 0xEEC988 (registered at 0xD73D40,
// deleter 0x807F60), base CIFBarWnd.
//
// Primary vtable 0xDD0A14 (CIFBarWnd's 49 slots); overrides:
//   0 0x807FB0 GetClassMetadataAddress   1 0x807FF0 GetClassMetadataValue
//   2 0x808070 ~CIFApprenticeShipHonorSlot                                10 0x808090 OnCreate
// Secondary (CTextBoard, 0xDD09CC): only slot 0 0x807FE0 (dtor thunk).
class CIFApprenticeShipHonorSlot : public CIFBarWnd
{
public:
    // --- CIFBarWnd slot overrides ---
    // slot 0 (0x807FB0): the CIFApprenticeShipHonorSlot runtime-class record (0xEEC988).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x807FF0): the record's +0x0C dword (0xEEC994, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x807FC0 (scalar deleting 0x808070 frees through MemCacheFree).
    virtual ~CIFApprenticeShipHonorSlot();
    // slot 10 (0x808090): CIFBarWnd's, then the layout's children; the icon control. AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x807F80
    CIFApprenticeShipHonorSlot();

    // 0x808000: factory create entry of the runtime-class record: MemCacheAlloc(0x50C) + ctor; NULL
    // when the allocation fails.
    static CIFApprenticeShipHonorSlot* CreateObject();
    // 0x807F60: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFApprenticeShipHonorSlot* pObject);

    // 0x808100: fill the row: "<byRank>", the icon of byHonorLevel (shown), strName,
    // "<byLevel>(<bySubLevel>)<LV text>", "<dwNumber>" and strGuild (the UIIT_STT_NO_GUILD text when
    // it is empty).
    void SetRow(BYTE byRank, BYTE byHonorLevel, LWString strName, BYTE byLevel, BYTE bySubLevel,
                DWORD dwNumber, LWString strGuild);
    // 0x808440: every text empty and the icon picture removed.
    void ClearRow();

    enum { CONTROL_RANK = 1, CONTROL_HONOR_ICON = 2, CONTROL_NAME = 3, CONTROL_LEVEL = 4,
           CONTROL_NUMBER = 5, CONTROL_GUILD = 6 };

public:
    CIFWnd* m_pHonorIcon;   // +0x508 control 2

private:
    CIFApprenticeShipHonorSlot(const CIFApprenticeShipHonorSlot&);            // not defined
    CIFApprenticeShipHonorSlot& operator=(const CIFApprenticeShipHonorSlot&); // not defined
};

C_ASSERT(sizeof(CIFApprenticeShipHonorSlot) == 0x50C);
C_ASSERT(offsetof(CIFApprenticeShipHonorSlot, m_pHonorIcon) == 0x508);

// 0x00EEC988: the CIFApprenticeShipHonorSlot runtime-class record (defined in CIFApprenticeShipHonorSlot.cpp).
extern SGWndRuntimeClass g_CIFApprenticeShipHonorSlotRuntimeClass;
