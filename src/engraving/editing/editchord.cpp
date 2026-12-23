/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2025 MuseScore Limited and others
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include "editchord.h"

#include "../dom/arpeggio.h"
#include "../dom/articulation.h"
#include "../dom/chord.h"
#include "../dom/chordrest.h"
#include "../dom/factory.h"
#include "../dom/note.h"
#include "../dom/score.h"
#include "../dom/segment.h"
#include "../dom/tapping.h"
#include "../dom/tremolotwochord.h"
#include "../dom/utils.h"

using namespace mu::engraving;

void EditChord::addChordParentheses(Chord* chord, std::vector<Note*> notes, bool addToLinked, bool generated)
{
    if (notes.empty()) {
        return;
    }
    undoAddParenthesesToNotes(chord, notes, addToLinked, generated);
}

//---------------------------------------------------------
//   toggleArticulation
///   Toggle attribute \a attr for all selected notes/rests.
//---------------------------------------------------------

void EditChord::toggleArticulation(Score* score, SymId attr)
{
    std::set<Chord*> set;
    for (EngravingItem* el : score->selection().elements()) {
        if (el->isNote() || el->isChord()) {
            Chord* cr = nullptr;
            if (el->isNote()) {
                cr = toNote(el)->chord();
                if (muse::contains(set, cr)) {
                    continue;
                }
            }
            Articulation* na = Factory::createArticulation(score->dummy());
            na->setSymId(attr);
            if (!EditChord::toggleArticulation(score, el, na)) {
                delete na;
            }
            if (cr) {
                set.insert(cr);
            }
        }
    }
}

bool EditChord::toggleArticulation(Score* score, EngravingItem* el, Articulation* a)
{
    Chord* c;
    if (el->isNote()) {
        c = toNote(el)->chord();
    } else if (el->isChord()) {
        c = toChord(el);
    } else {
        return false;
    }
    Articulation* oa = c->hasArticulation(a);
    if (oa) {
        score->undoRemoveElement(oa);
        return false;
    }

    Tapping* tap = c->tapping();
    if (tap) {
        score->undoRemoveElement(tap);
    }

    if (!a->isDouble()) {
        a->setOwnershipParent(c);
        a->setTrack(c->track());
        score->undoAddElement(a);
        return true;
    }

    std::set<SymId> newSubComponentIds = splitArticulations({ a->symId() });
    for (const SymId& id : newSubComponentIds) {
        Articulation* articCopy = a->clone();
        articCopy->setSymId(id);

        if (!c->hasArticulation(articCopy)) {
            articCopy->setOwnershipParent(c);
            articCopy->setTrack(c->track());
            score->undoAddElement(articCopy);
            continue;
        }
        delete articCopy;
    }
    return true;
}

