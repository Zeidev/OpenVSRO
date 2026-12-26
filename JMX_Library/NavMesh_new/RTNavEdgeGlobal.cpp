#include "NavMesh_new/RTNavEdgeGlobal.h"
#include "NavMesh_new/RTNavEdge.h"             // CRTNavCellQuad
#include "GFXFileManager/JArchiveFm.h"

#include <math.h>

// Obj::GetField_0x30
BYTE CRTNavEdge::GetFlag30()
{
    return m_byFlag30;
}

// Obj::FieldPtr_0x14
NavEdgeLine* CRTNavEdge::GetMember14()
{
    return &m_NavEdge.m_Line;
}

// Obj::SetField_0x30
BYTE CRTNavEdge::SetFlag30(BYTE byValue)
{
    m_byFlag30 = byValue;
    return byValue;
}

// sub_9A76D0. The x87 compares: fEpsilon < fDist gives 2; otherwise -fEpsilon > fDist gives 1
// (an unordered compare gives 0).
int NavEdgeLine::Classify(const Point2D* pPoint, float fEpsilon)
{
    if (!bNormal)
        ComputeNormal();
    float fDX = pPoint->x - line.p0.x;
    float fDZ = pPoint->z - line.p0.z;
    float fDist = (float)((double)normal.z * fDZ + (double)normal.x * fDX);
    if (fEpsilon < fDist)
        return 2;
    return (-fEpsilon > fDist) ? 1 : 0;
}

// sub_9A7750
void NavEdgeLine::ComputeNormal()
{
    normal.x = line.p1.x - line.p0.x;
    normal.z = line.p1.z - line.p0.z;
    Normalize(&normal);
    float fX = normal.z;
    normal.z = -normal.x;
    normal.x = fX;
    bNormal = true;
}

static float NavLength(const Point2D& v)
{
    // The x87 code stores the sum of the products and the square root as floats.
    float fLenSq = (float)((double)v.z * v.z + (double)v.x * v.x);
    return (float)sqrt(fLenSq);
}

void NavEdgeLine::StepTowardCenter(Point2D* pPoint, float fCenterX, float fCenterZ)
{
    // Both cell shapes use the same step (GS 0xB45DE8, client 0xE1B850).
    static const double s_dStep = 0.19999998807907104;
    Point2D dir;
    dir.x = fCenterX - pPoint->x;
    dir.z = fCenterZ - pPoint->z;
    if (NavLength(dir) > s_dStep)
    {
        Normalize(&dir);
        dir.x = (float)(dir.x * s_dStep);
        dir.z = (float)(dir.z * s_dStep);
    }
    pPoint->x += dir.x;
    pPoint->z += dir.z;
}

// sub_9A77A0
void NavEdgeLine::Normalize(Point2D* pv)
{
    float fLen = NavLength(*pv);
    double dInv = 0.0;
    if (fLen > 0.0)
        dInv = 1.0 / fLen;
    float fInv = (float)dInv;
    pv->x = pv->x * fInv;
    pv->z = fInv * pv->z;
}

#ifdef SRO_CLIENT
// sro_client 0x40F330
float NavEdgeLine::GetDistance(const Point2D* pPoint)
{
    if (!bNormal)
        ComputeNormal();
    float fDX = pPoint->x - line.p0.x;
    float fDZ = pPoint->z - line.p0.z;
    return normal.z * fDZ + normal.x * fDX;
}

// sro_client 0x40F3C0
void NavEdgeLine::GetDirection(Point2D* pOut) const
{
    pOut->x = line.p1.x - line.p0.x;
    pOut->z = line.p1.z - line.p0.z;
    Normalize(pOut);
}
#endif

// sub_9A7870
int CRTNavEdge::Classify(const Point2D* pPoint, float fEpsilon)
{
    return m_NavEdge.m_Line.Classify(pPoint, fEpsilon);
}

// sub_9A7810
BOOL CRTNavEdge::IsBorder()
{
    return (m_byFlag30 & 3) != 0;
}

// sub_9A7820: through the vftable of the edge part (a NavEdgeGlobal in CRTNavEdgeGlobal).
int CRTNavEdge::IsGlobal()
{
    NavEdge* pEdge = &m_NavEdge;
    return pEdge->IsGlobal();
}

// sub_9A7890
int CRTNavEdge::IsInternal()
{
    NavEdge* pEdge = &m_NavEdge;
    return pEdge->IsInternal();
}

// 0x9A7320 (ReturnConst_2_2)
BYTE CRTNavCellQuad::Slot07()
{
    return 2;
}

