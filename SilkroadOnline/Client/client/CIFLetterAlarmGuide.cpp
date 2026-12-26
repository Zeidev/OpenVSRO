#include "CIFLetterAlarmGuide.h"
#include "CGInterface.h"
#include "CNIFGuildWnd.h"
#include "CNIFCommunityWnd.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEB448 (registered at 0xD6F0A0): "CIFLetterAlarmGuide", sizeof 0x420, base CIFDecoratedStatic.
SGWndRuntimeClass g_CIFLetterAlarmGuideRuntimeClass("CIFLetterAlarmGuide", CIFLetterAlarmGuide::CreateObject,
                                                    CIFLetterAlarmGuide::DestroyObject,
                                                    &g_CIFDecoratedStaticRuntimeClass,
                                                    sizeof(CIFLetterAlarmGuide), 0);

// --- foreign (unported) callees ---
// CGInterface (inlined getters): the community window (NIF interface 176) and its tab window (+0x7A4).
// CGInterface (index ToggleIcon55): icon 55 (the letter alarm) of the alarm-guide bar on / off.

namespace
{
    const char* const s_szIcon       = "icon\\etc\\letteralarm_1.ddj";
    const char* const s_szDecoration = "icon\\etc\\letteralarm_2.ddj";
    const DWORD       PULSE_PERIOD   = 500;
    const int         TAB_LETTER     = 5;
}

// 0x7118B0
CIFLetterAlarmGuide::CIFLetterAlarmGuide()   // : CIFDecoratedStatic() (0x634350)
{
}

// 0x7118E0 (scalar deleting 0x711A20, CTextBoard thunk 0x711990)
CIFLetterAlarmGuide::~CIFLetterAlarmGuide()
{
    // ~CIFDecoratedStatic (0x634550) - implicit.
}

// 0x7119B0
CIFLetterAlarmGuide* CIFLetterAlarmGuide::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFLetterAlarmGuide));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFLetterAlarmGuide();
}

// 0x711890
void CIFLetterAlarmGuide::DestroyObject(CIFLetterAlarmGuide* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFLetterAlarmGuide();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7118D0)
void* CIFLetterAlarmGuide::GetClassMetadataAddress()
{
    return &g_CIFLetterAlarmGuideRuntimeClass;
}

// slot 1 (0x7119A0): the dword at record+0x0C (0xEEB454).
INT_PTR CIFLetterAlarmGuide::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFLetterAlarmGuideRuntimeClass.pParent;
}

// slot 10 (0x711A40)
char CIFLetterAlarmGuide::OnCreate(int nParam)
{
    CIFDecoratedStatic::OnCreate(nParam);
    SetPrimaryTextureName(LString(s_szIcon), 0, 0);
    SetDecorationTexture(LString(s_szDecoration));
    SetBlendMode(BLEND_PULSE);
    SetAnimationDuration(PULSE_PERIOD);
    return 1;
}

// slot 41 (0x711920)
void CIFLetterAlarmGuide::RebuildGeometry()
{
    CIFDecoratedStatic::RebuildGeometry();
    CopyDecorationVertices();
}

// slot 43 (0x711900)
char CIFLetterAlarmGuide::CloseWindow()
{
    CIFDecoratedStatic::CloseWindow();
    g_pCGInterface->ToggleLetterAlarmIcon(0);
    return 1;
}

// slot 29 (0x711930)
int CIFLetterAlarmGuide::StubReturnZero29(int /*nFlags*/, int /*x*/, int /*y*/)
{
    if ( !g_pCGInterface->GetCommunityTabWnd()->IsVisible() )
        static_cast<CNIFGuildWnd*>(g_pCGInterface->GetCommunityWnd())->ToggleCommunityWindow();
    static_cast<CNIFCommunityWnd*>(g_pCGInterface->GetCommunityTabWnd())->OpenCommunityTab(TAB_LETTER);
    return (unsigned char)CloseWindow();
}
