#include "CIFDurabilityErr.h"
#include "CIFDecoratedStatic.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class records ---
// 0x00EECAB4 (registered at 0xD74080): "CIFDurabilityErr", sizeof 0x3BC, base CIFWnd.
SGWndRuntimeClass g_CIFDurabilityErrRuntimeClass("CIFDurabilityErr", CIFDurabilityErr::CreateObject,
                                                 CIFDurabilityErr::DestroyObject, &g_CIFWndRuntimeClass,
                                                 sizeof(CIFDurabilityErr), 0);

namespace
{
    const char* const s_szDurabilityErrLayout = "resinfo\\ifdurabilityerr.txt";

    const DWORD STYLE_TOOLTIP = 0x80;   // CIFWnd style: hovering shows the tooltip
}

// 0x811F40
CIFDurabilityErr::CIFDurabilityErr()   // : CIFWnd() (0x654520)
{
    // m_errors: the list head node (0x811E30) - constructed by the member.
    // m_dwCurrentIndex is first set by OnCreate.
}

// 0x811E70 (scalar deleting 0x811F00, CTextBoard thunk 0x811EC0)
CIFDurabilityErr::~CIFDurabilityErr()
{
    // m_errors cleared and its head node freed (0x811CF0 + CPoolAlloc::Deallocate) by the member;
    // ~CIFWnd (0x653720) - implicit.
}

// 0x811FC0
CIFDurabilityErr* CIFDurabilityErr::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFDurabilityErr));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFDurabilityErr();
}

// 0x811B30
void CIFDurabilityErr::DestroyObject(CIFDurabilityErr* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFDurabilityErr();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x811EB0)
void* CIFDurabilityErr::GetClassMetadataAddress()
{
    return &g_CIFDurabilityErrRuntimeClass;
}

// slot 1 (0x811ED0): the dword at record+0x0C (0xEECAC0).
INT_PTR CIFDurabilityErr::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFDurabilityErrRuntimeClass.pParent;
}

// slot 5 (0x811B70)
void CIFDurabilityErr::OnTimer(DWORD /*dwTimerId*/)
{
}

// slot 12 (0x811B50)
void CIFDurabilityErr::UpdateChildrenAndOrder()
{
}

// slot 13 (0x811B60)
int CIFDurabilityErr::DispatchEnabledPhases()
{
    return CIFWnd::DispatchEnabledPhases();
}

// slot 10 (0x812030)
char CIFDurabilityErr::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szDurabilityErrLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    for ( int i = 0; i < ICON_COUNT; ++i )
    {
        CIFDecoratedStatic* pIcon = static_cast<CIFDecoratedStatic*>(m_resource.FindValueByKey(i, true));
        m_apIcons[i] = pIcon;
        pIcon->SetCellGrid(0);
        pIcon->SetFlag39D(1);
        pIcon->AddStyle(STYLE_TOOLTIP);
    }
    m_dwCurrentIndex = 0;
    return 1;
}

// 0x811B80
void CIFDurabilityErr::SetWarningState(int nFrame)
{
    for ( int i = 0; i < ICON_COUNT; ++i )
    {
        if ( !m_apIcons[i]->IsVisible() )
            continue;
        m_apIcons[i]->SetDecorationProgress(m_adwSlotError[i] ? nFrame : 0);
    }
}
