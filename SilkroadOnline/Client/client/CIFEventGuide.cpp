#include "CIFEventGuide.h"
#include "CAlramGuideMgrWnd.h"
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CGlobalDataManager.h"                 // g_GlobalDataManager.GetShownGuideMask
#include "CGEffSoundBody.h"                     // g_pSoundBody
#include "CGInterface.h"
#include "SGWndRuntimeClass.h"
#include "BSLib/BSDebug.h"                      // BSDebugOutput (0x49D640)
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEBE60 (registered at 0xD70C10): "CIFEventGuide", sizeof 0x424, base CIFDecoratedStatic.
SGWndRuntimeClass g_CIFEventGuideRuntimeClass("CIFEventGuide", CIFEventGuide::CreateObject,
                                              CIFEventGuide::DestroyObject, &g_CIFDecoratedStaticRuntimeClass,
                                              sizeof(CIFEventGuide), 0);

// --- foreign (unported) callees ---
// CGInterface::ShowGameGuideTopic: open the game-guide window at topic nState.
// CGInterface (inlined getter): the alarm-guide bar (CAlramGuideMgrWnd, interface control 158).
// The already-shown guide bits come from g_GlobalDataManager.GetShownGuideMask (the original reaches it
// through the forwarder 0x9D4CB0).

namespace
{
    const char* const s_szIcon       = "icon\\etc\\eventguide_1.ddj";
    const char* const s_szDecoration = "icon\\etc\\eventguide_2.ddj";
    const DWORD       PULSE_PERIOD   = 500;
}

// 0x764FF0
CIFEventGuide::CIFEventGuide()   // : CIFDecoratedStatic() (0x634350)
{
    m_nGuideState = 0;
}

// 0x765030 (scalar deleting 0x7651E0, CTextBoard thunk 0x765150)
CIFEventGuide::~CIFEventGuide()
{
    // ~CIFDecoratedStatic (0x634550) - implicit.
}

// 0x765170
CIFEventGuide* CIFEventGuide::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFEventGuide));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFEventGuide();
}

// 0x764FD0
void CIFEventGuide::DestroyObject(CIFEventGuide* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFEventGuide();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x765020)
void* CIFEventGuide::GetClassMetadataAddress()
{
    return &g_CIFEventGuideRuntimeClass;
}

// slot 1 (0x765160): the dword at record+0x0C (0xEEBE6C).
INT_PTR CIFEventGuide::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFEventGuideRuntimeClass.pParent;
}

// slot 10 (0x765200)
char CIFEventGuide::OnCreate(int nParam)
{
    CIFDecoratedStatic::OnCreate(nParam);
    SetPrimaryTextureName(LString(s_szIcon), 0, 0);
    SetDecorationTexture(LString(s_szDecoration));
    SetBlendMode(BLEND_PULSE);
    SetAnimationDuration(PULSE_PERIOD);
    return 1;
}

// slot 41 (0x765090)
void CIFEventGuide::RebuildGeometry()
{
    CIFDecoratedStatic::RebuildGeometry();
    CopyDecorationVertices();
}

// slot 29 (0x765050)
int CIFEventGuide::StubReturnZero29(int /*nFlags*/, int /*x*/, int /*y*/)
{
    g_pCGInterface->ShowGameGuideTopic(m_nGuideState, 1);
    static_cast<CAlramGuideMgrWnd*>(g_pCGInterface->GetAlarmGuideManager())->RemoveGuideWindow(GetControlId());
    return 1;
}

// 0x7650A0
int CIFEventGuide::SetGuideState(int nState)
{
    const __int64 qwBit = (__int64)1 << (nState - 1);
    if ( (g_GlobalDataManager.GetShownGuideMask() & (unsigned __int64)qwBit) != 0 )
    {
        m_nGuideState = nState;
    }
    else
    {
        BSDebugOutput("Not Setted GuideState Call: %d < State : %x >", nState,
                      g_GlobalDataManager.GetShownGuideMask());
        m_nGuideState = 0;
    }

    if ( !m_nGuideState )
        return SetVisible(0);
    if ( !IsVisible() )
        g_pSoundBody->PlayUiSound(L"snd_quest");
    return SetVisible(1);
}
