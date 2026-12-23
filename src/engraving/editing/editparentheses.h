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

#include <vector>

#include "../types/types.h"

namespace mu::engraving {
class Chord;
class EngravingItem;
class Note;
struct NoteParenthesisInfo;
class Parenthesis;
class Score;
class Transaction;

class EditParentheses
{
public:
    struct ParenthesisState {
        bool exists = false;
        bool visible = true;
        PointF offset;

        static ParenthesisState capture(const Parenthesis* paren);
        void applyPropertiesTo(Parenthesis* paren) const;
    };

    struct ParenthesisPairState {
        bool generated = false;
        ParenthesisState left;
        ParenthesisState right;

        static ParenthesisPairState capture(const NoteParenthesisInfo* info);
    };

    static void toggleParentheses(Transaction& tx, Score* score);

    static void addParenthesesToNotes(Transaction& tx, const std::vector<Note*>& notes);
    static void removeParenthesesFromNotes(Transaction& tx, const std::vector<Note*>& notes);
    static void addParenthesesToNotes(Transaction& tx, Score* score);
    static void removeParenthesesFromNotes(Transaction& tx, Score* score);

    static void toggleParenthesesOnNotes(Transaction& tx, Score* score);

    static void applyPairStateToNoteParenInfo(Chord* chord, const NoteParenthesisInfo* info, const ParenthesisPairState& state);

private:
    static void toggleParenthesesOnItem(Transaction& tx, EngravingItem* el);
};
}
