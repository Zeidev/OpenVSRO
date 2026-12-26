#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString
#include "EngineCommon/MemPool.h"   // CMemPool
#include "CIFWnd.h"
#include "CLinkedScroll.h"
#include "__PML_DATA_OUTPUT.h"

struct SGWndRuntimeClass;
class CPMLLayer;

// CIFPML (RTTI .?AVCIFPML@@, IFPML.cpp): a window that shows a PML markup text (the help bubbles,
// the message boxes' extra texts, the game guide): SetText parses the markup into its document
// (__PML_DATA_OUTPUT) and lays it out into a CPMLLayer drawn inside the client
// area, optionally scrolled by a linked vertical scroll bar. CLinkedScroll at +0x36C. sizeof 0x384
// (the factory CreateObject 0x64A1A0 allocates 900 bytes). Runtime-class record 0xEE9634 (registered
// at 0xD6ADF0, deleter 0x649A20), base CIFWnd.
//
// Primary vtable 0xD9D9EC (CIFWnd's 49 slots + 1 new); overrides:
//   0 0x649AD0 GetClassMetadataAddress   1 0x64A190 GetClassMetadataValue   2 0x64C3B0 ~CIFPML
//  10 0x64C270 OnCreate   13 0x649AE0 DispatchEnabledPhases   36 0x649CB0 OnMouseWheel   45 0x64B720 SetText
//  new: 49 0x649B50 SetFormattedText
// Secondary (CTextBoard) 0xD9D9A4: only slot 0 0x64A180 (dtor thunk).
// CLinkedScroll 0xD9D990: 0 0x649D50 SetScrollBar, 1 0x649D90 OnScrollPos (empty), 2 0x649DA0
//   GetContentExtent, 3 0x649DD0 GetVisibleExtent.
class CIFPML : public CIFWnd, public CLinkedScroll
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x649AD0): the CIFPML runtime-class record (0xEE9634).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x64A190): the record's +0x0C dword (0xEE9640, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x64C300 (scalar deleting 0x64C3B0 frees through MemCacheFree).
    virtual ~CIFPML();
    // slot 10 (0x64C270): the document (from its pool); doubled quotes unescaped. AL=1.
    virtual char OnCreate(int nParam);
    // slot 13 (0x649AE0): CIFWnd's draw, then the layer clipped to the client area (scrolled by the bar's
    // position when scrolling is on).
    virtual int DispatchEnabledPhases();
    // slot 36 (0x649CB0): with a scroll bar: the wheel (per 20 units) scrolls by the bar's line step. 1.
    virtual int OnMouseWheel(int nKeys, int nDelta, int x, int y);
    // slot 45 (0x64B720): the markup pszText parsed into the document and laid out (NULL: no layer). 0
    // without a document or when the markup does not parse.
    virtual char SetText(const wchar_t* pszText);

    // --- new virtual slot 49 ---
    // 0x649B50 (cdecl, varargs): SetText of the printf-style text (4096 wide characters at most). 0
    // without a format or a document.
    virtual char SetFormattedText(const wchar_t* pszFormat, ...);

    // --- CLinkedScroll slot overrides ---
    // slot 0 (0x649D50): links the scroll bar, sets m_bScrollable, and updates the scroll range.
    virtual int SetScrollBar(CIFScrollBar* pScrollBar);
    // slot 1 (0x649D90): nothing (the bar's position is read when drawing).
    virtual void OnScrollPos(int nPos);
    // slot 2 (0x649DA0): the layer's height; 0 without a layer.
    virtual int GetContentExtent();
    // slot 3 (0x649DD0): the window's height.
    virtual int GetVisibleExtent();

public:
    // 0x649A40
    CIFPML();

    // 0x64A1A0: factory create entry of the runtime-class record: MemCacheAlloc(0x384) + ctor; NULL
    // when the allocation fails.
    static CIFPML* CreateObject();
    // 0x649A20: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFPML* pObject);

    // 0x649BE0: the window's width is the layer's width + 2, its height the layer's height.
    void FitToText();
    // 0x649C20 (inline): SetText first strips a quoted, multi-line markup of its quotes.
    void SetQuotedMarkupUnescaping(BYTE bUnescape) { m_bUnescapeQuoted = bUnescape; }
    // 0x649C30: the linked bar's track (the height - 48) and range (the part of the layer below the
    // window).
    void UpdateScrollRange();

private:
    // 0x64A790: the layer given back to its pool.
    void ReleaseLayer();
    // 0x64B2C0: a new layer laid out from the document in the client area with the text board's font,
    // colours and alignment; vertically centred / bottom-aligned.
    void RebuildLayout();
    // 0x64AA30 (stdcall): a markup of more than one line in double quotes loses them and its doubled
    // quotes become single ones.
    static void UnescapeQuotedString(LWString* pstrText);

public:
    BYTE                m_bUnescapeQuoted;      // +0x374 (OnCreate: 1)
    BYTE                m_abyPad375[3];         // +0x375
    __PML_DATA_OUTPUT*  m_pDocument;            // +0x378 OnCreate (g_pmlDocumentPool)
    CPMLLayer*          m_pLayer;               // +0x37C RebuildLayout (g_pmlLayerPool)
    BYTE                m_bScrollable;          // +0x380 the linked bar scrolls the layer (set by the users)
    BYTE                m_abyPad381[3];         // +0x381

private:
    CIFPML(const CIFPML&);            // not defined
    CIFPML& operator=(const CIFPML&); // not defined
};

C_ASSERT(sizeof(CIFPML) == 0x384);
C_ASSERT(offsetof(CIFPML, m_bUnescapeQuoted) == 0x374);
C_ASSERT(offsetof(CIFPML, m_pDocument)       == 0x378);
C_ASSERT(offsetof(CIFPML, m_pLayer)          == 0x37C);
C_ASSERT(offsetof(CIFPML, m_bScrollable)     == 0x380);

// 0x00EE9634: the CIFPML runtime-class record (defined in CIFPML.cpp).
extern SGWndRuntimeClass g_CIFPMLRuntimeClass;
// 0x00EE95E0 (static ctor 0xD6ADB0): the document pool, "PML007" (RTTI CMemPool<...,__PML_DATA_OUTPUT,100,1>;
// defined in CIFPML.cpp).
extern CMemPool<0x504D4C3030370000ui64, __PML_DATA_OUTPUT, 100, 1> g_pmlDocumentPool;
