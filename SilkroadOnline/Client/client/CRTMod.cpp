#include "CRTMod.h"

// 0xC455B0
CRTMod::CRTMod()
{
    // vftable installed by the compiler. Clear the config words, set the -1 sentinel and the default
    // threshold 0.5. m_name default-constructs to the empty inline state (its proxy word at +0x1C is
    // left untouched, exactly as the original).
    m_field04 = 0;
    m_field0C = 0;
    m_context08 = 0;
    m_field10 = 0;
    m_field14 = 0;
    m_field18 = 0xFFFFFFFF;
    m_field38 = 0;
    m_threshold = 0.5f;
}

// 0xC456C0
CRTMod::~CRTMod()
{
    // vftable reinstalled by the compiler. The name's heap buffer is freed by m_name's implicit
    // destructor after this body. Returns 0 in the original; a direct destructor call discards it.
}

// 0xC43750
int CRTMod::Initialize(INT_PTR param0C, INT_PTR context08, int param10, INT_PTR param04, int param14)
{
    m_field0C = param0C;
    m_field10 = param10;
    m_context08 = context08;
    m_field14 = param14;
    m_field04 = param04;
    return 1;
}

// 0xC43780
BOOL CRTMod::MeetsContextThreshold()
{
    // Compare this modifier's threshold against the context object's compareValue (+0x7C). The compare
    // is done in x87 double precision in the original; the result is the `>=` test.
    return m_threshold >= ((const SRTModContext*)m_context08)->compareValue;
}

// slots 2..14: empty reserved virtuals (bare `retn 4`, slots 3 / 7 / 10 / 12 no argument; eax left undefined,
// modeled as 0).
int CRTMod::Reserved02(int) { return 0; }
int CRTMod::Reserved03() { return 0; }
int CRTMod::Reserved04(int, INT_PTR, int*) { return 0; }
int CRTMod::Reserved05(int, int*) { return 0; }
int CRTMod::Reserved06(int) { return 0; }
int CRTMod::Reserved07() { return 0; }
int CRTMod::Reserved08(int) { return 0; }
int CRTMod::Reserved09(CRTModRegistry*) { return 0; }
int CRTMod::Reserved10() { return 0; }
int CRTMod::Reserved11(int) { return 0; }
int CRTMod::Reserved12() { return 0; }
int CRTMod::Reserved13(INT_PTR) { return 0; }
int CRTMod::Reserved14(int) { return 0; }
