#include "CIFSelectableArea.h"
#include "CGFontTexture.h"                      // the text board's state slots
#include "CTextureCache.h"                      // AcquireCachedTextureByName / ReleaseCachedTextureByName
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE96C0 (registered at 0xD6AF50): "CIFSelectableArea", sizeof 0x3F0, base CIFStatic.
SGWndRuntimeClass g_CIFSelectableAreaRuntimeClass("CIFSelectableArea", CIFSelectableArea::CreateObject,
                                                  CIFSelectableArea::DestroyObject, &g_CIFStaticRuntimeClass,
                                                  sizeof(CIFSelectableArea), 0);

namespace
{
    const UINT MSG_HOVER_ENTER = 0x4009;
    const UINT MSG_HOVER_LEAVE = 0x400A;
}

// 0x64CD20: no pictures, empty names, unselected and enabled.
CIFSelectableArea::CIFSelectableArea()   // : CIFStatic() (0x64D5F0)
    : m_pSelectedTexture(NULL),
      m_pUnselectedTexture(NULL),
      m_pDisabledTexture(NULL),
      m_bSelected(0),
      m_bDisabled(0)
{
    // The three names start empty (assigned "" in the original).
}

// 0x64D110 (scalar deleting 0x64D2F0, CTextBoard thunk 0x64CE10): the text board forgets the drawn
// picture, the three state pictures are released (SetStateTextures with three empty names), then the
// names and ~CIFStatic (0x64D690).
CIFSelectableArea::~CIFSelectableArea()
{
    m_currentPrimaryTexture = NULL;
    m_savedPrimaryTexture = NULL;
    SetStateTextures(LString(), LString(), LString());
}

// 0x64D0A0
CIFSelectableArea* CIFSelectableArea::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFSelectableArea));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFSelectableArea();
}

// 0x64CB50
void CIFSelectableArea::DestroyObject(CIFSelectableArea* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFSelectableArea();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x64CE00)
void* CIFSelectableArea::GetClassMetadataAddress()
{
    return &g_CIFSelectableAreaRuntimeClass;
}

// slot 1 (0x64CE20): the dword at record+0x0C (0xEE96CC).
INT_PTR CIFSelectableArea::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFSelectableAreaRuntimeClass.pParent;
}

// slot 17 (0x64CB80)
char CIFSelectableArea::DispatchInputTree(MSG* pMsg)
{
    if ( pMsg->message != WM_LBUTTONDOWN )
        return 0;
    BubbleMessage(GetControlId(), 0, NULL, NULL);
    return 1;
}

// slot 19 (0x64CBB0)
void CIFSelectableArea::OnWndMessage(const MSG* pMsg)
{
    if ( m_auxCachedTexture )
    {
        if ( pMsg->message == MSG_HOVER_ENTER )
            m_currentPrimaryTexture = m_auxCachedTexture;
        else if ( pMsg->message == MSG_HOVER_LEAVE )
            m_currentPrimaryTexture = m_savedPrimaryTexture;
    }
    CIFStatic::OnWndMessage(pMsg);
}

// 0x64CC30
void CIFSelectableArea::SetSelected(BYTE bSelected)
{
    if ( m_bDisabled )
        return;
    if ( bSelected )
    {
        FontTexture().AddMaskSlot(CGFontTexture::SLOT_NORMAL, CGFontTexture::STYLE_BOLD);
        m_currentPrimaryTexture = m_pSelectedTexture;
    }
    else
    {
        FontTexture().ClearMaskSlot(CGFontTexture::SLOT_NORMAL, CGFontTexture::STYLE_BOLD);
        m_currentPrimaryTexture = m_pUnselectedTexture;
    }
    FontTexture().SelectState(CGFontTexture::SLOT_NORMAL);
    m_savedPrimaryTexture = m_currentPrimaryTexture;
    m_bSelected = bSelected;
    OnContentChanged();
}

// 0x64CCB0
void CIFSelectableArea::SetDisabled(BYTE bDisabled)
{
    m_bDisabled = bDisabled;
    if ( bDisabled )
    {
        SetEnabled(0);
        FontTexture().SelectState(CGFontTexture::SLOT_DISABLED);
        m_currentPrimaryTexture = m_pDisabledTexture;
        m_savedPrimaryTexture = m_pDisabledTexture;
        OnContentChanged();
    }
    else
    {
        SetEnabled(1);
        SetSelected(m_bSelected);
    }
}

// The old picture of one state: a named one goes back to the texture cache, an unnamed one is released
// directly.
static void ReleaseStateTexture(IDirect3DTexture9* pTexture, const LString& strName)
{
    if ( !strName.empty() )
    {
        if ( pTexture )
            ReleaseCachedTextureByName(strName);
    }
    else if ( pTexture )
    {
        pTexture->Release();
    }
}

// The picture of a stored state name (none for an empty name).
static IDirect3DTexture9* AcquireNamedTexture(const LString& strName)
{
    if ( strName.empty() )
        return NULL;
    return AcquireCachedTextureByName(strName);
}

// 0x64CE30
void CIFSelectableArea::SetStateTextures(LString strSelected, LString strUnselected, LString strDisabled)
{
    // The selected picture, drawn at once.
    if ( !m_strSelectedTexture.empty() )
    {
        if ( m_pSelectedTexture )
        {
            ReleaseCachedTextureByName(m_strSelectedTexture);
            m_currentPrimaryTexture = NULL;
        }
    }
    else if ( m_pSelectedTexture )
    {
        m_pSelectedTexture->Release();
    }
    if ( !strSelected.empty() )
    {
        m_pSelectedTexture = AcquireCachedTextureByName(strSelected);
        m_strSelectedTexture.assign(strSelected.c_str());
        m_primaryDrawEnabled = 1;
    }
    else
    {
        m_strSelectedTexture.clear();
        m_pSelectedTexture = NULL;
        m_primaryDrawEnabled = 0;
    }

    // The unselected picture.
    ReleaseStateTexture(m_pUnselectedTexture, m_strUnselectedTexture);
    m_strUnselectedTexture.assign(strUnselected, 0, LString::npos);
    m_pUnselectedTexture = AcquireNamedTexture(m_strUnselectedTexture);

    // The disabled picture; none given: the unselected one again.
    ReleaseStateTexture(m_pDisabledTexture, m_strDisabledTexture);
    if ( !strDisabled.empty() )
        m_strDisabledTexture.assign(strDisabled, 0, LString::npos);
    else
        m_strDisabledTexture.assign(m_strUnselectedTexture, 0, LString::npos);
    m_pDisabledTexture = AcquireNamedTexture(m_strDisabledTexture);
}
