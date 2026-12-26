#include "CPrimAnimation.h"
#include "CGlobalObj.h"   // g_GlobalObj (0x01112FB0): file manager 0
#include <string.h>   // memcpy / memset
#include "GFXFileManager/JArchiveFm.h"   // real CJArchiveFm reader + IFileManager (OpenArchive slot 10)

#include "client/JmxvFileHeader.h"   // JmxvBigEndianTag; BSAssertDialog
#include <intrin.h>                  // __debugbreak

// The archive reader is the ported CJArchiveFm, opened through the real IFileManager::OpenArchive.

static const char s_szPrimAnimationFile[] =
    "D:\\Project\\SilkroadOnline\\TOOLS & PLUGINS\\SimpleViewer\\objengine\\PrimAnimation.cpp";

// 0xBFCFB0 (__stdcall(archive, header)): read the 20-byte .ban header and check it. A file shorter than
// the header asserts and fails; a version other than "0102" asserts and fails after the tag check; a tag
// other than "BAN " asserts and fails.
static BOOL ValidateAnimationFileHeader(CJArchiveFm& ar, char (&header)[20])
{
    BOOL bResult = TRUE;
    char szPath[1024];
    ar.m_pFileManager->GetFileName(ar.m_hFile, szPath, sizeof(szPath));
    if (ar.m_pFileManager->GetFileSize(ar.m_hFile, NULL) < sizeof(header))
    {
        if (!BSAssertDialog(188, s_szPrimAnimationFile, "%s, File Version Error.", szPath))
            __debugbreak();
        return FALSE;
    }

    ar.Read(header, sizeof(header));
    const BOOL bTagOk = JmxvBigEndianTag(header + 4) == 'BAN ';
    const DWORD dwFileVersion = JmxvBigEndianTag(header + 8);
    if (dwFileVersion != '0102')
    {
        // "%s, File Version Error.\n[current version: %d - file version: %d]" (CP949)
        if (!BSAssertDialog(199, s_szPrimAnimationFile,
                            "%s, File Version Error.\n[\xC7\xF6\xC0\xE7 \xB9\xF6\xC0\xFC: %d - \xC8\xAD\xC0\xCF \xB9\xF6\xC0\xFC: %d]",
                            szPath, '0102', dwFileVersion))
            __debugbreak();
        bResult = FALSE;
    }
    if (!bTagOk)
    {
        if (!BSAssertDialog(205, s_szPrimAnimationFile, "%s, File Version Error.", szPath))
            __debugbreak();
        return FALSE;
    }
    return bResult;
}

// ------------------------------------------------------------------------------------------------
// Lifecycle
// ------------------------------------------------------------------------------------------------

// 0xC01950
CPrimAnimation::CPrimAnimation()
{
    // CPrim::CPrim ran first; m_animation, m_name2 and m_keyTimeIndex are constructed by the compiler.
    m_loaded = 0;
    m_formatType = 3;   // "JMXVBAN" format selector for CheckFileSignature
}

// 0xC01A00 (scalar-deleting thunk 0xC01AE0, compiler re-emitted)
CPrimAnimation::~CPrimAnimation()
{
    // Release the base child handles; m_keyTimeIndex, m_name2 and m_animation are destroyed by the compiler
    // afterwards (reverse member order), then CPrim::~CPrim.
    CPrim::ClearElements();
}

// ------------------------------------------------------------------------------------------------
// OnQueryName (vtable slot 1)
// ------------------------------------------------------------------------------------------------

// 0xBFF080
int CPrimAnimation::OnQueryName(void* pNamePath, INT_PTR nContext)
{
    // Base stores the path into CPrim::m_name; we additionally keep a local copy and reset the load flag.
    if (!CPrim::OnQueryName(pNamePath, nContext))
        return 0;
    m_loaded = 0;
    m_name2 = *(LString*)pNamePath;
    return 1;
}

// ------------------------------------------------------------------------------------------------
// Load
// ------------------------------------------------------------------------------------------------

// 0xC01E20
int CPrimAnimation::Load(void* pFileManager, void* pPath)
{
    if (m_loaded)
        return 1;

    char header[20];
    memset(header, 0, sizeof(header));
    memcpy(header, "JMXVBAN 0102", 12);   // prefill (overwritten by the header read inside the validator)

    CJArchiveFm ar;

    IFileManager* fm = (IFileManager*)pFileManager;
    const char* path = ((LString*)pPath)->c_str();

    if (fm->OpenArchive(&ar, path, 0x80000000 /*GENERIC_READ*/, 0)
        && ValidateAnimationFileHeader(ar, header))
    {
        m_animation.ReadFromArchive(ar);

        // Map each keyframe time to its index (0x452230 is the map's insert).
        DWORD index = 0;
        for (LVector<DWORD>::Type::const_iterator time = m_animation.m_vecKeyTimes.begin();
             time != m_animation.m_vecKeyTimes.end(); ++time, ++index)
        {
            m_keyTimeIndex.insert(KeyTimeIndexMap::value_type(*time, index));
        }
        m_loaded = 1;
    }

    int result = m_loaded;
    ar.Flush();            // flush, then the stack object's destructor flushes again and closes the file
    return result;
}

// 0xC02050
int CPrimAnimation::IsResourceReady()
{
    if (m_loaded)
        return 1;
    if (m_name2.empty())
        return 0;
    return Load(g_GlobalObj.GetFileManager(0), &m_name2);
}

// ------------------------------------------------------------------------------------------------
// Keyframe sampling
// ------------------------------------------------------------------------------------------------

// 0xBFCE70
void CPrimAnimation::SampleTrackKeyframe(const SAnimSampleCursor& cursor, DWORD nTrack, STransform7* pOut) const
{
    const AnimationTrack& track = m_animation.m_tracks[nTrack];
    *pOut = track.vecKeys[cursor.nKey0];
    if (cursor.nKey0 == cursor.nKey1)
        return;

    const STransform7& next = track.vecKeys[cursor.nKey1];
    const float t = cursor.fBlend;
    pOut->trans[0] = (next.trans[0] - pOut->trans[0]) * t + pOut->trans[0];
    pOut->trans[1] = (next.trans[1] - pOut->trans[1]) * t + pOut->trans[1];
    pOut->trans[2] = (next.trans[2] - pOut->trans[2]) * t + pOut->trans[2];
    QuaternionSlerp(pOut->quat, next.quat, t);
}

// 0xBFDFE0
BOOL CPrimAnimation::FindKeyframeSpan(SAnimSampleCursor& cursor) const
{
    KeyTimeIndexMap::const_iterator after = m_keyTimeIndex.upper_bound(cursor.dwTime);
    if (after == m_keyTimeIndex.end())
        return FALSE;

    KeyTimeIndexMap::const_iterator before = after;
    if (before != m_keyTimeIndex.begin())
        --before;

    const DWORD dwSpan = after->first - before->first;
    if (dwSpan == 0)
    {
        // The time precedes the first key: hold the first keyframe.
        cursor.fBlend = 0.0f;
        cursor.nKey1  = before->second;
        cursor.nKey0  = before->second;
        return TRUE;
    }

    cursor.nKey0  = before->second;
    cursor.nKey1  = after->second;
    cursor.fBlend = (float)((double)(cursor.dwTime - before->first) / (double)dwSpan);
    return TRUE;
}
