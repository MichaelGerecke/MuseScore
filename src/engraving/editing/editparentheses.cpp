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

#include "editparentheses.h"

#include <algorithm>
#include <map>
#include <set>

#include "editchord.h"

#include "../dom/accidental.h"
#include "../dom/articulation.h"
#include "../dom/chord.h"
#include "../dom/engravingitem.h"
#include "../dom/factory.h"
#include "../dom/note.h"
#include "../dom/parenthesis.h"
#include "../dom/score.h"
#include "../dom/select.h"
#include "../dom/staff.h"
#include "../dom/timesig.h"
#include "../dom/utils.h"
#include "../types/symnames.h"

#include "log.h"

using namespace mu::engraving;

namespace {
struct NoteComparator {
    bool operator()(const Note* n1, const Note* n2) const
    {
        if (noteIsBefore(n1, n2)) {
            return true;
        }
        if (noteIsBefore(n2, n1)) {
            return false;
        }
        // tiebreak by pointer address so we can have unison notes in the set
        return n1 < n2;
    }
};

std::map<Chord*, std::set<Note*, NoteComparator> > getNotesByChord(const std::vector<Note*>& notes)
{
    // Return map of notes by chord
    // Include all notes between highest and lowest in each chord
    std::map<Chord*, std::set<Note*, NoteComparator> > notesByChord;
    for (Note* noteToAdd : notes) {
        Chord* chord = noteToAdd->chord();
        auto notesByChordIt = notesByChord.find(chord);

        if (notesByChordIt == notesByChord.end()) {
            notesByChord.emplace(chord, std::set<Note*, NoteComparator> { noteToAdd });
            continue;
        }

        // Add all notes between last note and this one
        const Note* prevNote = *notesByChordIt->second.rbegin();

        const Note* firstNote = noteIsBefore(noteToAdd, prevNote) ? noteToAdd : prevNote;
        const Note* secondNote = firstNote == noteToAdd ? prevNote : noteToAdd;

        const std::vector<Note*>& chordNotes = chord->notes();

        std::vector<Note*>::const_iterator firstNoteIt = std::find(chordNotes.begin(), chordNotes.end(), firstNote);
        std::vector<Note*>::const_iterator secondNoteIt = std::find(chordNotes.begin(), chordNotes.end(), secondNote);

        assert(firstNoteIt != chordNotes.end() && secondNoteIt != chordNotes.end());

        for (std::vector<Note*>::const_iterator chordNoteIt = firstNoteIt; chordNoteIt != std::next(secondNoteIt);
             chordNoteIt = std::next(chordNoteIt)) {
            Note* note = *chordNoteIt;
            notesByChordIt->second.insert(note);
        }
    }

    return notesByChord;
}

bool isArticulationUp(const Articulation* a)
{
    if (!a) {
        return true;
    }
    if (a->ldata()->isValid()) {
        return a->up();
    }
    if (a->anchor() == ArticulationAnchor::TOP) {
        return true;
    }
    if (a->anchor() == ArticulationAnchor::BOTTOM) {
        return false;
    }
    if (a->direction() == DirectionV::UP) {
        return true;
    }
    if (a->direction() == DirectionV::DOWN) {
        return false;
    }
    const String symName = String::fromAscii(SymNames::nameForSymId(a->symId()).ascii());
    if (symName.endsWith(u"Below")) {
        return false;
    }
    if (symName.endsWith(u"Above")) {
        return true;
    }
    if (const ChordRest* cr = a->chordRest()) {
        return !cr->up();
    }
    return true;
}

// Group chord articulations per chord and staff side when adding parentheses,
// include unselected articulations stacked between selected ones
std::map<std::pair<Chord*, bool>, std::vector<EngravingItem*> > getChordArticulationGroups(
    const std::vector<Articulation*>& articulations, bool expandBetweenSelected)
{
    std::map<std::pair<Chord*, bool>, std::vector<Articulation*> > selectedBySide;
    for (Articulation* artic : articulations) {
        if (!artic || !artic->ownershipParent() || !artic->ownershipParent()->isChord()) {
            continue;
        }
        Chord* chord = toChord(artic->ownershipParent());
        selectedBySide[{ chord, isArticulationUp(artic) }].push_back(artic);
    }

    std::map<std::pair<Chord*, bool>, std::vector<EngravingItem*> > result;
    for (auto& [key, selected] : selectedBySide) {
        Chord* chord = key.first;
        const bool isUp = key.second;
        const std::vector<Articulation*>& chordArtics = chord->articulations();

        if (!expandBetweenSelected || selected.size() <= 1) {
            std::vector<EngravingItem*> items;
            items.reserve(selected.size());
            for (Articulation* a : selected) {
                if (!muse::contains(items, static_cast<EngravingItem*>(a))) {
                    items.push_back(a);
                }
            }
            std::sort(items.begin(), items.end(), ParenthesisGroup::elementIsBefore);
            result.emplace(key, std::move(items));
            continue;
        }

        size_t minIdx = chordArtics.size();
        size_t maxIdx = 0;
        for (Articulation* a : selected) {
            auto it = std::find(chordArtics.begin(), chordArtics.end(), a);
            if (it != chordArtics.end()) {
                const size_t idx = static_cast<size_t>(std::distance(chordArtics.begin(), it));
                minIdx = std::min(minIdx, idx);
                maxIdx = std::max(maxIdx, idx);
            }
        }

        std::vector<EngravingItem*> items;
        if (minIdx <= maxIdx && maxIdx < chordArtics.size()) {
            for (size_t idx = minIdx; idx <= maxIdx; ++idx) {
                Articulation* candidate = chordArtics[idx];
                if (isArticulationUp(candidate) == isUp) {
                    items.push_back(candidate);
                }
            }
        } else {
            for (Articulation* a : selected) {
                items.push_back(a);
            }
            std::sort(items.begin(), items.end(), ParenthesisGroup::elementIsBefore);
        }

        if (!items.empty()) {
            result.emplace(key, std::move(items));
        }
    }

    return result;
}

bool parenPairMatchesStyle(const Parenthesis* left, const Parenthesis* right, std::optional<ParenthesisStyle> targetStyle)
{
    if (!left || !right) {
        return false;
    }
    if (!targetStyle.has_value()) {
        return true;
    }
    return left->parenthesisStyle() == *targetStyle && right->parenthesisStyle() == *targetStyle;
}

bool itemHasParenthesisPair(const EngravingItem* el, std::optional<ParenthesisStyle> targetStyle = std::nullopt)
{
    if (!el) {
        return false;
    }
    if (const ParenthesisGroup* group = el->elementParenthesisGroup()) {
        return parenPairMatchesStyle(group->leftParen(), group->rightParen(), targetStyle);
    }
    if (el->isNote()) {
        const NoteParenthesisInfo* info = toNote(el)->parenthesisInfo();
        return info && parenPairMatchesStyle(info->leftParen(), info->rightParen(), targetStyle);
    }
    if (el->isAccidental()) {
        const AccidentalBracket bracket = toAccidental(el)->bracket();
        if (!targetStyle.has_value()) {
            return bracket == AccidentalBracket::PARENTHESIS || bracket == AccidentalBracket::BRACKET;
        }
        const AccidentalBracket expected = *targetStyle == ParenthesisStyle::BRACKET
                                           ? AccidentalBracket::BRACKET
                                           : AccidentalBracket::PARENTHESIS;
        return bracket == expected;
    }
    if (el->isTimeSig()) {
        if (targetStyle.has_value() && *targetStyle != ParenthesisStyle::PARENTHESIS) {
            return false;
        }
        return toTimeSig(el)->largeParentheses();
    }
    return parenPairMatchesStyle(el->leftParen(), el->rightParen(), targetStyle);
}

void applyStyleToParenthesis(Parenthesis* paren, ParenthesisStyle targetStyle)
{
    if (!paren) {
        return;
    }

    const PropertyValue defVal = paren->propertyDefault(Pid::PARENTHESIS_STYLE);
    const ParenthesisStyle defaultStyle = defVal.isValid()
                                          ? defVal.value<ParenthesisStyle>()
                                          : ParenthesisStyle::PARENTHESIS;
    if (targetStyle == defaultStyle) {
        if (paren->propertyFlags(Pid::PARENTHESIS_STYLE) != PropertyFlags::STYLED
            || paren->parenthesisStyle() != defaultStyle) {
            paren->undoResetProperty(Pid::PARENTHESIS_STYLE);
        }
    } else if (paren->parenthesisStyle() != targetStyle
               || paren->propertyFlags(Pid::PARENTHESIS_STYLE) != PropertyFlags::UNSTYLED) {
        paren->undoChangeProperty(Pid::PARENTHESIS_STYLE, targetStyle, PropertyFlags::UNSTYLED);
    }
}
}

