#include "CIFSkillMastery.h"
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "CTextStringManager.h"                 // g_TextStringManager
#include "Data/MasteryData.h"                   // SMasteryRecord
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEA65C (registered at 0xD6C200): "CIFSkillMastery", sizeof 0x378, base CIFWnd.
SGWndRuntimeClass g_CIFSkillMasteryRuntimeClass("CIFSkillMastery", CIFSkillMastery::CreateObject,
                                                CIFSkillMastery::DestroyObject, &g_CIFWndRuntimeClass,
                                                sizeof(CIFSkillMastery), 0);

namespace
{
    const char* const s_szLayout     = "resinfo\\ifskill_mastery.txt";
    const char* const s_szSourceFile = "D:\\vss-od\\Silkroad\\Client\\client\\IFSkillMastery.cpp";
    const int         ASSERT_LINE_MASTERY_DATA = 57;
    const char* const s_szTabOn      = "interface\\skill\\skl_mastery_tab_on.ddj";
    const char* const s_szTabOff     = "interface\\skill\\skl_mastery_tab_off.ddj";
    const int         FONT_STATE_SELECTED   = 0;
    const int         FONT_STATE_UNSELECTED = 3;
}

// 0x69F710
CIFSkillMastery::CIFSkillMastery()   // : CIFWnd() (0x654520)
    : m_dwMasteryId(0)
    , m_pMasteryRecord(NULL)
{
    // The name text is set by OnCreate.
}

// 0x69F750 (scalar deleting 0x69F840, CTextBoard thunk 0x69F7B0): ~CIFWnd (0x653720).
CIFSkillMastery::~CIFSkillMastery()
{
}

// 0x69F7D0
CIFSkillMastery* CIFSkillMastery::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFSkillMastery));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFSkillMastery();
}

// 0x69F6F0
void CIFSkillMastery::DestroyObject(CIFSkillMastery* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFSkillMastery();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x69F740)
void* CIFSkillMastery::GetClassMetadataAddress()
{
    return &g_CIFSkillMasteryRuntimeClass;
}

// slot 1 (0x69F7C0): the dword at record+0x0C (0xEEA668).
INT_PTR CIFSkillMastery::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFSkillMasteryRuntimeClass.pParent;
}

// slot 10 (0x69F8E0)
char CIFSkillMastery::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pNameText = m_resource.FindValueByKey(0, true);
    return 1;
}

// slot 17 (0x69F770)
char CIFSkillMastery::DispatchInputTree(MSG* pMsg)
{
    if ( pMsg->message != WM_LBUTTONDOWN )
        return 0;
    BubbleMessage(GetControlId(), 0, NULL, NULL);
    return 1;
}

// 0x69F860
void CIFSkillMastery::SetMasteryId(DWORD dwMasteryId)
{
    m_dwMasteryId = dwMasteryId;
    m_pMasteryRecord = g_GlobalDataManager.GetMasteryRecord(dwMasteryId);
    if ( !m_pMasteryRecord && !BSAssertDialog(ASSERT_LINE_MASTERY_DATA, s_szSourceFile, "m_pMasteryData") )
        __debugbreak();
    const SMasteryRecord* pRecord = g_GlobalDataManager.GetMasteryRecord(dwMasteryId);
    m_pNameText->SetText(g_TextStringManager.GetText(pRecord->strNameCode)->c_str());
}

// 0x69F940
void CIFSkillMastery::SetSelected(BYTE bSelected)
{
    if ( bSelected )
    {
        SetPrimaryTextureName(LString(s_szTabOn), 0, 0);
        m_pNameText->FontTexture().SelectState(FONT_STATE_SELECTED);
    }
    else
    {
        SetPrimaryTextureName(LString(s_szTabOff), 0, 0);
        m_pNameText->FontTexture().SelectState(FONT_STATE_UNSELECTED);
    }
}
