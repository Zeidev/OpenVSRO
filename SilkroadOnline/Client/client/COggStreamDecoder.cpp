#include "COggStreamDecoder.h"
#include "SOggStream.h"
#include "GFXFileManager/JArchiveFm.h"   // CJArchiveFm (the datasource of the callbacks)
#include "GFXFileManager/FileManager.h"  // IFileManager::GetFileSize / Seek / Close
#include <objbase.h>                     // CoInitialize / CoUninitialize
#include <string.h>                      // memset, memcpy, memcmp

// 0x011114B0: the scratch buffer ov_read decodes into before the PCM is copied into the locked buffer
// (at most 512 bytes per call).
static char s_abDecodeBuffer[512];

// 0xBB77F0
COggStreamDecoder::COggStreamDecoder(HWND hWnd, IDirectSound8* pDirectSound)
{
    Initialize(hWnd, pDirectSound);
    m_callbacks.read_func  = ReadCallback;
    m_callbacks.close_func = CloseCallback;
    m_callbacks.seek_func  = SeekCallback;
    m_callbacks.tell_func  = TellCallback;
}

// 0xBB7470
COggStreamDecoder::~COggStreamDecoder()
{
    Uninitialize();
}

// 0xBB71C0
int COggStreamDecoder::Initialize(HWND hWnd, IDirectSound8* pDirectSound)
{
    m_pDirectSound = NULL;
    CoInitialize(NULL);
    m_pDirectSound = pDirectSound;
    return pDirectSound->SetCooperativeLevel(hWnd, DSSCL_PRIORITY) >= 0 ? 0 : -3;
}

// 0xBB7200
int COggStreamDecoder::Uninitialize()
{
    if ( !m_pDirectSound )
        return -2;
    m_pDirectSound = NULL;
    CoUninitialize();
    return 0;
}

// 0xBB7480
int __stdcall COggStreamDecoder::ReadSignature(CJArchiveFm* pArchive, DWORD* pdwSignature)
{
    *pdwSignature = 0;
    if ( pArchive->m_pFileManager->GetFileSize(pArchive->m_hFile, NULL) < 4 )
        return -25;
    pArchive->ReadRaw(pdwSignature, sizeof(DWORD));
    return 0;
}

// 0xBB75C0
int COggStreamDecoder::Open(CJArchiveFm* pArchive, SOggStream* pStream)
{
    memset(pStream, 0, sizeof(SOggStream));
    DWORD adwSignature[2];
    if ( ReadSignature(pArchive, adwSignature) )
        return -26;
    if ( memcmp(adwSignature, "OggS", 4) )
        return 0;

    pStream->bIsOgg = 1;
    pArchive->Flush();
    pArchive->m_pFileManager->Seek(pArchive->m_hFile, 0, FILE_BEGIN);
    if ( ov_open_callbacks(pArchive, &pStream->vf, NULL, 0, m_callbacks) < 0 )
        return -27;
    vorbis_info* pInfo = ov_info(&pStream->vf, -1);
    pStream->pInfo = pInfo;
    if ( !pInfo )
        return -28;

    WAVEFORMATEX& wfx = pStream->wfx;
    wfx.wFormatTag      = WAVE_FORMAT_PCM;
    wfx.nChannels       = (WORD)pInfo->channels;
    wfx.nBlockAlign     = (WORD)(2 * wfx.nChannels);
    wfx.nSamplesPerSec  = pInfo->rate;
    wfx.wBitsPerSample  = 16;
    wfx.nAvgBytesPerSec = pInfo->rate * wfx.nBlockAlign;

    DSBUFFERDESC& desc = pStream->desc;
    desc.dwSize  = sizeof(DSBUFFERDESC);
    desc.dwFlags = DSBCAPS_GETCURRENTPOSITION2 | DSBCAPS_CTRLVOLUME | DSBCAPS_CTRLPAN | DSBCAPS_CTRLFREQUENCY;
    DWORD dwTotalBytes = wfx.nBlockAlign * (DWORD)ov_pcm_total(&pStream->vf, -1);
    desc.dwBufferBytes   = dwTotalBytes;
    pStream->dwTotalBytes = dwTotalBytes;
    desc.lpwfxFormat     = &wfx;
    pStream->dwReserved8 = 0;
    return 0;
}

// 0xBB7440
int COggStreamDecoder::CloseStream(SOggStream* pStream)
{
    if ( !m_pDirectSound )
        return -2;
    ov_clear(&pStream->vf);
    return 0;
}

// 0xBB7220
int COggStreamDecoder::CreateSoundBuffer(IDirectSoundBuffer** ppBuffer, const DSBUFFERDESC* pDesc)
{
    return m_pDirectSound->CreateSoundBuffer(pDesc, ppBuffer, NULL) >= 0 ? 0 : -10;
}

