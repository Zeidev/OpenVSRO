#pragma once

#include <stddef.h>           // offsetof
#include "CIFWnd.h"

struct SGWndRuntimeClass;
class CIFComboBox;

// CIFVideoOptionSlot (RTTI .?AVCIFVideoOptionSlot@@, IFOption_Video.cpp): one row of the video page of
// the option window (CIFOption_Video, its parent): a label (0) and a combo box (2) of the choices of
// one graphics setting (resinfo\ifvideooptionslot.txt). A change of the combo tells the page: the
// preset row (kind 1) loads the chosen preset, any other row turns the preset custom. sizeof 0x378 (the
// factory CreateObject 0x6F6EF0 allocates 888 bytes). Runtime-class record 0xEEB178 (registered at
// 0xD6E510, deleter 0x6F6BB0), base CIFWnd.
//
// Primary vtable 0xDAC74C (CIFWnd's 49 slots); overrides:
//   0 0x6F6DA0 GetClassMetadataAddress   1 0x6F6EE0 GetClassMetadataValue   2 0x6F6F80 ~CIFVideoOptionSlot
//   3 0x6F6D60 GetSharedDispatchMetadata 10 0x6F6FA0 OnCreate
// Secondary (CTextBoard, 0xDAC704): only slot 0 0x6F6E40 (dtor thunk).
// Message map 0xDAC5DC (entries 0xEBAAF8.., filled by the dynamic initializer 0xD6E540): 0x806F
// (combo selection) on 2 OnSelectionChanged (0x6F6DD0).
class CIFVideoOptionSlot : public CIFWnd
{
public:
    enum
    {
        CONTROL_LABEL       = 0,
        CONTROL_COMBO       = 2,
    };
    // m_nKind.
    enum
    {
        KIND_SETTING        = 0,    // a single setting: the preset turns custom
        KIND_PRESET         = 1,    // the quality preset
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x6F6DA0): the CIFVideoOptionSlot runtime-class record (0xEEB178).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6F6EE0): the record's +0x0C dword (0xEEB184, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6F6DB0 (scalar deleting 0x6F6F80 frees through MemCacheFree).
    virtual ~CIFVideoOptionSlot();
    // slot 3 (0x6F6D60): the message map 0xDAC5DC.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x6F6FA0): the layout, the label and the combo (5 rows, centred). AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x6F6D70
    CIFVideoOptionSlot();

    // 0x6F6EF0: factory create entry of the runtime-class record: MemCacheAlloc(0x378) + ctor; NULL
    // when the allocation fails.
    static CIFVideoOptionSlot* CreateObject();
    // 0x6F6BB0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFVideoOptionSlot* pObject);

    // 0x6F6E30 (CIFOption_Video::OnCreate): the row kind (KIND_*).
    int SetKind(int nKind) { m_nKind = nKind; return nKind; }

    // --- message-map handlers ---
    // 0x6F6DD0 (0x806F): the combo changed: no selection selects the first entry (and reports it);
    // otherwise the page hears of it by the row kind.
    void OnSelectionChanged(const int* pInfo, const void* pArgument);

public:
    CIFWnd*         m_pLabel;       // +0x36C control 0
    CIFComboBox*    m_pCombo;       // +0x370 control 2
    int             m_nKind;        // +0x374 KIND_* (ctor 0)

private:
    CIFVideoOptionSlot(const CIFVideoOptionSlot&);            // not defined
    CIFVideoOptionSlot& operator=(const CIFVideoOptionSlot&); // not defined
};

C_ASSERT(sizeof(CIFVideoOptionSlot) == 0x378);
C_ASSERT(offsetof(CIFVideoOptionSlot, m_pLabel) == 0x36C);
C_ASSERT(offsetof(CIFVideoOptionSlot, m_pCombo) == 0x370);
C_ASSERT(offsetof(CIFVideoOptionSlot, m_nKind)  == 0x374);

// 0x00EEB178: the CIFVideoOptionSlot runtime-class record (defined in CIFVideoOptionSlot.cpp).
extern SGWndRuntimeClass g_CIFVideoOptionSlotRuntimeClass;
