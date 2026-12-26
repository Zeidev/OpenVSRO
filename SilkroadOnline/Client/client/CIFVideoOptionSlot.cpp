#include "CIFVideoOptionSlot.h"
#include "CIFOption_Video.h"                    // the page (the parent)
#include "CIFComboBox.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEB178 (registered at 0xD6E510): "CIFVideoOptionSlot", sizeof 0x378, base CIFWnd.
SGWndRuntimeClass g_CIFVideoOptionSlotRuntimeClass("CIFVideoOptionSlot", CIFVideoOptionSlot::CreateObject,
                                                   CIFVideoOptionSlot::DestroyObject, &g_CIFWndRuntimeClass,
                                                   sizeof(CIFVideoOptionSlot), 0);

// 0xDAC5DC: the CIFVideoOptionSlot message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFVideoOptionSlot, CIFWnd)
    MSGMAP_ENTRY(0x2, 0x806F, 2, 2, MSGSIG_V_MESSAGE_HWND, CIFVideoOptionSlot::OnSelectionChanged)   // 0x6F6DD0
END_MSGMAP()

namespace
{
    const char* const s_szLayout        = "resinfo\\ifvideooptionslot.txt";
    const char* const s_szSectionCreate = "Create";
    const int         COMBO_ROWS        = 5;
    const int         COMBO_TEXT_LAYOUT = 1;
}

// 0x6F6D70
CIFVideoOptionSlot::CIFVideoOptionSlot()   // : CIFWnd() (0x654520)
    : m_nKind(KIND_SETTING)
{
    // m_pLabel / m_pCombo are set by OnCreate.
}

// 0x6F6DB0 (scalar deleting 0x6F6F80, CTextBoard thunk 0x6F6E40): ~CIFWnd (0x653720).
CIFVideoOptionSlot::~CIFVideoOptionSlot()
{
}

// 0x6F6EF0
CIFVideoOptionSlot* CIFVideoOptionSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFVideoOptionSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFVideoOptionSlot();
}

// 0x6F6BB0
void CIFVideoOptionSlot::DestroyObject(CIFVideoOptionSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFVideoOptionSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6F6DA0)
void* CIFVideoOptionSlot::GetClassMetadataAddress()
{
    return &g_CIFVideoOptionSlotRuntimeClass;
}

// slot 1 (0x6F6EE0): the dword at record+0x0C (0xEEB184).
INT_PTR CIFVideoOptionSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFVideoOptionSlotRuntimeClass.pParent;
}

// slot 3 (0x6F6D60)
void* CIFVideoOptionSlot::GetSharedDispatchMetadata()
{
    return &g_CIFVideoOptionSlotMessageMap;
}

// slot 10 (0x6F6FA0)
char CIFVideoOptionSlot::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString(s_szSectionCreate), this);
    m_pLabel = m_resource.FindValueByKey(CONTROL_LABEL, true);
    m_pCombo = static_cast<CIFComboBox*>(m_resource.FindValueByKey(CONTROL_COMBO, true));
    m_pCombo->SetMaxVisibleItems(COMBO_ROWS);
    m_pCombo->SetLayoutValue1(COMBO_TEXT_LAYOUT);
    return 1;
}

// 0x6F6DD0
void CIFVideoOptionSlot::OnSelectionChanged(const int* /*pInfo*/, const void* /*pArgument*/)
{
    const int nSelection = m_pCombo->GetSelection();
    if ( nSelection == -1 )
    {
        m_pCombo->SetCurrentSelection(0);
        return;
    }
    CIFOption_Video* pPage = static_cast<CIFOption_Video*>(GetParent());
    if ( m_nKind == KIND_SETTING )
        pPage->DetectCustomQuality();
    else if ( m_nKind == KIND_PRESET )
        pPage->SelectQualityPreset((BYTE)nSelection);
}
