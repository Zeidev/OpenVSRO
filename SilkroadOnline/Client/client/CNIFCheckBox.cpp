#include "CNIFCheckBox.h"
#include "CNIFStatic.h"                         // the check mark (g_CNIFStaticRuntimeClass)
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x0115E0D0 (registered at 0xD64A90): "CNIFCheckBox", sizeof 0x350, base CNIFWnd.
SGWndRuntimeClass g_CNIFCheckBoxRuntimeClass("CNIFCheckBox", CNIFCheckBox::CreateObject,
                                             CNIFCheckBox::DestroyObject, &g_CNIFWndRuntimeClass,
                                             sizeof(CNIFCheckBox), 0);

namespace
{
    enum { CONTROL_CHECK_MARK = 0 };

    const char* const kDefaultBoxTexture = "interface\\ifcommon\\com_checkbutton_off.ddj";
    const char* const kOnSuffix          = "on.ddj";
    const char* const kOffSuffix         = "off.ddj";
    const size_t      kMinNameLength     = 5;      // names of 4 characters or fewer are ignored
    const unsigned char kEnabledAlpha    = 255;
    const unsigned char kDisabledAlpha   = 128;
}

// (inlined into 0x482950)
CNIFCheckBox::CNIFCheckBox()   // : CNIFWnd() (0x46C3D0)
    : m_bChecked(1)
    , m_bEnabled(1)
    , m_pCheckMark(NULL)
{
    m_pad34A[0] = 0;
    m_pad34A[1] = 0;
}

// (inlined into the scalar deleting destructor 0x482A50; CNIFTextBoard thunk 0x483020)
CNIFCheckBox::~CNIFCheckBox()
{
    // ~CNIFWnd (0x46C690) - implicit.
}

// 0x482950
CNIFCheckBox* CNIFCheckBox::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFCheckBox));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFCheckBox();
}

// 0x4829F0
void CNIFCheckBox::DestroyObject(CNIFCheckBox* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFCheckBox();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x482930)
void* CNIFCheckBox::GetClassMetadataAddress()
{
    return &g_CNIFCheckBoxRuntimeClass;
}

// slot 1 (0x482940): the dword at record+0x0C (0x115E0DC).
INT_PTR CNIFCheckBox::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFCheckBoxRuntimeClass.pParent;
}

// slot 10 (0x482AA0)
char CNIFCheckBox::OnCreate(int /*nParam*/)
{
    RECT rc = { 0, 0, 0, 0 };
    m_pCheckMark = static_cast<CNIFStatic*>(CGWnd::CreateWnd(this, &g_CNIFStaticRuntimeClass, &rc,
                                                             CONTROL_CHECK_MARK, 0));
    SetPrimaryTextureName(LString(kDefaultBoxTexture), 0, 0);
    return 1;
}

// slot 13 (0x482B60)
int CNIFCheckBox::DispatchEnabledPhases()
{
    return CNIFWnd::DispatchEnabledPhases();
}

// slot 17 (0x482B70)
char CNIFCheckBox::DispatchInputTree(MSG* pMsg)
{
    if ( pMsg->message == WM_LBUTTONDOWN )
        return 1;
    if ( pMsg->message != WM_LBUTTONUP )
        return 0;
    if ( m_bEnabled )
    {
        const bool bWasChecked = (m_bChecked == 1);
        m_bChecked ^= 1;
        m_pCheckMark->SetVisible(bWasChecked ? 0 : 1);
        BubbleMessage(GetControlId(), 0, NULL, NULL);
    }
    return 1;
}

// slot 21 (0x482D50)
int CNIFCheckBox::SetExtentAlias(int cx, int cy)
{
    CGWndBase::SetExtentAlias(cx, cy);
    RebuildGeometry();
    LayoutBorderWindows();
    OnContentChanged();
    SIZE size;
    GetSize(&size);
    return m_pCheckMark->SetExtentAlias(size.cx, size.cy);
}

// 0x482D00
void CNIFCheckBox::SetEnabled(bool bEnabled)
{
    m_bEnabled = bEnabled ? 1 : 0;
    SetAlpha(bEnabled ? kEnabledAlpha : kDisabledAlpha);
}

// 0x482CB0
void CNIFCheckBox::SetChecked(unsigned char bChecked)
{
    if ( !m_bEnabled )
        return;
    m_bChecked = bChecked & 1;
    m_pCheckMark->SetVisible(m_bChecked ? 1 : 0);
}

// 0x482BD0
void CNIFCheckBox::SetCheckMarkTexture(LString strName)
{
    m_pCheckMark->SetPrimaryTextureName(strName, 0, 0);
    SIZE size;
    GetSize(&size);
    m_pCheckMark->SetExtentAlias(size.cx, size.cy);
}

// secondary slot 13 (0x482DC0)
void CNIFCheckBox::SetPrimaryTextureName(LString nameByValue, int /*option1*/, int /*option2*/)
{
    if ( nameByValue.size() < kMinNameLength )
        return;
    // The prefix up to and including the last '_'.
    nameByValue = nameByValue.substr(0, nameByValue.rfind('_') + 1);
    const LString strOn = nameByValue + kOnSuffix;
    const LString strOff = nameByValue + kOffSuffix;
    CNIFTextBoard::SetPrimaryTextureName(strOff, 0, 0);
    SetCheckMarkTexture(strOn);
}
