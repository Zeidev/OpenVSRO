#pragma once
#include <windows.h>
#include <stddef.h>

#include "BSLib/PoolStl.h"   // LString, LWString (the real pooled SSO strings)

class CStringProcessW;        // gfx/gfxmainframe/StringProcessW.h (the wide token reader)
struct STRING_SEPARATORS_W;   // gfx/gfxmainframe/StringSeparatorsW.h

// The game character the Condition predicates apply/restore a visual change on (CICharactor.h), and its
// equipment-wearing model (CCObjCharacter.h) that the CObject factory slots query. Only pointers are used
// in the slot signatures, so forward declarations are enough here.
class CICharactor;
class CCObjCharacter;

// CharacterVisualChange — enclosing scope for the visual-change condition types. Its nested Condition
// base (RTTI .?AUCondition@CharacterVisualChange@@, vftable 0x00D81AAC, 6 slots) and the CObject record
// (vftable 0xD81C34, 7 slots) are reconstructed here. The sibling/derived types Condition_Item /
// Condition_Avartar and CObjItem / CObjAvartar / CObjDefalutCloth / CObjTime (their own batches) derive
// these and override the factory/evaluator slots.
struct CharacterVisualChange
{
    // CharacterVisualChange::Condition (object extent 0x0C). Base of the thirteen Condition_* predicate
    // subclasses. The predicate argument is another Condition (the query instance), not a separate
    // Target type: Matches* read the query's m_value (+0x04) and, in the derived overrides, the query's
    // own added id fields (+0x0C/+0x10/+0x14/+0x16). The prior `struct Target` was that misread.
    struct Condition
    {
        // 0x4E7F80: install the vptr and zero both fields. (IDA marks it dead; callers inline it.)
        Condition();

        // 0x4E7FB0 (vftable slot 0, scalar deleting destructor): reinstall the vptr; free via the CRT
        // free when the thunk's flags bit 0 is set.
        virtual ~Condition();

        // 0x4E8510 (slot 1): true when pOther and m_value are both set and pOther->m_value == m_value.
        virtual bool MatchesTag(const Condition* pOther);

        // 0x4E84E0 (slot 2): same predicate body as MatchesTag in the base; the derived predicates
        // override this slot to additionally compare their own added id fields against pOther's.
        virtual bool MatchesCondition(const Condition* pOther);

        // 0x4E8540 (slot 3): base stub, returns false. Derived overrides parse the row columns.
        // pInts = the int-argument vector (column values), pTokens = the wide code-name vector. Both
        // are read-only; confirmed from the caller 0x4ED040 that passes &intVec and &wstrVec.
        virtual bool LoadArguments(const LVector<int>::Type* pInts,
                                   const LVector<LWString>::Type* pTokens);

        // 0x4E8550 (slot 4): base stub, returns 0. Derived overrides apply the visual to pChar.
        virtual int EvaluatePrimary(CICharactor* pChar);

        // 0x4E8560 (slot 5): base stub, returns 0. Derived overrides restore the visual on pChar.
        virtual int EvaluateSecondary(CICharactor* pChar);

        // 0x4ED040: the arguments of the condition from the row: m_field08, four int columns and four
        // code-name tokens ("xxx" = an empty token) up to pStrEnd's separators, handed to
        // LoadArguments (slot 3). TRUE when LoadArguments accepts them.
        BOOL ParseArguments(CStringProcessW* pStr, STRING_SEPARATORS_W* pStrEnd);

        int m_value;    // +0x04  the id this condition matches against (0 = inactive)
        int m_field08;  // +0x08  zeroed by the constructor; meaning not established
    };

    // The thirteen Condition predicate subclasses (one class per file, Condition_<Name>.h/.cpp). The
    // RTTI single-inheritance chain is: Condition <- {TID, SkillCodeName, ItemCodeName, Material};
    // TID <- {VisualSlot, Item, DefaultCloth}; VisualSlot <- Avartar; SkillCodeName <- Skill;
    // ItemCodeName <- {AddAttach, Time}; Time <- GameTime; Material <- OptimizeCloth. Only TID,
    // VisualSlot, SkillCodeName, ItemCodeName, Time and Material override any slot; the other seven
    // add only a constructor. Forward declarations; the definitions derive Condition out-of-line.
    struct Condition_TID;
    struct Condition_VisualSlot;
    struct Condition_Item;
    struct Condition_Avartar;
    struct Condition_DefaultCloth;
    struct Condition_SkillCodeName;
    struct Condition_Skill;
    struct Condition_ItemCodeName;
    struct Condition_AddAttach;
    struct Condition_Time;
    struct Condition_GameTime;
    struct Condition_Material;
    struct Condition_OptimizeCloth;

