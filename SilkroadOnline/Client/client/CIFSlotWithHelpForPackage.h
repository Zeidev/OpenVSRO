#pragma once

#include <stddef.h>           // offsetof
#include <d3d9.h>             // IDirect3DTexture9
#include "BSLib/PoolStl.h"    // LMultiMap / LString
#include "CIFWnd.h"

class CSOPackageItem;
class CIFSlotWithHelp;
class CIFHelperBubbleWindow;
class CRefScrapOfPackageItemData;

// CIFSlotWithHelpForPackage (RTTI .?AVCIFSlotWithHelpForPackage@@): a package slot of the item-mall /
// specialty stores (CIFStoreForPackage): the package's icon with the "new" / "hot" badges and the rare
// sparkle, a package tooltip (name, contents, description, country, prices), a hidden CIFSlotWithHelp
// child that shows the single item's tooltip, and Ctrl + right click buys it. Base CIFWnd (not
// CIFSlotWithHelp). sizeof 0x3AC (the factory CreateObject 0x68C380 allocates 940 bytes).
// Runtime-class record 0xEEA518 (registered at 0xD6BE10, deleter 0x687E70).
//
// Primary vtable 0xDA4C5C (CIFWnd's 49 slots); overrides:
//   0 0x68C170 GetClassMetadataAddress   1 0x68C190 GetClassMetadataValue
//   2 0x68C360 ~CIFSlotWithHelpForPackage 5 0x687FF0 OnTimer              10 0x6887D0 OnCreate
//  13 0x68BEB0 DispatchEnabledPhases    19 0x68A900 OnWndMessage          25 0x688510 OnDragBegin
//  26 0x687F60 OnDragEnd                28 0x687F30 DefaultReject         29 0x68A6C0 StubReturnZero29
//  32 0x687F10 StubReturnZero32         33 0x687F20 StubReturnZero33      48 0x68C1A0 ShowTooltip
// Secondary (CTextBoard, 0xDA4C14): 0 0x68C180 (dtor thunk), 13 0x688950 SetPrimaryTextureName.
class CIFSlotWithHelpForPackage : public CIFWnd
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x68C170): the CIFSlotWithHelpForPackage runtime-class record (0xEEA518).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x68C190): the record's +0x0C dword (0xEEA524, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x68BFB0 (scalar deleting 0x68C360 frees through MemCacheFree).
    virtual ~CIFSlotWithHelpForPackage();
    // slot 5 (0x687FF0): timer 1 / 2 step the new / hot badge frame (0..9), timer 3 counts the rare
    // sparkle down (32 again after 0).
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x6887D0): a 2-pixel wider hit area, the three badge pictures loaded; AL=1. (CIFWnd's
    // creation hook is not called.)
    virtual char OnCreate(int nParam);
    // slot 13 (0x68BEB0): CIFWnd's draw, the badges (while any window is hovered), the rare sparkle.
    virtual int DispatchEnabledPhases();
    // slot 19 (0x68A900): hover enter shows the package tooltip (several items) or hands the item to
    // the hidden item slot; hover leave hides both bubbles; then CIFWnd's handling.
    virtual void OnWndMessage(const MSG* pMsg);
    // slot 25 (0x688510): a slot without an icon cannot be dragged; else the parent decides.
    virtual char OnDragBegin(INT_PTR nParam);
    // slot 26 (0x687F60): forwarded to the parent with this slot.
    virtual void OnDragEnd(INT_PTR nParam);
    // slot 28 (0x687F30): forwarded to the parent with this slot and one more depth.
    virtual char DefaultReject(CGWnd* pSource, INT_PTR arg2, int nDepth);
    // slot 29 (0x68A6C0, the right button release): Ctrl + click buys the package into the inventory
    // (or, for a specialty good, into the trade pet). 0 without a package, else 1.
    virtual int StubReturnZero29(int arg1, int arg2, int arg3);
    // slots 32 / 33 (0x687F10 / 0x687F20): handled, nothing done (1).
    virtual int StubReturnZero32(int arg1, int arg2, int arg3);
    virtual int StubReturnZero33(int arg1, int arg2, int arg3);
    // slot 48 (0x68C1A0): the package tooltip in the helper bubble next to the slot.
    virtual void ShowTooltip();

    // --- CTextBoard (secondary) slot override ---
    // secondary slot 13 (0x688950): set the icon by name; a non-empty name that did not load shows
    // icon\icon_default.ddj.
    virtual void SetPrimaryTextureName(LString nameByValue, int option1, int option2);

public:
    // 0x68C260
    CIFSlotWithHelpForPackage();

    // 0x68C380: factory create entry of the runtime-class record: MemCacheAlloc(0x3AC) + ctor; NULL
    // when the allocation fails.
    static CIFSlotWithHelpForPackage* CreateObject();
    // 0x687E70: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFSlotWithHelpForPackage* pObject);

    // 0x687ED0 / 0x687EE0: the kind of the owning store window (15: the specialty store).
    int  SetParentWindowKind(int nKind)     { m_nParentWindowKind = nKind; return nKind; }
    int  GetParentWindowKind() const        { return m_nParentWindowKind; }
    // 0x687EF0: the slot mode (0: the Ctrl + click purchase is off).
    int  SetSlotMode(BYTE byMode)           { m_nSlotMode = byMode; return byMode; }
    // 0x687F00 / 0x687F90: the slot's number in its store page.
    int  SetItemId(int nItemId)             { m_nItemId = nItemId; return nItemId; }
    int  GetItemId() const                  { return m_nItemId; }
    // 0x687F80
    CSOPackageItem* GetPackage() const      { return m_pPackage; }
    // 0x6880A0: the badge kind (0 new, 1 hot, 2 ...) and whether the badges are shown.
    BYTE SetSlotFlags(BYTE byBadgeKind, BYTE bShowBadges)
    {
        m_byBadgeKind = byBadgeKind;
        m_bShowNewBadge = bShowBadges;
        m_bShowHotBadge = bShowBadges;
        return bShowBadges;
    }
    // 0x6880C0: the hover shows tooltips / hands the item on.
    BYTE SetInteractionEnabled(BYTE bEnabled) { m_bInteractionEnabled = bEnabled; return bEnabled; }
    // 0x688320: the slot has no icon (an empty slot).
    bool HasNoIcon() const                  { return m_primaryTextureName.empty(); }

    // 0x68AEA0 (index SetSource): show pPackage (NULL: none): its scraps (several items) or the rare
    // sparkle (one rare item), its icon and the badge animation its sale tag asks for.
    void SetPackage(CSOPackageItem* pPackage);

private:
    // 0x687FA0 (index StartEffect): restart the badge animation: wKind 1 the new badge, 2 the hot one
    // (4: none).
    void StartBadgeAnimation(WORD wKind);
    // 0x688070 (index StartSparkleTimer): the rare sparkle from a random frame.
    void StartSparkleTimer();
    // 0x68B920: the rare sparkle over the icon of a single rare item.
    void RenderRarityAnimation();
    // 0x68BAE0: the new / hot badge in the top left corner.
    void RenderItemBadges();
    // One badge of RenderItemBadges: frame nFrame (two pictures of a 32 x 32 atlas of 13 x 13 cells).
    void RenderBadge(IDirect3DTexture9* pTexture, int nFrame, float fLeft, float fTop);

    // --- the package tooltip (BuildPackageTooltip 0x68BED0 and its parts) ---
    // 0x688A20: reads the payment devices of the package; adds nothing to the bubble.
    void AppendPackagePaymentType(CIFHelperBubbleWindow* pBubble);
    // 0x68BED0: name, contents, description, country, prices.
    void BuildPackageTooltip(CIFHelperBubbleWindow* pBubble);
    // 0x6895A0: the package's name.
    void AppendPackageName(CIFHelperBubbleWindow* pBubble);
    // 0x68B0C0: "<package element>" and one numbered line per distinct item (quantity, count), with
    // the degree class and the rare tier of a rare item.
    void AppendPackageContents(CIFHelperBubbleWindow* pBubble);
    // 0x6893B0: the explanation header and the package's description.
    void AppendPackageDescription(CIFHelperBubbleWindow* pBubble);
    // 0x68AAB0: the country of the items (red when not the player's), each different one once.
    void AppendPackageItemDetails(CIFHelperBubbleWindow* pBubble);
    // 0x688CB0: "<price>" and the price on every payment device the package accepts.
    void AppendPackagePrice(CIFHelperBubbleWindow* pBubble);

public:
    typedef LMultiMap<int, CRefScrapOfPackageItemData*>::Type ScrapMap;

    enum
    {
        TIMER_NEW_BADGE = 1,
        TIMER_HOT_BADGE = 2,
        TIMER_SPARKLE   = 3
    };

    int                 m_nItemId;               // +0x36C SetItemId
    int                 m_nSlotMode;             // +0x370 SetSlotMode
    int                 m_nParentWindowKind;     // +0x374 SetParentWindowKind
    CSOPackageItem*     m_pPackage;              // +0x378 SetPackage
    BYTE                m_byBadgeKind;           // +0x37C SetSlotFlags
    BYTE                abyReserved37D[3];
    IDirect3DTexture9*  m_pNewTexture;           // +0x380 interface\mall\mall_new.ddj
    IDirect3DTexture9*  m_pHotTexture;           // +0x384 interface\mall\mall_hot.ddj
    IDirect3DTexture9*  m_pRareTexture;          // +0x388 icon\item\etc\icon_edge_rare.ddj
    int                 m_nNewBadgeFrame;        // +0x38C -1: not animated
    int                 m_nHotBadgeFrame;        // +0x390 -1: not animated
    int                 m_nSparkleFrame;         // +0x394 32 .. 1
    BYTE                m_bShowNewBadge;         // +0x398
    BYTE                m_bShowHotBadge;         // +0x399
    BYTE                m_bInteractionEnabled;   // +0x39A (1)
    BYTE                byReserved39B;
    ScrapMap            m_mapScraps;             // +0x39C the package's scraps by item id (several items)
    CIFSlotWithHelp*    m_pItemSlot;             // +0x3A8 the hidden item slot (created on hover)

private:
    CIFSlotWithHelpForPackage(const CIFSlotWithHelpForPackage&);            // not defined
    CIFSlotWithHelpForPackage& operator=(const CIFSlotWithHelpForPackage&); // not defined
};

