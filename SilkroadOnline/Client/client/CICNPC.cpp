#include "CICNPC.h"
#include "SGWndRuntimeClass.h"
#include <new>                                  // placement new
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "StringConvert.h"                      // WideToLString
#include "RefDataString.h"                      // SetRefDataString
#include "Data/CCharacterData.h"                // SCharacterRecord
#include "Data/RefShopLookups.h"                // CGlobalDataManager / g_GlobalDataManager
#include "Data/SNpcCustomizationRecord.h"

// The runtime-class record and class id of CICNPC (data of the class registration).
// 0x00EF1AC4 (registered at 0xD76510): "CICNPC", sizeof 0x7A0, base CICNonuser.
SGWndRuntimeClass g_CICNPCRuntimeClass("CICNPC", CICNPC::CreateObject, CICNPC::DestroyObject,
                                       &g_CICNonuserRuntimeClass, sizeof(CICNPC), 0);


namespace
{
    const int    kModelFolder       = 2;      // SetRefDataString folder of a model path
    const int    kUnscaledPercent   = 100;
    const float  kSizeToHeight      = 0.5f;   // dbl_E1B7D0
    const double kPercent           = 100.0;  // dbl_E1B7D8
}

// 0x9D4420
CICNPC::CICNPC()
{
    m_dwUnknown79C = 0;
}

// 0x9D4460; scalar deleting dtor 0x9D45B0.
CICNPC::~CICNPC()
{
    // Nothing of its own; ~CICNonuser (0x9D4330) follows.
}

// 0x9D44A0
CICNPC* CICNPC::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CICNPC));
    if (!pBlock)
        return NULL;
    return new (pBlock) CICNPC();
}

// 0x9D43F0
void CICNPC::DestroyObject(CICNPC* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if (pObject)
    {
        pObject->~CICNPC();
        MemCacheFree(pObject);
    }
}

// 0x9D4450 (slot 0)
void* CICNPC::GetClassMetadataAddress()
{
    return &g_CICNPCRuntimeClass;
}

// 0x9D4490 (slot 1)
INT_PTR CICNPC::GetClassMetadataValue()
{
    return (INT_PTR)g_CICNPCRuntimeClass.pParent;
}

// 0x9D4480 (slot 19)
void CICNPC::Despawn(int bImmediate)
{
    CIGIDObject::Despawn(bImmediate);
}

// 0x9D46C0 (slot 25)
void CICNPC::ReadSpawnData(CMsgStreamBuffer* pMsg)
{
    // The original passes the spawn message to slot 22 (only CICUser's override reads it).
    LoadReferenceData(pMsg);

    // The customization row of this NPC rewrites the shared character record (model file and name
    // key) and the model record's height.
    SNpcCustomizationRecord* pRow =
        g_GlobalDataManager.FindNpcCustomization(m_pCharRecord->strCodeName);
    if (pRow)
    {
        LString strModelFile = WideToLString(pRow->strModelFile);
        SetRefDataString(&m_pCharRecord->strModelFile, strModelFile.c_str(), kModelFolder);

        if (pRow->nScalePercent)
            m_pCharRecord->strNameStrID.assign(pRow->strNameStrID, 0, LWString::npos);
        else
            m_pCharRecord->strNameStrID.clear();

        if (pRow->fSize != 0.0f)
            m_pLodData->fHeight = pRow->fSize * kSizeToHeight;
    }

    ReadSpawnPosition(pMsg);                    // slot 23
    ReadCustomData(pMsg);                       // slot 34
    LoadReferenceModel(1);                      // slot 24
    UpdateModelHeight();                        // slot 28

    float fScale = 1.0f;
    if (pRow)
    {
        if (pRow->fHeadingOffset != 0.0f)
            m_fSpawnAngle += pRow->fHeadingOffset;
        if (pRow->nScalePercent != kUnscaledPercent)
            fScale = (float)(pRow->nScalePercent / kPercent);
    }
    SetScale(fScale);
    ApplySpawnPosition();                       // slot 27
}
