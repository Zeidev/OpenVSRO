#include "CEFCStaticEmit.h"

#include "IEEParameter.h"
#include "IEESaveArchive.h"
#include "GFXFileManager/JArchiveFm.h"

// 0xE0F8DC
const SEERuntimeClass CEFCStaticEmit::classCEFCStaticEmit =
    { "CEFCStaticEmit", sizeof(CEFCStaticEmit), &CEFCStaticEmit::CreateObject, &CEFController::classCEFController };

// 0xCBA510
CEFCStaticEmit::CEFCStaticEmit()
{
    m_pSourceSettings = NULL;
    m_settings.nStartFrame = 0;
    m_settings.nDuration = 1;
    m_settings.nInterval = 1;
    m_settings.nMaxCount = 1;
    m_settings.fCountPerEmit = 1.0f;
}

// 0xCBB090
CEEObject* CEFCStaticEmit::CreateObject()
{
    return new CEFCStaticEmit;
}

// 0xCB9300
const SEERuntimeClass* CEFCStaticEmit::GetRuntimeClass()
{
    return &classCEFCStaticEmit;
}

// 0xCBA570
void CEFCStaticEmit::Save(IEESaveArchive* pArchive)
{
    pArchive->Write(&m_settings, sizeof(m_settings));
}

// 0xCBB0B0
void CEFCStaticEmit::Load(CJArchiveFm* pArchive)
{
    pArchive->ReadRaw(&m_settings, sizeof(m_settings));
}

// 0xCB9310
void CEFCStaticEmit::Apply()
{
    SEESourceRecord* pSource = m_pOwner->m_emitProgram.AddSource("StaticEmit", 0);
    m_pSourceSettings = static_cast<SEFStaticEmit*>(pSource->m_pParam->GetValue());
    *m_pSourceSettings = m_settings;
}
