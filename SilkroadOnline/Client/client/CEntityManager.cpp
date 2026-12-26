#include "CEntityManager.h"
#include <new>                                  // placement new
#include <stdlib.h>                             // free
#include <string.h>                             // memcpy
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "BSNet/CClassLink.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "gfx/gfxmainframe/FrameTime.h"         // g_dwElapsedTime
#include "SGWndRuntimeClass.h"
#include "CIEntity.h"

// 0x0110F978 (registered at 0xD78F0D): "CEntityManager", sizeof 0x48, base CObjChild.
SGWndRuntimeClass g_CEntityManagerRuntimeClass("CEntityManager", CEntityManager::CreateObject,
                                               CEntityManager::DestroyObject, &g_CObjChildRuntimeClass,
                                               sizeof(CEntityManager), 0);

CEntityManager* g_pEntityManager = NULL;   // 0x0110F7D8

namespace
{
    const char s_szEntityManagerFile[] = ".\\entitymanager.cpp";
    // The two assertion texts (Korean, CP949):
    // "already destroyed ID or a wrong ID.(%d)" (0xE090CC)
    const char s_szNotActiveId[] =
        "\xc0\xcc\xb9\xcc \xc6\xc4\xb1\xab\xb5\xc8 ID \xc0\xcc\xb0\xc5\xb3\xaa "
        "\xc0\xdf\xb8\xf8\xb5\xc8 ID\xc0\xd4\xb4\xcf\xb4\xd9.(%d)";
    // "ID already registered for destruction.(%d)" (0xE09090)
    const char s_szAlreadyDeferredId[] =
        "\xc0\xcc\xb9\xcc \xc6\xc4\xb1\xab\xb5\xc9\xb7\xc1\xb0\xed "
        "\xb5\xe9\xb7\xcf\xb5\xc8 ID\xc0\xd4\xb4\xcf\xb4\xd9.(%d)";

    const int kInitialIdCapacity = 10000;

    typedef CClassLink<CIEntity> EntityLink;

    // The entity whose CClassLink<CIEntity> member is pLink.
    CIEntity* EntityFromLink(EntityLink* pLink)
    {
        return reinterpret_cast<CIEntity*>(reinterpret_cast<BYTE*>(pLink) - FIELD_OFFSET(CIEntity, m_link));
    }
}

// 0xBA3A70
CEntityManager::CEntityManager()   // : CObjChild(), m_mapActive(), m_mapDeferred()
{
    m_dwNextId = 0;
    g_pEntityManager = this;
    m_nIdCapacity = kInitialIdCapacity;
    m_bLocked = 1;
    m_byUnknown3D = 0;
    m_pIdBuffer = static_cast<DWORD*>(::operator new(kInitialIdCapacity * sizeof(DWORD)));
}

// 0xBA3940
CEntityManager::~CEntityManager()
{
    m_nIdCapacity = 0;
    free(m_pIdBuffer);   // operator new is malloc in this CRT
    g_pEntityManager = NULL;
    // The maps (deferred, then active) free their nodes; the entities they point to stay alive.
}

// 0xBA3B80
CEntityManager* CEntityManager::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CEntityManager));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CEntityManager();
}

// 0xBA23C0
void CEntityManager::DestroyObject(CEntityManager* pObject)
{
    if ( pObject )
        delete pObject;   // scalar deleting destructor (slot 2), flags 1
}

// slot 0 (0xBA3A10)
void* CEntityManager::GetClassMetadataAddress()
{
    return &g_CEntityManagerRuntimeClass;
}

// slot 1 (0xBA3A20): the dword at record+0x0C (0x0110F984).
INT_PTR CEntityManager::GetClassMetadataValue()
{
    return (INT_PTR)g_CEntityManagerRuntimeClass.pParent;
}

// slot 7 (0xBA2820)
char CEntityManager::ResetEntityMaps(DWORD /*dwUnused*/)
{
    CIEntity::s_dwPendingEntityId = 0;
    CIEntity::s_dwPendingCreatorId = 0;
    m_mapActive.clear();
    m_mapDeferred.clear();
    m_bLocked = 0;
    return 1;
}

// slot 8 (0xBA3B70)
char CEntityManager::ClearAll()
{
    return Clear();
}

// 0xBA3A30
char CEntityManager::Clear()
{
    m_bLocked = 1;
    while ( m_mapActive.size() )
        DeferEntityRemoval(m_mapActive.begin()->second);
    ClearDeferredEntities();
    m_bLocked = 0;
    return 1;
}

// slot 9 (0xBA34E0)
void CEntityManager::UpdateEntities()
{
    int nCount = CollectActiveEntityIds();   // slot 11

    for ( EntityLink* pLink = EntityLink::IterFirst(); pLink; pLink = EntityLink::IterNext() )
        EntityFromLink(pLink)->ProcessQueuedEvents();

    for ( int i = 0; i < nCount; ++i )
    {
        LMap<DWORD, CIEntity*>::Type::iterator it = m_mapActive.find(m_pIdBuffer[i]);
        if ( it == m_mapActive.end() )
            continue;
        CIEntity* pEntity = it->second;
        if ( pEntity )
        {
            pEntity->Update();
            ++pEntity->m_dwFrameStamp;
            pEntity->m_dwElapsedTime += g_dwElapsedTime;
        }
    }

    ClearDeferredEntities();
}

