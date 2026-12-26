#include "CIFCheckBox.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new
#include <d3d9.h>                               // IDirect3DTexture9, D3DSURFACE_DESC

// --- runtime-class record ---
// 0x00EE9848 (registered at 0xD6B2C0): "CIFCheckBox", sizeof 0x370, base CIFWnd.
SGWndRuntimeClass g_CIFCheckBoxRuntimeClass("CIFCheckBox", CIFCheckBox::CreateObject,
                                            CIFCheckBox::DestroyObject, &g_CIFWndRuntimeClass,
                                            sizeof(CIFCheckBox), 0);

namespace
{
    const char* const s_szLayout   = "resinfo\\ifcheckbox.txt";
    const char* const s_szBoxImage = "interface\\ifcommon\\com_checkbutton_off.ddj";
    const BYTE        ALPHA_ENABLED  = 255;
    const BYTE        ALPHA_DISABLED = 128;
}

// 0x656C70
CIFCheckBox::CIFCheckBox()   // : CIFWnd() (0x654520)
{
    m_bChecked = 1;
    m_bEnabled = 1;
}

// 0x656CB0 (scalar deleting 0x656EA0, CTextBoard thunk 0x656E10)
CIFCheckBox::~CIFCheckBox()
{
    // ~CIFWnd (0x653720) - implicit.
}

// 0x656E30
CIFCheckBox* CIFCheckBox::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFCheckBox));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFCheckBox();
}

// 0x656C50
void CIFCheckBox::DestroyObject(CIFCheckBox* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFCheckBox();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x656CA0)
void* CIFCheckBox::GetClassMetadataAddress()
{
    return &g_CIFCheckBoxRuntimeClass;
}

// slot 1 (0x656E20): the dword at record+0x0C (0xEE9854).
INT_PTR CIFCheckBox::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFCheckBoxRuntimeClass.pParent;
}

// slot 10 (0x656F90)
char CIFCheckBox::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    SetPrimaryTextureName(LString(s_szBoxImage), 0, 0);
    return 1;
}

// slot 13 (0x656CD0)
int CIFCheckBox::DispatchEnabledPhases()
{
    return CIFWnd::DispatchEnabledPhases();
}

// slot 17 (0x656CE0)
char CIFCheckBox::DispatchInputTree(MSG* pMsg)
{
    if ( pMsg->message == WM_LBUTTONDOWN )
        return 1;
    if ( pMsg->message != WM_LBUTTONUP )
        return 0;
    if ( m_bEnabled )
    {
        m_bChecked ^= 1;
        m_resource.FindValueByKey(CONTROL_CHECK_MARK, true)->SetVisible(m_bChecked ? 1 : 0);
        BubbleMessage(GetControlId(), CMD_TOGGLED, NULL, NULL);
    }
    return 1;
}

// 0x656D50
void CIFCheckBox::SetChecked(BYTE bChecked)
{
    if ( !m_bEnabled )
        return;
    m_bChecked = bChecked & 1;
    m_resource.FindValueByKey(CONTROL_CHECK_MARK, true)->SetVisible(m_bChecked ? 1 : 0);
}

// 0x656DC0
void CIFCheckBox::SetEnabled(bool bEnabled)
{
    m_bEnabled = bEnabled;
    SetAlpha(bEnabled ? ALPHA_ENABLED : ALPHA_DISABLED);
}

// 0x656EC0
void CIFCheckBox::SetCheckImage(LString strName)
{
    CIFWnd* pMark = m_resource.FindValueByKey(CONTROL_CHECK_MARK, true);
    pMark->SetPrimaryTextureName(strName, 0, 0);
    D3DSURFACE_DESC desc;
    static_cast<IDirect3DTexture9*>(pMark->m_currentPrimaryTexture)->GetLevelDesc(0, &desc);
    pMark->SetExtentAlias(desc.Width, desc.Height);
}
