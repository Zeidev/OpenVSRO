#include "CNIFVideoOptionSlot.h"
#include "CNIFOption.h"
#include "CNIFComboBox.h"
#include "SVideoOptionEntry.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EEB158: "CNIFVideoOptionSlot", sizeof 0x358, base CNIFSlot (registered at 0xD6E4A0).
SGWndRuntimeClass g_CNIFVideoOptionSlotRuntimeClass("CNIFVideoOptionSlot", CNIFVideoOptionSlot::CreateObject,
                                                    CNIFVideoOptionSlot::DestroyObject, &g_CNIFSlotRuntimeClass,
                                                    sizeof(CNIFVideoOptionSlot), 0);

// 0xDAC5D4: the CNIFVideoOptionSlot message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFVideoOptionSlot, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFVideoOptionSlot::OnBindControls)          // 0x6F6C50
    MSGMAP_ENTRY(0x2, 0x8070, 217, 217, MSGSIG_V_MESSAGE_HWND, CNIFVideoOptionSlot::OnSelectionChanged)   // 0x6F6CC0
END_MSGMAP()

namespace
{
    // The background of the combo box's drop-down list.
    const DWORD kComboDropDownColor = 0xB4000000;

    CNIFOption* GetOptionWnd(CGWnd* pSlot)
    {
        return static_cast<CNIFOption*>(pSlot->GetParent()->GetParent());
    }
}

// 0x6F6BE0
CNIFVideoOptionSlot::CNIFVideoOptionSlot()   // : CNIFSlot() (0x47F770)
    : m_pEntry(NULL)
{
    // m_pCombo is set by OnBindControls.
}

// 0x6F6C20: ~CNIFSlot (0x47F7C0).
CNIFVideoOptionSlot::~CNIFVideoOptionSlot()
{
}

// 0x6F6E70
CNIFVideoOptionSlot* CNIFVideoOptionSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFVideoOptionSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFVideoOptionSlot();
}

// 0x6F6B90
void CNIFVideoOptionSlot::DestroyObject(CNIFVideoOptionSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFVideoOptionSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6F6C10)
void* CNIFVideoOptionSlot::GetClassMetadataAddress()
{
    return &g_CNIFVideoOptionSlotRuntimeClass;
}

// slot 1 (0x6F6E60): the dword at record+0x0C (0xEEB164).
INT_PTR CNIFVideoOptionSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFVideoOptionSlotRuntimeClass.pParent;
}

// slot 3 (0x6F6BD0)
void* CNIFVideoOptionSlot::GetSharedDispatchMetadata()
{
    return &g_CNIFVideoOptionSlotMessageMap;
}

// slot 10 (0x6F6C40)
char CNIFVideoOptionSlot::OnCreate(int /*nParam*/)
{
    return 1;
}

// 0x6F6C50
int CNIFVideoOptionSlot::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    SetVisible(0);
    SetStyle(CNIFWnd::STYLE_TOOLTIP);
    RequestTailReorder();
    m_pCombo = static_cast<CNIFComboBox*>(FindChildById(CONTROL_COMBO));
    m_pCombo->SetMaxVisibleItems(COMBO_VISIBLE_ROWS);
    m_pCombo->SetLayoutValue1(1);
    GetOptionWnd(this)->AddGraphicsOptionSlot(this);
    return 0;
}

// 0x6F6CC0
void CNIFVideoOptionSlot::OnSelectionChanged(int /*nArg1*/, int /*nArg2*/)
{
    const int nSelection = m_pCombo->GetSelection();   // 0x487470 (inline)
    if ( nSelection == -1 )
    {
        m_pCombo->SetCurrentSelection(0);
        return;
    }
    m_pEntry->bySelection = (BYTE)nSelection;
    CNIFOption* pOption = GetOptionWnd(this);
    if ( m_pEntry->dwKind == KIND_SETTING )
        pOption->UpdateCustomGraphicsPreset();
    else if ( m_pEntry->dwKind == KIND_PRESET )
        pOption->SelectGraphicsPreset((BYTE)nSelection);
}

// 0x6F6D30
void CNIFVideoOptionSlot::RefreshSelection()
{
    if ( m_pEntry )
        static_cast<CNIFComboBox*>(FindChildById(CONTROL_COMBO))->SetSelection(m_pEntry->bySelection);
}

// 0x6F7040
void CNIFVideoOptionSlot::SetOptionData(SVideoOptionEntry* pEntry)
{
    m_pEntry = pEntry;
    if ( !pEntry )
    {
        SetVisible(0);
        return;
    }
    static_cast<CNIFWnd*>(FindChildById(CONTROL_LABEL))->SetText(pEntry->strName.c_str());
    SetVisible(1);
    SetTooltipText(&pEntry->strTooltip);
    CNIFComboBox* pCombo = static_cast<CNIFComboBox*>(FindChildById(CONTROL_COMBO));
    pCombo->ClearItems();
    for ( size_t i = 0; i < pEntry->vecChoices.size(); ++i )
    {
        const LWString strChoice(pEntry->vecChoices.at(i));
        pCombo->AppendItem(strChoice.c_str());
    }
    pCombo->SetMaxVisibleItems((int)pEntry->vecChoices.size());
    pCombo->SetDropDownColor(kComboDropDownColor);
    pCombo->SetSelection(pEntry->bySelection);
}