EditParentheses::ParenthesisState EditParentheses::ParenthesisState::capture(const Parenthesis* paren)
{
    ParenthesisState state;
    if (!paren) {
        return state;
    }
    state.exists = true;
    state.visible = paren->visible();
    state.autoplace = paren->autoplace();
    state.offset = paren->offset();
    state.color = paren->color();
    if (paren->propertyFlags(Pid::Z) == PropertyFlags::NOSTYLE) {
        state.z = paren->z();
    }
    state.style = paren->parenthesisStyle();
    state.styleFlags = paren->propertyFlags(Pid::PARENTHESIS_STYLE);
    state.topExtension = paren->topExtension();
    state.bottomExtension = paren->bottomExtension();
    state.midWidth = paren->midWidth();
    state.midWidthFlags = paren->propertyFlags(Pid::PARENTHESIS_MID_WIDTH);
    state.endWidth = paren->endWidth();
    state.endWidthFlags = paren->propertyFlags(Pid::PARENTHESIS_END_WIDTH);
    state.curvature = paren->curvature();
    state.curvatureFlags = paren->propertyFlags(Pid::PARENTHESIS_CURVATURE);
    state.bracketLineWidth = paren->bracketLineWidth();
    state.bracketLineWidthFlags = paren->propertyFlags(Pid::PARENTHESIS_BRACKET_LINE_WIDTH);
    state.bracketHookLen = paren->bracketHookLen();
    state.bracketHookLenFlags = paren->propertyFlags(Pid::PARENTHESIS_BRACKET_HOOK_LEN);
    state.syncPair = paren->syncPair();
    return state;
}

