#include "GFXFileManager/JArchiveFm.h"      // CJArchiveFm (winsock2.h before windows.h)
#include "SCameraScalarTrack.h"

// The time epsilon below which a segment is treated as zero-length (float constant 1e-4, as in 0x4E55E0
// / 0x4E5770); written as the exact widened value the binary compares against.
static const float kTimeEpsilon = 0.00009999999747378752f;

// 0x4E6AB0 / 0xA1BA90 / init 0x4E6320
SCameraScalarTrack::SCameraScalarTrack()
    : m_initMinusOne(-1.0f),
      m_initZero0(0.0f),
      m_initZero1(0.0f),
      pfnPrepare(0),
      pfnInterpolate(CatmullRomScalar),   // scalar Catmull-Rom
      cursor(0),
      result(0.0f)
{
}

// 0x4E5770
const float* SCameraScalarTrack::Evaluate(float t)
{
    const int n = (int)keys.size();
    if ( n >= cursor || cursor < 0 )
        cursor = 0;
    if ( cursor > 0 && keys[cursor - 1].time > t )
        cursor = 0;

    int i = cursor;
    if ( i >= n )
    {
        result = keys[n - 1].value;
        return &result;
    }
    for ( ;; )
    {
        if ( keys[i].time >= t )
            break;
        if ( ++i >= n )
        {
            result = keys[n - 1].value;
            return &result;
        }
    }
    cursor = i;
    if ( i == 0 )
    {
        result = keys[0].value;
        return &result;
    }

    const SScalarKey& prev = keys[i - 1];
    const float span  = keys[i].time - prev.time;
    const float alpha = ( span <= kTimeEpsilon ) ? 0.0f : ( t - prev.time ) / span;
    return EvaluateSegment(alpha, i - 1);
}

// 0x4E4770
const float* SCameraScalarTrack::EvaluateSegment(float alpha, int seg)
{
    const int n = (int)keys.size();
    if ( seg < 0 )
    {
        result = keys[0].value;
        return &result;
    }
    if ( seg >= n - 1 )
    {
        result = keys[n - 1].value;
        return &result;
    }

    SScalarKey& p0 = keys[seg > 0 ? seg - 1 : 0];
    SScalarKey& p1 = keys[seg];
    SScalarKey& p2 = keys[seg + 1];
    SScalarKey& p3 = keys[(seg == n - 2) ? seg + 1 : seg + 2];

    if ( pfnPrepare )
    {
        float c0 = p0.value, c1 = p1.value, c2 = p2.value, c3 = p3.value;
        pfnPrepare(&c0, &c1, &c2, &c3);
        pfnInterpolate(this, alpha, &result, &c0, &c1, &c2, &c3);
    }
    else
    {
        pfnInterpolate(this, alpha, &result,
                       &p0.value, &p1.value, &p2.value, &p3.value);
    }
    return &result;
}

// 0x4E6170
int SCameraScalarTrack::InsertKey(float t, const float* pValue)
{
    SScalarKey key;
    key.value = *pValue;
    key.time = t;
    int nIndex = 0;
    LVector<SScalarKey>::Type::iterator it = keys.begin();
    for ( ; it != keys.end(); ++it, ++nIndex )
    {
        if ( it->time - t > 0.0f )
            break;
    }
    keys.insert(it, key);
    return nIndex;
}

// 0xA19DD0: the keys as one block behind their count. The cursor is kept.
void SCameraScalarTrack::Serialize(CJArchiveFm& ar)
{
    if ( ar.m_bWrite )
    {
        UINT nCount = (UINT)keys.size();
        ar.WriteValue(nCount);
        // No block for a track without keys (the original addresses its first key anyway).
        if ( nCount )
            ar.WriteRaw(&keys[0], nCount * sizeof(SScalarKey));
        return;
    }
    keys.clear();
    UINT nCount;
    ar.ReadValue(nCount);
    keys.resize(nCount);
    if ( nCount )
        ar.ReadRaw(&keys[0], nCount * sizeof(SScalarKey));
}
