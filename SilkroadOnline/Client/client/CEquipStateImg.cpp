#include "CEquipStateImg.h"
#include "SGWndRuntimeClass.h"
#include "CGInterface.h"                        // g_pCGInterface (0x0110F80C), GetMainPopup
#include "CIFMainPopup.h"                       // GetEquipment
#include "CIFEquipment.h"                       // GetEquipSlotObject
#include "CSOItem.h"
#include "Data/CItemData.h"                     // SItemRecord
#include "TypeID.h"                             // STypeID
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <string.h>                             // strlen
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EE99C8 (registered at 0xD6B860): "CEquipStateImg", sizeof 0x568, base CIFStatic.
SGWndRuntimeClass g_CEquipStateImgRuntimeClass("CEquipStateImg", CEquipStateImg::CreateObject,
                                               CEquipStateImg::DestroyObject, &g_CIFStaticRuntimeClass,
                                               sizeof(CEquipStateImg), 0);

namespace
{
    // The pictures of the eight icons (yellow: worn, then red: broken), in the slot order of the icons.
    const char* const kIconPath[CEquipStateImg::ICON_PATH_COUNT] =
    {
        "interface\\ifcommon\\com_re_avatar01_y.ddj",
        "interface\\ifcommon\\com_re_avatar04_y.ddj",
        "interface\\ifcommon\\com_re_avatar03_y.ddj",
        "interface\\ifcommon\\com_re_avatar02_y.ddj",
        "interface\\ifcommon\\com_re_avatar05_y.ddj",
        "interface\\ifcommon\\com_re_avatar06_y.ddj",
        "interface\\ifcommon\\com_re_sword_y.ddj",
        "interface\\ifcommon\\com_re_shield_y.ddj",
        "interface\\ifcommon\\com_re_avatar01_r.ddj",
        "interface\\ifcommon\\com_re_avatar04_r.ddj",
        "interface\\ifcommon\\com_re_avatar03_r.ddj",
        "interface\\ifcommon\\com_re_avatar02_r.ddj",
        "interface\\ifcommon\\com_re_avatar05_r.ddj",
        "interface\\ifcommon\\com_re_avatar06_r.ddj",
        "interface\\ifcommon\\com_re_sword_r.ddj",
        "interface\\ifcommon\\com_re_shield_r.ddj",
    };
    // The summary picture of the window itself.
    const char* const kSummaryPath = "interface\\ifcommon\\com_re_avatar.ddj";
    // 0xE16204: the empty name (no picture).
    const char* const kNoPicture = "";
    // An item with durability up to this value is shown as worn down.
    const int kMaxShownDurability = 6;
}

// 0x65C940
CEquipStateImg::CEquipStateImg()
{
    // The CIFStatic base ctor (0x64D5F0) and the sixteen empty names run first.
    for (int i = 0; i < ICON_COUNT; ++i)
    {
        m_apIcon[i]   = NULL;
        m_abyState[i] = STATE_NONE;
    }
}

// 0x65CA10
CEquipStateImg::~CEquipStateImg()
{
    for (int i = 0; i < ICON_COUNT; ++i)
        CGWnd::ScheduleWindowDelete(m_apIcon[i]);
    // The sixteen names are destroyed (the array destructor), then ~CIFStatic (0x64D690) runs.
}

// 0x65CAB0
CEquipStateImg* CEquipStateImg::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CEquipStateImg));
    if (!pBlock)
        return NULL;
    return new (pBlock) CEquipStateImg();
}

// 0x65C920
void CEquipStateImg::DestroyObject(CEquipStateImg* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1: virtual destruction,
    // then MemCacheFree of the block (0x65CB20).
    if (pObject)
    {
        pObject->~CEquipStateImg();
        MemCacheFree(pObject);
    }
}

// 0x65C9E0 (slot 0)
void* CEquipStateImg::GetClassMetadataAddress()
{
    return &g_CEquipStateImgRuntimeClass;
}

// 0x65CA00 (slot 1)
INT_PTR CEquipStateImg::GetClassMetadataValue()
{
    return (INT_PTR)g_CEquipStateImgRuntimeClass.pParent;
}

// 0x65CEB0 (slot 10)
char CEquipStateImg::OnCreate(int /*nParam*/)
{
    CreateEquipmentIcons();
    return 1;
}

// 0x65CB40
void CEquipStateImg::RefreshEquipmentIcons()
{
    bool bAnyState = false;
    for (int i = 0; i < ICON_COUNT; ++i)
    {
        CIFStatic* pIcon = m_apIcon[i];
        const BYTE byState = m_abyState[i];
        if (byState != STATE_NONE)
        {
            // Worn down: the yellow picture of the slot; broken: the red one.
            const LString& strPicture = (byState == STATE_WORN) ? m_astrIconPath[i]
                                                                : m_astrIconPath[ICON_COUNT + i];
            pIcon->SetPrimaryTextureName(LString(strPicture), 0, 0);
            bAnyState = true;
            pIcon->SetVisible(1);
        }
        else
        {
            pIcon->SetPrimaryTextureName(LString(kNoPicture), 0, 0);
            pIcon->SetVisible(0);
        }
    }
    SetPrimaryTextureName(LString(bAnyState ? kSummaryPath : kNoPicture), 0, 0);
}

// 0x65CC50
void CEquipStateImg::UpdateEquipmentCondition()
{
    CIFEquipment* pEquipment = g_pCGInterface->GetMainPopup()->GetEquipment();
    for (int i = 0; i < ICON_COUNT; ++i)
        m_abyState[i] = STATE_NONE;
    for (int nSlot = 0; nSlot < ICON_COUNT; ++nSlot)
    {
        CSOItem* pItem = pEquipment->GetEquipSlotObject(nSlot);
        if (!pItem->IsValid())
            continue;
        const STypeID type(pItem->GetRefObjData()->wTypeBits);
        // Only armour and weapons (equipment that is not an accessory) wear down.
        if (!type.IsItem() || type.GetTID2() != 1 || type.IsAccessory())
            continue;
        if ((int)pItem->GetDurability() <= kMaxShownDurability)
            m_abyState[nSlot] = (pItem->GetDurability() != 0) ? STATE_WORN : STATE_BROKEN;
    }
    RefreshEquipmentIcons();
}

// 0x65CD20
void CEquipStateImg::CreateEquipmentIcons()
{
    for (int i = 0; i < ICON_PATH_COUNT; ++i)
        m_astrIconPath[i].assign(kIconPath[i], strlen(kIconPath[i]));

    // The icons cover the whole window: {0, 0, cx, cy}.
    RECT rcIcon;
    GetRect(&rcIcon);
    rcIcon.left = 0;
    rcIcon.top  = 0;
    for (int i = 0; i < ICON_COUNT; ++i)
    {
        m_apIcon[i] = static_cast<CIFStatic*>(CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &rcIcon, i, 0));
        m_apIcon[i]->SetVisible(0);
    }
    UpdateEquipmentCondition();
}
