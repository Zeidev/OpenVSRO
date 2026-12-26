#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LList / LWString
#include "CObjChild.h"

class CGWnd;
class CIFMessageBox;

// CMessageBoxManager (RTTI .?AVCMessageBoxManager@@, vftable 0xDAAFDC, 7 slots; base CObjChild at
// +0; sizeof 0x2C). The open message boxes of the game interface (CGInterface member +0x748): at most
// one box per message type (CIFMessageBox::m_nMsgType). Only the destructor (slot 2, scalar deleting
// 0x6EC910) is its own; slots 0/1 and 3..6 are CObjChild's (no runtime-class record of its own).
class CMessageBoxManager : public CObjChild
{
public:
    // 0x6EBF50
    CMessageBoxManager();
    // 0x6EC550: close every box, then the list frees its nodes.
    virtual ~CMessageBoxManager();

    // 0x6EBC80: a box is open.
    bool HasMessageBoxes() const { return !m_listBoxes.empty(); }
    // 0x6EC400: a box of message type nType is open.
    bool HasMessageBox(int nType) const;
    // 0x6EC4B0: the open box of message type nType, NULL when there is none.
    CIFMessageBox* FindMessageBox(int nType) const;
    // 0x6EC5D0: open a box of message type nType under pParent (none when one of that type is open
    // already): 308 x 148 (160 for type 6) in the parent's centre, moved by 20 / 20 when other boxes
    // are open; dwParam goes to SetupMessageBox, dwTargetId to the box's target object id.
    CIFMessageBox* CreateMessageBox(CGWnd* pParent, int nType, DWORD_PTR dwParam, DWORD dwTargetId, LWString strText);
    // 0x6EC7F0: close the box of message type nType (the first one found).
    void CloseMessageBox(int nType);
    // 0x6EC860: close the box pBox when it is one of ours; TRUE when it was.
    bool CloseMessageBoxByWnd(CIFMessageBox* pBox);
    // 0x6EC8D0: close the boxes of the gameplay messages (types 8, 6, 7, 15, 29 and 14).
    void CloseGameplayMessageBoxes();
    // 0x6EC440: close every box and empty the list.
    void ClearMessageBoxes();

public:
    LList<CIFMessageBox*>::Type m_listBoxes;   // +0x20 the open boxes, oldest first
};

C_ASSERT(offsetof(CMessageBoxManager, m_listBoxes) == 0x20);
C_ASSERT(sizeof(CMessageBoxManager) == 0x2C);