void EditParentheses::ParenthesisState::applyPropertiesTo(Parenthesis* paren, bool applySyncPair) const
{
    if (!exists || !paren) {
        return;
    }
    if (paren->generated()) {
        const auto resolveFlags = [](PropertyFlags flags) {
            return flags == PropertyFlags::STYLED ? PropertyFlags::STYLED : PropertyFlags::UNSTYLED;
        };

        for (EngravingObject* obj : paren->linkList()) {
            Parenthesis* linkedParen = toParenthesis(obj);
            linkedParen->setVisible(visible);
            linkedParen->setAutoplace(autoplace);
            linkedParen->setOffset(offset);
            if (color.isValid()) {
                linkedParen->setColor(color);
            }
            if (z.has_value() && linkedParen->z() != *z) {
                linkedParen->setZ(*z);
            }
            linkedParen->setTopExtension(topExtension);
            linkedParen->setBottomExtension(bottomExtension);
            if (applySyncPair) {
                linkedParen->setSyncPair(syncPair);
            }

            linkedParen->setPropertyFlags(Pid::PARENTHESIS_STYLE, resolveFlags(styleFlags));
            linkedParen->setPropertyFlags(Pid::PARENTHESIS_MID_WIDTH, resolveFlags(midWidthFlags));
            linkedParen->setPropertyFlags(Pid::PARENTHESIS_END_WIDTH, resolveFlags(endWidthFlags));
            linkedParen->setPropertyFlags(Pid::PARENTHESIS_CURVATURE, resolveFlags(curvatureFlags));
            linkedParen->setPropertyFlags(Pid::PARENTHESIS_BRACKET_LINE_WIDTH, resolveFlags(bracketLineWidthFlags));
            linkedParen->setPropertyFlags(Pid::PARENTHESIS_BRACKET_HOOK_LEN, resolveFlags(bracketHookLenFlags));

            if (styleFlags != PropertyFlags::STYLED) {
                linkedParen->setParenthesisStyle(style);
            }
            if (midWidthFlags != PropertyFlags::STYLED) {
                linkedParen->setMidWidth(midWidth);
            }
            if (endWidthFlags != PropertyFlags::STYLED) {
                linkedParen->setEndWidth(endWidth);
            }
            if (curvatureFlags != PropertyFlags::STYLED) {
                linkedParen->setCurvature(curvature);
            }
            if (bracketLineWidthFlags != PropertyFlags::STYLED) {
                linkedParen->setBracketLineWidth(bracketLineWidth);
            }
            if (bracketHookLenFlags != PropertyFlags::STYLED) {
                linkedParen->setBracketHookLen(bracketHookLen);
            }
            linkedParen->styleChanged();
        }
        return;
    }

    Parenthesis::ScopedPairSyncGuard guard;

    if (applySyncPair) {
        paren->undoChangeProperty(Pid::PARENTHESIS_SYNC_PAIR, syncPair);
    }
    paren->undoSetVisible(visible);
    paren->undoChangeProperty(Pid::AUTOPLACE, autoplace);
    paren->undoChangeProperty(Pid::OFFSET, offset);
    if (color.isValid()) {
        paren->undoChangeProperty(Pid::COLOR, color);
    }
    if (z.has_value() && paren->z() != *z) {
        paren->undoChangeProperty(Pid::Z, *z);
    }
    paren->undoChangeProperty(Pid::PARENTHESIS_TOP_EXTENSION, topExtension);
    paren->undoChangeProperty(Pid::PARENTHESIS_BOTTOM_EXTENSION, bottomExtension);

    auto applyStyled = [paren](Pid pid, const PropertyValue& val, PropertyFlags flags) {
        if (flags == PropertyFlags::STYLED) {
            paren->undoResetProperty(pid);
        } else {
            paren->undoChangeProperty(pid, val, PropertyFlags::UNSTYLED);
        }
    };

    applyStyled(Pid::PARENTHESIS_STYLE, style, styleFlags);
    applyStyled(Pid::PARENTHESIS_MID_WIDTH, midWidth, midWidthFlags);
    applyStyled(Pid::PARENTHESIS_END_WIDTH, endWidth, endWidthFlags);
    applyStyled(Pid::PARENTHESIS_CURVATURE, curvature, curvatureFlags);
    applyStyled(Pid::PARENTHESIS_BRACKET_LINE_WIDTH, bracketLineWidth, bracketLineWidthFlags);
    applyStyled(Pid::PARENTHESIS_BRACKET_HOOK_LEN, bracketHookLen, bracketHookLenFlags);
}

EditParentheses::ParenthesisPairState EditParentheses::ParenthesisPairState::capture(const ParenthesisGroup* group)
{
    ParenthesisPairState state;
    if (!group) {
        return state;
    }
    if (const Parenthesis* anyParen = group->anyParen()) {
        state.generated = anyParen->generated();
    }
    state.left = ParenthesisState::capture(group->leftParen());
    state.right = ParenthesisState::capture(group->rightParen());
    return state;
}

EditParentheses::ParenthesisPairState EditParentheses::ParenthesisPairState::capture(const NoteParenthesisInfo* info)
{
    ParenthesisPairState state;
    if (!info) {
        return state;
    }
    if (const Parenthesis* anyParen = info->anyParen()) {
        state.generated = anyParen->generated();
    }
    state.left = ParenthesisState::capture(info->leftParen());
    state.right = ParenthesisState::capture(info->rightParen());
    return state;
}

void EditParentheses::applyPairStateToParenthesisGroup(EngravingItem* owner, const ParenthesisGroup* group,
                                                       const ParenthesisPairState& state, bool syncLinked)
{
    if (!owner || !group) {
        return;
    }

    if (Parenthesis* leftParen = group->leftParen()) {
        if (state.left.exists) {
            state.left.applyPropertiesTo(leftParen);
        } else {
            removeSingleGroupParenthesis(owner, leftParen, syncLinked);
        }
    }

    if (Parenthesis* rightParen = group->rightParen()) {
        if (state.right.exists) {
            state.right.applyPropertiesTo(rightParen);
        } else {
            removeSingleGroupParenthesis(owner, rightParen, syncLinked);
        }
    }
}

void EditParentheses::applyPairStateToNoteParenInfo(Chord* chord, const NoteParenthesisInfo* info, const ParenthesisPairState& state)
{
    if (!chord || !info) {
        return;
    }

    if (Parenthesis* leftParen = info->leftParen()) {
        if (state.left.exists) {
            state.left.applyPropertiesTo(leftParen);
        } else {
            EditChord::removeSingleChordParenthesis(chord, leftParen);
        }
    }

    if (Parenthesis* rightParen = info->rightParen()) {
        if (state.right.exists) {
            state.right.applyPropertiesTo(rightParen);
        } else {
            EditChord::removeSingleChordParenthesis(chord, rightParen);
        }
    }
}

void EditParentheses::syncParenthesisToPartner(Parenthesis* target, const Parenthesis* source)
{
    if (!target || !source || target == source) {
        return;
    }

    const ParenthesisState state = ParenthesisState::capture(source);
    state.applyPropertiesTo(target, /*applySyncPair*/ false);
}

void EditParentheses::setParenthesisSyncPair(const std::vector<Parenthesis*>& parens, bool sync)
{
    std::set<const Parenthesis*> selectedSet;
    for (Parenthesis* paren : parens) {
        if (paren) {
            selectedSet.insert(paren);
        }
    }

    std::set<const Parenthesis*> processed;
    for (Parenthesis* paren : parens) {
        if (!paren || processed.count(paren) > 0) {
            continue;
        }

        Parenthesis* partner = paren->matchingParenthesis();
        processed.insert(paren);
        if (partner) {
            processed.insert(partner);
        }

        if (!sync) {
            paren->undoChangeProperty(Pid::PARENTHESIS_SYNC_PAIR, false);
            continue;
        }

        if (partner) {
            const bool partnerSelected = selectedSet.count(partner) > 0;
            if (partnerSelected) {
                // Both sides selected: deterministically use the left parenthesis as reference
                Parenthesis* ref = (paren->direction() == DirectionH::LEFT) ? paren : partner;
                Parenthesis* target = (ref == paren) ? partner : paren;
                syncParenthesisToPartner(target, ref);
            } else {
                // Single side selected: adopt all properties from the matching partner
                syncParenthesisToPartner(paren, partner);
            }
        }

        paren->undoChangeProperty(Pid::PARENTHESIS_SYNC_PAIR, true);
    }
}

