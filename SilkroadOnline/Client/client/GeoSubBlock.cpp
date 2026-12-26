#include "GeoSubBlock.h"
#include "GFXFileManager/JArchiveFm.h"   // real CJArchiveFm reader (ReadValue/Read) + IFileManager

// Foreign callee resolved through the sro_client coverage index (house style: a named typed extern at
// its original address; the real symbol resolves at the final client link). This TU compiles into the
// client lib only. The archive reader is the ported CJArchiveFm; its ReadValue<T>/Read are real members.


// 0xC19F90 (original __cdecl(archive, this), index name ReadNavigationMesh; only caller ReadMeshData).
CJArchiveFm& GeoSubBlock::Read(CJArchiveFm& ar)
{
    ar.ReadString(m_name);

    int vertexCount = 0;
    ar.ReadValue(vertexCount);
    m_verts.reserve(vertexCount);
    m_verts.resize(vertexCount);
    if (vertexCount > 0)
        ar.ReadRaw(&m_verts[0], 12 * vertexCount);

    int triangleCount = 0;
    ar.ReadValue(triangleCount);
    m_tris.reserve(triangleCount);
    GeoTriangle fill;
    fill.a = 0;
    fill.b = 0;
    fill.c = 0;
    m_tris.resize(triangleCount, fill);
    if (triangleCount > 0)
        ar.ReadRaw(&m_tris[0], 6 * triangleCount);

    return ar;
}
