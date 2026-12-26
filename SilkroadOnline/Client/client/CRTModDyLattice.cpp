#include "CRTModDyLattice.h"

// 0xC84420
CRTModDyLattice::CRTModDyLattice()
{
    // CRTMod::CRTMod ran first; the compiler installs the CRTModDyLattice vftable. Stamp the mod-type id.
    m_field18 = 9;
}

// 0xC84490 (real dtor; scalar-deleting thunk 0xC844A0 is compiler-generated).
CRTModDyLattice::~CRTModDyLattice() {}

// 0xC84450
int CRTModDyLattice::Initialize(INT_PTR param0C, INT_PTR context08, int param10, INT_PTR param04, int param14)
{
    return CRTMod::Initialize(param0C, context08, param10, param04, param14) != 0;
}

// 0xC84480 (vslot 2)
int CRTModDyLattice::Reserved02(int)
{
    return MeetsContextThreshold();
}
