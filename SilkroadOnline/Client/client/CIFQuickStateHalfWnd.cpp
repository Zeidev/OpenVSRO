#include "CIFQuickStateHalfWnd.h"
#include "CIFGauge.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0xEE79E8 (registered at 0xD65BE0): "CIFQuickStateHalfWnd", sizeof 0x370, base CIFWnd.
SGWndRuntimeClass g_CIFQuickStateHalfWndRuntimeClass("CIFQuickStateHalfWnd", CIFQuickStateHalfWnd::CreateObject, CIFQuickStateHalfWnd::DestroyObject,
                                   &g_CIFWndRuntimeClass, sizeof(CIFQuickStateHalfWnd), 0);

// 0xD899C4: the CIFQuickStateHalfWnd message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFQuickStateHalfWnd, CIFWnd)
END_MSGMAP()

namespace
{
    const char* const s_szLayout = "resinfo\\ifquickstatehalfwnd.txt";
}

// 0x55E060
CIFQuickStateHalfWnd::CIFQuickStateHalfWnd()   // : CIFWnd() (0x654520)
{
}

// 0x55E090: ~CIFWnd (0x653720).
CIFQuickStateHalfWnd::~CIFQuickStateHalfWnd()
{
}

// 0x55E100
CIFQuickStateHalfWnd* CIFQuickStateHalfWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFQuickStateHalfWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFQuickStateHalfWnd();
}

// 0x55E030
void CIFQuickStateHalfWnd::DestroyObject(CIFQuickStateHalfWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFQuickStateHalfWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x55E080)
void* CIFQuickStateHalfWnd::GetClassMetadataAddress()
{
    return &g_CIFQuickStateHalfWndRuntimeClass;
}

// slot 1 (0x55E0F0): the dword at record+0x0C.
INT_PTR CIFQuickStateHalfWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFQuickStateHalfWndRuntimeClass.pParent;
}

// slot 3 (0x55E050)
void* CIFQuickStateHalfWnd::GetSharedDispatchMetadata()
{
    return &g_CIFQuickStateHalfWndMessageMap;
}

// slot 10 (0x55E190)
char CIFQuickStateHalfWnd::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pHpGauge = static_cast<CIFGauge*>(m_resource.FindValueByKey(CONTROL_HP_GAUGE, true));
    m_pHpGauge->m_fCurrent = 0.0f;
    m_pHpGauge->m_fTarget  = 0.0f;
    m_pHpGauge->m_fBase    = 0.0f;
    m_pHpGauge->SetPrimaryTextureName(LString("interface\\ifcommon\\quick_hp.ddj"), 0, 0);
    return 1;
}

// 0x55E0B0
void CIFQuickStateHalfWnd::SetFill(float fFill)
{
    m_pHpGauge->m_fCurrent = fFill;
    m_pHpGauge->m_fTarget  = fFill;
    m_pHpGauge->m_fBase    = fFill;
}