// 0xBB7280. The silence after the decoded bytes stays within the locked regions, a failed Lock
// returns -12 and a region locked again after a Restore is decoded too (the original fills
// dwFillBytes from the first region although only dwLockBytes were locked, writes through the NULL
// region of a Lock that fails with another error than DSERR_BUFFERLOST, and only silences a region
// locked after a Restore).
int COggStreamDecoder::DecodeIntoLockedBuffer(IDirectSoundBuffer* pBuffer, SOggStream* pStream, DWORD dwOffset,
                                              DWORD dwLockBytes, DWORD dwFillBytes, DWORD dwLockFlags,
                                              DWORD* pdwDecoded)
{
    void* pPart1 = NULL;
    void* pPart2 = NULL;
    DWORD dwBytes1 = 0;
    DWORD dwBytes2 = 0;
    DWORD dwDecoded = 0;
    if ( !m_pDirectSound )
        return -2;
    if ( !pBuffer )
        return -33;

    HRESULT hr = pBuffer->Lock(dwOffset, dwLockBytes, &pPart1, &dwBytes1, &pPart2, &dwBytes2, dwLockFlags);
    if ( hr == DSERR_BUFFERLOST )
    {
        pBuffer->Restore();
        hr = pBuffer->Lock(dwOffset, dwLockBytes, &pPart1, &dwBytes1, &pPart2, &dwBytes2, dwLockFlags);
    }
    if ( FAILED(hr) || !pPart1 )
    {
        if ( pdwDecoded )
            *pdwDecoded = 0;
        return -12;
    }
    {
        // The two regions of the lock (the second one only when it wraps around).
        BYTE* pRegion = static_cast<BYTE*>(pPart1);
        DWORD dwRegionBytes = dwBytes1;
        for ( ;; )
        {
            DWORD dwDone = 0;
            if ( dwRegionBytes )
            {
                for ( ;; )
                {
                    DWORD dwLeft = dwRegionBytes - dwDone;
                    int nChunk = dwLeft >= sizeof(s_abDecodeBuffer) ? (int)sizeof(s_abDecodeBuffer) : (int)dwLeft;
                    long nRead = ov_read(&pStream->vf, s_abDecodeBuffer, nChunk, 0,
                                         pStream->wfx.wBitsPerSample >> 3, 1, &pStream->nCurrentSection);
                    if ( nRead <= 0 )
                        break;
                    memcpy(pRegion + dwDone, s_abDecodeBuffer, nRead);
                    dwDone += nRead;
                    if ( dwDone >= dwRegionBytes )
                        break;
                }
            }
            dwDecoded += dwDone;
            if ( pRegion != pPart1 )
                break;
            dwRegionBytes = dwBytes2;
            pRegion = static_cast<BYTE*>(pPart2);
            if ( !pRegion )
                break;
        }
    }

    if ( pdwDecoded )
        *pdwDecoded = dwDecoded;
    // Silence after the decoded bytes, up to dwFillBytes but within the two locked regions.
    DWORD dwFill = dwFillBytes;
    if ( dwFill > dwBytes1 + dwBytes2 )
        dwFill = dwBytes1 + dwBytes2;
    if ( dwDecoded < dwFill )
    {
        if ( dwDecoded < dwBytes1 )
        {
            DWORD dwEnd1 = dwFill < dwBytes1 ? dwFill : dwBytes1;
            memset(static_cast<BYTE*>(pPart1) + dwDecoded, 0, dwEnd1 - dwDecoded);
        }
        if ( dwFill > dwBytes1 && pPart2 )
        {
            DWORD dwStart2 = dwDecoded > dwBytes1 ? dwDecoded - dwBytes1 : 0;
            memset(static_cast<BYTE*>(pPart2) + dwStart2, 0, dwFill - dwBytes1 - dwStart2);
        }
    }
    return pBuffer->Unlock(pPart1, dwBytes1, pPart2, dwBytes2) >= 0 ? 0 : -13;
}

// 0xBB74F0
int COggStreamDecoder::FillSoundBufferFrames(IDirectSoundBuffer* pBuffer, SOggStream* pStream, DWORD dwStartFrame,
                                             DWORD dwLockFrames, DWORD dwFillFrames, DWORD dwLockFlags,
                                             DWORD* pdwDecoded)
{
    DWORD dwBlockAlign = pStream->wfx.nBlockAlign;
    return DecodeIntoLockedBuffer(pBuffer, pStream, dwStartFrame * dwBlockAlign, dwLockFrames * dwBlockAlign,
                                  dwFillFrames * dwBlockAlign, dwLockFlags, pdwDecoded);
}

// 0xBB74D0
size_t COggStreamDecoder::ReadCallback(void* pBuffer, size_t nSize, size_t nCount, void* pDataSource)
{
    CJArchiveFm* pArchive = static_cast<CJArchiveFm*>(pDataSource);
    return pArchive->Read(static_cast<char*>(pBuffer), (UINT)(nCount * nSize));
}

// 0xBB7530
int COggStreamDecoder::SeekCallback(void* pDataSource, ogg_int64_t nOffset, int nWhence)
{
    CJArchiveFm* pArchive = static_cast<CJArchiveFm*>(pDataSource);
    pArchive->Flush();
    pArchive->m_pFileManager->Seek(pArchive->m_hFile, (LONG)nOffset, nWhence);
    return 0;
}

// 0xBB7560
int COggStreamDecoder::CloseCallback(void* pDataSource)
{
    CJArchiveFm* pArchive = static_cast<CJArchiveFm*>(pDataSource);
    if ( pArchive->m_hFile != INVALID_HANDLE_VALUE )
    {
        pArchive->Flush();
        pArchive->m_pFileManager->Close(pArchive->m_hFile);
    }
    pArchive->m_hFile = INVALID_HANDLE_VALUE;
    return 0;
}

// 0xBB7590
long COggStreamDecoder::TellCallback(void* pDataSource)
{
    CJArchiveFm* pArchive = static_cast<CJArchiveFm*>(pDataSource);
    pArchive->Flush();
    return pArchive->m_pFileManager->Seek(pArchive->m_hFile, 0, FILE_CURRENT);
}