void EditChord::removeChordParentheses(Chord* chord, std::vector<Note*> notes, bool addToLinked, bool generated)
{
    if (notes.empty()) {
        return;
    }
    // Split based on parentheses group
    std::map<const NoteParenthesisInfo*, std::vector<Note*> > notesByGroup;

    for (Note* n : notes) {
        const NoteParenthesisInfo* noteParenInfo = chord->findNoteParenthesisInfo(n);
        if (!noteParenInfo) {
            continue;
        }

        auto groupIt = notesByGroup.find(noteParenInfo);

        if (groupIt == notesByGroup.end()) {
            std::vector<Note*> noteVec { n };
            notesByGroup.insert(std::make_pair(noteParenInfo, noteVec));
            continue;
        }

        groupIt->second.push_back(n);
    }

    for (auto pairIterator = notesByGroup.rbegin(); pairIterator != notesByGroup.rend(); pairIterator = std::next(pairIterator)) {
        auto groupNotesPair = *pairIterator;
        const NoteParenthesisInfo* parenInfo = groupNotesPair.first;
        if (parenInfo->notes().size() == groupNotesPair.second.size()) {
            // All notes marked for paren removal, clear parentheses group
            undoClearParenthesisGroup(chord, parenInfo->notes(), parenInfo->leftParen(), parenInfo->rightParen(), addToLinked);
            continue;
        }

        // Only some notes marked for removal. Remove from lowest note up. This keeps the paren group splitting logic safe
        for (auto noteIterator = groupNotesPair.second.begin(); noteIterator != groupNotesPair.second.end();
             noteIterator = std::next(noteIterator)) {
            // Remove paren from single note and create new paren group for all notes below
            Note* note = *noteIterator;
            const NoteParenthesisInfo* curParenInfo = note->parenthesisInfo();
            const std::vector<Note*> notesList = curParenInfo->notes();
            Parenthesis* leftParen = curParenInfo->leftParen();
            Parenthesis* rightParen = curParenInfo->rightParen();
            Parenthesis* parenKey = curParenInfo->anyParen();
            auto notePos = std::find(notesList.begin(), notesList.end(), note);

            if (notePos != notesList.end() && std::next(notePos) != notesList.end() && notePos != notesList.begin()) {
                // Create new group
                std::vector<Note*> newNoteGroup(notePos + 1, notesList.end());

                for (Note* noteToRemove : newNoteGroup) {
                    if (curParenInfo->notes().size() == 1) {
                        undoClearParenthesisGroup(chord, { noteToRemove }, leftParen, rightParen, addToLinked);
                    } else {
                        undoRemoveParenthesesFromNote(chord, noteToRemove, parenKey, addToLinked);
                    }
                }

                undoAddParenthesesToNotes(chord, newNoteGroup, addToLinked, generated);
                // Preserve single-sided state on the newly split lower group
                if (!leftParen || !rightParen) {
                    const NoteParenthesisInfo* splitInfo = newNoteGroup.front()->parenthesisInfo();
                    Parenthesis* sideToRemove = splitInfo ? (!leftParen ? splitInfo->leftParen() : splitInfo->rightParen()) : nullptr;
                    if (sideToRemove) {
                        removeSingleChordParenthesis(chord, sideToRemove, addToLinked);
                    }
                }
            }
            if (curParenInfo->notes().size() == 1) {
                undoClearParenthesisGroup(chord, { note }, leftParen, rightParen, addToLinked);
            } else {
                undoRemoveParenthesesFromNote(chord, note, parenKey, addToLinked);
            }
        }
    }
}

void EditChord::removeSingleChordParenthesis(Chord* chord, Parenthesis* paren, bool removeFromLinked)
{
    IF_ASSERT_FAILED(chord && paren) {
        return;
    }

    NoteParenthesisInfo* parenInfo = chord->findNoteParenthesisInfo(paren);
    IF_ASSERT_FAILED(parenInfo) {
        LOGD() << "removeSingleChordParenthesis: This parenthesis does not belong to this chord";
        return;
    }

    Parenthesis* otherParen = (paren == parenInfo->leftParen()) ? parenInfo->rightParen() : parenInfo->leftParen();
    if (!otherParen) {
        // Removing the last remaining parenthesis dissolves the note group
        for (Note* note : parenInfo->notes()) {
            note->undoChangeProperty(Pid::HIDE_GENERATED_PARENTHESES, true);
            note->undoChangeProperty(Pid::HAS_PARENTHESES, ParenthesesMode::NONE);
        }
        removeChordParentheses(chord, parenInfo->notes(), removeFromLinked, paren->generated());
        return;
    }

    auto removeOne = [](Chord* targetChord, NoteParenthesisInfo* targetInfo, Parenthesis* targetParen) {
        if (targetParen->generated()) {
            if (targetParen->selected() && targetChord->score()) {
                targetChord->score()->deselect(targetParen);
            }
            if (targetParen == targetInfo->leftParen()) {
                targetInfo->setLeftParen(nullptr);
            } else if (targetParen == targetInfo->rightParen()) {
                targetInfo->setRightParen(nullptr);
            }
            // Move to dummy instead of deleting because PropertiesPanel may still reference it
            targetParen->moveToDummy();
            targetChord->triggerLayout();
        } else {
            targetChord->score()->undo(new RemoveSingleChordParenthesis(targetChord, targetInfo, targetParen));
        }
    };

    if (!removeFromLinked) {
        removeOne(chord, parenInfo, paren);
        return;
    }

    for (EngravingObject* linkedObject : chord->linkList()) {
        if (linkedObject == chord) {
            removeOne(chord, parenInfo, paren);
            continue;
        }

        Chord* linkedChord = toChord(linkedObject);
        Staff* linkedStaff = linkedChord->staff();
        Parenthesis* linkedParen = toParenthesis(paren->findLinkedInStaff(linkedStaff));
        if (!linkedParen) {
            continue;
        }

        NoteParenthesisInfo* linkedInfo = linkedChord->findNoteParenthesisInfo(linkedParen);
        if (!linkedInfo) {
            continue;
        }

        Parenthesis* linkedOther = (linkedParen == linkedInfo->leftParen()) ? linkedInfo->rightParen() : linkedInfo->leftParen();
        if (linkedOther) {
            removeOne(linkedChord, linkedInfo, linkedParen);
        } else {
            doRemoveAllNoteParentheses(linkedChord, linkedParen);
        }
    }
}

