#include "CIFQuestSlotSub.h"
#include "__SQuestContents.h"
#include "CGInterface.h"                        // g_pCGInterface->ShowNotificationIfNonEmpty42
#include "CGFontTexture.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // vswprintf_s
#include <stdarg.h>                             // va_list
#include <wchar.h>                              // wcslen
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEAF38 (registered at 0xD6D860): "CIFQuestSlotSub", sizeof 0x380, base CIFQuestSlot.
SGWndRuntimeClass g_CIFQuestSlotSubRuntimeClass("CIFQuestSlotSub", CIFQuestSlotSub::CreateObject,
                                                CIFQuestSlotSub::DestroyObject, &g_CIFQuestSlotRuntimeClass,
                                                sizeof(CIFQuestSlotSub), 0);

namespace
{
    const DWORD kInProgressColor = 0xFFEFDAA4;
    const DWORD kDoneColor       = 0xFFFF9C68;
    const int   kTextChars       = 4096;
}

// 0x6E8110
CIFQuestSlotSub::CIFQuestSlotSub()   // : CIFQuestSlot() (0x6E52D0)
    : m_pContents(NULL),
      m_dw370(0),
      m_dw374(0),
      m_pText(NULL),
      m_pStatus(NULL)
{
}

// 0x6E8160: ~CIFQuestSlot (0x6E5300).
CIFQuestSlotSub::~CIFQuestSlotSub()
{
}

// 0x6E81C0
CIFQuestSlotSub* CIFQuestSlotSub::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFQuestSlotSub));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFQuestSlotSub();
}

// 0x6E80F0
void CIFQuestSlotSub::DestroyObject(CIFQuestSlotSub* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFQuestSlotSub();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6E8150)
void* CIFQuestSlotSub::GetClassMetadataAddress()
{
    return &g_CIFQuestSlotSubRuntimeClass;
}

// slot 1 (0x6E81B0): the dword at record+0x0C (0xEEAF44).
INT_PTR CIFQuestSlotSub::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFQuestSlotSubRuntimeClass.pParent;
}

// slot 10 (0x6E85D0)
char CIFQuestSlotSub::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash("resinfo\\ifquestslotsub.txt");
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pText = m_resource.FindValueByKey(CONTROL_TEXT, true);
    m_pStatus = m_resource.FindValueByKey(CONTROL_STATUS, true);
    return 1;
}

// 0x6E8250
void CIFQuestSlotSub::UpdateText(const __SQuestContents* pContents)
{
    const LWString* pFormat = g_TextStringManager.GetText(pContents->m_text1);
    if ( !pContents->m_entryCount40 )
    {
        m_pText->SetText(pFormat->c_str());
        return;
    }
    // As CNIFQuestSlot: the counters follow the buffer's header ({szText, 4096, format}, filled by the
    // original before it copies the block onto the stack for vswprintf_s, helper 0x6E8180).
    wchar_t szText[kTextChars];
    SQuestEntryBuffer* pBuffer = pContents->m_buffer44;
    pBuffer->reserved[0] = (DWORD_PTR)szText;
    pBuffer->reserved[1] = kTextChars;
    pBuffer->reserved[2] = (DWORD_PTR)pFormat->c_str();
    vswprintf_s(szText, kTextChars, pFormat->c_str(), reinterpret_cast<va_list>(pBuffer->entries));
    m_pText->SetText(szText);
}

// 0x6E8360
void CIFQuestSlotSub::UpdateStatus()
{
    if ( m_pContents->m_flag04 == OBJECTIVE_COMPLETED )
        m_pContents->m_flag04 = OBJECTIVE_DONE;
    const bool bInProgress = m_pContents->m_flag04 != OBJECTIVE_DONE;
    const DWORD dwColor = bInProgress ? kInProgressColor : kDoneColor;
    m_pText->m_fontTexture.SetAllColorSlots(dwColor);
    m_pStatus->m_fontTexture.SetAllColorSlots(dwColor);
    m_pStatus->SetText(g_TextStringManager.GetText(bInProgress ? L"UIIT_STT_QUEST_ING" : L"UIIT_STT_QUEST_END")->c_str());
}

// 0x6E8440
void CIFQuestSlotSub::SetObjective(__SQuestContents* pContents, int nMode)
{
    if ( pContents )
        m_pContents = pContents;
    else
        pContents = m_pContents;
    if ( nMode == SET_INITIAL )
    {
        UpdateText(pContents);
        UpdateStatus();
        return;
    }
    if ( nMode != SET_UPDATE )
        return;
    const LWString strOld(m_pText->GetText());
    UpdateText(pContents);
    const LWString strNew(m_pText->GetText());
    if ( pContents->m_flag04 != OBJECTIVE_DONE && strNew.compare(0, strNew.size(), strOld) != 0 )
    {
        // A counted objective notices once its format was filled; a plain one only as a tutorial step.
        bool bNotice;
        if ( pContents->m_entryCount40 == 1 )
            bNotice = pContents->m_buffer44->reserved[2] != 0;
        else
            bNotice = pContents->m_text1.find(L"CON_QTUTORIAL_EU", 0) == 0;
        if ( bNotice )
            g_pCGInterface->ShowNotificationIfNonEmpty42(&strNew);
    }
    UpdateStatus();
}
