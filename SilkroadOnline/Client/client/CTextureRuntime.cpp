#include "CTextureRuntime.h"
#include "CTextureLoadingManager.h"
#include "GFXFileManager/FileManager.h"   // IFileManager
#include <string.h>                        // strlen
#include "DDJTexture.h"                    // the main-thread DDJ texture loaders (0xB8C310 / 0xB8C740)


// 0xB8B080
CTextureRuntime::CTextureRuntime()
{
    m_pLoadedTexture = NULL;
    m_pTexture       = NULL;
    m_pFileManager   = NULL;
    m_dwFileOffset   = 0;
    m_bFlag          = 0;
    m_nLOD           = 0;
    InitializeCriticalSection(&m_cs);
    m_nState         = TEX_EMPTY;
    g_pRTTextureLoadingManager->RegisterRuntimeTexture(this);
}

// 0xB8B300 (+ 0xB8B5B0 scalar-deleting thunk, compiler-emitted).
CTextureRuntime::~CTextureRuntime()
{
    g_pRTTextureLoadingManager->UnregisterRuntimeTexture(this);
    ResetTexture();
    // quirk: m_cs is never deleted (DeleteCriticalSection is missing in the original).
    // m_strPath releases its own buffer in its member destructor.
}

// 0xB87EB0 (slot 1).
void CTextureRuntime::ReplaceTexture(IDirect3DTexture9* pTex, int nLOD)
{
    if (m_pTexture != pTex)
    {
        // quirk: the old texture is released only when state == ready; a stale +8 with another
        // state is overwritten without Release (leak).
        if (IsLoaded())
        {
            if (m_pTexture)
                m_pTexture->Release();
            m_pTexture = NULL;
        }
        InterlockedExchangePointer((void* volatile*)&m_pLoadedTexture, pTex);
        m_pTexture = pTex;   // +4 and +8 alias one reference (no AddRef)
        InterlockedExchange(&m_nState, TEX_READY);
    }
    SetLOD(nLOD);
}

// 0xB875C0 (slot 2).
IDirect3DTexture9* CTextureRuntime::GetTexture()
{
    if (!m_pTexture)
        InterlockedExchangePointer((void* volatile*)&m_pTexture, m_pLoadedTexture);
    return m_pTexture;
}

// 0xB875E0 / 0xB87610.
BOOL CTextureRuntime::IsLoaded()  { return m_nState == TEX_READY   ? TRUE : FALSE; }
BOOL CTextureRuntime::IsLoading() { return m_nState == TEX_LOADING ? TRUE : FALSE; }

// 0xB87510.
void CTextureRuntime::SetLOD(int nLOD)
{
    EnterCriticalSection(&m_cs);
    BOOL bChanged = FALSE;
    if (m_nLOD != nLOD)
    {
        m_nLOD = nLOD;
        bChanged = TRUE;
    }
    LeaveCriticalSection(&m_cs);
    if (bChanged && m_pTexture)
        m_pTexture->SetLOD((DWORD)nLOD);
}

// 0xB87560.
int CTextureRuntime::GetLOD()
{
    EnterCriticalSection(&m_cs);
    int nLOD = m_nLOD;
    LeaveCriticalSection(&m_cs);
    return nLOD;
}

// 0xB87580 (loader-thread publish).
void CTextureRuntime::SetLoadedTexture(IDirect3DTexture9* pTex)
{
    pTex->SetLOD((DWORD)GetLOD());
    InterlockedExchangePointer((void* volatile*)&m_pLoadedTexture, pTex);
    InterlockedExchange(&m_nState, TEX_READY);
}

// 0xB8B140.
void CTextureRuntime::RequestLoad(int nFMType, const char* pszPath, DWORD dwOffset, BOOL bFlag)
{
    if (IsLoaded() || IsLoading())
        return;
    // Original asserts 0 <= nFMType < THREADTEXTURE_FMTYPE_NUM; GetFileManagerByIndex re-asserts.
    EnterCriticalSection(&m_cs);
    m_dwFileOffset = dwOffset;
    m_pFileManager = g_pRTTextureLoadingManager->GetFileManagerByIndex(nFMType);
    m_strPath.assign(pszPath, strlen(pszPath));
    m_bFlag = (BYTE)(bFlag != 0);
    LeaveCriticalSection(&m_cs);
    InterlockedExchange(&m_nState, TEX_LOADING);
    g_pRTTextureLoadingManager->QueueTextureLoad(this);
}

// 0xB8B200.
void CTextureRuntime::RequestLoad(int nFMType, const LString& path, BOOL bFlag)
{
    RequestLoad(nFMType, path.c_str(), 0, bFlag);
}

// 0xB8B100.
void CTextureRuntime::ResetTexture()
{
    if (GetTexture())
    {
        g_pRTTextureLoadingManager->QueueTextureDisposal(this);
        m_pTexture = NULL;
    }
    InterlockedExchange((volatile LONG*)&m_pLoadedTexture, 0);
    InterlockedExchange(&m_nState, TEX_EMPTY);
}

// 0xB88C60.
void CTextureRuntime::SnapshotLoadRequest(STextureLoadRequest* pOut)
{
    EnterCriticalSection(&m_cs);
    pOut->pFileManager = m_pFileManager;
    pOut->dwOffset     = m_dwFileOffset;
    pOut->strPath.assign(m_strPath.c_str(), m_strPath.size());
    pOut->bFlag        = m_bFlag;
    pOut->nLOD         = m_nLOD;
    LeaveCriticalSection(&m_cs);
}

// 0xB88A90 (synchronous, from an open archive handle).
int CTextureRuntime::LoadFromStreamSync(IFileManager* pFM, HANDLE hFile, BOOL bFlag)
{
    if (IsLoaded() || IsLoading())
        return 0;
    IDirect3DTexture9* tex = CreateTextureFromDDJStream(g_pRTTextureLoadingManager->GetDevice(), pFM, hFile, bFlag);
    if (!tex)
        return 0;
    EnterCriticalSection(&m_cs);
    tex->SetLOD((DWORD)m_nLOD);
    m_pFileManager = pFM;
    m_dwFileOffset = 0;
    m_strPath.clear();
    m_bFlag = (BYTE)(bFlag != 0);
    LeaveCriticalSection(&m_cs);
    m_pTexture = tex;                       // quirk: only +8 set; +4 left as-is
    InterlockedExchange(&m_nState, TEX_READY);
    return 1;
}

// 0xB88CB0 (synchronous, from a packed file path).
int CTextureRuntime::LoadFromFileSync(IFileManager* pFM, const LString& path, BOOL bFlag)
{
    if (IsLoaded() || IsLoading())
        return 0;
    IDirect3DTexture9* tex = LoadJmxDdjTextureFromFileSystem(g_pRTTextureLoadingManager->GetDevice(), pFM, path, bFlag);
    if (!tex)
        return 0;
    EnterCriticalSection(&m_cs);
    tex->SetLOD((DWORD)m_nLOD);
    m_pFileManager = pFM;
    m_dwFileOffset = 0;
    m_strPath = path;
    m_bFlag = (BYTE)(bFlag != 0);
    LeaveCriticalSection(&m_cs);
    m_pTexture = tex;
    InterlockedExchange(&m_nState, TEX_READY);
    return 1;
}
