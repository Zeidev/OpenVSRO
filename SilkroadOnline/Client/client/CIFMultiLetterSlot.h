#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "CIFWnd.h"
#include "BSLib/PoolStl.h"    // LWString

class CIFCheckBox;

struct SGWndRuntimeClass;

// CIFMultiLetterSlot (RTTI .?AVCIFMultiLetterSlot@@; layout resinfo\ifmultiletterslot.txt): one
// recipient row of the multi-recipient letter window: a check box (control 10), the recipient's
// kindred icon (11, hidden until a recipient is set) and name (12). sizeof 0x390 (the factory
// CreateObject 0x7121B0 allocates 912 bytes). Runtime-class record 0xEEB488 (registered at 0xD6F100,
// deleter 0x712010), base CIFWnd.
//
// Primary vtable 0xDB1364 (CIFWnd's 49 slots); overrides:
//   0 0x712120 GetClassMetadataAddress   1 0x712140 GetClassMetadataValue   2 0x712220 ~CIFMultiLetterSlot
//   3 0x712030 GetSharedDispatchMetadata 10 0x712280 OnCreate
// Secondary (CTextBoard): only the destructor thunk (0x712130).
class CIFMultiLetterSlot : public CIFWnd
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x712120): the CIFMultiLetterSlot runtime-class record (0xEEB488).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x712140): the record's +0x0C dword (its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x712150 (scalar deleting 0x712220 frees through MemCacheFree).
    virtual ~CIFMultiLetterSlot();
    // slot 3 (0x712030): the message map 0xDB130C.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x712280): the layout, the check box cleared, the icon hidden. (CIFWnd::OnCreate is not called.) AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x7120E0
    CIFMultiLetterSlot();

    // 0x7121B0: factory create entry of the runtime-class record: MemCacheAlloc(0x390) + ctor; NULL
    // when the allocation fails.
    static CIFMultiLetterSlot* CreateObject();
    // 0x712010: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFMultiLetterSlot* pObject);

    enum
    {
        CONTROL_CHECK_BOX   = 10,
        CONTROL_ICON        = 11,
        CONTROL_NAME        = 12,
    };

    // 0x712240: the recipient name kept by the row.
    LWString GetRecipientName() const;
    // 0x712320: the recipient strName with the kindred icon of the character dwRefObjId (none when the
    // character data is unknown).
    void SetRecipient(LWString strName, DWORD dwRefObjId);

public:
    LWString        m_strRecipient;     // +0x36C (not written by the class; GetRecipientName)
    CIFWnd*         m_pName;            // +0x388 control 12
    CIFCheckBox*    m_pCheckBox;        // +0x38C control 10 (ctor NULL)

private:
    CIFMultiLetterSlot(const CIFMultiLetterSlot&);            // not defined
    CIFMultiLetterSlot& operator=(const CIFMultiLetterSlot&); // not defined
};

C_ASSERT(sizeof(CIFMultiLetterSlot) == 0x390);
C_ASSERT(offsetof(CIFMultiLetterSlot, m_strRecipient) == 0x36C);
C_ASSERT(offsetof(CIFMultiLetterSlot, m_pName)        == 0x388);
C_ASSERT(offsetof(CIFMultiLetterSlot, m_pCheckBox)    == 0x38C);

// 0xEEB488: the CIFMultiLetterSlot runtime-class record (defined in CIFMultiLetterSlot.cpp).
extern SGWndRuntimeClass g_CIFMultiLetterSlotRuntimeClass;
