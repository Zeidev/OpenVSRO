#include "CIFTradeInfoWndStoreSlot.h"
#include "CIFBarWnd.h"                          // the row bar (g_CIFBarWndRuntimeClass)
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE7B88 (registered at 0xD66040): "CIFTradeInfoWndStoreSlot", sizeof 0x378, base CIFSlot.
SGWndRuntimeClass g_CIFTradeInfoWndStoreSlotRuntimeClass("CIFTradeInfoWndStoreSlot",
                                                         CIFTradeInfoWndStoreSlot::CreateObject,
                                                         CIFTradeInfoWndStoreSlot::DestroyObject,
                                                         &g_CIFSlotRuntimeClass,
                                                         sizeof(CIFTradeInfoWndStoreSlot), 0);

namespace
{
    const char* const s_szBarNormal   = "interface\\ifcommon\\com_bar01_";
    const char* const s_szBarSelected = "interface\\ifcommon\\com_bar01select_";
    const int         ALIGN_CENTRE    = 1;
}

// 0x567120
CIFTradeInfoWndStoreSlot::CIFTradeInfoWndStoreSlot()   // : CIFSlot() (0x64D490)
{
    m_pBar = NULL;
    m_bSelectable = 0;
    m_dwData = 0;
}

// 0x567160 (scalar deleting 0x567730, CTextBoard thunk 0x5675B0)
CIFTradeInfoWndStoreSlot::~CIFTradeInfoWndStoreSlot()
{
    // ~CIFSlot (0x64D4C0) - implicit.
}

// 0x5675D0
CIFTradeInfoWndStoreSlot* CIFTradeInfoWndStoreSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFTradeInfoWndStoreSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFTradeInfoWndStoreSlot();
}

// 0x566F30
void CIFTradeInfoWndStoreSlot::DestroyObject(CIFTradeInfoWndStoreSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFTradeInfoWndStoreSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x567150)
void* CIFTradeInfoWndStoreSlot::GetClassMetadataAddress()
{
    return &g_CIFTradeInfoWndStoreSlotRuntimeClass;
}

// slot 1 (0x5675C0): the dword at record+0x0C (0xEE7B94).
INT_PTR CIFTradeInfoWndStoreSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFTradeInfoWndStoreSlotRuntimeClass.pParent;
}

// slot 10 (0x568AF0)
char CIFTradeInfoWndStoreSlot::OnCreate(int /*nParam*/)
{
    RECT rc;   // {x, y, cx, cy}: the whole slot
    GetRect(&rc);
    rc.left = 0;
    rc.top = 0;
    m_pBar = static_cast<CIFBarWnd*>(CGWnd::CreateWnd(this, &g_CIFBarWndRuntimeClass, &rc, CONTROL_BAR, 0));
    m_pBar->SetPrimaryTextureName(LString(s_szBarNormal), 0, 0);
    return 1;
}

// 0x567FE0
void CIFTradeInfoWndStoreSlot::SetStore(LWString strText, int nAlign, DWORD dwData)
{
    m_pBar->SetText(strText.c_str());
    m_pBar->SetTextAlignment(nAlign, ALIGN_CENTRE);
    m_dwData = dwData;
}

// 0x568B70
char CIFTradeInfoWndStoreSlot::SetSelected(bool bSelected)
{
    if ( !m_bSelectable )
        return 0;
    m_pBar->SetPrimaryTextureName(LString(bSelected ? s_szBarSelected : s_szBarNormal), 0, 0);
    return 1;
}
