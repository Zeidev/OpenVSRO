#include "NavMesh_new/RegionManagerBody.h"   // IRegionManager / g_pRegionManager (winsock2.h before windows.h)
#include "CGWorld.h"
#include <new>                                  // placement new
#include <stdio.h>                              // sprintf_s
#include <d3d9.h>                               // D3DRS_ZENABLE
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "SGWndRuntimeClass.h"
#include "CGFXMainFrame.h"                      // g_pMainFrame (its camera)
#include "CRStateMgr.h"                         // g_RStateMgr (0x01112428): the render-state cache
#include "Landscape/MapEngine/SWorld.h"

// 0x0110AFC0 (registered at 0xD78A7D): "CGWorld", sizeof 0x34, base CGObj.
SGWndRuntimeClass g_CGWorldRuntimeClass("CGWorld", CGWorld::CreateObject, CGWorld::DestroyObject,
                                        &g_CGObjRuntimeClass, sizeof(CGWorld), 0);

CGWorld* g_pGWorld = NULL;   // 0x0110F810

// --- foreign objects and functions (unported; typed externs) -------------------------------------
extern WORD       g_wOriginRegionId;      // 0x00EEF68C the region the local character is in

namespace
{
    // Region ids: low byte x, high byte z; bit 15 marks a dungeon region (no neighbours).
    const WORD kDungeonRegionFlag = 0x8000;
    const WORD kNoRegion = 0xFFFF;

    // The region dx / dz cells away from wRegionId (each byte wraps on its own).
    WORD NeighbourRegionId(WORD wRegionId, int dx, int dz)
    {
        BYTE byX = (BYTE)((wRegionId & 0xFF) + dx);
        return (WORD)((((wRegionId >> 8) + dz) << 8) | byX);
    }
}

// 0xAA1F80
CGWorld::CGWorld()   // : CGObj(), m_vecLoadedRegions()
{
    g_pGWorld = this;
    m_wCenterRegionId = kNoRegion;
}

// 0xAA16D0
CGWorld::~CGWorld()
{
    g_pGWorld = NULL;
    // m_vecLoadedRegions frees its buffer; the regions stay loaded in the region manager.
}

// 0xAA2120
CGWorld* CGWorld::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CGWorld));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CGWorld();
}

// 0xAA1000
void CGWorld::DestroyObject(CGWorld* pObject)
{
    if ( pObject )
        delete pObject;   // scalar deleting destructor (slot 2), flags 1
}

// slot 0 (0xAA1710)
void* CGWorld::GetClassMetadataAddress()
{
    return &g_CGWorldRuntimeClass;
}

// slot 1 (0xAA1720): the dword at record+0x0C (0x0110AFCC).
INT_PTR CGWorld::GetClassMetadataValue()
{
    return (INT_PTR)g_CGWorldRuntimeClass.pParent;
}

// slot 7 (0xAA1020)
bool CGWorld::Initialize(int /*nUnused*/)
{
    return true;
}

// slot 8 (0xAA1FE0)
char CGWorld::UnloadRegions()
{
    for ( LVector<WORD>::Type::iterator it = m_vecLoadedRegions.begin(); it != m_vecLoadedRegions.end(); ++it )
        g_pRegionManager->ReleaseRegion(*it, false);   // slot 6
    m_vecLoadedRegions.clear();
    return 1;
}

// slot 9 (0xAA2280)
void CGWorld::UpdateLoadedRegions()
{
    WORD wRegionId = g_wOriginRegionId;
    if ( m_wCenterRegionId != wRegionId )
    {
        DWORD dwStart = GetTickCount();
        m_wCenterRegionId = wRegionId;
        for ( LVector<WORD>::Type::iterator it = m_vecLoadedRegions.begin(); it != m_vecLoadedRegions.end();
              ++it )
        {
            g_pRegionManager->ReleaseRegion(*it, false);   // slot 6
        }
        m_vecLoadedRegions.clear();
        DWORD dwReleaseTime = GetTickCount() - dwStart;

        dwStart = GetTickCount();
        int nLoaded = 0;
        if ( !(m_wCenterRegionId & kDungeonRegionFlag) )
        {
            for ( int dz = -1; dz <= 1; ++dz )
            {
                for ( int dx = -1; dx <= 1; ++dx )
                {
                    WORD wNeighbour = NeighbourRegionId(m_wCenterRegionId, dx, dz);
                    if ( g_pRegionManager->LoadRegion(wNeighbour, false) )   // slot 5
                    {
                        m_vecLoadedRegions.push_back(wNeighbour);
                        ++nLoaded;
                    }
                }
            }
        }
        else if ( g_pRegionManager->LoadRegion(wRegionId, false) )
        {
            m_vecLoadedRegions.push_back(wRegionId);
            nLoaded = 1;
        }
        DWORD dwLoadTime = GetTickCount() - dwStart;

        dwStart = GetTickCount();
        if ( nLoaded )
            g_pRegionManager->VisitMeshes();   // slot 3
        // The timing trace ("release, load, visit") is stripped in the shipped exe; only the
        // formatting is left.
        char szTimes[256];
        sprintf_s(szTimes, sizeof(szTimes), "R(%d),A(%d),L(%d)", dwReleaseTime, dwLoadTime, GetTickCount() - dwStart);
    }

    g_World.UpdateWorld(&g_pMainFrame->m_Camera);   // slot 4
}

// slot 10 (0xAA2070)
int CGWorld::Render()
{
    g_RStateMgr.SetRenderState(D3DRS_ZENABLE, TRUE);
    return g_World.Draw(0);   // slot 5
}

// 0xAA1030
float CGWorld::GetRegionLightFactor(WORD wRegionId, const Vector3* pPos)
{
    if ( wRegionId & kDungeonRegionFlag )
        return 1.0f;
    return g_World.GetRegionLightFactor(wRegionId, pPos);   // slot 41
}

// 0xAA2190
void CGWorld::LoadRegionWithNeighbours(WORD wRegionId, bool bNeighbours)
{
    if ( g_pRegionManager->LoadRegion(wRegionId, true) )   // slot 5
        m_vecLoadedRegions.push_back(wRegionId);

    if ( bNeighbours && !(wRegionId & kDungeonRegionFlag) )
    {
        for ( int dz = -1; dz <= 1; ++dz )
        {
            for ( int dx = -1; dx <= 1; ++dx )
            {
                WORD wNeighbour = NeighbourRegionId(wRegionId, dx, dz);
                if ( g_pRegionManager->LoadRegion(wNeighbour, false) )
                    m_vecLoadedRegions.push_back(wNeighbour);
            }
        }
    }

    g_pRegionManager->VisitMeshes();   // slot 3
}