void EditChord::undoAddParenthesesToNotes(Chord* chord, std::vector<Note*> notes, bool addToLinked, bool generated)
{
    track_idx_t track = chord->track();
    Parenthesis* leftParen = Factory::createParenthesis(chord);
    leftParen->setTrack(track);
    leftParen->setDirection(DirectionH::LEFT);
    leftParen->setGenerated(generated);
    Parenthesis* rightParen = Factory::createParenthesis(chord);
    rightParen->setTrack(track);
    rightParen->setDirection(DirectionH::RIGHT);
    rightParen->setGenerated(generated);

    if (!addToLinked) {
        doAddNoteParentheses(chord, notes, leftParen, rightParen);
        return;
    }

    for (EngravingObject* linkedObject : chord->linkList()) {
        if (linkedObject == chord) {
            doAddNoteParentheses(chord, notes, leftParen, rightParen);
            continue;
        }

        Chord* linkedChord = toChord(linkedObject);
        Score* linkedScore = linkedChord->score();
        Staff* linkedStaff = linkedChord->staff();

        std::vector<Note*> linkedNotes;
        linkedNotes.reserve(notes.size());
        for (Note* note : notes) {
            Note* linkedNote = toNote(note->findLinkedInStaff(linkedStaff));
            if (!linkedNote) {
                continue;
            }
            linkedNotes.push_back(linkedNote);
        }
        if (linkedNotes.empty()) {
            continue;
        }

        Parenthesis* linkedParenLeft = toParenthesis(leftParen->linkedClone());
        linkedParenLeft->setScore(linkedScore);
        linkedParenLeft->setOwnershipParent(linkedChord);
        linkedParenLeft->setTrack(linkedChord->track());
        Parenthesis* linkedParenRight = toParenthesis(rightParen->linkedClone());
        linkedParenRight->setScore(linkedScore);
        linkedParenRight->setOwnershipParent(linkedChord);
        linkedParenRight->setTrack(linkedChord->track());

        doAddNoteParentheses(linkedChord, linkedNotes, linkedParenLeft, linkedParenRight);
    }
}

void EditChord::undoRemoveParenthesesFromNote(Chord* chord, Note* note, Parenthesis* parenKey, bool removeFromLinked)
{
    if (!parenKey) {
        return;
    }

    if (!removeFromLinked) {
        doRemoveSingleNoteParenthesis(chord, note, parenKey);
        return;
    }

    for (EngravingObject* linkedObject : chord->linkList()) {
        if (linkedObject == chord) {
            doRemoveSingleNoteParenthesis(chord, note, parenKey);
            continue;
        }

        Chord* linkedChord = toChord(linkedObject);
        Staff* linkedStaff = linkedChord->staff();
        Parenthesis* linkedParenKey = toParenthesis(parenKey->findLinkedInStaff(linkedStaff));
        if (!linkedParenKey) {
            continue;
        }

        Note* linkedNote = toNote(note->findLinkedInStaff(linkedStaff));
        if (!linkedNote) {
            continue;
        }

        const NoteParenthesisInfo* noteParenInfo = linkedChord->findNoteParenthesisInfo(linkedNote);
        if (noteParenInfo) {
            doRemoveSingleNoteParenthesis(linkedChord, linkedNote, linkedParenKey);
        }
    }
}

