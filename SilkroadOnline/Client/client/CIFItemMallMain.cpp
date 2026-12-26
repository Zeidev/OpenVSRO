#include "CIFItemMallMain.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0xEEC408 (registered at 0xD724B0): "CIFItemMallMain", sizeof 0x428, base CIFItemMallShop.
SGWndRuntimeClass g_CIFItemMallMainRuntimeClass("CIFItemMallMain", CIFItemMallMain::CreateObject,
                                                CIFItemMallMain::DestroyObject, &g_CIFItemMallShopRuntimeClass,
                                                sizeof(CIFItemMallMain), 0);

namespace
{
    const int   DESCRIPTION_COLOR_SLOT = 5;
    const DWORD DESCRIPTION_COLOR      = 0xFFF2DDA4;

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }
}

// 0x7CB0A0
CIFItemMallMain::CIFItemMallMain()   // : CIFItemMallShop() (0x7CE1E0)
{
}

// 0x7CB0F0: ~CIFItemMallShop (0x7CDFE0).
CIFItemMallMain::~CIFItemMallMain()
{
}

// 0x7CB140
CIFItemMallMain* CIFItemMallMain::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFItemMallMain));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFItemMallMain();
}

// 0x7CB080
void CIFItemMallMain::DestroyObject(CIFItemMallMain* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFItemMallMain();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7CB0D0)
void* CIFItemMallMain::GetClassMetadataAddress()
{
    return &g_CIFItemMallMainRuntimeClass;
}

// slot 1 (0x7CB130): the dword at record+0x0C (0xEEC414).
INT_PTR CIFItemMallMain::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFItemMallMainRuntimeClass.pParent;
}

// slot 10 (0x7CB1D0)
char CIFItemMallMain::OnCreate(int nParam)
{
    CIFItemMallShop::OnCreate(nParam);
    SetShopType(SHOP_TYPE);
    m_resource.CreateControlsFromLayout(LString("ShopMain"), this);
    CreateDescription();
    m_pDescription->SetLayoutValue1(1);
    m_pDescription->SetLayoutValue2(1);
    m_pDescription->FontTexture().SetColorSlot(DESCRIPTION_COLOR_SLOT, DESCRIPTION_COLOR);
    m_pDescription->FontTexture().SelectState(0);
    m_pDescription->SetText(Text(L"UIIT_STT_SILKMALL_MAIN_INTRO"));
    m_resource.FindValueByKey(CONTROL_EXPLAIN, true)->SetText(Text(L"UIIT_STT_SILKMALL_MAIN_EXPLAIN"));
    return 1;
}

// slot 17 (0x7CB110)
char CIFItemMallMain::DispatchInputTree(MSG* /*pMsg*/)
{
    return 1;
}

// slot 49 (0x7CB0E0)
BYTE CIFItemMallMain::HasShopItems()
{
    return 1;
}
