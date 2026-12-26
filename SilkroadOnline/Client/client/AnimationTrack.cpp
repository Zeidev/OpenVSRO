#include "AnimationTrack.h"
#include "GFXFileManager/JArchiveFm.h"   // CJArchiveFm (ReadString / ReadValue / Read)

// 0xC00630
void AnimationTrack::ReadFromArchive(CJArchiveFm& ar)
{
    ar.ReadString(strBoneName);
    int nKeys;
    ar.ReadValue(nKeys);
    vecKeys.reserve(nKeys);
    // The fill is the identity rotation; the original leaves its translation uninitialised (the keys are
    // overwritten by the read below).
    STransform7 identity = { { 0.0f, 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, 0.0f } };
    vecKeys.resize(nKeys, identity);
    if (nKeys > 0)
        ar.ReadRaw(&vecKeys[0], 28 * nKeys);
}
