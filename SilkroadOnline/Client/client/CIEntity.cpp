#include "CIEntity.h"
#include "SGWndRuntimeClass.h"
#include <new>                                  // placement new
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "CEntityManager.h"                     // g_pEntityManager: DeferEntityRemoval

// 0x00ED7D10: the auto-link flag of the list is 1 in the client, so every object links itself in its constructor.
template <> BOOL CClassLink<CIEntity>::ms_bAutoLink = TRUE;

// 0x0110F86C (registered at 0xD78DCD): "CIEntity", sizeof 0x54, base CObjChild.
SGWndRuntimeClass g_CIEntityRuntimeClass("CIEntity", CIEntity::CreateObject, CIEntity::DestroyObject,
                                         &g_CObjChildRuntimeClass, sizeof(CIEntity), 0);

DWORD CIEntity::s_dwPendingCreatorId = 0;   // 0x0110F860
DWORD CIEntity::s_dwPendingEntityId  = 0;   // 0x0110F864

// 0xB93AF0
CIEntity::CIEntity()
{
    // CObjChild base ctor (0xB92C90), then the CIEntity vptr, then the CClassLink<CIEntity> member
    // ctor (0xB93930: vptr 0xE08E4C, unlinked, auto-links when the list's flag is set).
    m_dwEntityId  = s_dwPendingEntityId;
    m_dwCreatorId = s_dwPendingCreatorId;
    s_dwPendingEntityId  = 0;
    s_dwPendingCreatorId = 0;

    m_dwFrameStamp  = 0;
    m_dwElapsedTime = 0;
    m_bRemoved      = 0;
    m_nQueuedEvents = 0;
    m_pEventQueue   = NULL;
    m_dwState       = 1;
}

// 0xB94080
CIEntity::~CIEntity()
{
    // The vector object was raw operator new(0x10) (== malloc in this CRT); delete runs its
    // destructor (pooled element buffer freed, 0x402AE0) and frees the object (CRT free).
    if (m_pEventQueue)
    {
        delete m_pEventQueue;
        m_pEventQueue = NULL;
    }
    // m_link's destructor (vptr 0xE08E4C + Unlink 0xB938C0) and ~CObjChild (0xB92B80) follow.
}

namespace
{
    const char s_szEntityHeader[] = "d:\\vss-od\\jmx_library\\gfx\\gfxmainframe\\IEntity.h";
    // The IEntity.h:114 assertion text (Korean, CP949; 0xDE2410): "wrong destructor call (only entities
    // created with CreateEntityIC may use DestroyEntityIC)".
    const char s_szWrongDestroy[] =
        "\xc0\xdf\xb8\xf8\xb5\xc8 \xc6\xc4\xb1\xab\xc0\xda \xc8\xa3\xc3\xe2\xc0\xcc\xb4\xd9.\n"
        "(CreateEntityIC \xc0\xcc\xbf\xeb\xc7\xd1 \xbb\xfd\xbc\xba\xb8\xb8 DestroyEntityIC\xb8\xa6 "
        "\xbb\xe7\xbf\xeb\xc7\xd8\xbe\xdf\xc7\xd1\xb4\xd9.";
}

// IEntity.h:114 as inlined into CWeather's users (0xA42680, 0xA442C0, 0xA44A00, ...), CIDamageText::Update
// (0xA465A0) and the other entities that remove themselves.
void CIEntity::RequestRemoval()
{
    if (m_dwEntityId)
    {
        if (!BSAssertDialog(114, s_szEntityHeader, s_szWrongDestroy))
            __debugbreak();
    }
    else
    {
        g_pEntityManager->DeferEntityRemoval(this);
    }
}

// 0xB93C90
CIEntity* CIEntity::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIEntity));
    if (!pBlock)
        return NULL;
    return new (pBlock) CIEntity();
}

// 0xB938A0
void CIEntity::DestroyObject(CIEntity* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1: virtual destruction,
    // then MemCacheFree of the block.
    if (pObject)
    {
        pObject->~CIEntity();
        MemCacheFree(pObject);
    }
}

// 0xB93B50 (slot 0)
void* CIEntity::GetClassMetadataAddress()
{
    return &g_CIEntityRuntimeClass;
}

// 0xB93B60 (slot 1)
INT_PTR CIEntity::GetClassMetadataValue()
{
    return (INT_PTR)g_CIEntityRuntimeClass.pParent;
}

// 0x52EA70 (slot 7)
void CIEntity::OnCreate(void* /*pCreateParam*/)
{
}

// 0x535540 (slot 8)
void CIEntity::OnDestroy()
{
}

// 0xB936A0 (slot 9)
void CIEntity::Update()
{
}

// 0xB936B0 (slot 10)
void CIEntity::Render()
{
}

// 0xB946A0 (slot 11)
void CIEntity::ProcessQueuedEvents()
{
    if (!m_pEventQueue)
        return;

    // at(): the original's bounds check throws std::out_of_range("invalid vector<T> subscript").
    for (int nIndex = 0; nIndex < m_nQueuedEvents; ++nIndex)
        HandleQueuedEvent(&m_pEventQueue->at(nIndex));
    m_nQueuedEvents = 0;
}

// 0x4DFDB0 (slot 12)
bool CIEntity::HandleQueuedEvent(SEntityEvent* /*pEvent*/)
{
    return true;
}

// 0x4DFDC0 (slot 13)
INT_PTR CIEntity::OnEntityMessage(DWORD /*dwMessage*/, DWORD /*dwParam*/)
{
    return 0;
}

// 0xB949D0
SEntityEvent* CIEntity::QueueEvent(const SEntityEvent* pEvent)
{
    if (!m_pEventQueue)
        m_pEventQueue = new LVector<SEntityEvent>::Type;

    // Full: grow to count + 10 zero-filled entries (0xB94900 = vector::resize).
    if ((size_t)m_nQueuedEvents >= m_pEventQueue->size())
        m_pEventQueue->resize(m_nQueuedEvents + 10);

    SEntityEvent& slot = m_pEventQueue->at(m_nQueuedEvents++);
    slot = *pEvent;
    return &slot;
}

// 0xB940E0 (slot 2): scalar deleting destructor. Compiler-emitted from the virtual ~CIEntity; it
// calls ~CIEntity, frees this via MemCacheFree (0xB96130) when flags bit 0 is set, returns this.
