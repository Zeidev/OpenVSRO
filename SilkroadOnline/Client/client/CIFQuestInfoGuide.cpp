#include "CIFQuestInfoGuide.h"
#include "CAlramGuideMgrWnd.h"
#include "CGInterface.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEB868 (registered at 0xD6F9E0): "CIFQuestInfoGuide", sizeof 0x420, base CIFDecoratedStatic.
SGWndRuntimeClass g_CIFQuestInfoGuideRuntimeClass("CIFQuestInfoGuide", CIFQuestInfoGuide::CreateObject,
                                                  CIFQuestInfoGuide::DestroyObject,
                                                  &g_CIFDecoratedStaticRuntimeClass,
                                                  sizeof(CIFQuestInfoGuide), 0);

// --- foreign (unported) callees ---
// CGInterface::ShowQuestInfo: open (1) the quest information window.
// CGInterface (inlined getter): the alarm-guide bar (CAlramGuideMgrWnd, interface control 158).

namespace
{
    const char* const s_szIcon       = "icon\\etc\\qstinfoic_1.ddj";
    const char* const s_szDecoration = "icon\\etc\\qstinfoic_2.ddj";
    const DWORD       PULSE_PERIOD   = 500;
}

// 0x731A00
CIFQuestInfoGuide::CIFQuestInfoGuide()   // : CIFDecoratedStatic() (0x634350)
{
}

// 0x731A30 (scalar deleting 0x731B30, CTextBoard thunk 0x731AA0)
CIFQuestInfoGuide::~CIFQuestInfoGuide()
{
    // ~CIFDecoratedStatic (0x634550) - implicit.
}

// 0x731AC0
CIFQuestInfoGuide* CIFQuestInfoGuide::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFQuestInfoGuide));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFQuestInfoGuide();
}

// 0x7319E0
void CIFQuestInfoGuide::DestroyObject(CIFQuestInfoGuide* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFQuestInfoGuide();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x731A20)
void* CIFQuestInfoGuide::GetClassMetadataAddress()
{
    return &g_CIFQuestInfoGuideRuntimeClass;
}

// slot 1 (0x731AB0): the dword at record+0x0C (0xEEB874).
INT_PTR CIFQuestInfoGuide::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFQuestInfoGuideRuntimeClass.pParent;
}

// slot 10 (0x731B50)
char CIFQuestInfoGuide::OnCreate(int nParam)
{
    CIFDecoratedStatic::OnCreate(nParam);
    SetPrimaryTextureName(LString(s_szIcon), 0, 0);
    SetDecorationTexture(LString(s_szDecoration));
    SetBlendMode(BLEND_PULSE);
    SetAnimationDuration(PULSE_PERIOD);
    return 1;
}

// slot 41 (0x731A50)
void CIFQuestInfoGuide::RebuildGeometry()
{
    CIFDecoratedStatic::RebuildGeometry();
    CopyDecorationVertices();
}

// slot 29 (0x731A60)
int CIFQuestInfoGuide::StubReturnZero29(int /*nFlags*/, int /*x*/, int /*y*/)
{
    g_pCGInterface->ShowQuestInfo(1);
    SetVisible(0);
    static_cast<CAlramGuideMgrWnd*>(g_pCGInterface->GetAlarmGuideManager())->RemoveGuideWindow(GetControlId());
    return 1;
}
