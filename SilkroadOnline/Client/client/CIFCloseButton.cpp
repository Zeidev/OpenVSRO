#include "CIFCloseButton.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE9868 (registered at 0xD6B2F0): "CIFCloseButton", sizeof 0x3D4, base CIFButton.
SGWndRuntimeClass g_CIFCloseButtonRuntimeClass("CIFCloseButton", CIFCloseButton::CreateObject,
                                               CIFCloseButton::DestroyObject, &g_CIFButtonRuntimeClass,
                                               sizeof(CIFCloseButton), 0);

namespace
{
    const char* const s_szNormalTexture  = "interface\\ifcommon\\com_windowclose.ddj";
    const char* const s_szPressedTexture = "interface\\ifcommon\\com_windowclose_press.ddj";
}

// 0x657040
CIFCloseButton::CIFCloseButton()   // : CIFButton() (0x656490)
{
}

// 0x657070 (scalar deleting 0x657120): ~CIFButton (0x656760).
CIFCloseButton::~CIFCloseButton()
{
}

// 0x6570B0
CIFCloseButton* CIFCloseButton::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFCloseButton));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFCloseButton();
}

// 0x657020
void CIFCloseButton::DestroyObject(CIFCloseButton* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFCloseButton();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x657060)
void* CIFCloseButton::GetClassMetadataAddress()
{
    return &g_CIFCloseButtonRuntimeClass;
}

// slot 1 (0x6570A0): the dword at record+0x0C (0xEE9874).
INT_PTR CIFCloseButton::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFCloseButtonRuntimeClass.pParent;
}

// slot 10 (0x657140)
char CIFCloseButton::OnCreate(int nParam)
{
    SetPrimaryTextureName(LString(s_szNormalTexture), 0, 0);   // CTextBoard slot 13
    SetPressedTexture(LString(s_szPressedTexture));
    return CIFButton::OnCreate(nParam);
}
