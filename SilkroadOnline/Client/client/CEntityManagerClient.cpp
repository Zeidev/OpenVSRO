#include "CEntityManagerClient.h"
#include <new>                                  // placement new
#include <stdlib.h>                             // free
#include <string.h>                             // memcpy
#include "BSNet/CClassLink.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "SGWndRuntimeClass.h"
#include "CIEntity.h"
#include "CICharactor.h"                        // g_CICharactorRuntimeClass, GetRideObject / GetRiderObject

// 0x00EEF690 (registered at 0xD7636D): "CEntityManagerClient", sizeof 0x48, base CEntityManager.
SGWndRuntimeClass g_CEntityManagerClientRuntimeClass("CEntityManagerClient", CEntityManagerClient::CreateObject,
                                                     CEntityManagerClient::DestroyObject,
                                                     &g_CEntityManagerRuntimeClass,
                                                     sizeof(CEntityManagerClient), 0);

namespace
{
    typedef CClassLink<CIEntity> EntityLink;

    // The entity whose CClassLink<CIEntity> member is pLink.
    CIEntity* EntityFromLink(EntityLink* pLink)
    {
        return reinterpret_cast<CIEntity*>(reinterpret_cast<BYTE*>(pLink) - FIELD_OFFSET(CIEntity, m_link));
    }
}

// 0x9C40F0
CEntityManagerClient::CEntityManagerClient()
{
}

// 0x9C4120
CEntityManagerClient::~CEntityManagerClient()
{
}

// 0x9C4480
CEntityManagerClient* CEntityManagerClient::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CEntityManagerClient));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CEntityManagerClient();
}

// 0x9C4020
void CEntityManagerClient::DestroyObject(CEntityManagerClient* pObject)
{
    if ( pObject )
        delete pObject;   // scalar deleting destructor (slot 2), flags 1
}

// slot 0 (0x9C4110)
void* CEntityManagerClient::GetClassMetadataAddress()
{
    return &g_CEntityManagerClientRuntimeClass;
}

// slot 1 (0x9C4470): the dword at record+0x0C (0x00EEF69C).
INT_PTR CEntityManagerClient::GetClassMetadataValue()
{
    return (INT_PTR)g_CEntityManagerClientRuntimeClass.pParent;
}

// slot 11 (0x9C4770)
int CEntityManagerClient::CollectActiveEntityIds()
{
    int nCount = 0;
    for ( EntityLink* pLink = EntityLink::IterFirst(); pLink; pLink = EntityLink::IterNext() )
    {
        CIEntity* pEntity = EntityFromLink(pLink);
        if ( !pEntity->m_dwEntityId )
            continue;
        // Room for two ids (a rider puts its ride's id in front of its own; the original grows the
        // buffer only when it is full and writes the second id past it).
        if ( nCount + 2 > m_nIdCapacity )
        {
            m_nIdCapacity *= 2;
            DWORD* pGrown = static_cast<DWORD*>(::operator new(m_nIdCapacity * sizeof(DWORD)));
            memcpy(pGrown, m_pIdBuffer, nCount * sizeof(DWORD));
            free(m_pIdBuffer);   // operator new is malloc in this CRT
            m_pIdBuffer = pGrown;
        }
        if ( pEntity->IsKindOf(&g_CICharactorRuntimeClass) )
        {
            CICharactor* pCharacter = static_cast<CICharactor*>(pEntity);
            if ( pCharacter->GetRideObject() )
            {
                m_pIdBuffer[nCount++] = pCharacter->GetRideObject()->m_dwEntityId;
            }
            else if ( pCharacter->GetRiderObject() )
            {
                continue;   // the rider puts this ride's id in front of its own
            }
        }
        m_pIdBuffer[nCount++] = pEntity->m_dwEntityId;
    }
    return nCount;
}