    // The visual record owned by CObject (built by the derived CreateVisualData factory and filled by
    // Parse). Field names other than strVisual are provisional; the layout and sizes are exact.
    // Destroyed by a plain delete — the two LWString members tear themselves down.
    struct VisualData
    {
        // 0x4EA1D0: zero the six scalar fields; the two LWString members default-construct empty.
        VisualData();

        // 0x4EA570 (CharacterVisualChangeManager.cpp): the row's values: four numbers (the fourth
        // into byFlag), a fifth, the animation-set name (L"xxx": none) and the two visual names
        // (L"xxx": empty). Always TRUE.
        BOOL Parse(CStringProcessW* pStr, STRING_SEPARATORS_W* pStrEnd);

        BYTE        byFlag;          // +0x00  ReadInt truncated to a byte
        int         nValue04;        // +0x04  ReadInt
        int         nValue08;        // +0x08  ReadInt
        int         nValue0C;        // +0x0C  ReadInt
        int         nValue10;        // +0x10  ReadInt
        const LString* pAnimationSet; // +0x14  the animation-set table entry of the first token
                                     //        (FindAnimationSetByName 0xA5B300); NULL for L"xxx"
        LWString    strVisual[2];    // +0x18, +0x34  [0] used when the target's secondary slot is off, [1] on
    };

    // The output record BuildVisualOutput fills for a caller. The caller owns/constructs it.
    struct VisualOutput
    {
        // 0x4E8750: pOther competes with this output: their nField04 slot masks overlap, and this one
        // has no group (dwID 0), or the overlap is outside this one's nField08 mask, or the groups
        // differ. 0 for a NULL pOther.
        BOOL ConflictsWith(const VisualOutput* pOther) const;
        // 0x4E8F90 (index CanOverride; CCObjCharacter::RebuildEquipmentVisuals): pOther may be applied
        // over this output: it is NULL, it does not conflict, or its byFlag (the priority) is higher.
        BOOL CanOverride(const VisualOutput* pOther) const;

        BYTE    byFlag;     // +0x00
        int     nField04;   // +0x04
        int     nField08;   // +0x08  seeded to -1
        int     dwID;       // +0x0C  copied from CObject::m_dwID
        INT_PTR     nField10;   // +0x10
        LString strVisual;  // +0x14  the chosen visual name, converted to narrow
    };

    // CharacterVisualChange::CObject (RTTI .?AV...@CharacterVisualChange@@, vftable 0xD81C34, 7 slots,
    // object extent 0x10). Owns a polymorphic Condition and a VisualData record.
    class CObject
    {
    public:
        // 0x4E8440: install the vftable and zero the three fields. (IDA marks it dead; callers inline it.)
        CObject();

        // 0x4E9A10 / slot 0 scalar deleting destructor 0x4E9A20: reset the vptr and release the owned
        // condition + visual record via ReleaseOwnedData.
        virtual ~CObject();

        // slot 1 (0x4E87B0): ignores its argument, returns 0. The true parameter type is a
        // Condition* (the current game-time condition): the CObjTime override (0x4E93C0) reads it,
        // and CDataManagerCore::ApplyVisualChanges forwards its own Condition* unchanged. The base
        // body ignores it.
        virtual int RejectRequest(const Condition* pGameTime);

        // slot 2 (0x4EA860): build the visual output string for a context. The first parameter is
        // the character being queried (CObjItem/CObjAvartar read equipment through it).
        virtual int BuildVisualOutput(const CCObjCharacter* pChar, VisualOutput* pOut);

        // slot 3 (0x4E8790): ignores its argument, returns 1. True parameter is the character being
        // queried (the CObjItem override 0x4E8830 reads its equipment); the base body ignores it.
        virtual int AcceptRequest(const CCObjCharacter* pChar);

        // slot 4 (0x4E87A0): ignores its argument, returns 0. (Distinct slot from RejectRequest.)
        // True parameter is the character being queried (CObjItem override 0x4E8870).
        virtual int RejectSecondaryRequest(const CCObjCharacter* pChar);

        // slot 5 (0xB436FD __purecall): derived factory, creates the owned Condition.
        virtual Condition* CreateCondition() = 0;

        // slot 6 (0xB436FD __purecall): derived factory, creates the owned visual-data record.
        virtual VisualData* CreateVisualData() = 0;

