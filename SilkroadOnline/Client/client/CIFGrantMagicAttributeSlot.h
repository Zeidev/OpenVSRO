#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString
#include "CIFSlot.h"

struct SGWndRuntimeClass;

// CIFGrantMagicAttributeSlot (RTTI .?AVCIFGrantMagicAttributeSlot@@): one row of the grant-magic-
// attribute list: a label (control 0 of the layout resinfo\ifgrantmagicattributeslot.txt, section
// "Create") with the attribute's text, and the attribute code behind it. A left release over the row
// reports command 0; selection switches the row picture (interface\guild\gil_bar02_select / _deselect).
// sizeof 0x38C (the factory CreateObject 0x8089E0 allocates 908 bytes). Runtime-class record 0xEEC9C8
// (registered at 0xD73E20, deleter 0x8088B0), base CIFSlot.
//
// Primary vtable 0xDD0E34 (CIFSlot's 49 slots); overrides:
//   0 0x808950 GetClassMetadataAddress   1 0x808970 GetClassMetadataValue   2 0x808A50 ~CIFGrantMagicAttributeSlot
//  10 0x808B70 OnCreate                 17 0x8088D0 DispatchInputTree
// Secondary (CTextBoard, 0xDD0DEC): only slot 0 0x808960 (dtor thunk).
class CIFGrantMagicAttributeSlot : public CIFSlot
{
public:
    // --- CIFSlot slot overrides ---
    // slot 0 (0x808950): the CIFGrantMagicAttributeSlot runtime-class record (0xEEC9C8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x808970): the record's +0x0C dword (0xEEC9D4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x808980 (scalar deleting 0x808A50 frees through MemCacheFree).
    virtual ~CIFGrantMagicAttributeSlot();
    // slot 10 (0x808B70): the layout's children, the label, no code. AL=1.
    virtual char OnCreate(int nParam);
    // slot 17 (0x8088D0): a left release (while the label has a text) reports command 0 with the
    // row's control id. Always handled.
    virtual char DispatchInputTree(MSG* pMsg);

public:
    // 0x808910
    CIFGrantMagicAttributeSlot();

    // 0x8089E0: factory create entry of the runtime-class record: MemCacheAlloc(0x38C) + ctor; NULL
    // when the allocation fails.
    static CIFGrantMagicAttributeSlot* CreateObject();
    // 0x8088B0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFGrantMagicAttributeSlot* pObject);

    // 0x808A70: a copy of the attribute code into *pOut. Returns pOut.
    LWString* GetAttributeCode(LWString* pOut) const;
    // 0x808AB0: the label's text and the attribute code.
    void SetAttributeText(LWString strText, LWString strCode);
    // 0x808BE0: the row picture of the selected / normal state.
    void SetSelected(bool bSelected);

    enum { CONTROL_LABEL = 0 };

public:
    CIFWnd*  m_pLabel;          // +0x36C control 0
    LWString m_strAttribute;    // +0x370 the attribute code

private:
    CIFGrantMagicAttributeSlot(const CIFGrantMagicAttributeSlot&);            // not defined
    CIFGrantMagicAttributeSlot& operator=(const CIFGrantMagicAttributeSlot&); // not defined
};

C_ASSERT(sizeof(CIFGrantMagicAttributeSlot) == 0x38C);
C_ASSERT(offsetof(CIFGrantMagicAttributeSlot, m_pLabel)       == 0x36C);
C_ASSERT(offsetof(CIFGrantMagicAttributeSlot, m_strAttribute) == 0x370);

// 0x00EEC9C8: the CIFGrantMagicAttributeSlot runtime-class record (defined in CIFGrantMagicAttributeSlot.cpp).
extern SGWndRuntimeClass g_CIFGrantMagicAttributeSlotRuntimeClass;
