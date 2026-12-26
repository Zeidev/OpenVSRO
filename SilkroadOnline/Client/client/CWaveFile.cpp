#include "CWaveFile.h"
#include "CGlobalObj.h"                  // g_GlobalObj (0x01112FB0): the file managers
#include "GFXFileManager/JArchiveFm.h"   // CJArchiveFm (the .wav image reader)
#include "GFXFileManager/FileManager.h"  // IFileManager (OpenArchive 10 / Close 17 / GetFileSize 35)
#include <stdlib.h>                      // free
#include <string.h>                      // memset, memcpy

// ------------------------------------------------------------------------------------------------
// Lifecycle
// ------------------------------------------------------------------------------------------------

// 0xC65E50
CWaveFile::CWaveFile()
{
    m_pwfx = NULL;
    m_hmmio = NULL;
    m_dwSize = 0;
    m_dwFlags = WAVEFILE_READ;
    m_pResourceBuffer = NULL;
    m_pbData = NULL;
    m_pbDataCur = NULL;
    m_ulDataSize = 0;
    m_bIsReadingFromMemory = FALSE;
}

// 0xC66580
CWaveFile::~CWaveFile()
{
    Close();
    if (!m_bIsReadingFromMemory && m_pwfx)
    {
        free(m_pwfx);   // operator new (= malloc in this CRT) allocated it
        m_pwfx = NULL;
    }
}

// ------------------------------------------------------------------------------------------------
// Open
// ------------------------------------------------------------------------------------------------

// 0xC66770
HRESULT CWaveFile::OpenFromArchive(const LString& strFileName, WAVEFORMATEX* /*pwfx*/, DWORD dwFlags)
{
    if (dwFlags != WAVEFILE_READ)
        return E_FAIL;

    Close();
    if (!m_bIsReadingFromMemory)
        free(m_pwfx);
    m_pwfx = NULL;
    m_dwFlags = dwFlags;
    m_bIsReadingFromMemory = FALSE;

    CJArchiveFm ar;
    IFileManager* pFileManager = g_GlobalObj.GetFileManager(2);   // 0xBC1530
    if (!pFileManager || !pFileManager->OpenArchive(&ar, strFileName.c_str(), GENERIC_READ, 0))
        return E_FAIL;

    DWORD dwFileSize = ar.m_pFileManager->GetFileSize(ar.m_hFile, NULL);
    if (dwFileSize < 12)
        return E_FAIL;
    m_pResourceBuffer = static_cast<BYTE*>(malloc(dwFileSize));
    if (!m_pResourceBuffer)
        return E_OUTOFMEMORY;

    if (ar.ReadRaw(m_pResourceBuffer, dwFileSize) != dwFileSize ||
        !ReadArchiveFormat(dwFileSize))
    {
        Close();
        return E_FAIL;
    }
    return S_OK;
}

