#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "CIFStatic.h"
#include "BSLib/PoolStl.h"    // LString, LVector

class CGWnd;

struct SGWndRuntimeClass;

// CIFNumberWnd (RTTI .?AVCIFNumberWnd@@): a CIFStatic that shows an unsigned number as a row of digit
// pictures (<prefix>0.ddj .. <prefix>9.ddj): SetNumber creates one CIFStatic child per digit (ids
// 2000 + n) in a row from an origin, growing to the left (alignment 0, the last digit at the origin) or
// to the right (alignment 1). Used by the battle arena result window. sizeof 0x4BC (the factory
// CreateObject 0x55D400 allocates 1212 bytes). Runtime-class record 0xEE7940 (registered at 0xD65AF0,
// deleter 0x55C4E0), base CIFStatic.
//
// Primary vtable 0xD89524 (CIFStatic's slots); overrides:
//   0 0x55CB90 GetClassMetadataAddress   1 0x55CBB0 GetClassMetadataValue   2 0x55CBF0 ~CIFNumberWnd
// Secondary (CTextBoard): only the destructor thunk (0x55CBA0).
class CIFNumberWnd : public CIFStatic
{
public:
    // --- CIFStatic slot overrides ---
    // slot 0 (0x55CB90): the CIFNumberWnd runtime-class record (0xEE7940).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x55CBB0): the record's +0x0C dword (its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x55CAE0 (scalar deleting 0x55CBF0 frees through MemCacheFree).
    virtual ~CIFNumberWnd();

public:
    // 0x55D290
    CIFNumberWnd();

    // 0x55D400: factory create entry of the runtime-class record: MemCacheAlloc(0x4BC) + ctor; NULL
    // when the allocation fails.
    static CIFNumberWnd* CreateObject();
    // 0x55C4E0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFNumberWnd* pObject);

    enum
    {
        ALIGN_RIGHT         = 0,        // digits grow to the left of the origin
        ALIGN_LEFT          = 1,        // digits grow to the right of the origin
        ALIGN_COUNT         = 4,        // other values fall back to ALIGN_RIGHT in ConfigureDigits
        DIGIT_CONTROL_FIRST = 2000,
        DIGIT_COUNT         = 10,
    };

    // 0x55CE10 (CNIFBattleArenaResultWnd): the digit pictures <*pPrefix>0.ddj .. 9.ddj, the digit size,
    // the origin and the alignment (0 for values of 4 and above).
    void ConfigureDigits(const LString* pPrefix, int nDigitWidth, int nDigitHeight, int x, int y, BYTE byAlign);
    // 0x55D5B0 (CNIFBattleArenaResultWnd): the digit children of nNumber (decimal) rebuilt.
    void SetNumber(UINT nNumber);

private:
    // 0x55C500: the rectangle {x, y, cx, cy} of digit nIndex (0 = first character) of a number of
    // nCount digits; *pRect is left unchanged for alignments other than 0 / 1.
    void GetDigitRect(RECT* pRect, int nCount, int nIndex);

public:
    BYTE                        m_byAlign;          // +0x380 ALIGN_*
    BYTE                        m_abyPad381[3];     // +0x381
    int                         m_nOriginX;         // +0x384
    int                         m_nOriginY;         // +0x388
    int                         m_nDigitWidth;      // +0x38C
    int                         m_nDigitHeight;     // +0x390
    LString                     m_astrDigitTexture[DIGIT_COUNT];   // +0x394 the picture of digit n
    LVector<CGWnd*>::Type       m_vecDigits;        // +0x4AC the digit children, first character first

private:
    CIFNumberWnd(const CIFNumberWnd&);            // not defined
    CIFNumberWnd& operator=(const CIFNumberWnd&); // not defined
};

C_ASSERT(sizeof(CIFNumberWnd) == 0x4BC);
C_ASSERT(offsetof(CIFNumberWnd, m_byAlign)          == 0x380);
C_ASSERT(offsetof(CIFNumberWnd, m_nOriginX)         == 0x384);
C_ASSERT(offsetof(CIFNumberWnd, m_nDigitHeight)     == 0x390);
C_ASSERT(offsetof(CIFNumberWnd, m_astrDigitTexture) == 0x394);
C_ASSERT(offsetof(CIFNumberWnd, m_vecDigits)        == 0x4AC);

// 0xEE7940: the CIFNumberWnd runtime-class record (defined in CIFNumberWnd.cpp).
extern SGWndRuntimeClass g_CIFNumberWndRuntimeClass;