void EditParentheses::toggleParentheses(Transaction& tx, Score* score, std::optional<ParenthesisStyle> style)
{
    const std::vector<Note*> notes = score->selection().uniqueNotes(muse::nidx, false);
    std::vector<EngravingItem*> items;
    items.reserve(notes.size() + score->selection().elements().size());
    items.insert(items.end(), notes.begin(), notes.end());

    for (EngravingItem* el : score->selection().elements()) {
        if (!el || el->isNote()) {
            continue;
        }
        if (el->isParenthesis()) {
            if (style.has_value()) {
                applyStyleToParenthesis(toParenthesis(el), *style);
            }
            continue;
        }
        items.push_back(el);
    }

    if (items.empty()) {
        return;
    }

    bool add = false;
    for (const EngravingItem* el : items) {
        if (el && !itemHasParenthesisPair(el, style)) {
            add = true;
            break;
        }
    }

    if (add) {
        addParenthesesToItems(tx, items, style);
    } else {
        removeParenthesesFromItems(tx, items);
    }
}

void EditParentheses::addParenthesesToItems(Transaction& tx, const std::vector<EngravingItem*>& items,
                                            std::optional<ParenthesisStyle> style)
{
    std::vector<Note*> notes;
    std::vector<Articulation*> articulations;

    for (EngravingItem* el : items) {
        if (!el) {
            continue;
        }
        if (el->isParenthesis()) {
            if (style.has_value()) {
                applyStyleToParenthesis(toParenthesis(el), *style);
            }
            continue;
        }
        if (el->isNote()) {
            notes.push_back(toNote(el));
        } else if (el->isArticulationFamily()) {
            articulations.push_back(toArticulation(el));
        } else if (el->isAccidental()) {
            const AccidentalBracket target = (style.has_value() && *style == ParenthesisStyle::BRACKET)
                                             ? AccidentalBracket::BRACKET
                                             : AccidentalBracket::PARENTHESIS;
            toAccidental(el)->undoChangeProperty(Pid::ACCIDENTAL_BRACKET, static_cast<int>(target));
        } else if (el->isTimeSig()) {
            if (!style.has_value() || *style == ParenthesisStyle::PARENTHESIS) {
                toTimeSig(el)->setLargeParentheses(true);
            }
        } else {
            addParenthesesToItem(el, style);
        }
    }

    if (!notes.empty()) {
        addParenthesesToNotes(tx, notes, style);
    }
    if (!articulations.empty()) {
        addParenthesesToArticulations(tx, articulations, style);
    }
}

void EditParentheses::removeParenthesesFromItems(Transaction& tx, const std::vector<EngravingItem*>& items)
{
    std::vector<Note*> notes;
    std::vector<Articulation*> articulations;

    for (EngravingItem* el : items) {
        if (!el || el->isParenthesis()) {
            continue;
        }
        if (el->isNote()) {
            notes.push_back(toNote(el));
        } else if (el->isArticulationFamily()) {
            articulations.push_back(toArticulation(el));
        } else if (el->isAccidental()) {
            toAccidental(el)->undoChangeProperty(Pid::ACCIDENTAL_BRACKET, static_cast<int>(AccidentalBracket::NONE));
        } else if (el->isTimeSig()) {
            toTimeSig(el)->setLargeParentheses(false);
        } else {
            const bool hasGenerated = (el->leftParen() && el->leftParen()->generated())
                                      || (el->rightParen() && el->rightParen()->generated());
            if (hasGenerated) {
                el->undoChangeProperty(Pid::HIDE_GENERATED_PARENTHESES, true);
            }
            el->undoChangeProperty(Pid::HAS_PARENTHESES, ParenthesesMode::NONE);
        }
    }

    if (!notes.empty()) {
        removeParenthesesFromNotes(tx, notes);
    }
    if (!articulations.empty()) {
        removeParenthesesFromArticulations(tx, articulations);
    }
}

void EditParentheses::addParenthesesToNotes(Transaction&, const std::vector<Note*>& notes, std::optional<ParenthesisStyle> style)
{
    std::map<Chord*, std::set<Note*, NoteComparator> > notesByChord = getNotesByChord(notes);

    for (auto& [chord, noteSet] : notesByChord) {
        std::vector<Note*> noteVec(noteSet.begin(), noteSet.end());

        const NoteParenthesisInfo* existing = noteVec.front()->parenthesisInfo();
        const Parenthesis* anyExisting = existing ? existing->anyParen() : nullptr;
        if (existing && existing->notes() == noteVec && anyExisting && !anyExisting->generated()) {
            if (existing->leftParen() && existing->rightParen()) {
                if (style.has_value()) {
                    applyStyleToParenthesis(existing->leftParen(), *style);
                    applyStyleToParenthesis(existing->rightParen(), *style);
                }
                continue;
            }
            ParenthesisState existingState = ParenthesisState::capture(anyExisting);
            existingState.syncPair = true;
            for (Note* note : noteVec) {
                note->undoChangeProperty(Pid::HIDE_GENERATED_PARENTHESES, true);
                note->undoChangeProperty(Pid::HAS_PARENTHESES, ParenthesesMode::BOTH);
            }
            EditChord::removeChordParentheses(chord, noteVec);
            EditChord::addChordParentheses(chord, noteVec);
            if (const NoteParenthesisInfo* created = noteVec.front()->parenthesisInfo()) {
                existingState.applyPropertiesTo(created->leftParen());
                existingState.applyPropertiesTo(created->rightParen());
                if (style.has_value()) {
                    applyStyleToParenthesis(created->leftParen(), *style);
                    applyStyleToParenthesis(created->rightParen(), *style);
                }
            }
            continue;
        }

        for (Note* note : noteVec) {
            // User has overriden generated parentheses
            note->undoChangeProperty(Pid::HIDE_GENERATED_PARENTHESES, true);
            note->undoChangeProperty(Pid::HAS_PARENTHESES, ParenthesesMode::BOTH);
        }

        EditChord::removeChordParentheses(chord, noteVec);
        EditChord::addChordParentheses(chord, noteVec);

        if (style.has_value()) {
            if (const NoteParenthesisInfo* created = noteVec.front()->parenthesisInfo()) {
                applyStyleToParenthesis(created->leftParen(), *style);
                applyStyleToParenthesis(created->rightParen(), *style);
            }
        }
    }
}