bool CWaveFile::ReadArchiveFormat(DWORD dwFileSize)
{
    DWORD dwRiffSize;
    memcpy(&dwRiffSize, m_pResourceBuffer + 4, sizeof(dwRiffSize));
    if (memcmp(m_pResourceBuffer, "RIFF", 4) || memcmp(m_pResourceBuffer + 8, "WAVE", 4) ||
        dwRiffSize < 4 || dwRiffSize > dwFileSize - 8)
        return false;

    const BYTE* pFormat = NULL;
    BYTE* pData = NULL;
    DWORD dwFormatSize = 0;
    DWORD dwDataSize = 0;
    BYTE* pChunk = m_pResourceBuffer + 12;
    const BYTE* pEnd = m_pResourceBuffer + 8 + dwRiffSize;
    while (pChunk < pEnd)
    {
        if (pEnd - pChunk < 8)
            return false;
        DWORD dwChunkSize;
        memcpy(&dwChunkSize, pChunk + 4, sizeof(dwChunkSize));
        BYTE* pChunkData = pChunk + 8;
        if (dwChunkSize > static_cast<DWORD>(pEnd - pChunkData))
            return false;

        if (!memcmp(pChunk, "fmt ", 4))
        {
            pFormat = pChunkData;
            dwFormatSize = dwChunkSize;
        }
        else if (!memcmp(pChunk, "data", 4))
        {
            pData = pChunkData;
            dwDataSize = dwChunkSize;
        }

        pChunk = pChunkData + dwChunkSize;
        if ((dwChunkSize & 1) && pChunk < pEnd)
            ++pChunk;
    }

    const size_t nPcmFormatSize = offsetof(WAVEFORMATEX, cbSize);
    if (!pFormat || !pData || dwFormatSize < nPcmFormatSize)
        return false;

    WAVEFORMATEX format = {0};
    memcpy(&format, pFormat, nPcmFormatSize);
    if (format.wFormatTag != WAVE_FORMAT_PCM)
    {
        if (dwFormatSize < sizeof(format))
            return false;
        memcpy(&format.cbSize, pFormat + nPcmFormatSize, sizeof(format.cbSize));
        if (format.cbSize > dwFormatSize - sizeof(format))
            return false;
    }

    m_pwfx = static_cast<WAVEFORMATEX*>(malloc(sizeof(format) + format.cbSize));
    if (!m_pwfx)
        return false;
    *m_pwfx = format;
    if (format.cbSize)
        memcpy(m_pwfx + 1, pFormat + sizeof(format), format.cbSize);

    // DirectSound sizes its buffer from the sample count, which excludes RIFF headers and metadata.
    m_pbData = pData;
    m_ulDataSize = dwDataSize;
    m_dwSize = dwDataSize;
    return true;
}

// ------------------------------------------------------------------------------------------------
// Read
// ------------------------------------------------------------------------------------------------

// 0xC66050
HRESULT CWaveFile::ResetFile()
{
    if (m_bIsReadingFromMemory)
    {
        m_pbDataCur = m_pbData;
        return S_OK;
    }
    if (!m_hmmio)
        return CO_E_NOTINITIALIZED;

    if (m_dwFlags == WAVEFILE_READ)
    {
        // Seek to the data and search the input file for the "data" chunk.
        if (mmioSeek(m_hmmio, m_ckRiff.dwDataOffset + sizeof(FOURCC), SEEK_SET) == -1)
            return E_FAIL;
        m_ck.ckid = mmioFOURCC('d', 'a', 't', 'a');
        if (mmioDescend(m_hmmio, &m_ck, &m_ckRiff, MMIO_FINDCHUNK))
            return E_FAIL;
        return S_OK;
    }

    // A write file: create the "data" chunk that holds the samples.
    m_ck.ckid = mmioFOURCC('d', 'a', 't', 'a');
    m_ck.cksize = 0;
    if (mmioCreateChunk(m_hmmio, &m_ck, 0))
        return E_FAIL;
    if (mmioGetInfo(m_hmmio, &m_mmioinfoOut, 0))
        return E_FAIL;
    return S_OK;
}

// 0xC66100
HRESULT CWaveFile::Read(BYTE* pBuffer, DWORD dwSizeToRead, DWORD* pdwSizeRead)
{
    if (m_bIsReadingFromMemory)
    {
        if (!m_pbDataCur)
            return E_FAIL;
        if (pdwSizeRead)
            *pdwSizeRead = 0;
        if (m_pbDataCur + dwSizeToRead > m_pbData + m_ulDataSize)
            dwSizeToRead = m_ulDataSize - static_cast<DWORD>(m_pbDataCur - m_pbData);
        memcpy(pBuffer, m_pbDataCur, dwSizeToRead);   // the SDK sample does not advance the cursor
        if (pdwSizeRead)
            *pdwSizeRead = dwSizeToRead;
        return S_OK;
    }

    if (!m_hmmio)
        return E_FAIL;
    if (!pBuffer)
        return E_INVALIDARG;
    if (!pdwSizeRead)
        return E_FAIL;

    *pdwSizeRead = 0;
    MMIOINFO mmioinfoIn;
    if (mmioGetInfo(m_hmmio, &mmioinfoIn, 0))
        return E_FAIL;

    DWORD cbDataIn = dwSizeToRead;
    if (cbDataIn > m_ck.cksize)
        cbDataIn = m_ck.cksize;
    m_ck.cksize -= cbDataIn;

    for (DWORD cT = 0; cT < cbDataIn; ++cT)
    {
        // Copy the bytes from the io to the buffer.
        if (mmioinfoIn.pchNext == mmioinfoIn.pchEndRead)
        {
            if (mmioAdvance(m_hmmio, &mmioinfoIn, MMIO_READ))
                return E_FAIL;
            if (mmioinfoIn.pchNext == mmioinfoIn.pchEndRead)
                return E_FAIL;
        }
        pBuffer[cT] = *reinterpret_cast<BYTE*>(mmioinfoIn.pchNext);
        ++mmioinfoIn.pchNext;
    }

    if (mmioSetInfo(m_hmmio, &mmioinfoIn, 0))
        return E_FAIL;
    *pdwSizeRead = cbDataIn;
    return S_OK;
}

