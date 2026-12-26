#include "CIFNumberWnd.h"
#include <stdio.h>                              // sprintf_s
#include <string.h>                             // strlen
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0xEE7940 (registered at 0xD65AF0): "CIFNumberWnd", sizeof 0x4BC, base CIFStatic.
SGWndRuntimeClass g_CIFNumberWndRuntimeClass("CIFNumberWnd", CIFNumberWnd::CreateObject, CIFNumberWnd::DestroyObject,
                                   &g_CIFStaticRuntimeClass, sizeof(CIFNumberWnd), 0);

// 0x55D290
CIFNumberWnd::CIFNumberWnd()   // : CIFStatic() (0x64D5F0)
{
}

// 0x55CAE0: ~CIFStatic (0x64D690).
CIFNumberWnd::~CIFNumberWnd()
{
    // The digit vector and the ten picture names go implicitly (the children belong to the window tree).
}

// 0x55D400
CIFNumberWnd* CIFNumberWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFNumberWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFNumberWnd();
}

// 0x55C4E0
void CIFNumberWnd::DestroyObject(CIFNumberWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFNumberWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x55CB90)
void* CIFNumberWnd::GetClassMetadataAddress()
{
    return &g_CIFNumberWndRuntimeClass;
}

// slot 1 (0x55CBB0): the dword at record+0x0C.
INT_PTR CIFNumberWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFNumberWndRuntimeClass.pParent;
}

// 0x55CE10
void CIFNumberWnd::ConfigureDigits(const LString* pPrefix, int nDigitWidth, int nDigitHeight, int x, int y,
                                   BYTE byAlign)
{
    m_byAlign      = byAlign < ALIGN_COUNT ? byAlign : (BYTE)ALIGN_RIGHT;
    m_nDigitWidth  = nDigitWidth;
    m_nDigitHeight = nDigitHeight;
    m_nOriginX     = x;
    m_nOriginY     = y;
    for ( int nDigit = 0; nDigit < DIGIT_COUNT; ++nDigit )
    {
        char szDigit[4] = { 0 };
        sprintf_s(szDigit, sizeof(szDigit), "%d", nDigit);
        m_astrDigitTexture[nDigit] = *pPrefix;
        m_astrDigitTexture[nDigit].append(szDigit, strlen(szDigit));
        m_astrDigitTexture[nDigit].append(".ddj", 4);
    }
}

// 0x55C500
void CIFNumberWnd::GetDigitRect(RECT* pRect, int /*nCount*/, int nIndex)
{
    int x;
    if ( m_byAlign == ALIGN_RIGHT )
        x = m_nOriginX - m_nDigitWidth * (nIndex + 1);
    else if ( m_byAlign == ALIGN_LEFT )
        x = m_nOriginX + nIndex * m_nDigitWidth;
    else
        return;
    pRect->left   = x;
    pRect->top    = m_nOriginY;
    pRect->right  = m_nDigitWidth;
    pRect->bottom = m_nDigitHeight;
}

// 0x55D5B0
void CIFNumberWnd::SetNumber(UINT nNumber)
{
    for ( UINT i = 0; i < m_vecDigits.size(); ++i )
    {
        if ( m_vecDigits[i] )
            CGWnd::DestroyWnd(m_vecDigits[i]);
    }
    m_vecDigits.clear();

    char szNumber[16] = { 0 };
    sprintf_s(szNumber, sizeof(szNumber), "%u", nNumber);
    const int nCount = (int)strlen(szNumber);
    for ( int i = 0; i < nCount; ++i )
    {
        CGWnd* pDigit;
        if ( (UINT)i < m_vecDigits.size() )
        {
            pDigit = m_vecDigits[i];
        }
        else
        {
            RECT rcDigit;
            GetDigitRect(&rcDigit, nCount, i);
            pDigit = CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &rcDigit, DIGIT_CONTROL_FIRST + i, 0);
            if ( pDigit )
                m_vecDigits.push_back(pDigit);
        }

        // Alignment 0 takes the characters from the end, 1 from the start; other alignments show digit 0.
        UINT nDigit = 0;
        if ( m_byAlign == ALIGN_RIGHT )
            nDigit = (UINT)(szNumber[nCount - 1 - i] - '0');
        else if ( m_byAlign == ALIGN_LEFT )
            nDigit = (UINT)(szNumber[i] - '0');
        if ( nDigit > 9 )
            continue;
        if ( pDigit )
            static_cast<CIFWnd*>(pDigit)->SetPrimaryTextureName(m_astrDigitTexture[nDigit], 0, 0);
    }
}
