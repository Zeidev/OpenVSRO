#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "CIFWnd.h"

struct SGWndRuntimeClass;

// CIFLoading (RTTI .?AVCIFLoading@@): a bare CIFWnd used as a loading cover - it builds no controls
// (OnCreate only accepts) and takes the input only while it is shown. sizeof 0x370 (the factory
// CreateObject 0x660510 allocates 880 bytes): one dword after the CIFWnd part that no code of the
// class touches. Runtime-class record 0xEE9AA8 (registered at 0xD6BBE0, deleter 0x660400), base
// CIFWnd.
//
// Primary vtable 0xDA0A84 (CIFWnd's 49 slots); overrides:
//   0 0x660440 GetClassMetadataAddress   1 0x660500 GetClassMetadataValue   2 0x660580 ~CIFLoading
//  10 0x660470 OnCreate                 17 0x660490 DispatchInputTree
// Secondary (CTextBoard, 0xDA0A3C): only the destructor thunk.
class CIFLoading : public CIFWnd
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x660440): the CIFLoading runtime-class record (0xEE9AA8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x660500): the record's +0x0C dword (0xEE9AB4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x660450 (scalar deleting 0x660580 frees through MemCacheFree).
    virtual ~CIFLoading();
    // slot 10 (0x660470): no controls; accept. (CIFWnd::OnCreate is not called.)
    virtual char OnCreate(int nParam);
    // slot 17 (0x660490): the message is consumed exactly while the window is visible (the cover
    // swallows the input under it); it is not routed to the CIFWnd button hooks.
    virtual char DispatchInputTree(MSG* pMsg);

public:
    // 0x660420
    CIFLoading();

    // 0x660510: factory create entry of the runtime-class record: MemCacheAlloc(0x370) + ctor; NULL
    // when the allocation fails.
    static CIFLoading* CreateObject();
    // 0x660400: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFLoading* pObject);

public:
    DWORD m_dwReserved36C;   // +0x36C never initialised or read by the class

private:
    CIFLoading(const CIFLoading&);            // not defined
    CIFLoading& operator=(const CIFLoading&); // not defined
};

C_ASSERT(offsetof(CIFLoading, m_dwReserved36C) == 0x36C);
C_ASSERT(sizeof(CIFLoading) == 0x370);

// 0x00EE9AA8: the CIFLoading runtime-class record (defined in CIFLoading.cpp).
extern SGWndRuntimeClass g_CIFLoadingRuntimeClass;
