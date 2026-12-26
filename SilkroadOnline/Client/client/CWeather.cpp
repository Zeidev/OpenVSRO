#include "CWeather.h"
#include "SGWndRuntimeClass.h"
#include <new>                                  // placement new
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree

// The CWeather list auto-links its members (flag 0x00EC59C4 is 1 in .data).
template <> BOOL CClassLink<CWeather>::ms_bAutoLink = TRUE;

// 0x0110A344 (registered at 0xD769ED): "CWeather", sizeof 0x74, base CIEntity.
SGWndRuntimeClass g_CWeatherRuntimeClass("CWeather", CWeather::CreateObject, CWeather::DestroyObject,
                                         &g_CIEntityRuntimeClass, sizeof(CWeather), 0);

// Filled by the guarded block of the rain / snow Render functions (0x110A368 + 0x6C bytes of 9 vectors).
const D3DXVECTOR3 CWeather::s_avTileOffsets[CWeather::kTileCount] =
{
    D3DXVECTOR3(  0.0f, 0.0f,   0.0f),
    D3DXVECTOR3( 50.0f, 0.0f,   0.0f),
    D3DXVECTOR3(  0.0f, 0.0f,  50.0f),
    D3DXVECTOR3( 50.0f, 0.0f,  50.0f),
    D3DXVECTOR3(-50.0f, 0.0f,  50.0f),
    D3DXVECTOR3(-50.0f, 0.0f, -50.0f),
    D3DXVECTOR3( 50.0f, 0.0f, -50.0f),
    D3DXVECTOR3(  0.0f, 0.0f, -50.0f),
    D3DXVECTOR3(-50.0f, 0.0f,   0.0f),
};

// 0xA44020
CWeather::CWeather()
{
    // The CIEntity base ctor (0xB93AF0) runs first, then the CWeather vptr, then the CClassLink<CWeather>
    // member ctor (0xA43F80). m_vPos and m_fStartY are left untouched (exact).
}

// 0xA44070
CWeather::~CWeather()
{
    // The vptr is set to CWeather's vftable, the link member is destroyed (0xA43F10 unlinks it), then
    // ~CIEntity (0xB94080) runs.
}

// 0xA44090
CWeather* CWeather::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CWeather));
    if (!pBlock)
        return NULL;
    return new (pBlock) CWeather();
}

// 0xA43E80
void CWeather::DestroyObject(CWeather* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1: virtual destruction, then
    // MemCacheFree of the block (0xA44100).
    if (pObject)
    {
        pObject->~CWeather();
        MemCacheFree(pObject);
    }
}

// 0xA44040 (slot 0)
void* CWeather::GetClassMetadataAddress()
{
    return &g_CWeatherRuntimeClass;
}

// 0xA44060 (slot 1)
INT_PTR CWeather::GetClassMetadataValue()
{
    return (INT_PTR)g_CWeatherRuntimeClass.pParent;
}

// 0xA44050 (slot 14)
void CWeather::SetFallTime(float /*fSeconds*/)
{
}
