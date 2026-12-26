#include "CNIFGameOptionSlot.h"
#include "CNIFOption.h"
#include "CNIFStatic.h"
#include "CNIFCheckBox.h"
#include "CNGFontTexture.h"
#include "SGameOptionEntry.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EEAF98: "CNIFGameOptionSlot", sizeof 0x354, base CNIFSlot (registered at 0xD6DAA0).
SGWndRuntimeClass g_CNIFGameOptionSlotRuntimeClass("CNIFGameOptionSlot", CNIFGameOptionSlot::CreateObject,
                                                   CNIFGameOptionSlot::DestroyObject, &g_CNIFSlotRuntimeClass,
                                                   sizeof(CNIFGameOptionSlot), 0);

// 0xDAAFF8: the CNIFGameOptionSlot message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFGameOptionSlot, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFGameOptionSlot::OnBindControls)   // 0x6EC9F0
    MSGMAP_ENTRY(0x1, 0x0, 201, 201, MSGSIG_V, CNIFGameOptionSlot::OnCheckChanged)                // 0x6ECAD0
END_MSGMAP()

namespace
{
    CNIFOption* GetOptionWnd(CGWnd* pSlot)
    {
        return static_cast<CNIFOption*>(pSlot->GetParent()->GetParent()->GetParent());
    }
}

// 0x6EC980
CNIFGameOptionSlot::CNIFGameOptionSlot()   // : CNIFSlot() (0x47F770)
    : m_pLabel(NULL),
      m_pCheckBox(NULL),
      m_pEntry(NULL)
{
}

// 0x6EC9C0: ~CNIFSlot (0x47F7C0).
CNIFGameOptionSlot::~CNIFGameOptionSlot()
{
}

// 0x6ECDD0
CNIFGameOptionSlot* CNIFGameOptionSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFGameOptionSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFGameOptionSlot();
}

// 0x6EC930
void CNIFGameOptionSlot::DestroyObject(CNIFGameOptionSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFGameOptionSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6EC9B0)
void* CNIFGameOptionSlot::GetClassMetadataAddress()
{
    return &g_CNIFGameOptionSlotRuntimeClass;
}

// slot 1 (0x6ECDC0): the dword at record+0x0C (0xEEAFA4).
INT_PTR CNIFGameOptionSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFGameOptionSlotRuntimeClass.pParent;
}

// slot 3 (0x6EC970)
void* CNIFGameOptionSlot::GetSharedDispatchMetadata()
{
    return &g_CNIFGameOptionSlotMessageMap;
}

// slot 10 (0x6EC9E0)
char CNIFGameOptionSlot::OnCreate(int /*nParam*/)
{
    return 1;
}

// 0x6EC9F0
int CNIFGameOptionSlot::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pLabel    = static_cast<CNIFStatic*>(FindChildById(CONTROL_LABEL));
    m_pCheckBox = static_cast<CNIFCheckBox*>(FindChildById(CONTROL_CHECK_BOX));
    GetOptionWnd(this)->AddGameOptionSlot(this);
    SetVisible(0);
    return 0;
}

// 0x6ECA50
void CNIFGameOptionSlot::SetOptionEnabled(BYTE bEnabled)
{
    SetEnabled(bEnabled != 0);
    m_pCheckBox->SetEnabled(bEnabled != 0);
    m_pLabel->m_font.SelectState(bEnabled ? CNGFontTexture::SLOT_NORMAL : CNGFontTexture::SLOT_DISABLED);
}

// 0x6ECAB0
void CNIFGameOptionSlot::SetChecked(BYTE bChecked)
{
    m_pCheckBox->SetChecked(bChecked);
}

// 0x6ECAD0: the option checks dereference the entry without the first test's NULL check.
void CNIFGameOptionSlot::OnCheckChanged()
{
    if ( m_pEntry )
        m_pEntry->bChecked = m_pCheckBox->m_bChecked;   // 0x482CF0 (inline)
    CNIFOption* pOption = GetOptionWnd(this);
    if ( !pOption )
        return;
    if ( m_pEntry->dwOptionId == 9 || m_pEntry->dwOptionId == 10 )
        pOption->OnGameOptionChanged(0);
    if ( m_pEntry->dwOptionId == 14 || m_pEntry->dwOptionId == 15 )
    {
        SetChecked(1);
        m_pEntry->bChecked = 1;
        pOption->OnGameOptionChanged(m_pEntry->dwOptionId);
    }
}

// 0x6ECF00
void CNIFGameOptionSlot::SetOption(SGameOptionEntry* pEntry)
{
    m_pEntry = pEntry;
    if ( !pEntry )
    {
        SetVisible(0);
        return;
    }
    m_pLabel->SetText(pEntry->strName.c_str());
    // Not in the original (fix): the original 0x6ECF00 calls SetChecked before enabling a reused row.
    SetOptionEnabled(1);
    SetChecked(pEntry->bChecked);
    SetOptionEnabled(pEntry->bEnabled);
    SetVisible(1);
}
