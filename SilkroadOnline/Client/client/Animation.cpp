#include "Animation.h"
#include "GFXFileManager/JArchiveFm.h"   // CJArchiveFm (ReadString / ReadValue / Read)

// 0xC00D90: the name, both vectors and the tracks construct empty (the original assigns the name a
// zero-length copy of an empty literal).
Animation::Animation()
    : m_dwDuration(0)
    , m_dwHeader24(0)
    , m_dwHeader28(1)
{
}

// 0xC01550: the original erases the tracks, frees the key-time vector, tidies the track vector and frees
// the name; the members' own destructors do the same.
Animation::~Animation()
{
}

// 0xC014E0
void Animation::ClearTracks()
{
    m_tracks.erase(m_tracks.begin(), m_tracks.end());
}

// 0xC00E20
int Animation::GetTrackCount() const
{
    return static_cast<int>(m_tracks.size());
}

// 0xC01CA0
void Animation::ReadFromArchive(CJArchiveFm& ar)
{
    ar.ReadString(m_strName);
    ar.ReadValue(m_dwDuration);
    ar.ReadValue(m_dwHeader24);
    ar.ReadValue(m_dwHeader28);

    int nKeys;
    ar.ReadValue(nKeys);
    m_vecKeyTimes.reserve(nKeys);
    m_vecKeyTimes.resize(nKeys, 0);
    if (nKeys > 0)
        ar.ReadRaw(&m_vecKeyTimes[0], 4 * nKeys);

    int nTracks;
    ar.ReadValue(nTracks);
    m_tracks.resize(nTracks);
    for (int i = 0; i < nTracks; ++i)
        m_tracks[i].ReadFromArchive(ar);
}
