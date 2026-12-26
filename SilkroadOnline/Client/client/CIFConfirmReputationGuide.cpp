#include "CIFConfirmReputationGuide.h"
#include "CIFButton.h"                          // the button (g_CIFButtonRuntimeClass)
#include "CTextStringManager.h"                 // g_TextStringManager: the tooltip text
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE7838 (registered at 0xD65870): "CIFConfirmReputationGuide", sizeof 0x424, base CIFDecoratedStatic.
SGWndRuntimeClass g_CIFConfirmReputationGuideRuntimeClass("CIFConfirmReputationGuide",
                                                          CIFConfirmReputationGuide::CreateObject,
                                                          CIFConfirmReputationGuide::DestroyObject,
                                                          &g_CIFDecoratedStaticRuntimeClass,
                                                          sizeof(CIFConfirmReputationGuide), 0);

// 0xD87600: the CIFConfirmReputationGuide message map {entries 0xEAF6B8}: control 1 MSGSIG 0xC:
// OnReputationButton; the end entry. The handler pointer is stored by the dynamic initializer 0xD65880;
// the dispatcher is CObjChild::DispatchMessageToHandlers (0xB92790).
BEGIN_MSGMAP(CIFConfirmReputationGuide, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 1, 1, MSGSIG_V, CIFConfirmReputationGuide::OnReputationButton)   // 0x5376F0
END_MSGMAP()

namespace
{
    const char* const    s_szButtonTexture = "interface\\ifcommon\\com_grad_icon.ddj";
    const wchar_t* const s_szTooltipKey    = L"UIIT_STT_EGYPT_REPUTATION_ICON_TOOLTIP";
    const int            BUTTON_SIZE       = 40;
}

// 0x537680
CIFConfirmReputationGuide::CIFConfirmReputationGuide()   // : CIFDecoratedStatic() (0x634350)
{
}

// 0x5376B0 (scalar deleting 0x537790, CTextBoard thunk 0x537700)
CIFConfirmReputationGuide::~CIFConfirmReputationGuide()
{
    // ~CIFDecoratedStatic (0x634550) - implicit.
}

// 0x537720
CIFConfirmReputationGuide* CIFConfirmReputationGuide::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFConfirmReputationGuide));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFConfirmReputationGuide();
}

// 0x537650
void CIFConfirmReputationGuide::DestroyObject(CIFConfirmReputationGuide* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFConfirmReputationGuide();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5376A0)
void* CIFConfirmReputationGuide::GetClassMetadataAddress()
{
    return &g_CIFConfirmReputationGuideRuntimeClass;
}

// slot 1 (0x537710): the dword at record+0x0C (0xEE7844).
INT_PTR CIFConfirmReputationGuide::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFConfirmReputationGuideRuntimeClass.pParent;
}

// slot 3 (0x537670)
void* CIFConfirmReputationGuide::GetSharedDispatchMetadata()
{
    return &g_CIFConfirmReputationGuideMessageMap;
}

// slot 10 (0x5377B0)
char CIFConfirmReputationGuide::OnCreate(int nParam)
{
    CIFDecoratedStatic::OnCreate(nParam);
    SetPrimaryTextureName(LString(""), 0, 0);
    SetBlendMode(BLEND_NORMAL);

    RECT rc = { 0, 0, BUTTON_SIZE, BUTTON_SIZE };
    m_pButton = static_cast<CIFButton*>(CGWnd::CreateWnd(this, &g_CIFButtonRuntimeClass, &rc,
                                                         CONTROL_BUTTON, 0));
    m_pButton->SetPrimaryTextureName(LString(s_szButtonTexture), 0, 0);
    LWString strTooltip(g_TextStringManager.GetText(s_szTooltipKey)->c_str());
    m_pButton->SetTooltipText(&strTooltip);
    m_pButton->AddStyle(STYLE_TOOLTIP);
    return 1;
}

// slot 41 (0x5376E0)
void CIFConfirmReputationGuide::RebuildGeometry()
{
    CIFDecoratedStatic::RebuildGeometry();
    CopyDecorationVertices();
}

// slot 43 (0x5376D0)
char CIFConfirmReputationGuide::CloseWindow()
{
    CIFDecoratedStatic::CloseWindow();
    return 1;
}

// 0x5376F0
void CIFConfirmReputationGuide::OnReputationButton()
{
    g_InterfaceNetSender.SendOp74DF(1, 0);
}
