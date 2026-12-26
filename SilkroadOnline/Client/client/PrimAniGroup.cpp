#include "PrimAniGroup.h"
#include "CPrimAnimation.h"
#include "GFXFileManager/JArchiveFm.h"   // CJArchiveFm: WriteValue / Write / ReadValue / Read

CMemPool<0x5330303035360000ui64, PrimAniGroup,  1000, 1> g_poolPrimAniGroup;   // 0x1113318 "S00056"
CMemPool<0x5330303034310000ui64, SAniTypeEntry, 1000, 1> g_poolAniTypeEntry;   // 0x1113FF0 "S00041"

// ==================================================================================================
// PrimAniGroup
// ==================================================================================================

// 0xBE0340. The name and the map construct themselves.
PrimAniGroup::PrimAniGroup()
{
}

// 0xBE03C0
PrimAniGroup::~PrimAniGroup()
{
    ClearAnimationTypes();
}

// 0xC0F650
void PrimAniGroup::ClearAnimationTypes()
{
    for (TypeMap::iterator it = mapTypes.begin(); it != mapTypes.end(); ++it)
        g_poolAniTypeEntry.Delete(it->second);
    mapTypes.clear();
}

// 0xC0E950
SAniTypeEntry* PrimAniGroup::FindAnimationType(DWORD nType)
{
    TypeMap::iterator it = mapTypes.find(nType);
    if (it == mapTypes.end())
        return 0;
    return it->second;
}

// 0xC0F470
SAniTypeEntry* PrimAniGroup::SetAnimationType(DWORD nType, CPrimAnimation* pAnimation)
{
    TypeMap::iterator it = mapTypes.find(nType);
    if (it != mapTypes.end())
    {
        it->second->pAnimation = pAnimation;
        return it->second;
    }
    SAniTypeEntry* pEntry = g_poolAniTypeEntry.New();
    mapTypes[nType] = pEntry;
    pEntry->pAnimation = pAnimation;
    return pEntry;
}

// 0xC0F8A0
int PrimAniGroup::RemoveAnimationType(DWORD nType)
{
    TypeMap::iterator it = mapTypes.find(nType);
    if (it != mapTypes.end())
    {
        g_poolAniTypeEntry.Delete(it->second);
        mapTypes.erase(it);
    }
    return (int)mapTypes.size();
}

// 0xC0E660. Per entry: the type, the index of its animation in vecAnimations (-1: none or not
// found), the events and the curve.
void PrimAniGroup::WriteAnimationTypes(CJArchiveFm* pAr, const PrimitiveVector& vecAnimations)
{
    CJArchiveFm& ar = *pAr;
    ar.WriteValue((int)mapTypes.size());
    for (TypeMap::iterator it = mapTypes.begin(); it != mapTypes.end(); ++it)
    {
        DWORD          nType  = it->first;
        SAniTypeEntry* pEntry = it->second;
        int            nIndex = -1;
        if (pEntry->pAnimation)
        {
            int nAt = 0;
            for (PrimitiveVector::const_iterator a = vecAnimations.begin(); a != vecAnimations.end(); ++a, ++nAt)
            {
                if (*a == pEntry->pAnimation)
                {
                    nIndex = nAt;
                    break;
                }
            }
        }
        ar.WriteValue(nType);
        ar.WriteValue(nIndex);
        WriteAnimationEvents(pAr, pEntry->mapEvents);
        WriteAnimationCurve(pAr, pEntry->vecCurve, pEntry->fCurveScale);
    }
}

// 0xC0F500
void PrimAniGroup::ReadAnimationTypes(CJArchiveFm* pAr, const PrimitiveVector& vecAnimations)
{
    CJArchiveFm& ar = *pAr;
    int nCount = 0;
    ar.ReadValue(nCount);
    for (int i = 0; i < nCount; ++i)
    {
        DWORD nType  = 0;
        int   nIndex = 0;
        ar.ReadValue(nType).ReadValue(nIndex);
        CPrimAnimation* pAnimation = 0;
        if (nIndex >= 0)
            pAnimation = static_cast<CPrimAnimation*>(vecAnimations[nIndex]);
        SAniTypeEntry* pEntry = SetAnimationType(nType, pAnimation);
        ReadAnimationEvents(pAr, pEntry->mapEvents);
        ReadAnimationCurve(pAr, pEntry->vecCurve, &pEntry->fCurveScale);
    }
}

