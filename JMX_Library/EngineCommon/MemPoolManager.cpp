#include "EngineCommon/MemPoolManager.h"

#ifdef SRO_CLIENT

#include "BSLib/BSDebug.h"

// The manager's code is inline in IMemory.h; __FILE__ of the unit that expanded it.
static const char s_szIMemoryFileMgr[] = "D:\\vss-od\\JMX_Library\\EngineCommon/IMemory.h";

// 0xED7CD8
CMemPoolManager g_MemPoolManager;

CMemPoolManager::CMemPoolManager()
{
    m_nFlag = 0;
}

CMemPoolManager::~CMemPoolManager()
{
    ClearAll();
}

void* CMemPoolManager::Alloc(size_t nSize)
{
    size_t nItemSize = nSize + sizeof(CAllocPool*);
    CAllocPool* pPool;
    std::map<size_t, CAllocPool*>::iterator it = m_mapPool.find(nItemSize);
    if (it == m_mapPool.end())
    {
        // "CMEMPMGR"
        pPool = new CAllocPool(0x434D454D504D4752ui64, nItemSize, -1, m_nFlag, FALSE);
        pPool->m_nObjOffset = sizeof(CAllocPool*);
        pPool->m_nObjSize2 = nSize;
        m_mapPool[nItemSize] = pPool;
    }
    else
    {
        pPool = it->second;
    }
    CAllocPool** p = static_cast<CAllocPool**>(pPool->Alloc());
    *p = pPool;
    return p + 1;
}

BOOL CMemPoolManager::Free(void* p)
{
    CAllocPool** pObj = static_cast<CAllocPool**>(p) - 1;
    CAllocPool* pPool = *pObj;
    if (!pPool)
    {
        if (!BSAssertDialog(905, s_szIMemoryFileMgr, "MemCacheConfer(%X)", p))
            __debugbreak();
        return FALSE;
    }
    pPool->CheckFree(pObj);
    pPool->ReleaseItem(pObj);
    return TRUE;
}

void CMemPoolManager::ClearAll()
{
    for (std::map<size_t, CAllocPool*>::iterator it = m_mapPool.begin(); it != m_mapPool.end();
         ++it)
    {
        if (it->second)
            delete it->second;
    }
    m_mapPool.clear();
}

// 0xB9C6B0
void* MemCacheAlloc(size_t nSize)
{
    return g_MemPoolManager.Alloc(nSize);
}

// 0xB96130
BOOL MemCacheFree(void* p)
{
    return g_MemPoolManager.Free(p);
}

#endif  // SRO_CLIENT