void EditParentheses::addParenthesesToNotes(Transaction& tx, Score* score, std::optional<ParenthesisStyle> style)
{
    addParenthesesToNotes(tx, score->selection().uniqueNotes(muse::nidx, false), style);
}

void EditParentheses::removeParenthesesFromNotes(Transaction&, const std::vector<Note*>& notes)
{
    std::map<Chord*, std::set<Note*, NoteComparator> > notesByChord = getNotesByChord(notes);

    for (auto& [chord, noteSet] : notesByChord) {
        std::vector<Note*> noteVec(noteSet.begin(), noteSet.end());

        for (Note* note : noteVec) {
            note->undoChangeProperty(Pid::HAS_PARENTHESES, ParenthesesMode::NONE);

            // User has overriden generated parentheses
            note->undoChangeProperty(Pid::HIDE_GENERATED_PARENTHESES, true);
        }

        EditChord::removeChordParentheses(chord, std::move(noteVec));
    }
}

void EditParentheses::removeParenthesesFromNotes(Transaction& tx, Score* score)
{
    removeParenthesesFromNotes(tx, score->selection().uniqueNotes(muse::nidx, false));
}

void EditParentheses::toggleParenthesesOnNotes(Transaction& tx, Score* score, std::optional<ParenthesisStyle> style)
{
    std::vector<Note*> notes = score->selection().uniqueNotes(muse::nidx, false);
    if (notes.empty()) {
        return;
    }

    bool add = false;
    for (const Note* note : notes) {
        if (note && !itemHasParenthesisPair(note, style)) {
            add = true;
            break;
        }
    }

    if (add) {
        addParenthesesToNotes(tx, notes, style);
    } else {
        removeParenthesesFromNotes(tx, notes);
    }
}

void EditParentheses::addParenthesesToArticulations(Transaction&, const std::vector<Articulation*>& articulations,
                                                    std::optional<ParenthesisStyle> style)
{
    auto chordGroups = getChordArticulationGroups(articulations, /*expandBetweenSelected*/ true);
    for (auto& [key, groupItems] : chordGroups) {
        Chord* chord = key.first;
        const ParenthesisGroup* existing = chord->findParenthesisGroupForItem(groupItems.front());
        const Parenthesis* anyExisting = existing ? existing->anyParen() : nullptr;
        if (existing && existing->elements() == groupItems && anyExisting && !anyExisting->generated()) {
            if (existing->parenthesesMode() == ParenthesesMode::BOTH) {
                if (style.has_value()) {
                    applyStyleToParenthesis(existing->leftParen(), *style);
                    applyStyleToParenthesis(existing->rightParen(), *style);
                }
                continue;
            }
            ParenthesisState existingState = ParenthesisState::capture(anyExisting);
            existingState.syncPair = true;
            removeElementsFromParenthesisGroup(chord, groupItems);
            addParenthesisGroup(chord, groupItems);
            if (const ParenthesisGroup* created = chord->findParenthesisGroupForItem(groupItems.front())) {
                existingState.applyPropertiesTo(created->leftParen());
                existingState.applyPropertiesTo(created->rightParen());
                if (style.has_value()) {
                    applyStyleToParenthesis(created->leftParen(), *style);
                    applyStyleToParenthesis(created->rightParen(), *style);
                }
            }
            continue;
        }
        for (EngravingItem* item : groupItems) {
            if (item->leftParen() || item->rightParen()) {
                item->undoChangeProperty(Pid::HAS_PARENTHESES, ParenthesesMode::NONE);
            }
        }
        removeElementsFromParenthesisGroup(chord, groupItems);
        addParenthesisGroup(chord, groupItems);
        if (style.has_value()) {
            if (const ParenthesisGroup* created = chord->findParenthesisGroupForItem(groupItems.front())) {
                applyStyleToParenthesis(created->leftParen(), *style);
                applyStyleToParenthesis(created->rightParen(), *style);
            }
        }
    }

    for (Articulation* artic : articulations) {
        if (!artic || (artic->ownershipParent() && artic->ownershipParent()->isChord())) {
            continue;
        }
        addParenthesesToItem(artic, style);
    }
}

void EditParentheses::removeParenthesesFromArticulations(Transaction&, const std::vector<Articulation*>& articulations)
{
    auto chordGroups = getChordArticulationGroups(articulations, /*expandBetweenSelected*/ false);
    for (auto& [key, groupItems] : chordGroups) {
        Chord* chord = key.first;
        for (EngravingItem* item : groupItems) {
            if (item->leftParen() || item->rightParen()) {
                item->undoChangeProperty(Pid::HAS_PARENTHESES, ParenthesesMode::NONE);
            }
        }
        removeElementsFromParenthesisGroup(chord, std::move(groupItems));
    }

    for (Articulation* artic : articulations) {
        if (!artic || (artic->ownershipParent() && artic->ownershipParent()->isChord())) {
            continue;
        }
        artic->undoChangeProperty(Pid::HAS_PARENTHESES, ParenthesesMode::NONE);
    }
}

void EditParentheses::toggleParenthesesOnArticulations(Transaction& tx, const std::vector<Articulation*>& articulations,
                                                       std::optional<ParenthesisStyle> style)
{
    if (articulations.empty()) {
        return;
    }

    bool add = false;
    for (const Articulation* artic : articulations) {
        if (artic && !itemHasParenthesisPair(artic, style)) {
            add = true;
            break;
        }
    }

    if (add) {
        addParenthesesToArticulations(tx, articulations, style);
    } else {
        removeParenthesesFromArticulations(tx, articulations);
    }
}

