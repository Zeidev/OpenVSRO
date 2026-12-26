#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "CIFStatic.h"
#include "BSLib/PoolStl.h"    // LList, LWString

struct SGWndRuntimeClass;

// CIFSpin_Option (RTTI .?AVCIFSpin_Option@@; layout resinfo\ifspin_option.txt): the option window's
// value picker: a select bar (opt_selectbar_1 / _2.ddj by style) showing the current entry of a list of
// texts, with a previous (control 1) and a next (control 2) arrow that step through the list and notify
// the parent. The entry adder 0x6F4FE0 is dead in the original (not ported), so the list stays empty in
// the live code. sizeof 0x3AC (the factory CreateObject 0x6F4D80 allocates 940 bytes). Runtime-class
// record 0xEEB118 (registered at 0xD6E310, deleter 0x6F4870), base CIFStatic.
//
// Primary vtable 0xDAC2BC (CIFStatic's slots); overrides:
//   0 0x6F4A20 GetClassMetadataAddress   1 0x6F4A40 GetClassMetadataValue   2 0x6F4B10 ~CIFSpin_Option
//   3 0x6F4890 GetSharedDispatchMetadata 10 0x6F4DF0 OnCreate              11 0x6F49D0 OnDestroy
//  17 0x6F48A0 DispatchInputTree
// Secondary (CTextBoard): only the destructor thunk (0x6F4A30).
// Message map 0xDAC268 (entries 0xEBA858, dynamic initializer 0xD6E320): control 1 -> OnClickPrev
// (0x6F4EF0), control 2 -> OnClickNext (0x6F4F30).
class CIFSpin_Option : public CIFStatic
{
public:
    // --- CIFStatic slot overrides ---
    // slot 0 (0x6F4A20): the CIFSpin_Option runtime-class record (0xEEB118).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6F4A40): the record's +0x0C dword (its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6F49E0 (scalar deleting 0x6F4B10 frees through MemCacheFree).
    virtual ~CIFSpin_Option();
    // slot 3 (0x6F4890): the message map 0xDAC268.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x6F4DF0): the layout, the bar and the two arrows, style 0. (CIFStatic::OnCreate is not called.) AL=1.
    virtual char OnCreate(int nParam);
    // slot 11 (0x6F49D0): the entries dropped; AL=1.
    virtual char OnDestroy();
    // slot 17 (0x6F48A0): every input message is taken (AL=1).
    virtual char DispatchInputTree(MSG* pMsg);

public:
    // 0x6F4A80
    CIFSpin_Option();

    // 0x6F4D80: factory create entry of the runtime-class record: MemCacheAlloc(0x3AC) + ctor; NULL
    // when the allocation fails.
    static CIFSpin_Option* CreateObject();
    // 0x6F4870: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFSpin_Option* pObject);

    enum
    {
        CONTROL_BAR     = 0,
        CONTROL_PREV    = 1,
        CONTROL_NEXT    = 2,
        STYLE_WIDE      = 0,    // opt_selectbar_1.ddj, 176 x 24
        STYLE_NARROW    = 1,    // opt_selectbar_2.ddj, 156 x 24
    };

    // 0x6F4B30 (OnCreate: style 0): the bar picture and width of nStyle; the arrows and the bar placed.
    void SetStyle(int nStyle);

    // --- message-map handlers ---
    // 0x6F4EF0 (control 1): one entry back (not below m_nFirst); the parent notified.
    void OnClickPrev();
    // 0x6F4F30 (control 2): one entry on (not past the last); the parent notified.
    void OnClickNext();

private:
    // 0x6F4E80: the window text is the entry m_nCurrent of the list.
    void RefreshText();

public:
    DWORD                   m_dwReserved380;    // +0x380 (ctor 0)
    int                     m_nCurrent;         // +0x384 the entry shown (ctor 0)
    int                     m_nCount;           // +0x388 the entries (the dead adder counts them; ctor 0)
    int                     m_nFirst;           // +0x38C the lowest entry (ctor 0)
    CIFWnd*                 m_pBar;             // +0x390 control 0
    CIFWnd*                 m_pPrevButton;      // +0x394 control 1
    CIFWnd*                 m_pNextButton;      // +0x398 control 2
    int                     m_nStyle;           // +0x39C STYLE_*
    LList<LWString>::Type   m_listEntries;      // +0x3A0 the texts

private:
    CIFSpin_Option(const CIFSpin_Option&);            // not defined
    CIFSpin_Option& operator=(const CIFSpin_Option&); // not defined
};

C_ASSERT(sizeof(CIFSpin_Option) == 0x3AC);
C_ASSERT(offsetof(CIFSpin_Option, m_nCurrent)    == 0x384);
C_ASSERT(offsetof(CIFSpin_Option, m_nFirst)      == 0x38C);
C_ASSERT(offsetof(CIFSpin_Option, m_pBar)        == 0x390);
C_ASSERT(offsetof(CIFSpin_Option, m_nStyle)      == 0x39C);
C_ASSERT(offsetof(CIFSpin_Option, m_listEntries) == 0x3A0);

// 0xEEB118: the CIFSpin_Option runtime-class record (defined in CIFSpin_Option.cpp).
extern SGWndRuntimeClass g_CIFSpin_OptionRuntimeClass;
