#include "CNIFMultiLetterSlot.h"
#include "CNIFMultiLetter.h"                    // the parent list
#include "CNIFCheckBox.h"
#include "CNIFStatic.h"
#include "CGlobalDataManager.h"                 // g_GlobalDataManager (0xEEDF08)
#include "Data/CCharacterData.h"                // CCharacterData::GetRecord (country)
#include "SAllianceGuild.h"
#include "CCharacterDependentData.h"             // g_charDependentData (0xEEEBD8)
#include "SGuildMember.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE88D0 (registered at 0xD68760): "CNIFMultiLetterSlot", sizeof 0x4F4, base CNIFBarWnd.
SGWndRuntimeClass g_CNIFMultiLetterSlotRuntimeClass("CNIFMultiLetterSlot", CNIFMultiLetterSlot::CreateObject,
                                                    CNIFMultiLetterSlot::DestroyObject,
                                                    &g_CNIFBarWndRuntimeClass, sizeof(CNIFMultiLetterSlot), 0);

// 0xD9424C: the CNIFMultiLetterSlot message map (base CNIFWnd's 0xE15F38, entries 0xEB3300): two
// handlers, OnBindControls (0x5CC020) and OnCheckToggled (0x5CB680), stored by the dynamic initializer
// 0xD68770; the dispatcher is CObjChild::DispatchMessageToHandlers (0xB92790).
BEGIN_MSGMAP(CNIFMultiLetterSlot, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFMultiLetterSlot::OnBindControls)   // 0x5CC020
    MSGMAP_ENTRY(0x1, 0x0, 75, 75, MSGSIG_V, CNIFMultiLetterSlot::OnCheckToggled)                  // 0x5CB680
END_MSGMAP()

namespace
{
    enum
    {
        CONTROL_CHECK        = 75,
        CONTROL_KINDRED_ICON = 76,
        CONTROL_NAME         = 341,
    };
}

// 0x5C9100
CNIFMultiLetterSlot::CNIFMultiLetterSlot()   // : CNIFBarWnd() (0x472480)
    : m_dwRecipientId(0)
{
    // m_pCheck / m_pKindredIcon / m_pName are set by OnBindControls.
}

// 0x5C9140 (scalar deleting 0x5C9610, CNIFTextBoard thunk 0x5C9580)
CNIFMultiLetterSlot::~CNIFMultiLetterSlot()
{
    // ~CNIFBarWnd (0x472540) - implicit.
}

// 0x5C95A0
CNIFMultiLetterSlot* CNIFMultiLetterSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFMultiLetterSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFMultiLetterSlot();
}

// 0x5C9050
void CNIFMultiLetterSlot::DestroyObject(CNIFMultiLetterSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFMultiLetterSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5C9130)
void* CNIFMultiLetterSlot::GetClassMetadataAddress()
{
    return &g_CNIFMultiLetterSlotRuntimeClass;
}

// slot 1 (0x5C9590): the dword at record+0x0C.
INT_PTR CNIFMultiLetterSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFMultiLetterSlotRuntimeClass.pParent;
}

// slot 3 (0x5C90F0)
void* CNIFMultiLetterSlot::GetSharedDispatchMetadata()
{
    return &g_CNIFMultiLetterSlotMessageMap;
}

// 0x5CC020
int CNIFMultiLetterSlot::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pCheck       = static_cast<CNIFCheckBox*>(FindChildById(CONTROL_CHECK));
    m_pKindredIcon = static_cast<CNIFStatic*>(FindChildById(CONTROL_KINDRED_ICON));
    m_pName        = static_cast<CNIFStatic*>(FindChildById(CONTROL_NAME));
    m_pCheck->SetVisible(0);
    m_pKindredIcon->SetVisible(0);
    m_pName->SetVisible(0);
    static_cast<CNIFMultiLetter*>(GetParent())->RegisterSlot(this);   // the row's parent
    return 0;
}

// 0x5CB680
void CNIFMultiLetterSlot::OnCheckToggled()
{
    static_cast<CNIFMultiLetter*>(GetParent())->SetRecipientSelected(m_dwRecipientId, m_pCheck->IsChecked() ? 1 : 0);
}

// 0x5C9890
void CNIFMultiLetterSlot::SetAllianceGuild(DWORD dwGuildId, unsigned char bChecked)
{
    m_dwRecipientId = dwGuildId;
    m_pKindredIcon->SetVisible(0);
    if ( !dwGuildId )
    {
        m_pCheck->SetVisible(0);
        m_pName->SetVisible(0);
        return;
    }

    const SAllianceGuild* pGuild =
        g_charDependentData.FindAllianceGuild(dwGuildId);
    m_pName->SetText(pGuild->strName.c_str());
    m_pCheck->SetChecked(bChecked);
    m_pCheck->SetVisible(1);
    m_pName->SetVisible(1);
}

// 0x5CA320
void CNIFMultiLetterSlot::SetGuildMember(DWORD dwMemberId, unsigned char bChecked)
{
    m_dwRecipientId = dwMemberId;
    if ( !dwMemberId )
    {
        m_pCheck->SetVisible(0);
        m_pKindredIcon->SetVisible(0);
        m_pName->SetVisible(0);
        return;
    }

    const SGuildMember* pMember = g_charDependentData.FindGuildMember(dwMemberId);
    LString strKindredIcon;
    CCharacterData* pCharacter = g_GlobalDataManager.FindCharacterDataOnDemand(pMember->dwRefObjId);
    if ( pCharacter )
        strKindredIcon = GetKindredIconPath(pCharacter->GetRecord()->byCountry, 1);

    m_pName->SetText(pMember->strName.c_str());
    m_pCheck->SetChecked(bChecked);
    m_pKindredIcon->SetPrimaryTextureName(strKindredIcon, 0, 0);
    m_pCheck->SetVisible(1);
    m_pKindredIcon->SetVisible(1);
    m_pName->SetVisible(1);
}
