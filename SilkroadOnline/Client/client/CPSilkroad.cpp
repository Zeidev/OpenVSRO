#include "NavMesh_new/RegionManagerBody.h"   // (winsock2.h before windows.h, as the other CIGIDObject users)
#include "CPSilkroad.h"
#include <new>                                  // placement new
#include "CGlobalObj.h"                         // g_GlobalObj: the crowd flag
#include <math.h>                               // sqrt
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "BSNet/CClassLink.h"                   // CClassLink<T>
#include "SGWndRuntimeClass.h"
#include "CIGIDObject.h"                        // the GID object list and its distance fields
#include "CIFWnd.h"                             // ScaleInterfaceToViewport
#include "CD3DApplication.h"                    // g_fScreenScaleX / g_fScreenScaleY
#include "CGFXMainFrame.h"                      // the main frame (0x0110F7D0): camera position
#include "DistanceIndexes.h"

// 0x00EED84C (registered at 0xD745D0): "CPSilkroad", sizeof 0xE0, base CProcess.
SGWndRuntimeClass g_CPSilkroadRuntimeClass("CPSilkroad", CPSilkroad::CreateObject, CPSilkroad::DestroyObject,
                                           &g_CProcessRuntimeClass, sizeof(CPSilkroad), 0);

class CICharactor;

// The distance indexes (DistanceIndexes.h; constant-initialised, duplicates allowed).
fast_multi_map<DWORD, DWORD> g_distanceToPlayerIndex;    // 0x00EC24C0
fast_multi_map<DWORD, DWORD> g_distanceToCameraIndex;    // 0x00EC24E4


// The renderer's crowd flag (inlined setter 0xBBDB00 on 0x011123CC).

// Runtime-class records (built by the unported class-registration code).
extern SGWndRuntimeClass g_CPSMissionRuntimeClass;   // 0x00EED874  the game process
extern SGWndRuntimeClass g_CICScriptObjRuntimeClass;   // 0x00EF1D8C  CICScriptObj

// --- foreign functions (thiscall members modelled as typed pointers; the first parameter is ECX) ------

namespace
{
    const int   kCrowdCharacterCount = 100;     // g_GlobalObj.m_bManyCharacters from this many characters on
    const DWORD kDistanceIndexLimit  = 10000;
    const float kScriptObjVisibleRange = 600.0f;

    float Distance(const D3DXVECTOR3& a, const D3DXVECTOR3& b)
    {
        float dx = a.x - b.x;
        float dy = a.y - b.y;
        float dz = a.z - b.z;
        return (float)sqrt(dy * dy + dx * dx + dz * dz);
    }
}

// 0x849B30
CPSilkroad::CPSilkroad()   // : CProcess() runs first, then m_resource (0x8B5BA0)
{
    AddTimer(TIMER_DISTANCE_INDEX, DISTANCE_INDEX_INTERVAL_MS);
}

// 0x84A1C0
CPSilkroad* CPSilkroad::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CPSilkroad));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CPSilkroad();
}

// 0x849B00
void CPSilkroad::DestroyObject(CPSilkroad* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CPSilkroad();
        MemCacheFree(pObject);
    }
}

// slot 2 real destructor body (0x849BB0): m_resource (0x8B5AE0), then ~CProcess.
CPSilkroad::~CPSilkroad()
{
}

// slot 0 (0x849BA0)
void* CPSilkroad::GetClassMetadataAddress()
{
    return &g_CPSilkroadRuntimeClass;
}

// slot 1 (0x84A1B0): the dword at record+0x0C (0x00EED858).
INT_PTR CPSilkroad::GetClassMetadataValue()
{
    return (INT_PTR)g_CPSilkroadRuntimeClass.pParent;
}

// slot 5 (0x84A610)
void CPSilkroad::OnTimer(DWORD dwTimerId)
{
    typedef CClassLink<CICharactor> CharLink;
    if ( dwTimerId != TIMER_DISTANCE_INDEX || IsExactKindOf(&g_CPSMissionRuntimeClass) )
        return;

    // Only the camera index is rebuilt here (the game process has CICPlayer rebuild both).
    g_distanceToCameraIndex.Clear();
    D3DXVECTOR3 vCamera = g_pMainFrame->m_Camera.vEye;
    typedef CClassLink<CIGIDObject> GidLink;
    for ( GidLink* pLink = GidLink::IterFirst(); pLink; pLink = GidLink::IterNext() )
    {
        CIGIDObject* pObject = CONTAINING_RECORD(pLink, CIGIDObject, m_gidLink);
        if ( !pObject )
            continue;
        if ( g_distanceToCameraIndex.GetCount() >= kDistanceIndexLimit )
            break;
        pObject->m_fLodDistance = Distance(vCamera, pObject->m_vWorldPos);
        if ( pObject->IsExactKindOf(&g_CICScriptObjRuntimeClass) )
            pObject->m_bVisible = pObject->m_fLodDistance <= kScriptObjVisibleRange;
        DWORD dwKey = (DWORD)(__int64)(pObject->m_fLodDistance * 10.0);
        // A full index takes no more nodes (InsertKey gives NULL).
        if ( fast_multi_map<DWORD, DWORD>::SNode* pNode = g_distanceToCameraIndex.InsertKey(dwKey) )  // 0x84A350
            pNode->value = pObject->m_dwEntityId;
    }
    g_GlobalObj.m_bManyCharacters = CharLink::ms_nCount >= kCrowdCharacterCount;
}

// slot 12 (0x849C60)
void CPSilkroad::UpdateChildrenAndOrder()
{
    // Empty hook (single `retn`).
}

// slot 40 (0x849C20)
void CPSilkroad::ShowQuitDialog()
{
    // Empty hook (single `retn`).
}

// 0x849C70
void ScaleInterfaceToViewport(CIFWnd* pWnd, int bKeepAspect)
{
    RECT rc;   // {x, y, cx, cy}
    pWnd->GetRect(&rc);
    int nX = (int)((double)rc.left * g_fScreenScaleX + 0.5);
    int nWidth = (int)(g_fScreenScaleX * (double)rc.right + 0.5);
    const int nY = (int)((double)rc.top * g_fScreenScaleY + 0.5);
    const int nHeight = (int)(g_fScreenScaleY * (double)rc.bottom + 0.5);
    if ( bKeepAspect )
    {
        const int nExcess = nWidth - 4 * nHeight / 3;
        nX += nExcess / 2;
        nWidth += 2 * (nExcess / -2);
    }
    pWnd->SetPosition(nX, nY);
    pWnd->SetExtentAlias(nWidth, nHeight);
}
