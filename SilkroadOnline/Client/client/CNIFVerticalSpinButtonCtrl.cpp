#include "CNIFVerticalSpinButtonCtrl.h"
#include "CNIFButton.h"                         // the up / down buttons
#include "CNIFStatic.h"                         // the label
#include "CNIFWorldMap.h"                       // the auto-move flags
#include "CNGFontTexture.h"                     // the label's bold style
#include "CNInterfaceResource.h"                // g_NInterfaceResource.GetInterface (the world map)
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE9318 (registered at 0xD6A090): "CNIFVerticalSpinButtonCtrl", sizeof 0x368, base CNIFWnd.
SGWndRuntimeClass g_CNIFVerticalSpinButtonCtrlRuntimeClass("CNIFVerticalSpinButtonCtrl",
                                                           CNIFVerticalSpinButtonCtrl::CreateObject,
                                                           CNIFVerticalSpinButtonCtrl::DestroyObject,
                                                           &g_CNIFWndRuntimeClass,
                                                           sizeof(CNIFVerticalSpinButtonCtrl), 0);

// 0xD98F00: the CNIFVerticalSpinButtonCtrl message map {base map 0xE15F38 (CNIFWnd's), entries
// 0xEB5468}: control 24 code 1 command 0 MSGSIG_V: OnDownButton; control 22 code 1 command 0:
// OnUpButton; the end entry. The handler pointers are stored by the dynamic initializer 0xD6A0A0; the
// dispatcher is CObjChild::DispatchMessageToHandlers (0xB92790).
BEGIN_MSGMAP(CNIFVerticalSpinButtonCtrl, CNIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 24, 24, MSGSIG_V, CNIFVerticalSpinButtonCtrl::OnDownButton)   // 0x60EFC0
    MSGMAP_ENTRY(0x1, 0x0, 22, 22, MSGSIG_V, CNIFVerticalSpinButtonCtrl::OnUpButton)     // 0x60F080
END_MSGMAP()

namespace
{
    enum
    {
        CONTROL_UP_BUTTON   = 22,
        CONTROL_DOWN_BUTTON = 24,
        CONTROL_LABEL       = 27
    };

    // The interface window the handlers reset first (CGInterface's inlined accessor 0x799920).
    const DWORD kWorldMapInterfaceId = 0x1C;

    const char* const kBackgroundTexture = "interface\\store\\str_slot_02.ddj";
    const size_t      kLabelChars        = 8;
}

// 0x60ED40
CNIFVerticalSpinButtonCtrl::CNIFVerticalSpinButtonCtrl()   // : CNIFWnd() (0x46C3D0)
    : m_pDownButton(NULL)
    , m_pUpButton(NULL)
    , m_nMax(1)
    , m_nMin(0)
    , m_nValue(0)
    , m_chUnit(0)
    , m_nFormat(FORMAT_PLAIN)
{
    // m_pLabel is not initialised by the original.
}

// 0x60EDA0 (scalar deleting 0x60EFA0, CNIFTextBoard thunk 0x60EF10)
CNIFVerticalSpinButtonCtrl::~CNIFVerticalSpinButtonCtrl()
{
    // ~CNIFWnd (0x46C690) - implicit.
}

// 0x60EF30
CNIFVerticalSpinButtonCtrl* CNIFVerticalSpinButtonCtrl::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFVerticalSpinButtonCtrl));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFVerticalSpinButtonCtrl();
}

// 0x60ED10
void CNIFVerticalSpinButtonCtrl::DestroyObject(CNIFVerticalSpinButtonCtrl* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFVerticalSpinButtonCtrl();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x60ED90)
void* CNIFVerticalSpinButtonCtrl::GetClassMetadataAddress()
{
    return &g_CNIFVerticalSpinButtonCtrlRuntimeClass;
}

// slot 1 (0x60EF20): the dword at record+0x0C (0xEE9324).
INT_PTR CNIFVerticalSpinButtonCtrl::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFVerticalSpinButtonCtrlRuntimeClass.pParent;
}

// slot 3 (0x60ED30)
void* CNIFVerticalSpinButtonCtrl::GetSharedDispatchMetadata()
{
    return &g_CNIFVerticalSpinButtonCtrlMessageMap;
}

// slot 10 (0x60EDC0)
char CNIFVerticalSpinButtonCtrl::OnCreate(int /*nParam*/)
{
    return 1;
}

// 0x60F210
void CNIFVerticalSpinButtonCtrl::BindControls()
{
    m_pLabel = static_cast<CNIFStatic*>(FindChildById(CONTROL_LABEL));
    m_pLabel->m_font.AddMaskSlot(CNGFontTexture::SLOT_ALL, CNGFontTexture::STYLE_BOLD);
    m_pDownButton = static_cast<CNIFButton*>(FindChildById(CONTROL_DOWN_BUTTON));
    m_pUpButton = static_cast<CNIFButton*>(FindChildById(CONTROL_UP_BUTTON));
    SetPrimaryTextureName(LString(kBackgroundTexture), 0, 0);
    wchar_t szValue[kLabelChars];
    swprintf_s(szValue, kLabelChars, L"%d", m_nValue + 1);
    m_pLabel->SetText(szValue);
    UpdateLabel();
}

// 0x60EDD0
void CNIFVerticalSpinButtonCtrl::UpdateLabel()
{
    wchar_t szValue[kLabelChars];
    if ( m_nFormat == FORMAT_UNIT_BEFORE )
        swprintf_s(szValue, kLabelChars, L"%c%d", m_chUnit, m_nValue + 1);
    else if ( m_nFormat == FORMAT_UNIT_AFTER )
        swprintf_s(szValue, kLabelChars, L"%d%c", m_nValue + 1, m_chUnit);
    else
        swprintf_s(szValue, kLabelChars, L"%d", m_nValue + 1);
    m_pLabel->SetText(szValue);
}

void CNIFVerticalSpinButtonCtrl::EndWorldMapPendingState()
{
    // The original fetches the window three times (once per accessor).
    CNIFWorldMap* pWorldMap = static_cast<CNIFWorldMap*>(g_NInterfaceResource.GetInterface(kWorldMapInterfaceId));
    if ( pWorldMap->IsAutoMovePending() )
    {
        pWorldMap->SetAutoMoveSuspended(1);
        pWorldMap->SetAutoMovePending(0);
    }
}

// 0x60EFC0
void CNIFVerticalSpinButtonCtrl::OnDownButton()
{
    EndWorldMapPendingState();
    if ( m_nValue > m_nMin )
    {
        --m_nValue;
        UpdateLabel();
        s_pMessageSender = NULL;
        BubbleMessageToParent(GetControlId(), 0, NULL, NULL);
        m_pDownButton->SetEnabled(m_nValue > m_nMin);
        if ( m_nValue < m_nMax )
            m_pUpButton->SetEnabled(true);
    }
}

// 0x60F080
void CNIFVerticalSpinButtonCtrl::OnUpButton()
{
    EndWorldMapPendingState();
    if ( m_nValue < m_nMax )
    {
        ++m_nValue;
        UpdateLabel();
        s_pMessageSender = NULL;
        BubbleMessageToParent(GetControlId(), 0, NULL, NULL);
        m_pUpButton->SetEnabled(m_nValue < m_nMax);
        if ( m_nValue > m_nMin )
            m_pDownButton->SetEnabled(true);
    }
}