void EditParentheses::addParenthesisGroup(EngravingItem* owner, std::vector<EngravingItem*> elements, bool addToLinked, bool generated)
{
    if (!owner || elements.empty() || !owner->parenthesisGroups()) {
        return;
    }

    std::sort(elements.begin(), elements.end(), ParenthesisGroup::elementIsBefore);
    elements.erase(std::unique(elements.begin(), elements.end()), elements.end());

    undoAddParenthesisGroup(owner, std::move(elements), addToLinked, generated);
}

void EditParentheses::removeElementsFromParenthesisGroup(EngravingItem* owner, std::vector<EngravingItem*> elements, bool removeFromLinked,
                                                         bool generated)
{
    if (!owner || elements.empty() || !owner->parenthesisGroups()) {
        return;
    }

    std::map<const ParenthesisGroup*, std::vector<EngravingItem*> > elementsByGroup;
    for (EngravingItem* el : elements) {
        const ParenthesisGroup* group = owner->findParenthesisGroupForItem(el);
        if (!group) {
            continue;
        }
        auto& vec = elementsByGroup[group];
        if (!muse::contains(vec, el)) {
            vec.push_back(el);
        }
    }

    for (auto& [group, subset] : elementsByGroup) {
        std::sort(subset.begin(), subset.end(), ParenthesisGroup::elementIsBefore);

        if (subset.size() == group->size()) {
            undoRemoveParenthesisGroup(owner, group->leftParen(), group->rightParen(), removeFromLinked);
            continue;
        }

        for (EngravingItem* el : subset) {
            const ParenthesisGroup* curGroup = owner->findParenthesisGroupForItem(el);
            if (!curGroup) {
                continue;
            }
            const std::vector<EngravingItem*> curElements = curGroup->elements();
            Parenthesis* leftParen = curGroup->leftParen();
            Parenthesis* rightParen = curGroup->rightParen();
            Parenthesis* parenKey = curGroup->anyParen();
            auto pos = std::find(curElements.begin(), curElements.end(), el);

            // Split group when removing a middle element
            if (pos != curElements.end() && std::next(pos) != curElements.end() && pos != curElements.begin()) {
                const ParenthesisPairState splitState = ParenthesisPairState::capture(curGroup);
                std::vector<EngravingItem*> splitElements(pos + 1, curElements.end());

                for (EngravingItem* itemToRemove : splitElements) {
                    if (curGroup->size() == 1) {
                        undoRemoveParenthesisGroup(owner, leftParen, rightParen, removeFromLinked);
                    } else {
                        undoRemoveElementFromParenthesisGroup(owner, itemToRemove, parenKey, removeFromLinked);
                    }
                }

                undoAddParenthesisGroup(owner, splitElements, removeFromLinked, generated);
                applyPairStateToParenthesisGroup(owner, owner->findParenthesisGroupForItem(splitElements.front()), splitState,
                                                 removeFromLinked);
            }

            if (curGroup->size() == 1) {
                undoRemoveParenthesisGroup(owner, leftParen, rightParen, removeFromLinked);
            } else {
                undoRemoveElementFromParenthesisGroup(owner, el, parenKey, removeFromLinked);
            }
        }
    }
}

void EditParentheses::removeSingleGroupParenthesis(EngravingItem* owner, Parenthesis* paren, bool removeFromLinked)
{
    IF_ASSERT_FAILED(owner && paren) {
        return;
    }

    ParenthesisGroup* group = owner->findParenthesisGroup(paren);
    IF_ASSERT_FAILED(group) {
        LOGD() << "removeSingleGroupParenthesis: parenthesis does not belong to owner";
        return;
    }

    Parenthesis* otherParen = (paren == group->leftParen()) ? group->rightParen() : group->leftParen();
    if (!otherParen) {
        removeElementsFromParenthesisGroup(owner, group->elements(), removeFromLinked, paren->generated());
        return;
    }

    auto removeOne = [](EngravingItem* targetOwner, ParenthesisGroup* targetGroup, Parenthesis* targetParen) {
        if (targetParen->generated()) {
            if (targetParen->selected() && targetOwner->score()) {
                targetOwner->score()->deselect(targetParen);
            }
            if (targetParen == targetGroup->leftParen()) {
                targetGroup->setLeftParen(nullptr);
            } else if (targetParen == targetGroup->rightParen()) {
                targetGroup->setRightParen(nullptr);
            }
            // Park on dummy instead of deleting synchronously (PropertiesPanel may still reference it)
            targetParen->moveToDummy();
            targetOwner->triggerLayout();
        } else {
            targetOwner->score()->undo(new RemoveSingleGroupParenthesis(targetOwner, targetGroup, targetParen));
        }
    };

    if (!removeFromLinked) {
        removeOne(owner, group, paren);
        return;
    }

    for (EngravingObject* linkedObj : owner->linkList()) {
        if (linkedObj == owner) {
            removeOne(owner, group, paren);
            continue;
        }

        EngravingItem* linkedOwner = toEngravingItem(linkedObj);
        Staff* linkedStaff = linkedOwner->staff();
        Parenthesis* linkedParen = toParenthesis(paren->findLinkedInStaff(linkedStaff));
        if (!linkedParen) {
            continue;
        }

        ParenthesisGroup* linkedGroup = linkedOwner->findParenthesisGroup(linkedParen);
        if (!linkedGroup) {
            continue;
        }

        Parenthesis* linkedOther = (linkedParen == linkedGroup->leftParen()) ? linkedGroup->rightParen() : linkedGroup->leftParen();
        if (linkedOther) {
            removeOne(linkedOwner, linkedGroup, linkedParen);
        } else {
            doRemoveParenthesisGroup(linkedOwner, linkedParen);
        }
    }
}