C_ASSERT(sizeof(CIFSlotWithHelpForPackage) == 0x3AC);
C_ASSERT(offsetof(CIFSlotWithHelpForPackage, m_nItemId)             == 0x36C);
C_ASSERT(offsetof(CIFSlotWithHelpForPackage, m_nParentWindowKind)   == 0x374);
C_ASSERT(offsetof(CIFSlotWithHelpForPackage, m_pPackage)            == 0x378);
C_ASSERT(offsetof(CIFSlotWithHelpForPackage, m_byBadgeKind)         == 0x37C);
C_ASSERT(offsetof(CIFSlotWithHelpForPackage, m_pNewTexture)         == 0x380);
C_ASSERT(offsetof(CIFSlotWithHelpForPackage, m_nNewBadgeFrame)      == 0x38C);
C_ASSERT(offsetof(CIFSlotWithHelpForPackage, m_nSparkleFrame)       == 0x394);
C_ASSERT(offsetof(CIFSlotWithHelpForPackage, m_bShowNewBadge)       == 0x398);
C_ASSERT(offsetof(CIFSlotWithHelpForPackage, m_bInteractionEnabled) == 0x39A);
C_ASSERT(offsetof(CIFSlotWithHelpForPackage, m_mapScraps)           == 0x39C);
C_ASSERT(offsetof(CIFSlotWithHelpForPackage, m_pItemSlot)           == 0x3A8);

// 0x00EEA518: the CIFSlotWithHelpForPackage runtime-class record (defined in
// CIFSlotWithHelpForPackage.cpp).
extern SGWndRuntimeClass g_CIFSlotWithHelpForPackageRuntimeClass;