// ---------------------------------------------------------------------------------------------
// NavEdgeGlobal slots 2 / 3. The two region WORDs belong to the CRTNavEdgeGlobal whose edge
// part this is (+0x28 of the edge part is CRTNavEdgeGlobal +0x38): the rewrite keeps them in
// the owner (RTNavEdgeGlobal.h), so the owner is found from the edge part's place in it.

namespace
{

inline CRTNavEdgeGlobal* NavEdgeGlobal_GetOwner(NavEdgeGlobal* pEdge)
{
    return reinterpret_cast<CRTNavEdgeGlobal*>(reinterpret_cast<BYTE*>(pEdge)
                                               - FIELD_OFFSET(CRTNavEdge, m_NavEdge));
}

inline WORD* Archive_WriteWord(CJArchiveFm* pArchive, WORD wValue)
{
    if (pArchive->m_pCur + 2 > pArchive->m_pEnd)
        pArchive->Flush();
    WORD* pDst = reinterpret_cast<WORD*>(pArchive->m_pCur);
    *pDst = wValue;
    pArchive->m_pCur += 2;
    return pDst;
}

inline const WORD* Archive_ReadWord(CJArchiveFm* pArchive, WORD* pwValue)
{
    if (!pArchive->EnsureBuffered(2))
    {
        *pwValue = 0;
        return NULL;
    }
    const WORD* pSrc = reinterpret_cast<const WORD*>(pArchive->m_pCur);
    *pwValue = *pSrc;
    pArchive->m_pCur += 2;
    return pSrc;
}

// The CRTNavEdge whose edge part (+0x10) this is: the flag, the sides and the cell indexes
// NavEdge::Write / Read move are its members in the rewrite.
inline CRTNavEdge* NavEdge_GetOwner(NavEdge* pEdge)
{
    return reinterpret_cast<CRTNavEdge*>(reinterpret_cast<BYTE*>(pEdge)
                                         - FIELD_OFFSET(CRTNavEdge, m_NavEdge));
}

inline void Archive_WriteByte(CJArchiveFm* pArchive, BYTE byValue)
{
    if (pArchive->m_pCur + 1 > pArchive->m_pEnd)
        pArchive->Flush();
    *pArchive->m_pCur++ = byValue;
}

inline void Archive_ReadByte(CJArchiveFm* pArchive, BYTE* pbyValue)
{
    pArchive->ReadValue(*pbyValue);
}

}  // namespace

// NavEdge::vf02
int NavEdge::Write(CJArchiveFm* pArchive)
{
    pArchive->WriteRaw(&m_Line.line, 0x10);
    CRTNavEdge* pOwner = NavEdge_GetOwner(this);
    Archive_WriteByte(pArchive, pOwner->m_byFlag30);
    Archive_WriteByte(pArchive, pOwner->m_bySideA);
    Archive_WriteByte(pArchive, pOwner->m_bySideB);
    Archive_WriteWord(pArchive, pOwner->m_wCellA);
    return (int)(INT_PTR)Archive_WriteWord(pArchive, pOwner->m_wCellB);
}

// NavEdge::vf03
int NavEdge::Read(CJArchiveFm* pArchive)
{
    pArchive->ReadRaw(&m_Line.line, 0x10);
    CRTNavEdge* pOwner = NavEdge_GetOwner(this);
    Archive_ReadByte(pArchive, &pOwner->m_byFlag30);
    Archive_ReadByte(pArchive, &pOwner->m_bySideA);
    Archive_ReadByte(pArchive, &pOwner->m_bySideB);
    Archive_ReadWord(pArchive, &pOwner->m_wCellA);
    return (int)(INT_PTR)Archive_ReadWord(pArchive, &pOwner->m_wCellB);
}

// NavEdgeGlobal::vf02
int NavEdgeGlobal::Write(CJArchiveFm* pArchive)
{
    NavEdge::Write(pArchive);
    CRTNavEdgeGlobal* pOwner = NavEdgeGlobal_GetOwner(this);
    Archive_WriteWord(pArchive, pOwner->m_awAssocRgn[0]);
    return (int)(INT_PTR)Archive_WriteWord(pArchive, pOwner->m_awAssocRgn[1]);
}

// NavEdgeGlobal::vf03
int NavEdgeGlobal::Read(CJArchiveFm* pArchive)
{
    NavEdge::Read(pArchive);
    CRTNavEdgeGlobal* pOwner = NavEdgeGlobal_GetOwner(this);
    Archive_ReadWord(pArchive, &pOwner->m_awAssocRgn[0]);
    return (int)(INT_PTR)Archive_ReadWord(pArchive, &pOwner->m_awAssocRgn[1]);
}
