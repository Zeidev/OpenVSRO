#include "CIFItemMallTrunkExpandBar.h"
#include "CIFStatic.h"
#include "CGFontTexture.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC568 (registered at 0xD72950): "CIFItemMallTrunkExpandBar", sizeof 0x3B0, base CIFWnd.
SGWndRuntimeClass g_CIFItemMallTrunkExpandBarRuntimeClass("CIFItemMallTrunkExpandBar",
                                                          CIFItemMallTrunkExpandBar::CreateObject,
                                                          CIFItemMallTrunkExpandBar::DestroyObject,
                                                          &g_CIFWndRuntimeClass,
                                                          sizeof(CIFItemMallTrunkExpandBar), 0);

namespace
{
    const char* const s_szLayout = "resinfo\\ifitemmalltrunkexpbar.txt";

    enum
    {
        CONTROL_ICON    = 2,
        CONTROL_CAPTION = 3
    };
}

// 0x7D3890
CIFItemMallTrunkExpandBar::CIFItemMallTrunkExpandBar()   // : CIFWnd() (0x654520)
{
    m_pIcon = NULL;
    m_pCaption = NULL;
    m_bExpanded = 0;
    m_bHasRemaining = 0;
}

// 0x7D36D0 (scalar deleting 0x7D3790): the two icon strings are freed, then ~CIFWnd (0x653720).
CIFItemMallTrunkExpandBar::~CIFItemMallTrunkExpandBar()
{
}

// 0x7D3AE0
CIFItemMallTrunkExpandBar* CIFItemMallTrunkExpandBar::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFItemMallTrunkExpandBar));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFItemMallTrunkExpandBar();
}

// 0x7D3B60
void CIFItemMallTrunkExpandBar::DestroyObject(CIFItemMallTrunkExpandBar* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFItemMallTrunkExpandBar();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7D3760)
void* CIFItemMallTrunkExpandBar::GetClassMetadataAddress()
{
    return &g_CIFItemMallTrunkExpandBarRuntimeClass;
}

// slot 1 (0x7D3780): the dword at record+0x0C (0xEEC574).
INT_PTR CIFItemMallTrunkExpandBar::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFItemMallTrunkExpandBarRuntimeClass.pParent;
}

// slot 10 (0x7D3950): CIFWnd's OnCreate is not called.
char CIFItemMallTrunkExpandBar::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pIcon = m_resource.FindValueByKey(CONTROL_ICON, true);
    m_pCaption = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_CAPTION, true));
    SetRemainingSlots(0);
    return 1;
}

// 0x7D3640
void CIFItemMallTrunkExpandBar::SetRemainingSlots(BYTE byRemaining)
{
    if ( byRemaining )
    {
        m_pCaption->SetTextFormatted(g_TextStringManager.GetText(L"UIIT_STT_SILKMALL_REMAIN_INVENTORY")->c_str(),
                                     byRemaining);
        m_bHasRemaining = byRemaining;
    }
    else
    {
        m_pCaption->SetText(g_TextStringManager.GetText(L"UIIT_STT_NONE")->c_str());
        m_bHasRemaining = 0;
    }
}

// 0x7D37B0
void CIFItemMallTrunkExpandBar::SetExpanded(BYTE bExpanded, BYTE byRemaining)
{
    if ( bExpanded )
    {
        FontTexture().SelectState(CGFontTexture::SLOT_NORMAL);
        m_pIcon->SetPrimaryTextureName(m_strIcon, 0, 0);
        SetRemainingSlots(byRemaining);
        m_bExpanded = bExpanded;
    }
    else
    {
        FontTexture().SelectState(CGFontTexture::SLOT_DISABLED);
        m_pIcon->SetPrimaryTextureName(m_strIconDisabled, 0, 0);
        SetRemainingSlots(0);
        m_bExpanded = 0;
    }
}

// 0x7D39D0
void CIFItemMallTrunkExpandBar::SetIconTextures(LString strIcon, LString strIconDisabled)
{
    m_strIcon = strIcon;
    m_strIconDisabled = strIconDisabled;
}
