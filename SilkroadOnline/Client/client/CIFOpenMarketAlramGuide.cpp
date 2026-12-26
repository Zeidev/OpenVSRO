#include "CIFOpenMarketAlramGuide.h"
#include "CNInterfaceResource.h"                // g_NInterfaceResource.GetInterface
#include "CGInterface.h"
#include "CNIFOpenMarket.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE7960 (registered at 0xD65B20): "CIFOpenMarketAlramGuide", sizeof 0x420, base CIFDecoratedStatic.
SGWndRuntimeClass g_CIFOpenMarketAlramGuideRuntimeClass("CIFOpenMarketAlramGuide",
                                                        CIFOpenMarketAlramGuide::CreateObject,
                                                        CIFOpenMarketAlramGuide::DestroyObject,
                                                        &g_CIFDecoratedStaticRuntimeClass,
                                                        sizeof(CIFOpenMarketAlramGuide), 0);

// --- foreign (unported) callees ---
// CGInterface::ToggleOpenMarketResources: open (res_ui\open_market_2.2dt) / close (interface 197) the
// open-market window.

namespace
{
    const char* const s_szIcon       = "icon\\etc\\sell_icon_1.ddj";
    const char* const s_szDecoration = "icon\\etc\\sell_icon_2.ddj";
    const DWORD       PULSE_PERIOD   = 500;
    const DWORD       IFID_OPEN_MARKET = 190;   // the NIF interface id of the open-market window
}

// 0x55D840
CIFOpenMarketAlramGuide::CIFOpenMarketAlramGuide()   // : CIFDecoratedStatic() (0x634350)
{
}

// 0x55D870 (scalar deleting 0x55D980, CTextBoard thunk 0x55D8F0)
CIFOpenMarketAlramGuide::~CIFOpenMarketAlramGuide()
{
    // ~CIFDecoratedStatic (0x634550) - implicit.
}

// 0x55D910
CIFOpenMarketAlramGuide* CIFOpenMarketAlramGuide::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFOpenMarketAlramGuide));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFOpenMarketAlramGuide();
}

// 0x55D820
void CIFOpenMarketAlramGuide::DestroyObject(CIFOpenMarketAlramGuide* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFOpenMarketAlramGuide();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x55D860)
void* CIFOpenMarketAlramGuide::GetClassMetadataAddress()
{
    return &g_CIFOpenMarketAlramGuideRuntimeClass;
}

// slot 1 (0x55D900): the dword at record+0x0C (0xEE796C).
INT_PTR CIFOpenMarketAlramGuide::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFOpenMarketAlramGuideRuntimeClass.pParent;
}

// slot 10 (0x55D9A0)
char CIFOpenMarketAlramGuide::OnCreate(int nParam)
{
    CIFDecoratedStatic::OnCreate(nParam);
    SetPrimaryTextureName(LString(s_szIcon), 0, 0);
    SetDecorationTexture(LString(s_szDecoration));
    SetBlendMode(BLEND_PULSE);
    SetAnimationDuration(PULSE_PERIOD);
    return 1;
}

// slot 41 (0x55D8D0)
void CIFOpenMarketAlramGuide::RebuildGeometry()
{
    CIFDecoratedStatic::RebuildGeometry();
    CopyDecorationVertices();
}

// slot 29 (0x55D890)
int CIFOpenMarketAlramGuide::StubReturnZero29(int /*nFlags*/, int /*x*/, int /*y*/)
{
    CNIFOpenMarket* pMarket = static_cast<CNIFOpenMarket*>(g_NInterfaceResource.GetInterface(IFID_OPEN_MARKET));
    g_pCGInterface->ToggleOpenMarketResources(1);
    pMarket->SetStopIconBlink(1);   // inlined 0x5CC570
    return 1;
}

// slot 43 (0x55D8E0)
char CIFOpenMarketAlramGuide::CloseWindow()
{
    g_pCGInterface->ToggleOpenMarketResources(0);
    return 1;
}