void EditChord::undoClearParenthesisGroup(Chord* chord, std::vector<Note*> notes, Parenthesis* leftParen, Parenthesis* rightParen,
                                          bool removeFromLinked)
{
    Parenthesis* parenKey = leftParen ? leftParen : rightParen;
    if (!parenKey) {
        return;
    }

    if (!removeFromLinked) {
        doRemoveAllNoteParentheses(chord, parenKey);
        return;
    }

    for (EngravingObject* linkedObject : chord->linkList()) {
        if (linkedObject == chord) {
            doRemoveAllNoteParentheses(chord, parenKey);
            continue;
        }

        Chord* linkedChord = toChord(linkedObject);
        Staff* linkedStaff = linkedChord->staff();
        Parenthesis* linkedLeftParen = leftParen ? toParenthesis(leftParen->findLinkedInStaff(linkedStaff)) : nullptr;
        Parenthesis* linkedRightParen = rightParen ? toParenthesis(rightParen->findLinkedInStaff(linkedStaff)) : nullptr;
        Parenthesis* linkedParenKey = linkedLeftParen ? linkedLeftParen : linkedRightParen;

        if (!linkedParenKey) {
            continue;
        }

        std::vector<Note*> linkedNotes;
        linkedNotes.reserve(notes.size());
        for (Note* note : notes) {
            Note* linkedNote = toNote(note->findLinkedInStaff(linkedStaff));
            if (!linkedNote) {
                continue;
            }
            linkedNotes.push_back(linkedNote);
        }

        doRemoveAllNoteParentheses(linkedChord, linkedParenKey);
    }
}

void EditChord::doAddNoteParentheses(Chord* chord, std::vector<Note*> notes, Parenthesis* leftParen, Parenthesis* rightParen)
{
    NoteParenthesisInfo* parenInfo = new NoteParenthesisInfo(leftParen, rightParen, notes);
    Parenthesis* parenKey = parenInfo->anyParen();
    if (parenKey && parenKey->generated()) {
        chord->addNoteParenthesisInfo(parenInfo);
    } else {
        Score* score = chord->score();
        score->undo(new AddNoteParenthesisInfo(chord, parenInfo));
    }
}

void EditChord::doRemoveSingleNoteParenthesis(Chord* chord, Note* note, Parenthesis* parenKey)
{
    if (!parenKey) {
        return;
    }
    if (parenKey->generated()) {
        chord->removeNoteFromParenthesisInfo(note, parenKey);

        chord->triggerLayout();
    } else {
        Score* score = chord->score();
        score->undo(new RemoveSingleNoteParentheses(chord, note, parenKey));
    }
}

void EditChord::doRemoveAllNoteParentheses(Chord* chord, Parenthesis* parenKey)
{
    if (!parenKey) {
        return;
    }
    if (parenKey->generated()) {
        const NoteParenthesisInfo* noteParenInfo = chord->findNoteParenthesisInfo(parenKey);

        chord->removeNoteParenthesisInfo(noteParenInfo);
        //! HACK: don't delete as it may still be used in PropertiesPanel - see Score::doUndoRemoveElement
        // delete noteParenInfo

        chord->triggerLayout();
    } else {
        Score* score = chord->score();
        NoteParenthesisInfo* noteParenInfo = chord->findNoteParenthesisInfo(parenKey);

        score->undo(new RemoveNoteParenthesisInfo(chord, noteParenInfo));
    }
}

//---------------------------------------------------------
//   ChangeChordStaffMove
//---------------------------------------------------------

void ChangeChordStaffMove::flip()
{
    int v = chordRest->staffMove();
    staff_idx_t oldStaff = chordRest->vStaffIdx();

    chordRest->setStaffMove(staffMove);
    chordRest->checkStaffMoveValidity();
    chordRest->triggerLayout();
    if (chordRest->vStaffIdx() == oldStaff) {
        return;
    }

    for (EngravingObject* e : chordRest->linkList()) {
        ChordRest* cr = toChordRest(e);
        if (cr == chordRest) {
            continue;
        }
        cr->setStaffMove(staffMove);
        cr->checkStaffMoveValidity();
        cr->triggerLayout();
    }
    staffMove = v;
}