// 0xC66260
HRESULT CWaveFile::ReadFromData(BYTE* pBuffer, DWORD dwSizeToRead, DWORD* pdwSizeRead)
{
    if (!pdwSizeRead)
        return E_INVALIDARG;
    *pdwSizeRead = 0;
    if (!pBuffer || !m_pbData)
        return E_INVALIDARG;
    // Not in the original (fix): the original capped the copy by the whole file size, not the sample chunk's, so
    // past the samples it read the header's length beyond the buffer; the samples cap it too.
    if (dwSizeToRead > m_dwSize)
        dwSizeToRead = m_dwSize;
    if (dwSizeToRead > m_ulDataSize)
        dwSizeToRead = m_ulDataSize;
    memcpy(pBuffer, m_pbData, dwSizeToRead);
    *pdwSizeRead = dwSizeToRead;
    return S_OK;
}

// ------------------------------------------------------------------------------------------------
// Close
// ------------------------------------------------------------------------------------------------

// 0xC66290
HRESULT CWaveFile::Close()
{
    if (m_dwFlags == WAVEFILE_READ)
    {
        if (m_hmmio)
            mmioClose(m_hmmio, 0);
        m_hmmio = NULL;
        free(m_pResourceBuffer);
        m_pResourceBuffer = NULL;
        m_pbData = NULL;
        m_pbDataCur = NULL;
        m_ulDataSize = 0;
        m_dwSize = 0;
        return S_OK;
    }

    m_mmioinfoOut.dwFlags |= MMIO_DIRTY;
    if (!m_hmmio)
        return E_FAIL;
    if (mmioSetInfo(m_hmmio, &m_mmioinfoOut, 0))
        return E_FAIL;

    // Ascend the output file out of the "data" chunk: this writes its size. Then out of the RIFF chunk.
    if (mmioAscend(m_hmmio, &m_ck, 0))
        return E_FAIL;
    if (mmioAscend(m_hmmio, &m_ckRiff, 0))
        return E_FAIL;

    // Back into the file: an existing "data" chunk gets a zero DWORD (the SDK writes the "fact" sample
    // count here; this build looks for "data").
    mmioSeek(m_hmmio, 0, SEEK_SET);
    if (mmioDescend(m_hmmio, &m_ckRiff, NULL, 0))
        return E_FAIL;
    m_ck.ckid = mmioFOURCC('d', 'a', 't', 'a');
    if (!mmioDescend(m_hmmio, &m_ck, &m_ckRiff, MMIO_FINDCHUNK))
    {
        DWORD dwSamples = 0;
        mmioWrite(m_hmmio, reinterpret_cast<HPSTR>(&dwSamples), sizeof(DWORD));
        mmioAscend(m_hmmio, &m_ck, 0);
    }
    if (mmioAscend(m_hmmio, &m_ckRiff, 0))
        return E_FAIL;
    mmioClose(m_hmmio, 0);
    m_hmmio = NULL;
    return S_OK;
}
