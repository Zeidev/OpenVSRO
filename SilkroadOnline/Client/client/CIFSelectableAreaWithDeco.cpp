#include "CIFSelectableAreaWithDeco.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE96E0 (registered at 0xD6AF80): "CIFSelectableAreaWithDeco", sizeof 0x3F0, base CIFSelectableArea.
SGWndRuntimeClass g_CIFSelectableAreaWithDecoRuntimeClass("CIFSelectableAreaWithDeco",
                                                          CIFSelectableAreaWithDeco::CreateObject,
                                                          CIFSelectableAreaWithDeco::DestroyObject,
                                                          &g_CIFSelectableAreaRuntimeClass,
                                                          sizeof(CIFSelectableAreaWithDeco), 0);

// 0x64D330
CIFSelectableAreaWithDeco::CIFSelectableAreaWithDeco()   // : CIFSelectableArea() (0x64CD20)
{
}

// 0x64D360 (scalar deleting 0x64D450, CTextBoard thunk 0x64D3C0): ~CIFSelectableArea (0x64D110).
CIFSelectableAreaWithDeco::~CIFSelectableAreaWithDeco()
{
}

// 0x64D3E0
CIFSelectableAreaWithDeco* CIFSelectableAreaWithDeco::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFSelectableAreaWithDeco));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFSelectableAreaWithDeco();
}

// 0x64D310
void CIFSelectableAreaWithDeco::DestroyObject(CIFSelectableAreaWithDeco* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFSelectableAreaWithDeco();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x64D350)
void* CIFSelectableAreaWithDeco::GetClassMetadataAddress()
{
    return &g_CIFSelectableAreaWithDecoRuntimeClass;
}

// slot 1 (0x64D3D0): the dword at record+0x0C (0xEE96EC).
INT_PTR CIFSelectableAreaWithDeco::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFSelectableAreaWithDecoRuntimeClass.pParent;
}

// slot 19 (0x64D380)
void CIFSelectableAreaWithDeco::OnWndMessage(const MSG* pMsg)
{
    if ( m_auxCachedTexture )
    {
        if ( pMsg->message == 0x4009 )          // hover enter: the hover picture
            m_currentPrimaryTexture = m_auxCachedTexture;
        else if ( pMsg->message == 0x400A )     // hover leave: the resting picture
            m_currentPrimaryTexture = m_savedPrimaryTexture;
    }
    CIFSelectableArea::OnWndMessage(pMsg);
}
