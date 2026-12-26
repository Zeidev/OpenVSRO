#include "CIFServerEventGuide.h"
#include "CGInterface.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC8C8 (registered at 0xD73B20): "CIFServerEventGuide", sizeof 0x420, base CIFDecoratedStatic.
SGWndRuntimeClass g_CIFServerEventGuideRuntimeClass("CIFServerEventGuide", CIFServerEventGuide::CreateObject,
                                                    CIFServerEventGuide::DestroyObject,
                                                    &g_CIFDecoratedStaticRuntimeClass,
                                                    sizeof(CIFServerEventGuide), 0);

// --- foreign (unported) callees ---
// CGInterface (index FocusWindow180): bring interface control 180 (the server-event window) to the front.

namespace
{
    const char* const s_szIcon       = "icon\\etc\\eventwinter_1.ddj";
    const char* const s_szDecoration = "icon\\etc\\eventwinter_2.ddj";
    const DWORD       PULSE_PERIOD   = 500;
}

// 0x7FA540
CIFServerEventGuide::CIFServerEventGuide()   // : CIFDecoratedStatic() (0x634350)
{
}

// 0x7FA570 (scalar deleting 0x7FA650, CTextBoard thunk 0x7FA5C0)
CIFServerEventGuide::~CIFServerEventGuide()
{
    // ~CIFDecoratedStatic (0x634550) - implicit.
}

// 0x7FA5E0
CIFServerEventGuide* CIFServerEventGuide::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFServerEventGuide));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFServerEventGuide();
}

// 0x7FA520
void CIFServerEventGuide::DestroyObject(CIFServerEventGuide* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFServerEventGuide();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7FA560)
void* CIFServerEventGuide::GetClassMetadataAddress()
{
    return &g_CIFServerEventGuideRuntimeClass;
}

// slot 1 (0x7FA5D0): the dword at record+0x0C (0xEEC8D4).
INT_PTR CIFServerEventGuide::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFServerEventGuideRuntimeClass.pParent;
}

// slot 10 (0x7FA670)
char CIFServerEventGuide::OnCreate(int nParam)
{
    CIFDecoratedStatic::OnCreate(nParam);
    SetPrimaryTextureName(LString(s_szIcon), 0, 0);
    SetDecorationTexture(LString(s_szDecoration));
    SetBlendMode(BLEND_PULSE);
    SetAnimationDuration(PULSE_PERIOD);
    return 1;
}

// slot 41 (0x7FA5B0)
void CIFServerEventGuide::RebuildGeometry()
{
    CIFDecoratedStatic::RebuildGeometry();
    CopyDecorationVertices();
}

// slot 29 (0x7FA590)
int CIFServerEventGuide::StubReturnZero29(int /*nFlags*/, int /*x*/, int /*y*/)
{
    g_pCGInterface->FocusServerEventWnd();
    return 1;
}
