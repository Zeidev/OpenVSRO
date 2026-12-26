#include "CNIFTabButton.h"
#include "CNGFontTexture.h"                     // the embedded text layout (state flags, glyph count)
#include "CTextureCache.h"                      // Acquire / ReleaseCachedTextureByName
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <d3d9.h>                               // IDirect3DTexture9
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x0115DFC8: "CNIFTabButton", sizeof 0x3D4, base CNIFStatic.
SGWndRuntimeClass g_CNIFTabButtonRuntimeClass("CNIFTabButton", CNIFTabButton::CreateObject,
                                              CNIFTabButton::DestroyObject, &g_CNIFStaticRuntimeClass,
                                              sizeof(CNIFTabButton), 0);

// 0xE15F18: the CNIFTabButton message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFTabButton, CNIFWnd)
END_MSGMAP()

namespace
{
    const DWORD FONT_FLAG_SELECTED = CNGFontTexture::STYLE_BOLD;   // a selected tab's caption is bold
    const int   VALIGN_CENTER      = 1;       // CNIFTextBoard::m_layoutValue2
    const float kTextDropPixels    = 3.0f;    // a centred tab text sits this much lower
    const size_t kMinBaseNameChars = 5;       // shorter base names are ignored
}

// 0x479F00
CNIFTabButton::CNIFTabButton()   // : CNIFStatic() (0x481F20)
    : m_nGroupId(0), m_nPageId(-1), m_pTexOn(NULL), m_pTexOff(NULL), m_pTexDisable(NULL),
      m_bSelected(0), m_bLocked(0)
{
}

// 0x47A020 (scalar deleting 0x47A000, CNIFTextBoard thunk 0x47A9D0)
CNIFTabButton::~CNIFTabButton()
{
    m_currentPrimaryTexture = NULL;
    m_savedPrimaryTexture = NULL;
    // (An empty base name changes nothing; the original meant it to release the three textures.)
    SetTextureSetFromBaseName(LString(""));
    // The three cached textures give back the references the tab took.
    if ( m_pTexOn && !m_strOnName.empty() )
        ReleaseCachedTextureByName(m_strOnName);
    if ( m_pTexOff && !m_strOffName.empty() )
        ReleaseCachedTextureByName(m_strOffName);
    if ( m_pTexDisable && !m_strDisableName.empty() )
        ReleaseCachedTextureByName(m_strDisableName);
    // the three names, then ~CNIFStatic / ~CNIFWnd (0x46C690) - implicit.
}

// 0x479E60
CNIFTabButton* CNIFTabButton::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFTabButton));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFTabButton();
}

// 0x479ED0
void CNIFTabButton::DestroyObject(CNIFTabButton* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFTabButton();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x479E40)
void* CNIFTabButton::GetClassMetadataAddress()
{
    return &g_CNIFTabButtonRuntimeClass;
}

// slot 1 (0x479E50): the dword at record+0x0C (0x115DFD4).
INT_PTR CNIFTabButton::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFTabButtonRuntimeClass.pParent;
}

// slot 3 (0x479EF0)
void* CNIFTabButton::GetSharedDispatchMetadata()
{
    return &g_CNIFTabButtonMessageMap;
}

// slot 10 (0x47A1E0)
char CNIFTabButton::OnCreate(int /*nParam*/)
{
    return 1;
}

// slot 17 (0x47A240)
char CNIFTabButton::DispatchInputTree(MSG* pMsg)
{
    if ( pMsg->message != WM_LBUTTONUP )
        return 1;

    CNIFWnd* pParent = static_cast<CNIFWnd*>(GetParent());
    LList<CNIFWnd*>::Type tabs;
    pParent->CollectTabGroup(m_nGroupId, &tabs);
    for ( LList<CNIFWnd*>::Type::iterator it = tabs.begin(); it != tabs.end(); ++it )
    {
        CNIFTabButton* pTab = static_cast<CNIFTabButton*>(*it);
        if ( !pTab->m_bLocked )
        {
            pTab->m_font.ClearMaskSlot(CNGFontTexture::SLOT_NORMAL, FONT_FLAG_SELECTED);
            pTab->m_currentPrimaryTexture = pTab->m_pTexOff;
            pTab->m_font.SelectState(CNGFontTexture::SLOT_NORMAL);
            pTab->m_savedPrimaryTexture = pTab->m_currentPrimaryTexture;
            pTab->m_bSelected = 0;
            pTab->OnContentChanged();
        }
        CGWnd* pPage = static_cast<CGWnd*>(static_cast<CNIFWnd*>(pTab->GetParent())->FindChildById(pTab->m_nPageId));
        if ( pPage )
            pPage->SetVisible(0);
    }

    if ( !m_bLocked )
    {
        m_font.AddMaskSlot(CNGFontTexture::SLOT_NORMAL, FONT_FLAG_SELECTED);
        m_currentPrimaryTexture = m_pTexOn;
        m_font.SelectState(CNGFontTexture::SLOT_NORMAL);
        m_savedPrimaryTexture = m_currentPrimaryTexture;
        m_bSelected = 1;
        OnContentChanged();
    }
    CGWnd* pPage = static_cast<CGWnd*>(pParent->FindChildById(m_nPageId));
    if ( pPage )
        pPage->SetVisible(1);
    BubbleMessage(GetControlId(), 0, NULL, NULL);
    return 1;
}

