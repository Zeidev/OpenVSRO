#include "CNIFGuildGrantPowSlot.h"
#include "CNIFCheckBox.h"
#include "CNIFGuildGrantPow.h"
#include "CCharacterDependentData.h"            // g_charDependentData, GetKindredIconPath
#include "SGuildMember.h"
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "Data/CCharacterData.h"                // CCharacterData::GetRecord (country)
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE86B0 (registered at 0xD67960): "CNIFGuildGrantPowSlot", sizeof 0x510, base CNIFBarWnd.
SGWndRuntimeClass g_CNIFGuildGrantPowSlotRuntimeClass("CNIFGuildGrantPowSlot",
                                                      CNIFGuildGrantPowSlot::CreateObject,
                                                      CNIFGuildGrantPowSlot::DestroyObject,
                                                      &g_CNIFBarWndRuntimeClass,
                                                      sizeof(CNIFGuildGrantPowSlot), 0);

// 0xD91A1C: the CNIFGuildGrantPowSlot message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFGuildGrantPowSlot, CNIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 105, 105, MSGSIG_V, CNIFGuildGrantPowSlot::OnCheckBoxClicked)             // 0x5AC490
    MSGMAP_ENTRY(0x1, 0x0, 106, 106, MSGSIG_V, CNIFGuildGrantPowSlot::OnCheckBoxClicked)             // 0x5AC490
    MSGMAP_ENTRY(0x1, 0x0, 107, 107, MSGSIG_V, CNIFGuildGrantPowSlot::OnCheckBoxClicked)             // 0x5AC490
    MSGMAP_ENTRY(0x1, 0x0, 108, 108, MSGSIG_V, CNIFGuildGrantPowSlot::OnCheckBoxClicked)             // 0x5AC490
    MSGMAP_ENTRY(0x1, 0x0, 109, 109, MSGSIG_V, CNIFGuildGrantPowSlot::OnCheckBoxClicked)             // 0x5AC490
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFGuildGrantPowSlot::OnBindControls)   // 0x5AD290
END_MSGMAP()

// 0x5A9B60
CNIFGuildGrantPowSlot::CNIFGuildGrantPowSlot()   // : CNIFBarWnd() (0x472480)
    : m_bEditable(0),
      m_dwMemberId(0),
      m_pdwRights(&m_dwRights),
      m_pName(NULL)
{
    for ( int i = 0; i < 5; ++i )
        m_apRight[i] = NULL;
}

// 0x5A9BD0: nothing of its own; then ~CNIFBarWnd (0x472540).
CNIFGuildGrantPowSlot::~CNIFGuildGrantPowSlot()
{
}

// 0x5AA230
CNIFGuildGrantPowSlot* CNIFGuildGrantPowSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFGuildGrantPowSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFGuildGrantPowSlot();
}

// 0x5A9A80
void CNIFGuildGrantPowSlot::DestroyObject(CNIFGuildGrantPowSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFGuildGrantPowSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5A9BC0)
void* CNIFGuildGrantPowSlot::GetClassMetadataAddress()
{
    return &g_CNIFGuildGrantPowSlotRuntimeClass;
}

// slot 1 (0x5AA220): the dword at record+0x0C (0xEE86BC).
INT_PTR CNIFGuildGrantPowSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFGuildGrantPowSlotRuntimeClass.pParent;
}

// slot 3 (0x5A9B50)
void* CNIFGuildGrantPowSlot::GetSharedDispatchMetadata()
{
    return &g_CNIFGuildGrantPowSlotMessageMap;
}

// 0x5AD290
int CNIFGuildGrantPowSlot::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pKindredIcon = static_cast<CNIFWnd*>(FindChildById(CONTROL_ICON));
    m_pName        = static_cast<CNIFWnd*>(FindChildById(CONTROL_NAME));
    for ( int i = 0; i < 5; ++i )
        m_apRight[i] = static_cast<CNIFCheckBox*>(FindChildById(CONTROL_RIGHT1 + i));
    static_cast<CNIFGuildGrantPow*>(GetParent())->RegisterSlot(this);
    return 0;
}

void CNIFGuildGrantPowSlot::UpdateRightBit(const CNIFCheckBox* pBox, DWORD dwBit)
{
    if ( pBox->IsChecked() )
        *m_pdwRights |= dwBit;
    else
        *m_pdwRights &= ~dwBit;
}

// 0x5AC490: the third right is refused (the box unchecked again, nothing stored) when more than 12
// rows already hold it; otherwise the counter text is refreshed with the count taken before the
// change.
void CNIFGuildGrantPowSlot::OnCheckBoxClicked()
{
    const int nControlId = CGWnd::GetMessageSenderControlId();
    if ( !m_bEditable )
    {
        CNIFCheckBox* pBox = static_cast<CNIFCheckBox*>(FindChildById(nControlId));
        pBox->SetChecked(pBox->IsChecked() ? 0 : 1);
        return;
    }

    switch ( nControlId )
    {
    case CONTROL_RIGHT1: UpdateRightBit(m_apRight[0], 0x01); break;
    case CONTROL_RIGHT2: UpdateRightBit(m_apRight[1], 0x02); break;
    case CONTROL_RIGHT3:
    {
        const BYTE byCount = static_cast<CNIFGuildGrantPow*>(GetParent())->CountCheckedEntries();
        if ( byCount > MAX_RIGHT3_HOLDERS && m_apRight[2]->IsChecked() )
        {
            m_apRight[2]->SetChecked(0);
            return;
        }
        UpdateRightBit(m_apRight[2], 0x04);
        static_cast<CNIFGuildGrantPow*>(GetParent())->ShowPageCounterText(byCount);
        break;
    }
    case CONTROL_RIGHT4: UpdateRightBit(m_apRight[3], 0x08); break;
    case CONTROL_RIGHT5: UpdateRightBit(m_apRight[4], 0x10); break;
    default:             break;
    }
    static_cast<CNIFGuildGrantPow*>(GetParent())->SetStoredFlagsForId(m_dwMemberId, *m_pdwRights);
}

// 0x5AC150: the name label stays shown for an empty row.
void CNIFGuildGrantPowSlot::SetMember(DWORD dwMemberId)
{
    m_dwMemberId = dwMemberId;
    if ( !dwMemberId )
    {
        m_pKindredIcon->SetVisible(0);
        for ( int i = 0; i < 5; ++i )
            m_apRight[i]->SetVisible(0);
        return;
    }

    SGuildMember* pMember = g_charDependentData.FindGuildMember(dwMemberId);
    const LWString strName = pMember->strName;
    const DWORD dwRefObjId = pMember->dwRefObjId;
    *m_pdwRights = static_cast<CNIFGuildGrantPow*>(GetParent())->GetStoredFlagsForId(dwMemberId);

    m_pKindredIcon->SetVisible(1);
    LString strIcon;
    CCharacterData* pCharacter = g_GlobalDataManager.FindCharacterDataOnDemand(dwRefObjId);
    if ( pCharacter )
        strIcon = GetKindredIconPath(pCharacter->GetRecord()->byCountry, 1);
    m_pKindredIcon->SetPrimaryTextureName(strIcon, 0, 0);
    m_pName->SetText(strName.c_str());
    for ( int i = 0; i < 5; ++i )
        m_apRight[i]->SetVisible(1);
    for ( int i = 0; i < 5; ++i )
        m_apRight[i]->SetChecked(0);
    for ( int i = 0; i < 5; ++i )
    {
        if ( *m_pdwRights & (1u << i) )
            m_apRight[i]->SetChecked(1);
    }
}
