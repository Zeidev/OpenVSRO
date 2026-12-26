#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString
#include "CIFWnd.h"

struct SGWndRuntimeClass;
class CIFCheckBox;

// CIFGameOptionSlot (RTTI .?AVCIFGameOptionSlot@@, IFOption_Game.cpp): one switch of the game page of
// the option window (CIFOption_Game, its parent): two labels (1, 2) and a check box (11)
// (resinfo\ifgameoptionslot.txt). A disabled row greys its labels. Option ids 9 and 10 (the HP / MP
// warnings of the game list, the party / monster bars of the view list) make the page re-check its
// dependent switch. sizeof 0x37C (the factory CreateObject 0x6ECE50 allocates 892 bytes). Runtime-
// class record 0xEEAFB8 (registered at 0xD6DB10, deleter 0x6EC950), base CIFWnd.
//
// Primary vtable 0xDAB16C (CIFWnd's 49 slots); overrides:
//   0 0x6ECC00 GetClassMetadataAddress   1 0x6ECE40 GetClassMetadataValue   2 0x6ECEE0 ~CIFGameOptionSlot
//   3 0x6ECBB0 GetSharedDispatchMetadata 10 0x6ED040 OnCreate
// Secondary (CTextBoard, 0xDAB124): only slot 0 0x6ECDB0 (dtor thunk).
// Message map 0xDAB000 (entries 0xEB9E50.., filled by the dynamic initializer 0xD6DB40): click on 11
// OnCheckClicked (0x6ECD00).
class CIFGameOptionSlot : public CIFWnd
{
public:
    enum
    {
        CONTROL_LABEL       = 1,
        CONTROL_TEXT        = 2,
        CONTROL_CHECK       = 11,
    };
    // The option ids whose switch the page re-checks (CIFOption_Game::UpdateDependentOptions).
    enum
    {
        OPTION_DEPENDENCY_A = 9,
        OPTION_DEPENDENCY_B = 10,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x6ECC00): the CIFGameOptionSlot runtime-class record (0xEEAFB8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6ECE40): the record's +0x0C dword (0xEEAFC4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6ECC10 (scalar deleting 0x6ECEE0 frees through MemCacheFree).
    virtual ~CIFGameOptionSlot();
    // slot 3 (0x6ECBB0): the message map 0xDAB000.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x6ED040): the layout, the controls, shadowed labels, the row as enabled as it is.
    // AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x6ECBC0
    CIFGameOptionSlot();

    // 0x6ECE50: factory create entry of the runtime-class record: MemCacheAlloc(0x37C) + ctor; NULL
    // when the allocation fails.
    static CIFGameOptionSlot* CreateObject();
    // 0x6EC950: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFGameOptionSlot* pObject);

    // 0x6ECC30: the row and its check box enabled or not; the labels normal (state 0) or grey (3).
    void SetOptionEnabled(BYTE bEnabled);
    // 0x6ECC90 (thunk to the inline 0xB8F560): the row is enabled.
    BYTE IsOptionEnabled() const { return m_bEnabled; }
    // 0x6ECCB0: check / clear the switch; option 9 / 10 re-checks the page's dependent switch.
    void SetChecked(BYTE bChecked);
    // 0x6ECCF0 (inline): the switch is on.
    BYTE IsChecked() const;
    // 0x6ECCA0 (inline): the option id.
    int  SetOptionId(int nId) { m_nOptionId = nId; return nId; }
    // 0x6ECF70: the two label texts.
    void SetLabels(LWString strLabel, LWString strText);

    // --- message-map handlers ---
    // 0x6ECD00 (click on 11): option 9 / 10 re-checks the page's dependent switch.
    void OnCheckClicked();

private:
    // The page (the parent) re-checks its dependent switch after option 9 / 10 changed.
    void NotifyDependentOption();

public:
    CIFWnd*         m_pLabel;       // +0x36C control 1
    CIFWnd*         m_pText;        // +0x370 control 2
    CIFCheckBox*    m_pCheck;       // +0x374 control 11
    int             m_nOptionId;    // +0x378 (ctor -1)

private:
    CIFGameOptionSlot(const CIFGameOptionSlot&);            // not defined
    CIFGameOptionSlot& operator=(const CIFGameOptionSlot&); // not defined
};

C_ASSERT(sizeof(CIFGameOptionSlot) == 0x37C);
C_ASSERT(offsetof(CIFGameOptionSlot, m_pLabel)    == 0x36C);
C_ASSERT(offsetof(CIFGameOptionSlot, m_pCheck)    == 0x374);
C_ASSERT(offsetof(CIFGameOptionSlot, m_nOptionId) == 0x378);

// 0x00EEAFB8: the CIFGameOptionSlot runtime-class record (defined in CIFGameOptionSlot.cpp).
extern SGWndRuntimeClass g_CIFGameOptionSlotRuntimeClass;