// slot 10 (0xBA2570)
int CEntityManager::RenderEntities()
{
    for ( EntityLink* pLink = EntityLink::IterFirst(); pLink; pLink = EntityLink::IterNext() )
    {
        CIEntity* pEntity = EntityFromLink(pLink);
        if ( pEntity->m_dwEntityId && pEntity->m_dwState )
            pEntity->Render();
    }
    return 0;
}

// slot 11 (0xBA24C0)
int CEntityManager::CollectActiveEntityIds()
{
    int nCount = 0;
    for ( EntityLink* pLink = EntityLink::IterFirst(); pLink; pLink = EntityLink::IterNext() )
    {
        CIEntity* pEntity = EntityFromLink(pLink);
        if ( !pEntity->m_dwEntityId )
            continue;
        if ( nCount >= m_nIdCapacity )
        {
            m_nIdCapacity *= 2;
            DWORD* pGrown = static_cast<DWORD*>(::operator new(m_nIdCapacity * sizeof(DWORD)));
            memcpy(pGrown, m_pIdBuffer, nCount * sizeof(DWORD));
            free(m_pIdBuffer);
            m_pIdBuffer = pGrown;
        }
        m_pIdBuffer[nCount++] = pEntity->m_dwEntityId;
    }
    return nCount;
}

// 0xBA36D0
CIEntity* CEntityManager::CreateEntity(const SGWndRuntimeClass* pClass, void* pCreateParam)
{
    if ( m_bLocked )
        return NULL;

    do
    {
        if ( ++m_dwNextId == 0 )
            m_dwNextId = 1;
    }
    while ( m_mapActive.find(m_dwNextId) != m_mapActive.end() );

    CIEntity::s_dwPendingEntityId = m_dwNextId;
    CIEntity* pEntity = static_cast<CIEntity*>(pClass->pfnCreateObject());
    m_mapActive[pEntity->m_dwEntityId] = pEntity;
    pEntity->OnCreate(pCreateParam);
    return pEntity;
}

// 0xBA3770
void CEntityManager::DeferEntityRemoval(CIEntity* pEntity)
{
    DWORD dwEntityId = pEntity->m_dwEntityId;
    pEntity->m_bRemoved = 1;
    if ( !dwEntityId )
    {
        pEntity->OnDestroy();
        delete pEntity;   // scalar deleting destructor (slot 2), flags 1
        return;
    }

    LMap<DWORD, CIEntity*>::Type::iterator it = m_mapActive.find(dwEntityId);
    if ( it == m_mapActive.end() )
    {
        if ( !BSAssertDialog(209, s_szEntityManagerFile, s_szNotActiveId, dwEntityId) )
            __debugbreak();
        return;
    }
    CIEntity* pActive = it->second;
    m_mapActive.erase(it);
    pActive->OnDestroy();
    pActive->m_link.Unlink();

    if ( m_mapDeferred.find(dwEntityId) == m_mapDeferred.end() )
    {
        m_mapDeferred[dwEntityId] = pActive;
    }
    else if ( !BSAssertDialog(221, s_szEntityManagerFile, s_szAlreadyDeferredId, dwEntityId) )
    {
        __debugbreak();
    }
}

// 0xBA3200
void CEntityManager::DestroyEntity(CIEntity* pEntity)
{
    DWORD dwEntityId = pEntity->m_dwEntityId;
    pEntity->m_bRemoved = 1;

    LMap<DWORD, CIEntity*>::Type::iterator it = m_mapActive.find(dwEntityId);
    if ( it == m_mapActive.end() )
    {
        if ( !BSAssertDialog(235, s_szEntityManagerFile, s_szNotActiveId, dwEntityId) )
            __debugbreak();
        return;
    }
    m_mapActive.erase(it);

    if ( m_mapDeferred.find(dwEntityId) == m_mapDeferred.end() )
    {
        pEntity->OnDestroy();
        delete pEntity;   // scalar deleting destructor (slot 2), flags 1
    }
    else if ( !BSAssertDialog(246, s_szEntityManagerFile, s_szAlreadyDeferredId, dwEntityId) )
    {
        __debugbreak();
    }
}

// 0xBA3150
void CEntityManager::ClearDeferredEntities()
{
    for ( LMap<DWORD, CIEntity*>::Type::iterator it = m_mapDeferred.begin(); it != m_mapDeferred.end(); ++it )
    {
        if ( it->second )
            delete it->second;   // scalar deleting destructor (slot 2), flags 1
    }
    m_mapDeferred.clear();
}

// 0x517250
CIEntity* CEntityManager::FindEntity(DWORD dwEntityId)
{
    LMap<DWORD, CIEntity*>::Type::iterator it = m_mapActive.find(dwEntityId);
    if ( it == m_mapActive.end() )
        return NULL;
    return it->second;
}
