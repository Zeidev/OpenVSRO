#include "CNIFGuildWarSlot.h"
#include "CNIFStatic.h"
#include "CNIFGuildWar.h"                       // the row's parent
#include "CCharacterDependentData.h"            // g_charDependentData (0xEEEBD8)
#include "SHostileGuildInfo.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE8710 (registered at 0xD67BF0): "CNIFGuildWarSlot", sizeof 0x4F0, base CNIFBarWnd.
SGWndRuntimeClass g_CNIFGuildWarSlotRuntimeClass("CNIFGuildWarSlot", CNIFGuildWarSlot::CreateObject,
                                                 CNIFGuildWarSlot::DestroyObject, &g_CNIFBarWndRuntimeClass,
                                                 sizeof(CNIFGuildWarSlot), 0);

// 0xD91E14: the CNIFGuildWarSlot message map (base CNIFWnd's 0xE15F38, entries 0xEB24B8): one handler,
// OnBindControls (0x5B2FA0), stored by the dynamic initializer 0xD67C00; the dispatcher is
// CObjChild::DispatchMessageToHandlers (0xB92790).
BEGIN_MSGMAP(CNIFGuildWarSlot, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFGuildWarSlot::OnBindControls)   // 0x5B2FA0
END_MSGMAP()

namespace
{
    enum { CONTROL_MARK = 518 };

    const char* const kPlainBarTexture    = "interface\\ifcommon\\com_bar01_Left.ddj";
    const char* const kSelectedBarTexture = "interface\\ifcommon\\com_bar01select_Left.ddj";
}

// 0x5AD860
CNIFGuildWarSlot::CNIFGuildWarSlot()   // : CNIFBarWnd() (0x472480)
    : m_dwGuildId(0)
    , m_bSelected(0)
{
    // m_pMark is set by OnBindControls.
}

// 0x5AD8A0 (scalar deleting 0x5AE230, CNIFTextBoard thunk 0x5AE110)
CNIFGuildWarSlot::~CNIFGuildWarSlot()
{
    // ~CNIFBarWnd (0x472540) - implicit.
}

// 0x5AE130
CNIFGuildWarSlot* CNIFGuildWarSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFGuildWarSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFGuildWarSlot();
}

// 0x5AD730
void CNIFGuildWarSlot::DestroyObject(CNIFGuildWarSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFGuildWarSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5AD890)
void* CNIFGuildWarSlot::GetClassMetadataAddress()
{
    return &g_CNIFGuildWarSlotRuntimeClass;
}

// slot 1 (0x5AE120): the dword at record+0x0C.
INT_PTR CNIFGuildWarSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFGuildWarSlotRuntimeClass.pParent;
}

// slot 3 (0x5AD850)
void* CNIFGuildWarSlot::GetSharedDispatchMetadata()
{
    return &g_CNIFGuildWarSlotMessageMap;
}

// slot 17 (0x5B1880)
char CNIFGuildWarSlot::DispatchInputTree(MSG* pMsg)
{
    if ( pMsg->message == WM_LBUTTONDOWN && m_dwGuildId )
        static_cast<CNIFGuildWar*>(GetParent())->SelectGuild(m_dwGuildId);
    return 1;
}

// 0x5B2FA0
int CNIFGuildWarSlot::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pMark = static_cast<CNIFStatic*>(FindChildById(CONTROL_MARK));
    m_pMark->SetVisible(0);
    static_cast<CNIFGuildWar*>(GetParent())->RegisterGuildSlot(this);
    return 0;
}

// 0x5B0A20
void CNIFGuildWarSlot::UpdateSelection(DWORD dwSelectedGuildId)
{
    if ( m_dwGuildId == dwSelectedGuildId )
    {
        m_bSelected = 1;
        SetPrimaryTextureName(LString(kSelectedBarTexture), 0, 0);
    }
    else
    {
        m_bSelected = 0;
        SetPrimaryTextureName(LString(kPlainBarTexture), 0, 0);
    }
}

// 0x5B0970: the mark (control 518) shows the hostile guild's name of war dwWarId; an empty row hides
// it and takes the plain bar texture (the selection flag is left as it is).
void CNIFGuildWarSlot::SetGuild(DWORD dwWarId)
{
    m_dwGuildId = dwWarId;
    if ( dwWarId )
    {
        m_pMark->SetText(g_charDependentData.FindHostileGuild(dwWarId)->strHostileGuildName.c_str());
        m_pMark->SetVisible(1);
    }
    else
    {
        m_pMark->SetVisible(0);
        SetPrimaryTextureName(LString(kPlainBarTexture), 0, 0);
    }
}
