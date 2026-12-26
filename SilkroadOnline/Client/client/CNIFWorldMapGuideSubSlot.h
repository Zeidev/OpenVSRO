#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString
#include "CNIFWnd.h"

class CNIFStatic;

// CNIFWorldMapGuideSubSlot (RTTI .?AVCNIFWorldMapGuideSubSlot@@, sriflib): one entry under a category
// of the world map guide (CNIFWorldMapGuide): a background (93), the entry text (60) and a lamp (94)
// lit while the entry is selected. sizeof 0x358 (the factory CreateObject 0x629750 allocates 856
// bytes). Runtime-class record 0xEE939C (registered at 0xD6A3A0), base CNIFWnd.
//
// Primary vtable 0xD99F9C (CNIFWnd's layout); overrides:
//   0 0x629660 GetClassMetadataAddress   1 0x629740 GetClassMetadataValue   2 0x629850 ~CNIFWorldMapGuideSubSlot
//   3 0x629620 GetSharedDispatchMetadata 10 0x629690 OnCreate              30 0x629870 StubReturnZero30
// Secondary (CNIFTextBoard): only the destructor thunk (0x629730).
// Message map 0xD99F44 (no handler of its own).
class CNIFWorldMapGuideSubSlot : public CNIFWnd
{
public:
    // --- CNIFWnd slot overrides ---
    // slot 0 (0x629660): the CNIFWorldMapGuideSubSlot runtime-class record (0xEE939C).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x629740): the record's +0x0C dword (0xEE93A8, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x629670 (scalar deleting 0x629850 frees through MemCacheFree).
    virtual ~CNIFWorldMapGuideSubSlot();
    // slot 3 (0x629620): the message map 0xD99F44.
    virtual void* GetSharedDispatchMetadata();

    // --- message-map handlers ---
    // 0x6296A0: command 0x8065 (the layout is loaded): nothing to bind. 0.
    int OnBindControls(const int* pInfo, const void* pArgument);
    // slot 10 (0x629690): no layout of its own. AL=1.
    virtual char OnCreate(int nParam);
    // slot 30 (0x629870): a click selects the entry. 1.
    virtual int StubReturnZero30(int arg1, int arg2, int arg3);

public:
    // 0x629630
    CNIFWorldMapGuideSubSlot();

    // 0x629750: factory create entry of the runtime-class record: MemCacheAlloc(0x358) + ctor; NULL
    // when the allocation fails.
    static CNIFWorldMapGuideSubSlot* CreateObject();
    // 0x6295C0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFWorldMapGuideSubSlot* pObject);

    // 0x629C70 (CNIFWorldMapGuide): the background, the text strText in dwColor and the hidden lamp.
    void InitializeContents(LWString strText, DWORD dwColor);
    // 0x6296C0: select (the parent hears message 0x2806D, the lamp lights) / deselect the entry.
    void SetSelected(bool bSelected);
    bool IsSelected() const                  { return m_bSelected != 0; }

private:
    enum
    {
        CONTROL_BACKGROUND = 93,
        CONTROL_TEXT       = 60,
        CONTROL_LAMP       = 94,
        MSG_SUBSLOT_SELECTED = 0x2806D,
    };

    CNIFWorldMapGuideSubSlot(const CNIFWorldMapGuideSubSlot&);            // not defined
    CNIFWorldMapGuideSubSlot& operator=(const CNIFWorldMapGuideSubSlot&); // not defined

public:
    CNIFStatic*  m_pBackground;   // +0x348 control 93 (InitializeContents)
    CNIFStatic*  m_pText;         // +0x34C control 60
    CNIFStatic*  m_pLamp;         // +0x350 control 94
    BYTE         m_bSelected;     // +0x354 (ctor 0)
    BYTE         m_pad355[3];
};

C_ASSERT(sizeof(CNIFWorldMapGuideSubSlot) == 0x358);
C_ASSERT(offsetof(CNIFWorldMapGuideSubSlot, m_pBackground) == 0x348);
C_ASSERT(offsetof(CNIFWorldMapGuideSubSlot, m_pText)       == 0x34C);
C_ASSERT(offsetof(CNIFWorldMapGuideSubSlot, m_pLamp)       == 0x350);
C_ASSERT(offsetof(CNIFWorldMapGuideSubSlot, m_bSelected)   == 0x354);

// 0x00EE939C: the CNIFWorldMapGuideSubSlot runtime-class record (defined in CNIFWorldMapGuideSubSlot.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFWorldMapGuideSubSlotRuntimeClass;