        // 0x4E87C0: forward pChar to the owned condition's EvaluatePrimary (Condition vslot 4), 0 when
        // there is none. The argument is the character (same CICharactor* the condition slot takes).
        int ApplyVisualChange(CICharactor* pChar);

        // 0x4E87E0: forward pChar to the owned condition's EvaluateSecondary (Condition vslot 5), 0 when
        // there is none.
        int RestoreVisualChange(CICharactor* pChar);

        // 0x4E8800: the owned condition matches the query pQuery (Condition vslot 2, which reads the
        // query's m_value and its own id fields); 0 when either is missing. Used by CDataManagerCore's
        // FindMatchingVisual / CollectMatchingObjectIds.
        int MatchesCondition(const Condition* pQuery);

        // 0x4E9950: release the owned condition and visual record; always returns 1.
        int ReleaseOwnedData();

        // 0x4ED440: load id + condition + visual data from the token reader; returns 1 on success.
        BOOL LoadFromTokens(int dwID, CStringProcessW* pStr, STRING_SEPARATORS_W* pStrEnd);

    public:
        int         m_dwID;         // +0x04  opaque 32-bit identifier
        Condition*  m_pCondition;   // +0x08  owned polymorphic condition
        VisualData* m_pVisualData;  // +0x0C  owned visual record
    };

    // CharacterVisualChange::CDataManagerCore — the visual-object table (RTTI
    // .?AVCDataManagerCore@CharacterVisualChange@@, vftable 0x00D81E44, 2 slots). Nested forward
    // declaration only; the full definition and the method bodies live in CDataManagerCore.h /
    // CDataManagerCore.cpp (one class per file).
    class CDataManagerCore;

    // The seven CObject factory subclasses (each `class CharacterVisualChange::CObjX : public CObject`,
    // RTTI .?AVCObjX@CharacterVisualChange@@, object extent 0x10, defined one-per-file in CObjX.h /
    // CObjX.cpp). Nested forward declarations only; the factory 0x4E9E50 instantiates them by type id.
    class CObjItem;          // vftable 0xD81C5C, type id 1
    class CObjAvartar;       // vftable 0xD81C7C, type id 2
    class CObjSkill;         // vftable 0xD81CBC, type id 3
    class CObjAddAttach;     // vftable 0xD81CDC, type id 4
    class CObjOptimizeCloth; // vftable 0xD81D1C, type id 5
    class CObjDefalutCloth;  // vftable 0xD81C9C, type id 6 (original spelling)
    class CObjTime;          // vftable 0xD81CFC, type id 7

    // CharacterVisualChange::CDataManager (derives CDataManagerCore, vftable 0xD81E50, object extent
    // 0xB4; embeds m_wGameTime + seven complete Condition_* probes at +0x24..+0xA4). Nested forward
    // declaration only; the full definition and method bodies live in CDataManager.h / CDataManager.cpp.
    class CDataManager;
};

// 0x4E9E50 (free __cdecl factory): nType 1..7 -> the matching CharacterVisualChange::CObj* subclass
// (1 Item, 2 Avartar, 3 Skill, 4 AddAttach, 5 OptimizeCloth, 6 DefalutCloth, 7 Time), NULL otherwise.
// Defined in CreateVisualChangeObject.cpp. CDataManagerCore::LoadData calls it per table row.
CharacterVisualChange::CObject* CreateVisualChangeObject(int nType);

C_ASSERT(sizeof(CharacterVisualChange::Condition)               == 0x0C);
C_ASSERT(offsetof(CharacterVisualChange::Condition, m_value)    == 0x04);
C_ASSERT(offsetof(CharacterVisualChange::Condition, m_field08)  == 0x08);
C_ASSERT(sizeof(CharacterVisualChange::VisualData)              == 0x50);
C_ASSERT(offsetof(CharacterVisualChange::VisualData, pAnimationSet) == 0x14);
C_ASSERT(offsetof(CharacterVisualChange::VisualData, strVisual)   == 0x18);
C_ASSERT(sizeof(CharacterVisualChange::VisualOutput)            == 0x30);
C_ASSERT(offsetof(CharacterVisualChange::VisualOutput, strVisual) == 0x14);
C_ASSERT(sizeof(CharacterVisualChange::CObject)                 == 0x10);
C_ASSERT(offsetof(CharacterVisualChange::CObject, m_dwID)        == 0x04);
C_ASSERT(offsetof(CharacterVisualChange::CObject, m_pCondition)  == 0x08);
C_ASSERT(offsetof(CharacterVisualChange::CObject, m_pVisualData) == 0x0C);
