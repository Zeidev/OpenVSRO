#include "GFXFileManager/JArchiveFm.h"      // CJArchiveFm (winsock2.h before windows.h)
#include "SCameraVecTrack.h"

// The time epsilon below which a segment is treated as zero-length (float constant 1e-4, as in 0x4E55E0
// / 0x4E5770); written as the exact widened value the binary compares against.
static const float kTimeEpsilon = 0.00009999999747378752f;

// 0x4E6A40 / 0xA1BA30 / init 0x4E62D0
SCameraVecTrack::SCameraVecTrack()
    : m_initMinusOne(-1.0f),
      m_initZero0(0.0f),
      m_initZero1(0.0f),
      pfnPrepare(0),
      pfnInterpolate(CatmullRomVec3),   // vec3 Catmull-Rom (the default when the ctor arg is null)
      cursor(0)
{
    result[0] = result[1] = result[2] = 0.0f;
}

// 0x4E55E0
const float* SCameraVecTrack::Evaluate(float t)
{
    const int n = (int)keys.size();
    // Verified from the binary: the cursor is rewound whenever the key count is >= it (i.e. almost
    // always), so in practice the search restarts at 0 each call. Kept faithful.
    if ( n >= cursor || cursor < 0 )
        cursor = 0;
    if ( cursor > 0 && keys[cursor - 1].time > t )
        cursor = 0;

    int i = cursor;
    if ( i >= n )   // at/after the end -> clamp to the last key
    {
        const SPosKey& last = keys[n - 1];
        result[0] = last.x; result[1] = last.y; result[2] = last.z;
        return result;
    }
    for ( ;; )
    {
        if ( keys[i].time >= t )
            break;
        if ( ++i >= n )   // t is past the last key -> clamp to the last key
        {
            const SPosKey& last = keys[n - 1];
            result[0] = last.x; result[1] = last.y; result[2] = last.z;
            return result;
        }
    }
    cursor = i;
    if ( i == 0 )   // t is before the first key -> clamp to the first key
    {
        const SPosKey& first = keys[0];
        result[0] = first.x; result[1] = first.y; result[2] = first.z;
        return result;
    }

    const SPosKey& prev = keys[i - 1];
    const float span  = keys[i].time - prev.time;
    const float alpha = ( span <= kTimeEpsilon ) ? 0.0f : ( t - prev.time ) / span;
    return EvaluateSegment(alpha, i - 1);
}

// 0x4E4530
const float* SCameraVecTrack::EvaluateSegment(float alpha, int seg)
{
    const int n = (int)keys.size();
    if ( seg < 0 )              // before the first segment -> clamp to the first key
    {
        const SPosKey& k = keys[0];
        result[0] = k.x; result[1] = k.y; result[2] = k.z;
        return result;
    }
    if ( seg >= n - 1 )         // past the last segment -> clamp to the last key
    {
        const SPosKey& k = keys[n - 1];
        result[0] = k.x; result[1] = k.y; result[2] = k.z;
        return result;
    }

    // Catmull-Rom neighbourhood around the segment [seg, seg+1], clamped at the ends.
    SPosKey& p0 = keys[seg > 0 ? seg - 1 : 0];
    SPosKey& p1 = keys[seg];
    SPosKey& p2 = keys[seg + 1];
    SPosKey& p3 = keys[(seg == n - 2) ? seg + 1 : seg + 2];

    if ( pfnPrepare )
    {
        // Angle tracks: unwrap copies of the control points before interpolating (the keys stay intact).
        float c0[3] = { p0.x, p0.y, p0.z };
        float c1[3] = { p1.x, p1.y, p1.z };
        float c2[3] = { p2.x, p2.y, p2.z };
        float c3[3] = { p3.x, p3.y, p3.z };
        pfnPrepare(c0, c1, c2, c3);
        pfnInterpolate(this, alpha, result, c0, c1, c2, c3);
    }
    else
    {
        pfnInterpolate(this, alpha, result,
                       (float*)&p0, (float*)&p1, (float*)&p2, (float*)&p3);
    }
    return result;
}

// 0x4E6040
int SCameraVecTrack::InsertKey(float t, const float* pPosition)
{
    SPosKey key;
    key.x = pPosition[0];
    key.y = pPosition[1];
    key.z = pPosition[2];
    key.time = t;
    int nIndex = 0;
    LVector<SPosKey>::Type::iterator it = keys.begin();
    for ( ; it != keys.end(); ++it, ++nIndex )
    {
        if ( it->time - t > 0.0f )
            break;
    }
    keys.insert(it, key);
    return nIndex;
}

// 0xA19CE0: the keys as one block behind their count. The cursor is kept.
void SCameraVecTrack::Serialize(CJArchiveFm& ar)
{
    if ( ar.m_bWrite )
    {
        UINT nCount = (UINT)keys.size();
        ar.WriteValue(nCount);
        // No block for a track without keys (the original addresses its first key anyway).
        if ( nCount )
            ar.WriteRaw(&keys[0], nCount * sizeof(SPosKey));
        return;
    }
    keys.clear();
    UINT nCount;
    ar.ReadValue(nCount);
    keys.resize(nCount);
    if ( nCount )
        ar.ReadRaw(&keys[0], nCount * sizeof(SPosKey));
}
