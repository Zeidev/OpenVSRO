#include "CRTModDyVertex.h"

// 0xC842E0
CRTModDyVertex::CRTModDyVertex()
{
    // CRTMod::CRTMod ran first (installs the base vftable and defaults, m_field18 = -1); the compiler then
    // installs the CRTModDyVertex vftable. Stamp the mod-type id.
    m_field18 = 8;
}

// 0xC84350 (real dtor; the scalar-deleting thunk 0xC84360 is compiler-generated). Reinstalls the vftable
// and runs ~CRTMod, which frees the pooled name buffer.
CRTModDyVertex::~CRTModDyVertex() {}

// 0xC84310
int CRTModDyVertex::Initialize(INT_PTR param0C, INT_PTR context08, int param10, INT_PTR param04, int param14)
{
    return CRTMod::Initialize(param0C, context08, param10, param04, param14) != 0;
}

// 0xC84340 (vslot 2)
int CRTModDyVertex::Reserved02(int)
{
    return MeetsContextThreshold();
}
