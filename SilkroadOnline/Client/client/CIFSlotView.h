#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LList, LString, LWString
#include "CIFWnd.h"

struct SGWndRuntimeClass;
class CIFStatic;

// CIFSlotView (RTTI .?AVCIFSlotView@@): a window that lays its slot windows out one under another
// (one column: the view grows with them) or in a grid of m_nColumns columns, below an optional header
// strip (CreateHeader: a CIFStatic band with a caption). The new item mall's item information pages
// stack their rows in it. sizeof 0x3A8 (the factory CreateObject 0x62D020 allocates 936 bytes).
// Runtime-class record 0xEE942C (registered at 0xD6A500, deleter 0x62CED0), base CIFWnd. No message map
// of its own (slot 3 is CIFWnd's).
//
// Primary vtable 0xD9A59C (CIFWnd's 49 slots); overrides:
//   0 0x62CF50 GetClassMetadataAddress   1 0x62CF70 GetClassMetadataValue   2 0x62CF80 ~CIFSlotView
//  10 0x62CEF0 OnCreate                 12 0x62D2E0 UpdateChildrenAndOrder 14 0x62D320 OnPhaseMiddle
// Secondary (CTextBoard, 0xD9A554): only slot 0 0x62CF60 (dtor thunk).
class CIFSlotView : public CIFWnd
{
public:
    typedef LList<CIFWnd*>::Type SlotList;

    // --- CIFWnd slot overrides ---
    // slot 0 (0x62CF50): the CIFSlotView runtime-class record (0xEE942C).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x62CF70): the record's +0x0C dword (0xEE9438, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x62CF10 (scalar deleting 0x62CF80 frees through MemCacheFree).
    virtual ~CIFSlotView();
    // slot 10 (0x62CEF0): accept. AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x62D2E0): the slots' own update (CGWndBase's, not virtual).
    virtual void UpdateChildrenAndOrder();
    // slot 14 (0x62D320): draw the header, then every slot (CGWndBase::DispatchEnabledPhases, not
    // virtual).
    virtual int OnPhaseMiddle();

public:
    // 0x62CFA0
    CIFSlotView();

    // 0x62D020: factory create entry of the runtime-class record: MemCacheAlloc(0x3A8) + ctor; NULL
    // when the allocation fails.
    static CIFSlotView* CreateObject();
    // 0x62CED0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFSlotView* pObject);

    // 0x62D090: the header strip: the view grows by 20 pixels, a CIFStatic band (control 0x7FFFFFFF,
    // picture strTexture) over its top with the caption strText 10 pixels in (control 0x8FFFFFFF,
    // horizontal alignment nAlign, the band's font style without bold).
    void CreateHeader(const LWString& strText, int nAlign, LString strTexture);
    // 0x62D370: place the slots again: one column stacks them under the header (the view takes their
    // height); a grid puts them at their cell (header not counted).
    void LayoutSlots();
    // 0x62D5D0: one column from now on: pWnd (shown) goes right under pAfter (NULL: under the view's
    // rect) at the left edge or, with bRightAlign, the right edge; the view grows by its height. FALSE
    // when pAfter is not a slot of this view.
    BOOL InsertStackedWindow(CIFWnd* pWnd, CIFWnd* pAfter, BOOL bRightAlign);
    // 0x62D800: pWnd goes into the next grid cell (under the header) and the view's height ends below
    // it. FALSE for NULL. nUnused is not read.
    BOOL AddSlot(CIFWnd* pWnd, INT_PTR nUnused);
    // 0x62DA60: pWnd hidden and taken out; the slots placed again.
    void RemoveSlot(CIFWnd* pWnd);

public:
    UINT        m_nColumns;             // +0x36C the grid width (InsertStackedWindow: 1; not set by the
                                        //        ctor)
    CIFStatic*  m_pHeader;              // +0x370 CreateHeader's band
    SlotList    m_listSlots;            // +0x374 (size +0x37C)
    BYTE        m_abyUnused380[0x28];   // +0x380 no live code reads or writes them

private:
    CIFSlotView(const CIFSlotView&);            // not defined
    CIFSlotView& operator=(const CIFSlotView&); // not defined
};

C_ASSERT(sizeof(CIFSlotView) == 0x3A8);
C_ASSERT(offsetof(CIFSlotView, m_nColumns)  == 0x36C);
C_ASSERT(offsetof(CIFSlotView, m_pHeader)   == 0x370);
C_ASSERT(offsetof(CIFSlotView, m_listSlots) == 0x374);

// 0x00EE942C: the CIFSlotView runtime-class record (defined in CIFSlotView.cpp).
extern SGWndRuntimeClass g_CIFSlotViewRuntimeClass;
