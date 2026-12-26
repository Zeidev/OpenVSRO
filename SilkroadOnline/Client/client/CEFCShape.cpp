#include "CEFCShape.h"

#include "CEFEffect.h"
#include "EFGlobal.h"         // AcquireEFTextureByName
#include "IEESaveArchive.h"
#include "GFXFileManager/JArchiveFm.h"

// 0xE0F94C
const SEERuntimeClass CEFCShape::classCEFCShape =
    { "CEFCShape", sizeof(CEFCShape), &CEFCShape::CreateObject, &CEFController::classCEFController };

// 0xCC1410
CEFCShape::CEFCShape()
    : m_renderCommand("RenderNone")
{
    m_states.SetDefaults();
}

// 0xCC1680
CEEObject* CEFCShape::CreateObject()
{
    return new CEFCShape;
}

// 0xCB95C0
const SEERuntimeClass* CEFCShape::GetRuntimeClass()
{
    return &classCEFCShape;
}

// 0xCBB860
void CEFCShape::Save(IEESaveArchive* pArchive)
{
    pArchive->WriteString(m_renderCommand);
    pArchive->Write(&m_states, sizeof(m_states));
    int nEntries = (int)m_entries.size();
    pArchive->Write(&nEntries, 4);
    for (int i = 0; i < nEntries; ++i)
    {
        SEntry& entry = m_entries[i];
        pArchive->WriteString(entry.shapeName);
        int nTextures = (int)entry.textureNames.size();
        pArchive->Write(&nTextures, 4);
        for (int j = 0; j < nTextures; ++j)
            pArchive->WriteString(entry.textureNames[j]);
    }
}

// 0xCC1760
void CEFCShape::Load(CJArchiveFm* pArchive)
{
    pArchive->ReadString(m_renderCommand);
    pArchive->ReadRaw(&m_states, sizeof(m_states));
    if (m_states.dwCullMode == 2)
        m_states.dwCullMode = 3;

    int nEntries;
    pArchive->ReadValue(nEntries);
    m_entries.resize(nEntries);
    for (int i = 0; i < nEntries; ++i)
    {
        SEntry& entry = m_entries[i];
        pArchive->ReadString(entry.shapeName);
        int nTextures;
        pArchive->ReadValue(nTextures);
        entry.textureNames.resize(nTextures, LString());
        for (int j = 0; j < nTextures; ++j)
            pArchive->ReadString(entry.textureNames[j]);
    }
}

// 0xCBF660
void CEFCShape::ApplyLinks()
{
    m_pOwner->m_renderCommand.SetSource(m_renderCommand.c_str(), 0);
    m_pOwner->m_renderData.Reset();
    for (size_t i = 0; i < m_entries.size(); ++i)
    {
        SEFRenderData::SResource* pResource = m_pOwner->m_renderData.AddResource(m_entries[i].shapeName);
        for (size_t j = 0; j < m_entries[i].textureNames.size(); ++j)
            pResource->textures.push_back(AcquireEFTextureByName(m_entries[i].textureNames[j]));
    }
    m_pOwner->m_renderData.states = m_states;

    // The running effects take the new resources.
    for (CEFEffect* pEffect = g_EFEffectList.GetHead(); pEffect; pEffect = g_EFEffectList.GetNext(pEffect))
        pEffect->RefreshRenderResources();
}
