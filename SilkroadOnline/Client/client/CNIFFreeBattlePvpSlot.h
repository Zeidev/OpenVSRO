#pragma once

#include <stddef.h>           // offsetof
#include "CNIFWnd.h"

struct SGWndRuntimeClass;
class CNIFCheckBox;

// CNIFFreeBattlePvpSlot (RTTI .?AVCNIFFreeBattlePvpSlot@@, sriflib): the cape row of the free-PVP
// window (CNIFFreeBattlePvp control 2): five cape check boxes (controls 9 .. 13: red, gray, blue,
// white, yellow = capes 1 .. 5) with their colour icons (14, 16, 15, 17, 18) and the "take the cape
// off" button (7). A click asks the server for the cape (request 0x7516) and disables the boxes;
// CICPlayer checks the box of the cape the server confirmed and enables them again. sizeof 0x388 (the
// factory CreateObject 0x5A5550 allocates 904 bytes). Runtime-class record 0xEE8630 (registered at
// 0xD675B0, deleter 0x5A4F90), base CNIFWnd.
//
// Primary vtable 0xD914B4 (CNIFWnd's layout); overrides:
//   0 0x5A4FF0 GetClassMetadataAddress   1 0x5A5540 GetClassMetadataValue   2 0x5A55C0 ~CNIFFreeBattlePvpSlot
//   3 0x5A4FB0 GetSharedDispatchMetadata 10 0x5A5020 OnCreate              23 0x5A5030 SetVisible (thunk)
//  43 0x5A5040 CloseWindow
// Secondary (CNIFTextBoard, 0xD9146C): only slot 0 (dtor thunk 0x5A5530).
// Message map 0xD91460: OnBindControls (0x5A5050), OnRedCapeClicked (0x5A5670), OnGrayCapeClicked
// (0x5A5860), OnBlueCapeClicked (0x5A5A50), OnWhiteCapeClicked (0x5A5C40), OnYellowCapeClicked
// (0x5A5E30), OnCancelClicked (0x5A6020).
class CNIFFreeBattlePvpSlot : public CNIFWnd
{
public:
    enum
    {
        CAPE_COUNT  = 5,    // capes 1 .. 5 (red, gray, blue, white, yellow)
        CAPE_NONE   = 0,    // request 0x7516 value: no cape
    };

    // --- CNIFWnd slot overrides ---
    // slot 0 (0x5A4FF0): the CNIFFreeBattlePvpSlot runtime-class record (0xEE8630).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x5A5540): the record's +0x0C dword (0xEE863C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5A5000 (scalar deleting 0x5A55C0 frees through MemCacheFree).
    virtual ~CNIFFreeBattlePvpSlot();
    // slot 3 (0x5A4FB0): the message map 0xD91460.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x5A5020): accept (1) without the base's creation.
    virtual char OnCreate(int nParam);
    // slot 23 (0x5A5030): CNIFWnd's (a thunk).
    virtual int SetVisible(unsigned char bVisible);
    // slot 43 (0x5A5040): hide. 1.
    virtual char CloseWindow();

public:
    // 0x5A4FC0
    CNIFFreeBattlePvpSlot();

    // 0x5A5550: factory create entry of the runtime-class record: MemCacheAlloc(0x388) + ctor; NULL
    // when the allocation fails.
    static CNIFFreeBattlePvpSlot* CreateObject();
    // 0x5A4F90: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFFreeBattlePvpSlot* pObject);

    // --- message-map handlers ---
    // 0x5A5050: bind the check boxes (unchecked), the icons and the cancel button with their
    // tooltips; no cape requested. 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x5A5670 / 0x5A5860 / 0x5A5A50 / 0x5A5C40 / 0x5A5E30: the box of cape 1 .. 5 was clicked.
    void OnRedCapeClicked();
    void OnGrayCapeClicked();
    void OnBlueCapeClicked();
    void OnWhiteCapeClicked();
    void OnYellowCapeClicked();
    // 0x5A6020: the cancel button: take the cape off (request 0x7516 with no cape) when one is worn
    // or asked for; else "UIIT_MGS_ERR_FRPVP_OFF".
    void OnCancelClicked();

    // --- the cape boxes (CICPlayer) ---
    // 0x5A5330 / 0x5A5350 / 0x5A5370 / 0x5A5390 / 0x5A53B0: check / uncheck the box of cape 1 .. 5.
    void SetRedCapeChecked(BYTE bChecked);
    void SetGrayCapeChecked(BYTE bChecked);
    void SetBlueCapeChecked(BYTE bChecked);
    void SetWhiteCapeChecked(BYTE bChecked);
    void SetYellowCapeChecked(BYTE bChecked);
    // 0x5A54E0: enable / disable the five boxes.
    void SetCapeChecksEnabled(BYTE bEnabled);

    // 0x5A53D0 .. 0x5A5410 (inlined): the box of cape nCape (1 .. 5) is checked.
    bool IsCapeChecked(int nCape) const;
    // 0x5A5440 .. 0x5A5480 (inlined): cape nCape (1 .. 5) was asked for.
    void SetCapeRequested(int nCape, BOOL bRequested)   { m_abCapeRequested[nCape - 1] = bRequested; }
    // 0x5A5490 .. 0x5A54D0 (inlined)
    BOOL IsCapeRequested(int nCape) const               { return m_abCapeRequested[nCape - 1]; }

private:
    // The body the five cape handlers share (each a copy in the original).
    void OnCapeClicked(int nCape);
    // Every box but the one of nCape unchecked.
    void UncheckOtherCapes(int nCape);

    enum
    {
        CONTROL_CANCEL       = 7,
        CONTROL_CHECK_FIRST  = 9,    // 9 .. 13
    };

public:
    CNIFWnd*        m_apCapeIcons[CAPE_COUNT];       // +0x348 controls 14, 16, 15, 17, 18 (red .. yellow)
    CNIFCheckBox*   m_apCapeChecks[CAPE_COUNT];      // +0x35C controls 9 .. 13 (red .. yellow)
    BOOL            m_bCapeTakenOff;                 // +0x370 a cape was unchecked without the equip
                                                     //        cooldown (the cancel button then works)
    BOOL            m_abCapeRequested[CAPE_COUNT];   // +0x374 the cape asked for (one at a time)

private:
    CNIFFreeBattlePvpSlot(const CNIFFreeBattlePvpSlot&);            // not defined
    CNIFFreeBattlePvpSlot& operator=(const CNIFFreeBattlePvpSlot&); // not defined
};

C_ASSERT(offsetof(CNIFFreeBattlePvpSlot, m_apCapeIcons)     == 0x348);
C_ASSERT(offsetof(CNIFFreeBattlePvpSlot, m_apCapeChecks)    == 0x35C);
C_ASSERT(offsetof(CNIFFreeBattlePvpSlot, m_bCapeTakenOff)   == 0x370);
C_ASSERT(offsetof(CNIFFreeBattlePvpSlot, m_abCapeRequested) == 0x374);
C_ASSERT(sizeof(CNIFFreeBattlePvpSlot) == 0x388);

// 0x00EE8630: the CNIFFreeBattlePvpSlot runtime-class record (defined in CNIFFreeBattlePvpSlot.cpp).
extern SGWndRuntimeClass g_CNIFFreeBattlePvpSlotRuntimeClass;
