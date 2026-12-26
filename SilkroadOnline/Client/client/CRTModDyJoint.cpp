#include "CRTModDyJoint.h"

// 0xC84380
CRTModDyJoint::CRTModDyJoint()
{
    // CRTMod::CRTMod ran first; the compiler installs the CRTModDyJoint vftable. Stamp the mod-type id.
    m_field18 = 7;
}

// 0xC843F0 (real dtor; scalar-deleting thunk 0xC84400 is compiler-generated).
CRTModDyJoint::~CRTModDyJoint() {}

// 0xC843B0
int CRTModDyJoint::Initialize(INT_PTR param0C, INT_PTR context08, int param10, INT_PTR param04, int param14)
{
    return CRTMod::Initialize(param0C, context08, param10, param04, param14) != 0;
}

// 0xC843E0 (vslot 2)
int CRTModDyJoint::Reserved02(int)
{
    return MeetsContextThreshold();
}
