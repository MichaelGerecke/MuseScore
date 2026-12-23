/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2026 MuseScore Limited
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 */

#pragma once

#include <optional>
#include <vector>

#include "transaction/undoablecommand.h"
#include "../dom/property.h"
#include "../types/types.h"

namespace mu::engraving {
class Articulation;
class Chord;
class EngravingItem;
class Note;
struct NoteParenthesisInfo;
class Parenthesis;
class ParenthesisGroup;
class Score;
class Transaction;

class EditParentheses
{
public:
    struct ParenthesisState {
        bool exists = false;
        bool visible = true;
        bool autoplace = true;
        PointF offset;
        Color color;
        std::optional<int> z;
        ParenthesisStyle style = ParenthesisStyle::PARENTHESIS;
        PropertyFlags styleFlags = PropertyFlags::STYLED;
        Spatium topExtension = 0.0_sp;
        Spatium bottomExtension = 0.0_sp;
        Spatium midWidth = 0.12_sp;
        PropertyFlags midWidthFlags = PropertyFlags::STYLED;
        Spatium endWidth = 0.05_sp;
        PropertyFlags endWidthFlags = PropertyFlags::STYLED;
        double curvature = 0.20;
        PropertyFlags curvatureFlags = PropertyFlags::STYLED;
        Spatium bracketLineWidth = 0.10_sp;
        PropertyFlags bracketLineWidthFlags = PropertyFlags::STYLED;
        Spatium bracketHookLen = 0.35_sp;
        PropertyFlags bracketHookLenFlags = PropertyFlags::STYLED;
        bool syncPair = true;

        static ParenthesisState capture(const Parenthesis* paren);
        void applyPropertiesTo(Parenthesis* paren, bool applySyncPair = true) const;
        void applyCommonPropertiesTo(Parenthesis* paren) const;
        void applyStyleSpecificPropertiesTo(Parenthesis* paren) const;
    };

    struct ParenthesisPairState {
        bool generated = false;
        ParenthesisState left;
        ParenthesisState right;

        static ParenthesisPairState capture(const ParenthesisGroup* group);
        static ParenthesisPairState capture(const NoteParenthesisInfo* info);
    };

    static bool canHaveParentheses(const EngravingItem* item);
    static bool canAcceptParenthesisPrototype(const EngravingItem* item, const Parenthesis* prototype);

    static void applyPairStateToParenthesisGroup(EngravingItem* owner, const ParenthesisGroup* group, const ParenthesisPairState& state,
                                                 bool syncLinked = true);
    static void applyPairStateToNoteParenInfo(Chord* chord, const NoteParenthesisInfo* info, const ParenthesisPairState& state);
    static void syncParenthesisToPartner(Parenthesis* target, const Parenthesis* source);
    static void setParenthesisSyncPair(const std::vector<Parenthesis*>& parens, bool sync);

    static std::vector<EngravingItem*> applyParenthesisToItems(Transaction& tx, const std::vector<EngravingItem*>& items,
                                                               const Parenthesis* prototype,
                                                               std::optional<ParenthesesMode> mode = std::nullopt);
    //! Same as above, for callers without a Transaction reference
    static std::vector<EngravingItem*> applyParenthesisPrototype(const std::vector<EngravingItem*>& items, const Parenthesis* prototype,
                                                                 std::optional<ParenthesesMode> mode = std::nullopt);

    static void toggleParentheses(Transaction& tx, Score* score, std::optional<ParenthesisStyle> style = std::nullopt);

    static void addParenthesesToItems(Transaction& tx, const std::vector<EngravingItem*>& items,
                                      std::optional<ParenthesisStyle> style = std::nullopt);
    static void removeParenthesesFromItems(Transaction& tx, const std::vector<EngravingItem*>& items);

    static void addParenthesesToNotes(Transaction& tx, const std::vector<Note*>& notes,
                                      std::optional<ParenthesisStyle> style = std::nullopt);
    static void addParenthesesToNotes(Transaction& tx, Score* score, std::optional<ParenthesisStyle> style = std::nullopt);
    static void removeParenthesesFromNotes(Transaction& tx, const std::vector<Note*>& notes);
    static void removeParenthesesFromNotes(Transaction& tx, Score* score);
    static void toggleParenthesesOnNotes(Transaction& tx, Score* score, std::optional<ParenthesisStyle> style = std::nullopt);

    static void addParenthesesToArticulations(Transaction& tx, const std::vector<Articulation*>& articulations,
                                              std::optional<ParenthesisStyle> style = std::nullopt);
    static void removeParenthesesFromArticulations(Transaction& tx, const std::vector<Articulation*>& articulations);
    static void toggleParenthesesOnArticulations(Transaction& tx, const std::vector<Articulation*>& articulations,
                                                 std::optional<ParenthesisStyle> style = std::nullopt);

