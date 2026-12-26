#pragma once

#include <stddef.h>           // offsetof
#include "CIFWnd.h"

struct SGWndRuntimeClass;
class CIFMessageBox;
class CIFSlotWithHelp;
class CIFGauge;

// CIFCOSStatus (RTTI .?AVCIFCOSStatus@@): the status panel of one COS (pet / transport) under the COS
// manager (layout resinfo\ifcosstatus.txt): its icon (control 11), the HP gauge (12), the hunger gauge
// (13, attack pets only), the frame (7) and the details button frame (5). Clicking it makes its COS
// the active one; the sell-pet details box (a CIFMessageBox child) asks the 0x70C7 request. sizeof
// 0x38C (the factory CreateObject 0x7A8BB0 allocates 908 bytes). Runtime-class record 0xEEC108
// (registered at 0xD71670, deleter 0x7A8850), base CIFWnd.
//
// Primary vtable 0xDBB41C (CIFWnd's 49 slots); overrides:
//   0 0x7A88D0 GetClassMetadataAddress   1 0x7A8BA0 GetClassMetadataValue   2 0x7A8C20 ~CIFCOSStatus
//   3 0x7A8870 GetSharedDispatchMetadata 10 0x7A8C60 OnCreate              12 0x7A8900 UpdateChildrenAndOrder
//  29 0x7A8B50 StubReturnZero29 (click: select the COS)
//  33 0x7A8AF0 StubReturnZero33 (click: select the COS and relay "none")
// Message map 0xDBB3C4: OnMessageBoxResult 0x7A8C40.
class CIFCOSStatus : public CIFWnd
{
public:
    enum
    {
        CONTROL_DETAILS_FRAME   = 5,
        CONTROL_FRAME           = 7,
        CONTROL_ICON            = 11,   // CIFSlotWithHelp
        CONTROL_HP_GAUGE        = 12,   // CIFGauge
        CONTROL_HUNGER_GAUGE    = 13,   // CIFGauge
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x7A88D0): the CIFCOSStatus runtime-class record (0xEEC108).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7A8BA0): the record's +0x0C dword (0xEEC114, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7A88E0 (scalar deleting 0x7A8C20 frees through MemCacheFree).
    virtual ~CIFCOSStatus();
    // slot 3 (0x7A8870): the message map 0xDBB3C4.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x7A8C60): the layout and the controls; the details frame by m_bShowDetails. AL=1.
    // (No CIFWnd::OnCreate call.)
    virtual char OnCreate(int nParam);
    // slot 12 (0x7A8900): while shown, the gauges follow the COS's HP and hunger. (No CIFWnd update.)
    virtual void UpdateChildrenAndOrder();
    // slot 29 (0x7A8B50): the COS becomes the active one. 1.
    virtual int StubReturnZero29(int arg1, int arg2, int arg3);
    // slot 33 (0x7A8AF0): the COS becomes the active one; the active COS control is told "none". 1.
    virtual int StubReturnZero33(int arg1, int arg2, int arg3);

public:
    // 0x7A8880
    CIFCOSStatus();

    // 0x7A8BB0: factory create entry of the runtime-class record: MemCacheAlloc(0x38C) + ctor; NULL
    // when the allocation fails.
    static CIFCOSStatus* CreateObject();
    // 0x7A8850: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFCOSStatus* pObject);

    // 0x7A89D0: a new details box (a CIFMessageBox child, 308 x 148) centred on the screen.
    void  CreateMessageBox();
    // 0x7A8A60: the details box is deleted.
    void  CloseMessageBox();
    // 0x7A8A90: no COS; hidden.
    void  ClearPet();
    // 0x7A8AC0: the details frame shown or hidden.
    void  SetDetailsVisible(bool bVisible);
    // 0x7A8D70: the panel shows the COS dwCosId (its frame, outline, icon and gauges by its type);
    // shown. 0 when the player or the COS is missing.
    char  SetPet(DWORD dwCosId);
    // 0x7A90F0: the sell-pet details box (name, price, icon) when the interface allows it (11 in
    // CGInterface::m_set4FC).
    void  ShowPetDetails();
    // 0x7A8AE0 (message-map handler, control 215): request 0x70C7 (CInterfaceNetSender::SendNpcRequest70C7).
    void  OnRequest70C7Clicked();
    // 0x7A8C40 (message-map handler): "yes" in the details box sends 0x70C7; the box closes. 1.
    int   OnMessageBoxResult(int nParam1, int nAnswer);

    DWORD GetCosId() const { return m_dwCosId; }

public:
    CIFMessageBox*      m_pMessageBox;      // +0x36C the details box
    BYTE                m_bShowDetails;     // +0x370 the details frame's visibility (ctor 0)
    BYTE                m_ab371[3];         // +0x371
    DWORD               m_dwCosId;          // +0x374 the COS shown (0: none)
    CIFSlotWithHelp*    m_pIcon;            // +0x378 control 11
    CIFGauge*           m_pHPGauge;         // +0x37C control 12
    CIFGauge*           m_pHungerGauge;     // +0x380 control 13
    CIFWnd*             m_pFrame;           // +0x384 control 7
    CIFWnd*             m_pDetailsFrame;    // +0x388 control 5

private:
    CIFCOSStatus(const CIFCOSStatus&);            // not defined
    CIFCOSStatus& operator=(const CIFCOSStatus&); // not defined
};

C_ASSERT(sizeof(CIFCOSStatus) == 0x38C);
C_ASSERT(offsetof(CIFCOSStatus, m_pMessageBox)   == 0x36C);
C_ASSERT(offsetof(CIFCOSStatus, m_bShowDetails)  == 0x370);
C_ASSERT(offsetof(CIFCOSStatus, m_dwCosId)       == 0x374);
C_ASSERT(offsetof(CIFCOSStatus, m_pIcon)         == 0x378);
C_ASSERT(offsetof(CIFCOSStatus, m_pHungerGauge)  == 0x380);
C_ASSERT(offsetof(CIFCOSStatus, m_pDetailsFrame) == 0x388);

// 0x00EEC108: the CIFCOSStatus runtime-class record (defined in CIFCOSStatus.cpp).
extern SGWndRuntimeClass g_CIFCOSStatusRuntimeClass;
