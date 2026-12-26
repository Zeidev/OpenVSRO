#include "SEFRenderData.h"

#include "EFGlobal.h"         // the resource caches
#include "IEESaveArchive.h"
#include "GFXFileManager/JArchiveFm.h"

// 0xCBCC70
void SEFRenderData::SResource::ReleaseHandles()
{
    if (pMesh)
    {
        ReleaseEFMesh(pMesh);
        pMesh = NULL;
    }
    for (size_t i = 0; i < textures.size(); ++i)
        ReleaseEFTexture(textures[i]);
    textures.clear();
}

// 0xCC2A90
SEFRenderData::~SEFRenderData()
{
    Reset();
}

// 0xCBCEB0
void SEFRenderData::Reset()
{
    states.SetDefaults();
    for (size_t i = 0; i < resources.size(); ++i)
    {
        delete resources[i];    // ~SResource 0xCBCDC0, then free
    }
    resources.clear();
}

// 0xCBF310
SEFRenderData::SResource* SEFRenderData::AddResource(LString& shapeName)
{
    SResource* pResource = new SResource;
    if (pResource->pMesh)
        ReleaseEFMesh(pResource->pMesh);
    pResource->pMesh = AcquireEFMeshByName(shapeName);
    resources.push_back(pResource);
    return pResource;
}

// 0xCC2380 (with 0xCC2270 / 0xCC21C0 inline)
IEESaveArchive& operator<<(IEESaveArchive& archive, SEFRenderData& data)
{
    archive.Write(&data.states, sizeof(data.states));
    int nCount = (int)data.resources.size();
    archive.Write(&nCount, 4);
    for (int i = 0; i < nCount; ++i)
    {
        SEFRenderData::SResource* pResource = data.resources[i];

        LString shapeName;
        if (pResource->pMesh)
            GetEFMeshName(pResource->pMesh, shapeName);
        archive.WriteString(shapeName);

        int nTextures = (int)pResource->textures.size();
        archive.Write(&nTextures, 4);
        for (int j = 0; j < nTextures; ++j)
        {
            LString textureName;
            GetEFTextureName(pResource->textures[j], textureName);
            archive.WriteString(textureName);
        }
    }
    return archive;
}

// 0xCC3400 (with 0xCC32B0 / 0xCC2DE0 inline)
CJArchiveFm& operator>>(CJArchiveFm& archive, SEFRenderData& data)
{
    data.Reset();
    archive.ReadRaw(&data.states, sizeof(data.states));
    if (data.states.dwCullMode == 2)
        data.states.dwCullMode = 3;     // old files: CULL_NONE becomes CULL_CCW

    int nCount;
    archive.ReadValue(nCount);
    data.resources.resize(nCount, NULL);
    for (int i = 0; i < nCount; ++i)
    {
        SEFRenderData::SResource* pResource = new SEFRenderData::SResource;
        data.resources[i] = pResource;

        LString shapeName;
        archive.ReadString(shapeName);
        pResource->pMesh = AcquireEFMeshByName(shapeName);

        int nTextures;
        archive.ReadValue(nTextures);
        pResource->textures.resize(nTextures, NULL);
        for (int j = 0; j < nTextures; ++j)
        {
            LString textureName;
            archive.ReadString(textureName);
            pResource->textures[j] = AcquireEFTextureByName(textureName);
        }
    }
    return archive;
}