void EditParentheses::addParenthesesToItem(EngravingItem* el, std::optional<ParenthesisStyle> style)
{
    if (!el) {
        return;
    }

    Parenthesis* leftParen = el->leftParen();
    Parenthesis* rightParen = el->rightParen();
    const bool hasUserLeft = leftParen && !leftParen->generated();
    const bool hasUserRight = rightParen && !rightParen->generated();
    if (hasUserLeft && hasUserRight) {
        if (style.has_value()) {
            applyStyleToParenthesis(leftParen, *style);
            applyStyleToParenthesis(rightParen, *style);
        }
        return;
    }

    const Parenthesis* existingParen = hasUserLeft ? leftParen : (hasUserRight ? rightParen : nullptr);
    ParenthesisState existingState = ParenthesisState::capture(existingParen);
    const DirectionH missingSide = hasUserLeft ? DirectionH::RIGHT : DirectionH::LEFT;

    el->undoChangeProperty(Pid::HAS_PARENTHESES, ParenthesesMode::BOTH);

    if (existingState.exists) {
        Parenthesis* keptParen = (missingSide == DirectionH::LEFT) ? el->rightParen() : el->leftParen();
        Parenthesis* createdParen = (missingSide == DirectionH::LEFT) ? el->leftParen() : el->rightParen();
        if (keptParen) {
            keptParen->undoChangeProperty(Pid::PARENTHESIS_SYNC_PAIR, true);
        }
        if (createdParen) {
            if (keptParen) {
                syncParenthesisToPartner(createdParen, keptParen);
            } else {
                existingState.syncPair = true;
                existingState.applyPropertiesTo(createdParen);
            }
            createdParen->undoChangeProperty(Pid::PARENTHESIS_SYNC_PAIR, true);
        }
    }

    if (style.has_value()) {
        applyStyleToParenthesis(el->leftParen(), *style);
        applyStyleToParenthesis(el->rightParen(), *style);
    }
}

void EditParentheses::undoAddParenthesisGroup(EngravingItem* owner, std::vector<EngravingItem*> elements, bool addToLinked, bool generated)
{
    const bool anyVisible = std::any_of(elements.begin(), elements.end(), [](const EngravingItem* el) {
        return el && el->visible();
    });

    const track_idx_t track = owner->track();
    Parenthesis* leftParen = Factory::createParenthesis(owner);
    leftParen->setTrack(track);
    leftParen->setDirection(DirectionH::LEFT);
    leftParen->setGenerated(generated);
    leftParen->setVisible(anyVisible);

    Parenthesis* rightParen = Factory::createParenthesis(owner);
    rightParen->setTrack(track);
    rightParen->setDirection(DirectionH::RIGHT);
    rightParen->setGenerated(generated);
    rightParen->setVisible(anyVisible);

    if (!addToLinked) {
        doAddParenthesisGroup(owner, std::move(elements), leftParen, rightParen);
        return;
    }

    // Link directly without pushing a Link undo command when parentheses are layout-generated
    auto cloneLinkedParen = [generated](Parenthesis* src) -> Parenthesis* {
        if (generated) {
            Parenthesis* copy = src->clone();
            copy->linkTo(src);
            return copy;
        }
        return toParenthesis(src->linkedClone());
    };

    for (EngravingObject* linkedObj : owner->linkList()) {
        if (linkedObj == owner) {
            doAddParenthesisGroup(owner, elements, leftParen, rightParen);
            continue;
        }

        EngravingItem* linkedOwner = toEngravingItem(linkedObj);
        if (!linkedOwner->parenthesisGroups()) {
            continue;
        }
        Score* linkedScore = linkedOwner->score();
        Staff* linkedStaff = linkedOwner->staff();

        std::vector<EngravingItem*> linkedElements;
        linkedElements.reserve(elements.size());
        for (EngravingItem* el : elements) {
            EngravingItem* linkedEl = el ? el->findLinkedInStaff(linkedStaff) : nullptr;
            if (linkedEl) {
                linkedElements.push_back(linkedEl);
            }
        }
        if (linkedElements.empty()) {
            continue;
        }

        const bool linkedAnyVisible = std::any_of(linkedElements.begin(), linkedElements.end(), [](const EngravingItem* el) {
            return el && el->visible();
        });

        Parenthesis* linkedLeft = cloneLinkedParen(leftParen);
        linkedLeft->setScore(linkedScore);
        linkedLeft->setOwnershipParent(linkedOwner);
        linkedLeft->setTrack(linkedOwner->track());
        linkedLeft->setVisible(linkedAnyVisible);

        Parenthesis* linkedRight = cloneLinkedParen(rightParen);
        linkedRight->setScore(linkedScore);
        linkedRight->setOwnershipParent(linkedOwner);
        linkedRight->setTrack(linkedOwner->track());
        linkedRight->setVisible(linkedAnyVisible);

        doAddParenthesisGroup(linkedOwner, std::move(linkedElements), linkedLeft, linkedRight);
    }
}

void EditParentheses::undoRemoveElementFromParenthesisGroup(EngravingItem* owner, EngravingItem* element, Parenthesis* parenKey,
                                                            bool removeFromLinked)
{
    if (!parenKey) {
        return;
    }

    if (!removeFromLinked) {
        doRemoveElementFromParenthesisGroup(owner, element, parenKey);
        return;
    }

    for (EngravingObject* linkedObj : owner->linkList()) {
        if (linkedObj == owner) {
            doRemoveElementFromParenthesisGroup(owner, element, parenKey);
            continue;
        }

        EngravingItem* linkedOwner = toEngravingItem(linkedObj);
        Staff* linkedStaff = linkedOwner->staff();
        Parenthesis* linkedParenKey = toParenthesis(parenKey->findLinkedInStaff(linkedStaff));
        EngravingItem* linkedElement = element ? element->findLinkedInStaff(linkedStaff) : nullptr;
        if (!linkedParenKey || !linkedElement) {
            continue;
        }

        if (linkedOwner->findParenthesisGroupForItem(linkedElement)) {
            doRemoveElementFromParenthesisGroup(linkedOwner, linkedElement, linkedParenKey);
        }
    }
}

