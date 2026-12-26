#pragma once

#include <stddef.h>           // offsetof
#include "CIFWnd.h"

struct SGWndRuntimeClass;
struct SMasteryRecord;

// CIFSkillMastery (RTTI .?AVCIFSkillMastery@@, IFSkillMastery.cpp): one mastery tab of the skill window
// (a child of CIFSkillMasteryWndManager, 68 x 28, control id mastery + 100): the mastery name (control
// 0, resinfo\ifskill_mastery.txt) on the on / off tab picture. A left button press reports the tab to
// the manager. sizeof 0x378 (the factory CreateObject 0x69F7D0 allocates 888 bytes). Runtime-class
// record 0xEEA65C (registered at 0xD6C200, deleter 0x69F6F0), base CIFWnd.
//
// Primary vtable 0xDA5E94 (CIFWnd's 49 slots); overrides:
//   0 0x69F740 GetClassMetadataAddress   1 0x69F7C0 GetClassMetadataValue   2 0x69F840 ~CIFSkillMastery
//  10 0x69F8E0 OnCreate                 17 0x69F770 DispatchInputTree
class CIFSkillMastery : public CIFWnd
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x69F740): the CIFSkillMastery runtime-class record (0xEEA65C).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x69F7C0): the record's +0x0C dword (0xEEA668, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x69F750 (scalar deleting 0x69F840 frees through MemCacheFree).
    virtual ~CIFSkillMastery();
    // slot 10 (0x69F8E0): the layout; the name text (control 0). AL=1.
    virtual char OnCreate(int nParam);
    // slot 17 (0x69F770): a left button press reports the tab (its control id) up the window chain;
    // else not handled.
    virtual char DispatchInputTree(MSG* pMsg);

public:
    // 0x69F710
    CIFSkillMastery();

    // 0x69F7D0: factory create entry of the runtime-class record: MemCacheAlloc(0x378) + ctor; NULL
    // when the allocation fails.
    static CIFSkillMastery* CreateObject();
    // 0x69F6F0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFSkillMastery* pObject);

    // 0x69F7A0 (inline)
    DWORD GetMasteryId() const { return m_dwMasteryId; }
    // 0x69F860: the tab of the mastery dwMasteryId: its name (asserts the mastery record).
    void SetMasteryId(DWORD dwMasteryId);
    // 0x69F940: the on / off tab picture and the name's font state.
    void SetSelected(BYTE bSelected);

public:
    DWORD               m_dwMasteryId;      // +0x36C
    CIFWnd*             m_pNameText;        // +0x370 control 0
    SMasteryRecord*     m_pMasteryRecord;   // +0x374 SetMasteryId

private:
    CIFSkillMastery(const CIFSkillMastery&);            // not defined
    CIFSkillMastery& operator=(const CIFSkillMastery&); // not defined
};

C_ASSERT(sizeof(CIFSkillMastery) == 0x378);
C_ASSERT(offsetof(CIFSkillMastery, m_dwMasteryId)    == 0x36C);
C_ASSERT(offsetof(CIFSkillMastery, m_pNameText)      == 0x370);
C_ASSERT(offsetof(CIFSkillMastery, m_pMasteryRecord) == 0x374);

// 0x00EEA65C: the CIFSkillMastery runtime-class record (defined in CIFSkillMastery.cpp).
extern SGWndRuntimeClass g_CIFSkillMasteryRuntimeClass;
