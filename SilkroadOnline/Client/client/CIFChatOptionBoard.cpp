#include "CIFChatOptionBoard.h"
#include "CIFCheckBox.h"
#include "CGFXMainFrame.h"                      // g_pMainFrame (the program directory)
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // sprintf_s, fopen_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC128 (registered at 0xD71700): "CIFChatOptionBoard", sizeof 0x380, base CIFWnd.
SGWndRuntimeClass g_CIFChatOptionBoardRuntimeClass("CIFChatOptionBoard", CIFChatOptionBoard::CreateObject,
                                                   CIFChatOptionBoard::DestroyObject, &g_CIFWndRuntimeClass,
                                                   sizeof(CIFChatOptionBoard), 0);

// 0xDBB584: the CIFChatOptionBoard message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFChatOptionBoard, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 10, 10, MSGSIG_V, CIFChatOptionBoard::SaveOptions)   // 0x7A9510
    MSGMAP_ENTRY(0x1, 0x0, 11, 11, MSGSIG_V, CIFChatOptionBoard::SaveOptions)   // 0x7A9510
    MSGMAP_ENTRY(0x1, 0x0, 12, 12, MSGSIG_V, CIFChatOptionBoard::SaveOptions)   // 0x7A9510
    MSGMAP_ENTRY(0x1, 0x0, 13, 13, MSGSIG_V, CIFChatOptionBoard::SaveOptions)   // 0x7A9510
    MSGMAP_ENTRY(0x1, 0x0, 14, 14, MSGSIG_V, CIFChatOptionBoard::SaveOptions)   // 0x7A9510
END_MSGMAP()

namespace
{
    const char* const s_szLayout      = "resinfo\\ifchatoptionboard.txt";
    const char* const s_szOptionsPath = "%s\\Setting\\chop.dat";
}

// 0x7A93B0
CIFChatOptionBoard::CIFChatOptionBoard()   // : CIFWnd() (0x654520)
{
    // The check boxes are set by OnCreate, as in the original.
}

// 0x7A93E0 (scalar deleting 0x7A94F0)
CIFChatOptionBoard::~CIFChatOptionBoard()
{
    // ~CIFWnd (0x653720) - implicit.
}

// 0x7A9480
CIFChatOptionBoard* CIFChatOptionBoard::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFChatOptionBoard));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFChatOptionBoard();
}

// 0x7A9380
void CIFChatOptionBoard::DestroyObject(CIFChatOptionBoard* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFChatOptionBoard();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7A93D0)
void* CIFChatOptionBoard::GetClassMetadataAddress()
{
    return &g_CIFChatOptionBoardRuntimeClass;
}

// slot 1 (0x7A9470): the dword at record+0x0C (0xEEC134).
INT_PTR CIFChatOptionBoard::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFChatOptionBoardRuntimeClass.pParent;
}

// slot 3 (0x7A93A0)
void* CIFChatOptionBoard::GetSharedDispatchMetadata()
{
    return &g_CIFChatOptionBoardMessageMap;
}

// slot 17 (0x7A9450)
char CIFChatOptionBoard::DispatchInputTree(MSG* /*pMsg*/)
{
    return 1;
}

// 0x7A9400 .. 0x7A9440 (inline)
BYTE CIFChatOptionBoard::IsFilterChecked(int nFilter) const
{
    return m_apFilter[nFilter]->IsChecked();
}

// slot 10 (0x7A95F0)
char CIFChatOptionBoard::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    for ( int i = 0; i < FILTER_COUNT; ++i )
        m_apFilter[i] = static_cast<CIFCheckBox*>(m_resource.FindValueByKey(CONTROL_FIRST_FILTER + i, true));

    char szPath[512];
    sprintf_s(szPath, sizeof(szPath), s_szOptionsPath, g_pMainFrame->m_szProgramDir);
    FILE* pFile = NULL;
    fopen_s(&pFile, szPath, "rb+");
    if ( pFile )
    {
        BYTE abyStates[FILTER_COUNT];
        fread(abyStates, 1, FILTER_COUNT, pFile);
        for ( int i = 0; i < FILTER_COUNT; ++i )
            m_apFilter[i]->SetChecked(abyStates[i] != 0);
        fclose(pFile);
    }
    else
    {
        // Without the file only the second box is cleared; the others keep their layout state.
        m_apFilter[1]->SetChecked(0);
    }
    return 1;
}

// 0x7A9510
void CIFChatOptionBoard::SaveOptions()
{
    char szPath[512];
    sprintf_s(szPath, sizeof(szPath), s_szOptionsPath, g_pMainFrame->m_szProgramDir);
    FILE* pFile = NULL;
    fopen_s(&pFile, szPath, "wb+");
    if ( !pFile )
        return;
    BYTE abyStates[FILTER_COUNT];
    for ( int i = 0; i < FILTER_COUNT; ++i )
        abyStates[i] = m_apFilter[i]->IsChecked();
    fwrite(abyStates, 1, FILTER_COUNT, pFile);
    fclose(pFile);
}