// ==================================================================================================
// Event / curve streams
// ==================================================================================================

// 0xBFE130
BOOL WriteAnimationEvents(CJArchiveFm* pAr, const SAniTypeEntry::EventMap& mapEvents)
{
    pAr->WriteValue((int)mapEvents.size());
    for (SAniTypeEntry::EventMap::const_iterator it = mapEvents.begin(); it != mapEvents.end(); ++it)
        WriteAnimationEventKey(*pAr, it->second);
    return TRUE;
}

// 0xC00EB0. An event whose second word is 0 is dropped.
BOOL ReadAnimationEvents(CJArchiveFm* pAr, SAniTypeEntry::EventMap& mapEvents)
{
    mapEvents.clear();
    int nCount = 0;
    pAr->ReadValue(nCount);
    SAnimationEventKey key;
    for (int i = 0; i < nCount; ++i)
    {
        ReadAnimationEventKey(*pAr, key);
        if (key.dw04)
            mapEvents.insert(SAniTypeEntry::EventMap::value_type(key.dw00, key));
    }
    return TRUE;
}

// 0xC00770
BOOL WriteAnimationCurve(CJArchiveFm* pAr, SAniTypeEntry::CurveVector& vecCurve, float fScale)
{
    if (vecCurve.empty())
    {
        vecCurve.reserve(2);
        vecCurve.push_back(D3DXVECTOR2(0.0f, 0.0f));
        vecCurve.push_back(D3DXVECTOR2(1.0f, 1.0f));
    }
    pAr->WriteValue((int)vecCurve.size());
    pAr->WriteValue(fScale);
    for (SAniTypeEntry::CurveVector::iterator it = vecCurve.begin(); it != vecCurve.end(); ++it)
        pAr->WriteRaw(&*it, sizeof(D3DXVECTOR2));
    return TRUE;
}

// 0xC00890
BOOL ReadAnimationCurve(CJArchiveFm* pAr, SAniTypeEntry::CurveVector& vecCurve, float* pfScale)
{
    vecCurve.clear();
    int nCount = 0;
    pAr->ReadValue(nCount);
    if (!nCount)
        return FALSE;
    pAr->ReadValue(*pfScale);
    vecCurve.resize(nCount, D3DXVECTOR2());
    if (nCount > 0)
        pAr->ReadRaw(&vecCurve[0], nCount * sizeof(D3DXVECTOR2));
    return TRUE;
}

// 0xBFC620
float EvaluateBlendCurve(const SAniTypeEntry::CurveVector& curve, float t)
{
    if (t <= 0.0f)
        return 0.0f;
    if (t >= 1.0f)
        return 1.0f;
    const int nPoints = static_cast<int>(curve.size());
    if (!nPoints)
        return t;

    // The first point at or after t (a point at x 0 never qualifies).
    int nNext = 0;
    while (nNext < nPoints && !(curve[nNext].x >= t && curve[nNext].x != 0.0f))
        ++nNext;

    if (nNext == nPoints)
    {
        // Past the last point: toward (1, 1).
        const D3DXVECTOR2& last = curve[nPoints - 1];
        return (float)((t - last.x) * ((1.0 - last.y) / (1.0 - last.x)) + last.y);
    }
    if (nNext == 0)
        return (float)(t * (curve[0].y / curve[0].x));   // from (0, 0)

    const D3DXVECTOR2& prev = curve[nNext - 1];
    const D3DXVECTOR2& next = curve[nNext];
    return (float)((next.y - prev.y) / (next.x - prev.x) * (t - prev.x) + prev.y);
}
