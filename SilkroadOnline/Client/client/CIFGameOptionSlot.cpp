#include "CIFGameOptionSlot.h"
#include "CIFOption_Game.h"                     // the page (the parent)
#include "CIFCheckBox.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEAFB8 (registered at 0xD6DB10): "CIFGameOptionSlot", sizeof 0x37C, base CIFWnd.
SGWndRuntimeClass g_CIFGameOptionSlotRuntimeClass("CIFGameOptionSlot", CIFGameOptionSlot::CreateObject,
                                                  CIFGameOptionSlot::DestroyObject, &g_CIFWndRuntimeClass,
                                                  sizeof(CIFGameOptionSlot), 0);

// 0xDAB000: the CIFGameOptionSlot message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFGameOptionSlot, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 11, 11, MSGSIG_V, CIFGameOptionSlot::OnCheckClicked)   // 0x6ECD00
END_MSGMAP()

namespace
{
    const char* const s_szLayout        = "resinfo\\ifgameoptionslot.txt";
    const char* const s_szSectionCreate = "Create";
    const int         FONT_STATE_NORMAL   = 0;
    const int         FONT_STATE_DISABLED = 3;
}

// 0x6ECBC0
CIFGameOptionSlot::CIFGameOptionSlot()   // : CIFWnd() (0x654520)
    : m_pLabel(NULL)
    , m_pText(NULL)
    , m_pCheck(NULL)
    , m_nOptionId(-1)
{
}

// 0x6ECC10 (scalar deleting 0x6ECEE0, CTextBoard thunk 0x6ECDB0): ~CIFWnd (0x653720).
CIFGameOptionSlot::~CIFGameOptionSlot()
{
}

// 0x6ECE50
CIFGameOptionSlot* CIFGameOptionSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFGameOptionSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFGameOptionSlot();
}

// 0x6EC950
void CIFGameOptionSlot::DestroyObject(CIFGameOptionSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFGameOptionSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6ECC00)
void* CIFGameOptionSlot::GetClassMetadataAddress()
{
    return &g_CIFGameOptionSlotRuntimeClass;
}

// slot 1 (0x6ECE40): the dword at record+0x0C (0xEEAFC4).
INT_PTR CIFGameOptionSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFGameOptionSlotRuntimeClass.pParent;
}

// slot 3 (0x6ECBB0)
void* CIFGameOptionSlot::GetSharedDispatchMetadata()
{
    return &g_CIFGameOptionSlotMessageMap;
}

// slot 10 (0x6ED040)
char CIFGameOptionSlot::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString(s_szSectionCreate), this);
    m_pLabel = m_resource.FindValueByKey(CONTROL_LABEL, true);
    m_pText  = m_resource.FindValueByKey(CONTROL_TEXT, true);
    m_pCheck = static_cast<CIFCheckBox*>(m_resource.FindValueByKey(CONTROL_CHECK, true));
    m_pLabel->SetShadow(1);
    m_pText->SetShadow(1);
    SetOptionEnabled(IsOptionEnabled());
    return 1;
}

// 0x6ECC30
void CIFGameOptionSlot::SetOptionEnabled(BYTE bEnabled)
{
    SetEnabled(bEnabled);
    m_pCheck->SetEnabled(bEnabled != 0);
    const int nState = bEnabled ? FONT_STATE_NORMAL : FONT_STATE_DISABLED;
    m_pLabel->FontTexture().SelectState(nState);
    m_pText->FontTexture().SelectState(nState);
}

// 0x6ECCF0
BYTE CIFGameOptionSlot::IsChecked() const
{
    return m_pCheck->IsChecked();
}

// 0x6ECF70
void CIFGameOptionSlot::SetLabels(LWString strLabel, LWString strText)
{
    m_pLabel->SetText(strLabel.c_str());
    m_pText->SetText(strText.c_str());
}

void CIFGameOptionSlot::NotifyDependentOption()
{
    CGWnd* pParent = GetParent();
    if ( pParent && (m_nOptionId == OPTION_DEPENDENCY_A || m_nOptionId == OPTION_DEPENDENCY_B) )
        static_cast<CIFOption_Game*>(pParent)->UpdateDependentOptions();
}

// 0x6ECCB0
void CIFGameOptionSlot::SetChecked(BYTE bChecked)
{
    m_pCheck->SetChecked(bChecked);
    NotifyDependentOption();
}

// 0x6ECD00
void CIFGameOptionSlot::OnCheckClicked()
{
    NotifyDependentOption();
}
