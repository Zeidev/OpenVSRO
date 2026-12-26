#include "CEFStoredEffect.h"

#include <stdlib.h>          // _byteswap_ulong

#include "CEFController.h"
#include "CEFEffect.h"
#include "EasyFx.h"
#include "SEFControllerRegistry.h"   // g_bEFControllerMode
#include "GFXFileManager/FileManager.h"
#include "GFXFileManager/JArchiveFm.h"

// 0xCB8CE0
CEFStoredEffect::CEFStoredEffect()
    : m_fScale(1.0f),
      m_dwFlags(0),
      m_dwReserved26C(0),
      m_dwReserved270(0)
{
}

// 0xCB8870
CEFStoredEffect::~CEFStoredEffect()
{
}

// 0xCB8890
void CEFStoredEffect::Reset()
{
    CEFStoredObject::Reset();
    m_fScale = 1.0f;
    m_dwFlags = 0;
    m_dwReserved26C = 0;
    m_dwReserved270 = 0;
}

// 0xCB9060
void CEFStoredEffect::DetachAndRelease()
{
    while (CEFStoredObject* pChild = m_children.GetHead())
        pChild->DetachAndRelease();

    if (g_bEFControllerMode)
    {
        while (m_controllers.GetHead())
        {
            CEFController* pController = m_controllers.PopFront();
            if (pController)
                delete pController;
        }
    }
    CEFChunkObj<CEFStoredEffect, 256>::ms_pool.Free(this);
}

// 0xCB8D70
BOOL CEFStoredEffect::LoadFromFile(const LString& path)
{
    Reset();

    CJArchiveFm archive;
    g_pEFFileManager->OpenArchive(&archive, path.c_str(), GENERIC_READ, 0);

    // The 12-byte JMX header: signature, file type and version as 4 characters each; the type and
    // version compare as big-endian tags.
    DWORD adwHeader[3] = { 'VXMJ', 0, 0 };
    archive.ReadRaw(adwHeader, sizeof(adwHeader));
    if (_byteswap_ulong(adwHeader[1]) != 'EFF ')
        return FALSE;

    DWORD dwVersion = _byteswap_ulong(adwHeader[2]);
    if (dwVersion >= '0012')
        archive.ReadValue(m_fScale);
    if (dwVersion >= '0013')
    {
        archive.ReadValue(m_dwFlags);
        archive.ReadValue(m_dwReserved26C);
        archive.ReadValue(m_dwReserved270);
    }
    Load(&archive);
    return TRUE;
}

// 0xCB88C0
CEFEffect* CEFStoredEffect::CreateEffect()
{
    CEFEffect* pEffect = CEFEffect::Create();
    pEffect->InitializeFromStoredEffect(this);
    return pEffect;
}