//---------------------------------------------------------
//   SwapCR
//---------------------------------------------------------

void SwapCR::flip()
{
    Segment* s1 = cr1->segment();
    Segment* s2 = cr2->segment();
    track_idx_t track = cr1->track();

    if (cr1->isChord() && cr2->isChord() && toChord(cr1)->tremoloTwoChord()
        && (toChord(cr1)->tremoloTwoChord() == toChord(cr2)->tremoloTwoChord())) {
        TremoloTwoChord* t = toChord(cr1)->tremoloTwoChord();
        Chord* c1 = t->chord1();
        Chord* c2 = t->chord2();
        t->setOwnershipParent(toChord(c2));
        t->setChords(toChord(c2), toChord(c1));
    }

    EngravingItem* cr = s1->element(track);
    s1->setElement(track, s2->element(track));
    s2->setElement(track, cr);
    cr1->score()->setLayout(s1->tick(), cr1->staffIdx(), cr1);
    cr1->score()->setLayout(s2->tick(), cr1->staffIdx(), cr1);
}

//---------------------------------------------------------
//   ChangeSpanArpeggio
//---------------------------------------------------------

void ChangeSpanArpeggio::flip()
{
    Arpeggio* f_spanArp = m_chord->spanArpeggio();

    m_chord->setSpanArpeggio(m_spanArpeggio);
    m_spanArpeggio = f_spanArp;
}

void AddNoteParenthesisInfo::redo()
{
    m_chord->addNoteParenthesisInfo(m_noteParenInfo);

    m_chord->triggerLayout();
}

void mu::engraving::AddNoteParenthesisInfo::undo()
{
    m_chord->removeNoteParenthesisInfo(m_noteParenInfo);

    m_chord->triggerLayout();
}

void AddNoteParenthesisInfo::cleanup(bool wasDone)
{
    if (!wasDone) {
        delete m_noteParenInfo;
        m_noteParenInfo = nullptr;
    }
}

void RemoveNoteParenthesisInfo::redo()
{
    m_chord->removeNoteParenthesisInfo(m_noteParenInfo);

    m_chord->triggerLayout();
}

void RemoveNoteParenthesisInfo::undo()
{
    m_chord->addNoteParenthesisInfo(m_noteParenInfo);

    m_chord->triggerLayout();
}

void RemoveNoteParenthesisInfo::cleanup(bool wasDone)
{
    if (wasDone) {
        delete m_noteParenInfo;
        m_noteParenInfo = nullptr;
    }
}

void RemoveSingleNoteParentheses::redo()
{
    m_chord->removeNoteFromParenthesisInfo(m_note, m_paren);

    m_chord->triggerLayout();
}

void RemoveSingleNoteParentheses::undo()
{
    m_chord->addNoteToParenthesisInfo(m_note, m_paren);

    m_chord->triggerLayout();
}

RemoveSingleChordParenthesis::RemoveSingleChordParenthesis(Chord* chord, NoteParenthesisInfo* parenInfo, Parenthesis* paren)
    : m_chord(chord), m_parenInfo(parenInfo), m_paren(paren), m_direction(paren ? paren->direction() : DirectionH::LEFT)
{
}

void RemoveSingleChordParenthesis::redo()
{
    if (m_direction == DirectionH::LEFT) {
        m_parenInfo->setLeftParen(nullptr);
    } else {
        m_parenInfo->setRightParen(nullptr);
    }

    if (m_paren && m_paren->selected() && m_chord->score()) {
        m_chord->score()->deselect(m_paren);
    }

    m_chord->triggerLayout();
}

void RemoveSingleChordParenthesis::undo()
{
    if (m_direction == DirectionH::LEFT) {
        m_parenInfo->setLeftParen(m_paren);
    } else {
        m_parenInfo->setRightParen(m_paren);
    }

    m_chord->triggerLayout();
}

void RemoveSingleChordParenthesis::cleanup(bool wasDone)
{
    if (wasDone) {
        delete m_paren;
        m_paren = nullptr;
    }
}