void EditParentheses::undoRemoveParenthesisGroup(EngravingItem* owner, Parenthesis* leftParen, Parenthesis* rightParen,
                                                 bool removeFromLinked)
{
    Parenthesis* parenKey = leftParen ? leftParen : rightParen;
    if (!parenKey) {
        return;
    }

    if (!removeFromLinked) {
        doRemoveParenthesisGroup(owner, parenKey);
        return;
    }

    for (EngravingObject* linkedObj : owner->linkList()) {
        if (linkedObj == owner) {
            doRemoveParenthesisGroup(owner, parenKey);
            continue;
        }

        EngravingItem* linkedOwner = toEngravingItem(linkedObj);
        Staff* linkedStaff = linkedOwner->staff();
        Parenthesis* linkedLeft = leftParen ? toParenthesis(leftParen->findLinkedInStaff(linkedStaff)) : nullptr;
        Parenthesis* linkedRight = rightParen ? toParenthesis(rightParen->findLinkedInStaff(linkedStaff)) : nullptr;
        Parenthesis* linkedParenKey = linkedLeft ? linkedLeft : linkedRight;
        if (!linkedParenKey) {
            continue;
        }

        doRemoveParenthesisGroup(linkedOwner, linkedParenKey);
    }
}

void EditParentheses::doAddParenthesisGroup(EngravingItem* owner, std::vector<EngravingItem*> elements, Parenthesis* leftParen,
                                            Parenthesis* rightParen)
{
    ParenthesisGroup* group = new ParenthesisGroup(leftParen, rightParen, std::move(elements));
    Parenthesis* parenKey = group->anyParen();
    if (parenKey && parenKey->generated()) {
        owner->addParenthesisGroup(group);
        owner->triggerLayout();
    } else {
        owner->score()->undo(new AddParenthesisGroup(owner, group));
    }
}

void EditParentheses::doRemoveElementFromParenthesisGroup(EngravingItem* owner, EngravingItem* element, Parenthesis* parenKey)
{
    if (!parenKey) {
        return;
    }
    if (parenKey->generated()) {
        owner->removeElementFromParenthesisGroup(element, parenKey);
        owner->triggerLayout();
    } else {
        owner->score()->undo(new RemoveElementFromParenthesisGroup(owner, element, parenKey));
    }
}

void EditParentheses::doRemoveParenthesisGroup(EngravingItem* owner, Parenthesis* parenKey)
{
    if (!parenKey) {
        return;
    }
    ParenthesisGroup* group = owner->findParenthesisGroup(parenKey);
    if (!group) {
        return;
    }

    if (parenKey->generated()) {
        // Park generated parentheses on dummy (PropertiesPanel may still reference them)
        auto detachGeneratedParen = [owner](Parenthesis* paren) {
            if (!paren) {
                return;
            }
            if (paren->selected() && owner->score()) {
                owner->score()->deselect(paren);
            }
            paren->moveToDummy();
        };

        detachGeneratedParen(group->leftParen());
        detachGeneratedParen(group->rightParen());
        group->setLeftParen(nullptr);
        group->setRightParen(nullptr);

        owner->removeParenthesisGroup(group);
        delete group;
        owner->triggerLayout();
    } else {
        owner->score()->undo(new RemoveParenthesisGroup(owner, group));
    }
}

AddParenthesisGroup::AddParenthesisGroup(EngravingItem* owner, ParenthesisGroup* group)
    : m_owner(owner), m_group(group)
{
}

void AddParenthesisGroup::redo()
{
    m_owner->addParenthesisGroup(m_group);
    m_owner->triggerLayout();
}

void AddParenthesisGroup::undo()
{
    if (m_owner->score()) {
        if (m_group->leftParen() && m_group->leftParen()->selected()) {
            m_owner->score()->deselect(m_group->leftParen());
        }
        if (m_group->rightParen() && m_group->rightParen()->selected()) {
            m_owner->score()->deselect(m_group->rightParen());
        }
    }

    m_owner->removeParenthesisGroup(m_group);
    m_owner->triggerLayout();
}

void AddParenthesisGroup::cleanup(bool wasDone)
{
    if (!wasDone) {
        delete m_group;
        m_group = nullptr;
    }
}

RemoveParenthesisGroup::RemoveParenthesisGroup(EngravingItem* owner, ParenthesisGroup* group)
    : m_owner(owner), m_group(group)
{
}

void RemoveParenthesisGroup::redo()
{
    if (m_owner->score()) {
        if (m_group->leftParen() && m_group->leftParen()->selected()) {
            m_owner->score()->deselect(m_group->leftParen());
        }
        if (m_group->rightParen() && m_group->rightParen()->selected()) {
            m_owner->score()->deselect(m_group->rightParen());
        }
    }

    m_owner->removeParenthesisGroup(m_group);
    m_owner->triggerLayout();
}

void RemoveParenthesisGroup::undo()
{
    m_owner->addParenthesisGroup(m_group);
    m_owner->triggerLayout();
}

void RemoveParenthesisGroup::cleanup(bool wasDone)
{
    if (wasDone) {
        delete m_group;
        m_group = nullptr;
    }
}

RemoveElementFromParenthesisGroup::RemoveElementFromParenthesisGroup(EngravingItem* owner, EngravingItem* element, Parenthesis* paren)
    : m_owner(owner), m_element(element), m_paren(paren)
{
}

void RemoveElementFromParenthesisGroup::redo()
{
    m_owner->removeElementFromParenthesisGroup(m_element, m_paren);
    m_owner->triggerLayout();
}

void RemoveElementFromParenthesisGroup::undo()
{
    m_owner->addElementToParenthesisGroup(m_element, m_paren);
    m_owner->triggerLayout();
}

RemoveSingleGroupParenthesis::RemoveSingleGroupParenthesis(EngravingItem* owner, ParenthesisGroup* group, Parenthesis* paren)
    : m_owner(owner), m_group(group), m_paren(paren), m_direction(paren ? paren->direction() : DirectionH::LEFT)
{
}

void RemoveSingleGroupParenthesis::redo()
{
    if (m_direction == DirectionH::LEFT) {
        m_group->setLeftParen(nullptr);
    } else {
        m_group->setRightParen(nullptr);
    }

    if (m_paren && m_paren->selected() && m_owner->score()) {
        m_owner->score()->deselect(m_paren);
    }

    m_owner->triggerLayout();
}

void RemoveSingleGroupParenthesis::undo()
{
    if (m_direction == DirectionH::LEFT) {
        m_group->setLeftParen(m_paren);
    } else {
        m_group->setRightParen(m_paren);
    }

    m_owner->triggerLayout();
}

void RemoveSingleGroupParenthesis::cleanup(bool wasDone)
{
    if (wasDone) {
        delete m_paren;
        m_paren = nullptr;
    }
}