    static void addParenthesisGroup(EngravingItem* owner, std::vector<EngravingItem*> elements, bool addToLinked = true,
                                    bool generated = false);
    static void removeElementsFromParenthesisGroup(EngravingItem* owner, std::vector<EngravingItem*> elements, bool removeFromLinked = true,
                                                   bool generated = false);
    static void removeSingleGroupParenthesis(EngravingItem* owner, Parenthesis* paren, bool removeFromLinked = true);

private:
    static std::vector<EngravingItem*> applyParenthesisToNotes(const std::vector<Note*>& notes, const Parenthesis* prototype,
                                                               ParenthesesMode mode);
    static std::vector<EngravingItem*> applyParenthesisToArticulations(const std::vector<Articulation*>& articulations,
                                                                       const Parenthesis* prototype, ParenthesesMode mode);
    static EngravingItem* applyParenthesisToGroup(EngravingItem* owner, const std::vector<EngravingItem*>& groupItems,
                                                  const Parenthesis* prototype, ParenthesesMode mode);
    static EngravingItem* applyParenthesisToItem(EngravingItem* el, const Parenthesis* prototype, ParenthesesMode mode);

    static void addParenthesesToGroup(EngravingItem* owner, const std::vector<EngravingItem*>& groupItems,
                                      std::optional<ParenthesisStyle> style = std::nullopt);
    static void addParenthesesToItem(EngravingItem* el, std::optional<ParenthesisStyle> style = std::nullopt);

    static void undoAddParenthesisGroup(EngravingItem* owner, std::vector<EngravingItem*> elements, bool addToLinked, bool generated);
    static void undoRemoveElementFromParenthesisGroup(EngravingItem* owner, EngravingItem* element, Parenthesis* parenKey,
                                                      bool removeFromLinked);
    static void undoRemoveParenthesisGroup(EngravingItem* owner, Parenthesis* leftParen, Parenthesis* rightParen, bool removeFromLinked);

    static void doAddParenthesisGroup(EngravingItem* owner, std::vector<EngravingItem*> elements, Parenthesis* leftParen,
                                      Parenthesis* rightParen);
    static void doRemoveElementFromParenthesisGroup(EngravingItem* owner, EngravingItem* element, Parenthesis* parenKey);
    static void doRemoveParenthesisGroup(EngravingItem* owner, Parenthesis* parenKey);
};

class AddParenthesisGroup : public UndoableCommand
{
    OBJECT_ALLOCATOR(engraving, AddParenthesisGroup)

    EngravingItem* m_owner = nullptr;
    ParenthesisGroup* m_group = nullptr;

    void redo() override;
    void undo() override;
    void cleanup(bool wasDone) override;

public:
    AddParenthesisGroup(EngravingItem* owner, ParenthesisGroup* group);

    UNDO_NAME("AddParenthesisGroup")
    UNDO_TYPE(CommandType::AddParenthesisGroup)
    UNDO_CHANGED_OBJECTS({ m_owner })
};

class RemoveParenthesisGroup : public UndoableCommand
{
    OBJECT_ALLOCATOR(engraving, RemoveParenthesisGroup)

    EngravingItem* m_owner = nullptr;
    ParenthesisGroup* m_group = nullptr;

    void redo() override;
    void undo() override;
    void cleanup(bool wasDone) override;

public:
    RemoveParenthesisGroup(EngravingItem* owner, ParenthesisGroup* group);

    UNDO_NAME("RemoveParenthesisGroup")
    UNDO_TYPE(CommandType::RemoveParenthesisGroup)
    UNDO_CHANGED_OBJECTS({ m_owner })
};

class RemoveElementFromParenthesisGroup : public UndoableCommand
{
    OBJECT_ALLOCATOR(engraving, RemoveElementFromParenthesisGroup)

    EngravingItem* m_owner = nullptr;
    EngravingItem* m_element = nullptr;
    Parenthesis* m_paren = nullptr;

    void redo() override;
    void undo() override;

public:
    RemoveElementFromParenthesisGroup(EngravingItem* owner, EngravingItem* element, Parenthesis* paren);

    UNDO_NAME("RemoveElementFromParenthesisGroup")
    UNDO_TYPE(CommandType::ModifyParenthesisGroup)
    UNDO_CHANGED_OBJECTS({ m_owner, m_element })
};

class RemoveSingleGroupParenthesis : public UndoableCommand
{
    OBJECT_ALLOCATOR(engraving, RemoveSingleGroupParenthesis)

    EngravingItem* m_owner = nullptr;
    ParenthesisGroup* m_group = nullptr;
    Parenthesis* m_paren = nullptr;
    DirectionH m_direction = DirectionH::LEFT;

    void redo() override;
    void undo() override;
    void cleanup(bool wasDone) override;

public:
    RemoveSingleGroupParenthesis(EngravingItem* owner, ParenthesisGroup* group, Parenthesis* paren);

    UNDO_NAME("RemoveSingleGroupParenthesis")
    UNDO_TYPE(CommandType::ModifyParenthesisGroup)
    UNDO_CHANGED_OBJECTS({ m_owner })
};
}
