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
}

EditParentheses::ParenthesisState EditParentheses::ParenthesisState::capture(const Parenthesis* paren)
{
    ParenthesisState state;
    if (!paren) {
        return state;
    }
    state.exists = true;
    state.visible = paren->visible();
    state.offset = paren->offset();
    return state;
}

void EditParentheses::ParenthesisState::applyPropertiesTo(Parenthesis* paren) const
{
    if (!paren) {
        return;
    }
    if (paren->generated()) {
        for (EngravingObject* obj : paren->linkList()) {
            Parenthesis* linkedParen = toParenthesis(obj);
            linkedParen->setVisible(visible);
            linkedParen->setOffset(offset);
        }
        return;
    }

    paren->undoSetVisible(visible);
    paren->undoChangeProperty(Pid::OFFSET, offset);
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
                                                       const ParenthesisPairState& state)
{
    if (!owner || !group) {
        return;
    }

    if (Parenthesis* leftParen = group->leftParen()) {
        if (state.left.exists) {
            state.left.applyPropertiesTo(leftParen);
        } else {
            removeSingleGroupParenthesis(owner, leftParen);
        }
    }

    if (Parenthesis* rightParen = group->rightParen()) {
        if (state.right.exists) {
            state.right.applyPropertiesTo(rightParen);
        } else {
            removeSingleGroupParenthesis(owner, rightParen);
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

void EditParentheses::toggleParentheses(Transaction& tx, Score* score)
{
    toggleParenthesesOnNotes(tx, score);

    for (EngravingItem* el : score->selection().elements()) {
        if (el->isNote()) {
            continue;
        }
        toggleParenthesesOnItem(tx, el);
    }
}

void EditParentheses::addParenthesesToNotes(Transaction&, const std::vector<Note*>& notes)
{
    std::map<Chord*, std::set<Note*, NoteComparator> > notesByChord = getNotesByChord(notes);

    for (auto& [chord, noteSet] : notesByChord) {
        std::vector<Note*> noteVec(noteSet.begin(), noteSet.end());

        for (Note* note : noteVec) {
            // User has overriden generated parentheses
            note->undoChangeProperty(Pid::HIDE_GENERATED_PARENTHESES, true);
            note->undoChangeProperty(Pid::HAS_PARENTHESES, ParenthesesMode::BOTH);
        }

        EditChord::removeChordParentheses(chord, noteVec);
        EditChord::addChordParentheses(chord, std::move(noteVec));
    }
}

void EditParentheses::addParenthesesToNotes(Transaction& tx, Score* score)
{
    addParenthesesToNotes(tx, score->selection().uniqueNotes(muse::nidx, false));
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

void EditParentheses::toggleParenthesesOnNotes(Transaction& tx, Score* score)
{
    std::vector<Note*> notes = score->selection().uniqueNotes(muse::nidx, false);

    bool add = false;

    for (Note* note : notes) {
        if (note->getProperty(Pid::HAS_PARENTHESES).value<ParenthesesMode>() == ParenthesesMode::NONE) {
            add = true;
            break;
        }
    }

    if (add) {
        addParenthesesToNotes(tx, notes);
    } else {
        removeParenthesesFromNotes(tx, notes);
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
                std::vector<EngravingItem*> splitElements(pos + 1, curElements.end());

                for (EngravingItem* itemToRemove : splitElements) {
                    if (curGroup->size() == 1) {
                        undoRemoveParenthesisGroup(owner, leftParen, rightParen, removeFromLinked);
                    } else {
                        undoRemoveElementFromParenthesisGroup(owner, itemToRemove, parenKey, removeFromLinked);
                    }
                }

                undoAddParenthesisGroup(owner, splitElements, removeFromLinked, generated);
                if (!leftParen || !rightParen) {
                    const ParenthesisGroup* splitGroup = owner->findParenthesisGroupForItem(splitElements.front());
                    Parenthesis* sideToRemove = splitGroup ? (!leftParen ? splitGroup->leftParen() : splitGroup->rightParen()) : nullptr;
                    if (sideToRemove) {
                        removeSingleGroupParenthesis(owner, sideToRemove, removeFromLinked);
                    }
                }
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

void EditParentheses::toggleParenthesesOnItem(Transaction&, EngravingItem* el)
{
    if (el->isAccidental()) {
        Accidental* acc = toAccidental(el);
        acc->undoChangeProperty(Pid::ACCIDENTAL_BRACKET, int(AccidentalBracket::PARENTHESIS));
    } else if (el->type() == ElementType::TIMESIG) {
        TimeSig* ts = toTimeSig(el);
        ts->setLargeParentheses(true);
    } else {
        ParenthesesMode p = el->leftParen() || el->rightParen() ? ParenthesesMode::NONE : ParenthesesMode::BOTH;
        el->undoChangeProperty(Pid::HAS_PARENTHESES, p);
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
