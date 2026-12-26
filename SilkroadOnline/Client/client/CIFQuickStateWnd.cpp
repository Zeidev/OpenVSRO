#include "CIFQuickStateWnd.h"
#include "CIFGauge.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0xEE7A30 (registered at 0xD65C40): "CIFQuickStateWnd", sizeof 0x374, base CIFWnd.
SGWndRuntimeClass g_CIFQuickStateWndRuntimeClass("CIFQuickStateWnd", CIFQuickStateWnd::CreateObject, CIFQuickStateWnd::DestroyObject,
                                   &g_CIFWndRuntimeClass, sizeof(CIFQuickStateWnd), 0);

// 0xD89B38: the CIFQuickStateWnd message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFQuickStateWnd, CIFWnd)
END_MSGMAP()

namespace
{
    const char* const s_szLayout = "resinfo\\ifquickstatewnd.txt";
}

// 0x55E280
CIFQuickStateWnd::CIFQuickStateWnd()   // : CIFWnd() (0x654520)
{
}

// 0x55E2B0: ~CIFWnd (0x653720).
CIFQuickStateWnd::~CIFQuickStateWnd()
{
}

// 0x55E350
CIFQuickStateWnd* CIFQuickStateWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFQuickStateWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFQuickStateWnd();
}

// 0x55E250
void CIFQuickStateWnd::DestroyObject(CIFQuickStateWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFQuickStateWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x55E2A0)
void* CIFQuickStateWnd::GetClassMetadataAddress()
{
    return &g_CIFQuickStateWndRuntimeClass;
}

// slot 1 (0x55E340): the dword at record+0x0C.
INT_PTR CIFQuickStateWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFQuickStateWndRuntimeClass.pParent;
}

// slot 3 (0x55E270)
void* CIFQuickStateWnd::GetSharedDispatchMetadata()
{
    return &g_CIFQuickStateWndMessageMap;
}

// slot 10 (0x55E3E0)
char CIFQuickStateWnd::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pHpGauge = static_cast<CIFGauge*>(m_resource.FindValueByKey(CONTROL_HP_GAUGE, true));
    m_pMpGauge = static_cast<CIFGauge*>(m_resource.FindValueByKey(CONTROL_MP_GAUGE, true));
    m_pHpGauge->m_fCurrent = 0.0f;
    m_pHpGauge->m_fTarget  = 0.0f;
    m_pHpGauge->m_fBase    = 0.0f;
    m_pMpGauge->m_fCurrent = 0.0f;
    m_pMpGauge->m_fTarget  = 0.0f;
    m_pMpGauge->m_fBase    = 0.0f;
    m_pHpGauge->SetPrimaryTextureName(LString("interface\\ifcommon\\quick_hp.ddj"), 0, 0);
    m_pMpGauge->SetPrimaryTextureName(LString("interface\\ifcommon\\quick_mp.ddj"), 0, 0);
    return 1;
}

// 0x55E2D0
void CIFQuickStateWnd::SetPrimaryFill(float fFill)
{
    m_pHpGauge->m_fCurrent = fFill;
    m_pHpGauge->m_fTarget  = fFill;
    m_pHpGauge->m_fBase    = fFill;
}

// 0x55E300
void CIFQuickStateWnd::SetSecondaryFill(float fFill)
{
    m_pMpGauge->m_fCurrent = fFill;
    m_pMpGauge->m_fTarget  = fFill;
    m_pMpGauge->m_fBase    = fFill;
}
