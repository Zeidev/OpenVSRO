#include "CIFEInputChatBox.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0xEE99E8 (registered at 0xD6B890): "CIFEInputChatBox", sizeof 0xB480, base CIFEdit.
SGWndRuntimeClass g_CIFEInputChatBoxRuntimeClass("CIFEInputChatBox", CIFEInputChatBox::CreateObject, CIFEInputChatBox::DestroyObject,
                                   &g_CIFEditRuntimeClass, sizeof(CIFEInputChatBox), 0);

namespace
{
    const DWORD EDIT_STYLE_CHAT  = 2;
    const UINT  CHAT_MAX_LENGTH  = 100;
}

// 0x65CEE0
CIFEInputChatBox::CIFEInputChatBox()   // : CIFEdit() (0x635CC0)
{
}

// 0x65CF10: ~CIFEdit (0x635C10).
CIFEInputChatBox::~CIFEInputChatBox()
{
}

// 0x65CF80
CIFEInputChatBox* CIFEInputChatBox::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFEInputChatBox));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFEInputChatBox();
}

// 0x65CEC0
void CIFEInputChatBox::DestroyObject(CIFEInputChatBox* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFEInputChatBox();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x65CF00)
void* CIFEInputChatBox::GetClassMetadataAddress()
{
    return &g_CIFEInputChatBoxRuntimeClass;
}

// slot 1 (0x65CF70): the dword at record+0x0C.
INT_PTR CIFEInputChatBox::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFEInputChatBoxRuntimeClass.pParent;
}

// slot 10 (0x65CF30)
char CIFEInputChatBox::OnCreate(int nParam)
{
    CIFEdit::OnCreate(nParam);
    AddEditStyle(EDIT_STYLE_CHAT);
    SetMaxLength(CHAT_MAX_LENGTH);
    return 1;
}
