#include "CIFHorizontalScroll.h"
#include "CIFButton.h"
#include "SGWndRuntimeClass.h"
#include "IFDrawHelpers.h"                      // the cached FVF / texture binds, the quad draw,
                                                // RestoreTextureAlphaModes
#include "CRStateMgr.h"                         // g_RStateMgr (0x01112428)
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE9908 (registered at 0xD6B5E0): "CIFHorizontalScroll", sizeof 0x3B8, base CIFScrollBar.
SGWndRuntimeClass g_CIFHorizontalScrollRuntimeClass("CIFHorizontalScroll", CIFHorizontalScroll::CreateObject,
                                                    CIFHorizontalScroll::DestroyObject,
                                                    &g_CIFScrollBarRuntimeClass,
                                                    sizeof(CIFHorizontalScroll), 0);

namespace
{
    const char* const s_szLayout       = "resinfo\\ifhorizontalscroll.txt";
    const char* const s_szLeftTexture  = "interface\\ifcommon\\HScrollup.ddj";
    const char* const s_szRightTexture = "interface\\ifcommon\\HScrolldown.ddj";
    const char* const s_szThumbTexture = "interface\\ifcommon\\HScrollthumb.ddj";

    // One part: the same picture as the normal and the pressed face.
    void SetPartTexture(CIFButton* pPart, const char* pszName)
    {
        pPart->SetPrimaryTextureName(LString(pszName), 0, 0);
        pPart->SetPressedTexture(LString(pszName));
    }
}

// 0x6589B0
CIFHorizontalScroll::CIFHorizontalScroll()   // : CIFScrollBar() (0x658F40)
{
    m_bHorizontal = 1;
}

// 0x6589F0 (scalar deleting 0x658C40, CTextBoard thunk 0x658BB0)
CIFHorizontalScroll::~CIFHorizontalScroll()
{
    // ~CIFScrollBar (0x658F80) - implicit.
}

// 0x658BD0
CIFHorizontalScroll* CIFHorizontalScroll::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFHorizontalScroll));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFHorizontalScroll();
}

// 0x658990
void CIFHorizontalScroll::DestroyObject(CIFHorizontalScroll* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFHorizontalScroll();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6589E0)
void* CIFHorizontalScroll::GetClassMetadataAddress()
{
    return &g_CIFHorizontalScrollRuntimeClass;
}

// slot 1 (0x658BC0): the dword at record+0x0C (0xEE9914).
INT_PTR CIFHorizontalScroll::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFHorizontalScrollRuntimeClass.pParent;
}

// slot 10 (0x658C60)
char CIFHorizontalScroll::OnCreate(int nParam)
{
    CIFScrollBar::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pLeftButton = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_LEFT, true));
    m_pRightButton = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_RIGHT, true));
    m_pThumbButton = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_THUMB, true));
    SetPartTexture(m_pLeftButton, s_szLeftTexture);
    SetPartTexture(m_pRightButton, s_szRightTexture);
    SetPartTexture(m_pThumbButton, s_szThumbTexture);
    m_bHorizontal = 1;
    BindButtons(m_pLeftButton, m_pRightButton, m_pThumbButton);
    return 1;
}

// secondary slot 11 (0x658E30)
void CIFHorizontalScroll::DrawPrimaryTexture()
{
    g_RStateMgr.SetFVF(IFDraw::IF_FVF);
    g_RStateMgr.SetTexture(0, static_cast<IDirect3DBaseTexture9*>(m_currentPrimaryTexture));
    ApplyTextureFactor(0);
    IFDraw::DrawQuadFan(&m_aVertices[0]);
    RestoreTextureAlphaModes();
}