// slot 42 (0x47A470)
void CNIFTabButton::OnContentChanged()
{
    CNIFStatic::OnContentChanged();
    if ( m_font.HasText() && m_layoutValue2 == VALIGN_CENTER )
    {
        const float fHeight = (float)m_font.GetTextHeight();
        m_fTextTop = (m_fTextBottom + m_fTextTop - fHeight) * 0.5f + kTextDropPixels;
        m_fTextBottom = fHeight + m_fTextTop;
    }
}

// 0x47A950
void CNIFTabButton::SetSelected(unsigned char bSelected)
{
    if ( m_bLocked )
        return;
    if ( bSelected )
    {
        m_font.AddMaskSlot(CNGFontTexture::SLOT_NORMAL, FONT_FLAG_SELECTED);
        m_currentPrimaryTexture = m_pTexOn;
    }
    else
    {
        m_font.ClearMaskSlot(CNGFontTexture::SLOT_NORMAL, FONT_FLAG_SELECTED);
        m_currentPrimaryTexture = m_pTexOff;
    }
    m_font.SelectState(CNGFontTexture::SLOT_NORMAL);
    m_savedPrimaryTexture = m_currentPrimaryTexture;
    m_bSelected = bSelected;
    OnContentChanged();
}

// 0x47A200
void CNIFTabButton::SetActive(unsigned char bActive)
{
    SetSelected(bActive);
    CGWnd* pPage = static_cast<CGWnd*>(static_cast<CNIFWnd*>(GetParent())->FindChildById(m_nPageId));
    if ( pPage )
        pPage->SetVisible(bActive);
}

// 0x47A4E0
void CNIFTabButton::SetTextureSetFromBaseName(LString strBaseName)
{
    if ( strBaseName.size() < kMinBaseNameChars )
        return;

    // "<path>tab_xxx_on.ddj" -> "<path>tab_xxx_"
    const size_t nUnderscore = strBaseName.rfind('_');
    strBaseName = strBaseName.substr(0, nUnderscore + 1);
    LString strOn = strBaseName + "on.ddj";
    LString strOff = strBaseName + "off.ddj";
    LString strDisable = strBaseName + "disable.ddj";

    // Selected: release the old texture, load the new one.
    if ( !m_strOnName.empty() )
    {
        if ( m_pTexOn )
        {
            ReleaseCachedTextureByName(m_strOnName);
            m_currentPrimaryTexture = NULL;
        }
    }
    else if ( m_pTexOn )
    {
        // (The original releases the current primary texture here instead.)
        m_pTexOn->Release();
        m_currentPrimaryTexture = NULL;
    }
    if ( !strOn.empty() )
    {
        m_pTexOn = AcquireCachedTextureByName(strOn);
        m_strOnName.assign(strOn, 0, LString::npos);
        m_bTextureReady = 1;
    }
    else
    {
        m_strOnName.clear();
        m_pTexOn = NULL;
        m_bTextureReady = 0;
    }

    // Normal.
    if ( !m_strOffName.empty() )
    {
        if ( m_pTexOff )
            ReleaseCachedTextureByName(m_strOffName);
    }
    else if ( m_pTexOff )
    {
        m_pTexOff->Release();
    }
    if ( !strOff.empty() )
    {
        m_pTexOff = AcquireCachedTextureByName(strOff);
        m_strOffName.assign(strOff, 0, LString::npos);
    }
    else
    {
        m_strOffName.clear();
        m_pTexOff = NULL;
    }

    // Disabled (falls back to the normal texture's name).
    if ( !m_strDisableName.empty() )
    {
        if ( m_pTexDisable )
            ReleaseCachedTextureByName(m_strDisableName);
    }
    else if ( m_pTexDisable )
    {
        m_pTexDisable->Release();
    }
    if ( !strDisable.empty() )
    {
        m_pTexDisable = AcquireCachedTextureByName(strDisable);
        m_strDisableName.assign(strDisable, 0, LString::npos);
    }
    else
    {
        m_strDisableName.assign(m_strOffName, 0, LString::npos);
        if ( !m_strDisableName.empty() )
        {
            m_pTexDisable = AcquireCachedTextureByName(m_strDisableName);
        }
        else
        {
            m_strDisableName.clear();
            m_pTexDisable = NULL;
        }
    }

    m_currentPrimaryTexture = m_pTexOff;
    m_savedPrimaryTexture = m_pTexOff;
}
