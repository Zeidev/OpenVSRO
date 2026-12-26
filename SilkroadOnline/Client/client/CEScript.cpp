#include "CEScript.h"
#include "SGWndRuntimeClass.h"
#include "ICScriptObjManager.h"                 // g_ICScriptObjManager (0x00EF1CF8)
#include "Data/CCharacterData.h"                // CCharacterData (deleted through its virtual destructor)
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record and unported data ---
// 0x00EE74A0 (registered at 0xD65250): "CEScript", sizeof 0xB8, base CGWnd.
extern SGWndRuntimeClass g_CGWndRuntimeClass;
SGWndRuntimeClass g_CEScriptRuntimeClass("CEScript", CEScript::CreateObject, CEScript::DestroyObject,
                                         &g_CGWndRuntimeClass, sizeof(CEScript), 0);

// 0x00D82394 (off_D82394): the CEScript message map.
BEGIN_MSGMAP(CEScript, CObjChild)
END_MSGMAP()

// 0x4F6CC0
CEScript::CEScript()
{
    // The CGWnd base ctor (0xB9E270) runs first, then the vptr and the four empty containers.
    m_dwNextTimerId = 1;
}

// 0x4F6B50; scalar deleting dtor 0x4F6DD0
CEScript::~CEScript()
{
    ClearObjects();
    // The four containers are destroyed (last to first), then ~CGWnd (0xB9D7A0) runs.
}

// 0x4F6DF0
CEScript* CEScript::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CEScript));
    if (!pBlock)
        return NULL;
    return new (pBlock) CEScript();
}

// 0x4F51B0
void CEScript::DestroyObject(CEScript* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1: virtual destruction,
    // then MemCacheFree of the block (0x4F6DD0).
    if (pObject)
    {
        pObject->~CEScript();
        MemCacheFree(pObject);
    }
}

// 0x4F6C90 (slot 0)
void* CEScript::GetClassMetadataAddress()
{
    return &g_CEScriptRuntimeClass;
}

// 0x4F6CB0 (slot 1)
INT_PTR CEScript::GetClassMetadataValue()
{
    return (INT_PTR)g_CEScriptRuntimeClass.pParent;
}

// 0x4F51D0 (slot 3)
void* CEScript::GetSharedDispatchMetadata()
{
    return &g_CEScriptMessageMap;
}

// 0x4F6840 (slot 5)
void CEScript::OnTimer(DWORD dwTimerId)
{
    LMap<DWORD, DWORD>::Type::iterator itTimer = m_mapTimerToObject.find(dwTimerId);
    if (itTimer == m_mapTimerToObject.end())
        return;
    const DWORD dwObjectKey = itTimer->second;

    // The script object (removed at once).
    LSet<DWORD>::Type::iterator itObject = m_setScriptObjects.find(dwObjectKey);
    if (itObject != m_setScriptObjects.end())
    {
        g_ICScriptObjManager.RemoveObjectByKey(*itObject, 1);
        m_setScriptObjects.erase(itObject);
    }

    // Its character data.
    LMap<DWORD, CCharacterData*>::Type::iterator itData = m_mapCharacterData.find(dwObjectKey);
    if (itData != m_mapCharacterData.end())
    {
        delete itData->second;
        m_mapCharacterData.erase(itData);
    }

    // The timer links; the timer is only stopped when the reverse link exists.
    LMap<DWORD, DWORD>::Type::iterator itReverse = m_mapObjectToTimer.find(dwObjectKey);
    if (itReverse != m_mapObjectToTimer.end())
    {
        m_mapObjectToTimer.erase(itReverse);
        m_mapTimerToObject.erase(itTimer);
        KillTimer(dwTimerId);
    }
}

// 0x4F6250
void CEScript::ClearObjects()
{
    for (LSet<DWORD>::Type::iterator it = m_setScriptObjects.begin(); it != m_setScriptObjects.end(); ++it)
        g_ICScriptObjManager.RemoveObjectByKey(*it, 1);
    m_setScriptObjects.clear();

    // Not in the original (fix): the original stepped this iterator again after erasing its node; the loop
    // continues from the iterator erase returns.
    for (LMap<DWORD, CCharacterData*>::Type::iterator it = m_mapCharacterData.begin(); it != m_mapCharacterData.end(); )
    {
        delete it->second;
        it = m_mapCharacterData.erase(it);
    }
    m_mapCharacterData.clear();

    for (LMap<DWORD, DWORD>::Type::iterator it = m_mapTimerToObject.begin(); it != m_mapTimerToObject.end(); ++it)
        KillTimer(it->first);
    m_mapTimerToObject.clear();

    m_mapObjectToTimer.clear();
}
