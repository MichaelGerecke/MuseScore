/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2026 MuseScore Limited and others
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

#include <gtest/gtest.h>

#include <cmath>

#include "global/io/file.h"

#include "engraving/dom/accidental.h"
#include "engraving/dom/arpeggio.h"
#include "engraving/dom/articulation.h"
#include "engraving/dom/chord.h"
#include "engraving/dom/clef.h"
#include "engraving/dom/dynamic.h"
#include "engraving/dom/factory.h"
#include "engraving/dom/harmony.h"
#include "engraving/dom/keysig.h"
#include "engraving/dom/masterscore.h"
#include "engraving/dom/measure.h"
#include "engraving/dom/note.h"
#include "engraving/dom/parenthesis.h"
#include "engraving/dom/segment.h"
#include "engraving/dom/sig.h"
#include "engraving/dom/staff.h"
#include "engraving/dom/stafftext.h"
#include "engraving/dom/tempotext.h"
#include "engraving/dom/timesig.h"

#include "engraving/editing/editparentheses.h"
#include "engraving/editing/editvoice.h"
#include "engraving/editing/paste.h"
#include "engraving/editing/transaction/transaction.h"

#include "utils/scorerw.h"

using namespace mu::engraving;

static const String PAREN_DATA(u"paren_data/");

class Engraving_ParenthesesTests : public ::testing::Test
{
protected:
    static void toggleSingleNoteParen(MasterScore* score, Note* note)
    {
        score->select(note);

        score->transactionManager()->transaction(TranslatableString::untranslatable("Parentheses tests"), [&](Transaction& tx) {
            EditParentheses::toggleParentheses(tx, score);
        });
    }

    static void toggleMultipleNoteParen(MasterScore* score, std::vector<Note*>& notes)
    {
        std::vector<EngravingItem*> items(notes.begin(), notes.end());
        score->select(items, SelectType::ADD);

        score->transactionManager()->transaction(TranslatableString::untranslatable("Parentheses tests"), [&](Transaction& tx) {
            EditParentheses::toggleParentheses(tx, score);
        });
    }

    static MasterScore* loadScore(const String& filename)
    {
        MasterScore* score = ScoreRW::readScore(PAREN_DATA + filename);
        return score;
    }

    static Chord* findChordInMeasure(Measure* m, Fraction time, staff_idx_t staff)
    {
        Chord* chord = m->findChord(time, staff);
        return chord;
    }

    static void checkChordHasNoParens(Chord* chord)
    {
        EXPECT_TRUE(chord->noteParentheses().empty());
    }

    static void checkChordHasParens(Chord* chord, size_t count)
    {
        EXPECT_EQ(chord->noteParentheses().size(), count);
    }

    static void checkAllNotesHaveParenInfo(const std::vector<Note*>& notes)
    {
        for (const Note* note : notes) {
            EXPECT_TRUE(note->parenthesisInfo());
        }
    }

    static void checkNoNotesHaveParenInfo(const std::vector<Note*>& notes)
    {
        for (const Note* note : notes) {
            EXPECT_FALSE(note->parenthesisInfo());
        }
    }

    static void undoAndCheckRemoved(MasterScore* score, Chord* chord)
    {
        score->undoRedo(true, 0);
        checkChordHasNoParens(chord);
    }

    static void undoAndCheckRemovedLinked(MasterScore* score, Chord* chordStd, Chord* chordTab)
    {
        score->undoRedo(true, 0);
        checkChordHasNoParens(chordStd);
        checkChordHasNoParens(chordTab);
    }

    static void checkParenGroupsSplit(Chord* chord)
    {
        Note* n0 = chord->notes().at(0);
        Note* n1 = chord->notes().at(1);
        Note* n3 = chord->notes().at(3);
        Note* n4 = chord->notes().at(4);

        EXPECT_TRUE(n0->parenthesisInfo() == n1->parenthesisInfo());
        EXPECT_TRUE(n3->parenthesisInfo() == n4->parenthesisInfo());
        EXPECT_FALSE(n0->parenthesisInfo() == n4->parenthesisInfo());
    }
};

TEST_F(Engraving_ParenthesesTests, addParen)
{
    MasterScore* score = loadScore(u"single_staff.mscx");
    ASSERT_TRUE(score);

    // Find note
    Measure* m1 = score->firstMeasure();
    Chord* singleNoteChord = findChordInMeasure(m1, Fraction(0, 1), 0);
    ASSERT_TRUE(singleNoteChord);
    ASSERT_FALSE(singleNoteChord->notes().empty());
    Note* note = singleNoteChord->notes().front();
    ASSERT_TRUE(note);

    checkChordHasNoParens(singleNoteChord);

    // Toggle parentheses
    toggleSingleNoteParen(score, note);

    checkChordHasParens(singleNoteChord, 1);

    // Check that paren info has been created
    ASSERT_TRUE(note->parenthesisInfo());

    undoAndCheckRemoved(score, singleNoteChord);

    // Check that paren info has been removed
    EXPECT_FALSE(note->parenthesisInfo());
}

TEST_F(Engraving_ParenthesesTests, addParenLinkedStaff)
{
    MasterScore* score = loadScore(u"linked_staff.mscx");
    ASSERT_TRUE(score);

    // Find notes
    Measure* m1 = score->firstMeasure();
    Chord* singleNoteChordStd = findChordInMeasure(m1, Fraction(0, 1), 0);
    ASSERT_TRUE(singleNoteChordStd);
    ASSERT_FALSE(singleNoteChordStd->notes().empty());
    Chord* singleNoteChordTab = findChordInMeasure(m1, Fraction(0, 1), 4);
    ASSERT_TRUE(singleNoteChordTab);
    Note* noteStd = singleNoteChordStd->notes().front();
    ASSERT_TRUE(noteStd);
    Note* noteTab = singleNoteChordTab->notes().front();
    ASSERT_TRUE(noteTab);

    checkChordHasNoParens(singleNoteChordStd);

    toggleSingleNoteParen(score, noteStd);

    checkChordHasParens(singleNoteChordStd, 1);
    checkChordHasParens(singleNoteChordTab, 1);

    ASSERT_TRUE(noteStd->parenthesisInfo());
    ASSERT_TRUE(noteTab->parenthesisInfo());

    EXPECT_TRUE(noteStd->parenthesisInfo()->leftParen()->isLinked(noteTab->parenthesisInfo()->leftParen()));
    EXPECT_TRUE(noteStd->parenthesisInfo()->rightParen()->isLinked(noteTab->parenthesisInfo()->rightParen()));

    undoAndCheckRemovedLinked(score, singleNoteChordStd, singleNoteChordTab);

    // Check that paren info has been removed
    EXPECT_FALSE(noteStd->parenthesisInfo());
    EXPECT_FALSE(noteTab->parenthesisInfo());
}

TEST_F(Engraving_ParenthesesTests, addParensManyNotes)
{
    MasterScore* score = loadScore(u"single_staff.mscx");
    ASSERT_TRUE(score);

    // Find note
    Measure* m2 = score->firstMeasure()->nextMeasure();
    Chord* chord = findChordInMeasure(m2, Fraction(1, 1), 0);
    ASSERT_TRUE(chord);
    checkChordHasNoParens(chord);

    // Toggle parentheses
    toggleMultipleNoteParen(score, chord->notes());

    checkChordHasParens(chord, 1);

    // Check that paren info has been created
    checkAllNotesHaveParenInfo(chord->notes());

    undoAndCheckRemoved(score, chord);

    // Check that paren info has been removed
    checkNoNotesHaveParenInfo(chord->notes());
}

TEST_F(Engraving_ParenthesesTests, removeParensBottomNotes)
{
    MasterScore* score = loadScore(u"single_staff.mscx");
    ASSERT_TRUE(score);

    // Find chord in second measure
    Measure* m2 = score->firstMeasure()->nextMeasure();
    Chord* chord = findChordInMeasure(m2, Fraction(1, 1), 0);
    ASSERT_TRUE(chord);
    checkChordHasNoParens(chord);

    // Toggle parentheses for all notes
    toggleMultipleNoteParen(score, chord->notes());
    checkChordHasParens(chord, 1);
    checkAllNotesHaveParenInfo(chord->notes());

    // Remove parentheses from bottom 2 notes
    std::vector<Note*> notes = chord->notes();
    std::vector<EngravingItem*> bottomNotes{ notes.at(notes.size() - 2), notes.at(notes.size() - 1) };
    score->select(bottomNotes, SelectType::ADD);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Parentheses tests remove bottom notes"),
                                             [&](Transaction& tx) {
        EditParentheses::removeParenthesesFromNotes(tx, score);
    });

    // Assert that these 2 notes have no paren info
    EXPECT_FALSE(notes.at(notes.size() - 2)->parenthesisInfo());
    EXPECT_FALSE(notes.at(notes.size() - 1)->parenthesisInfo());
}

TEST_F(Engraving_ParenthesesTests, addParensManyNotesLinkedStaff)
{
    MasterScore* score = loadScore(u"linked_staff.mscx");
    ASSERT_TRUE(score);

    // Find note
    Measure* m2 = score->firstMeasure()->nextMeasure();
    Chord* chordStd = findChordInMeasure(m2, Fraction(1, 1), 0);
    ASSERT_TRUE(chordStd);
    checkChordHasNoParens(chordStd);
    Chord* chordTab = findChordInMeasure(m2, Fraction(1, 1), 4);
    ASSERT_TRUE(chordTab);
    checkChordHasNoParens(chordTab);

    // Toggle parentheses
    toggleMultipleNoteParen(score, chordStd->notes());

    checkChordHasParens(chordStd, 1);
    checkChordHasParens(chordTab, 1);

    // Check that paren info has been created
    checkAllNotesHaveParenInfo(chordStd->notes());
    checkAllNotesHaveParenInfo(chordTab->notes());

    undoAndCheckRemovedLinked(score, chordStd, chordTab);

    // Check that paren info has been removed
    checkNoNotesHaveParenInfo(chordStd->notes());
    checkNoNotesHaveParenInfo(chordTab->notes());
}

TEST_F(Engraving_ParenthesesTests, breakParenGroup)
{
    MasterScore* score = loadScore(u"single_staff.mscx");
    ASSERT_TRUE(score);

    // Find note
    Measure* m2 = score->firstMeasure()->nextMeasure();
    Chord* chord = findChordInMeasure(m2, Fraction(1, 1), 0);
    ASSERT_TRUE(chord);
    checkChordHasNoParens(chord);

    // Toggle parentheses
    toggleMultipleNoteParen(score, chord->notes());

    checkChordHasParens(chord, 1);

    Note* middleNote = chord->notes().at(2);

    // Break parenthesis group in the middle
    toggleSingleNoteParen(score, middleNote);

    checkChordHasParens(chord, 2);
    EXPECT_FALSE(middleNote->parenthesisInfo());

    Note* n0 = chord->notes().at(0);
    Note* n1 = chord->notes().at(1);
    Note* n3 = chord->notes().at(3);
    Note* n4 = chord->notes().at(4);

    EXPECT_TRUE(n0->parenthesisInfo() == n1->parenthesisInfo());
    EXPECT_TRUE(n3->parenthesisInfo() == n4->parenthesisInfo());
    EXPECT_FALSE(n0->parenthesisInfo() == n4->parenthesisInfo());

    // Undo, should have 1 parenthesis group again
    score->undoRedo(true, 0);

    checkChordHasParens(chord, 1);
    checkAllNotesHaveParenInfo(chord->notes());
}

TEST_F(Engraving_ParenthesesTests, breakParenGroupLinkedStaff)
{
    MasterScore* score = loadScore(u"linked_staff.mscx");
    ASSERT_TRUE(score);

    // Find chords
    Measure* m2 = score->firstMeasure()->nextMeasure();
    Chord* chordStd = findChordInMeasure(m2, Fraction(1, 1), 0);
    ASSERT_TRUE(chordStd);
    checkChordHasNoParens(chordStd);
    Chord* chordTab = findChordInMeasure(m2, Fraction(1, 1), 4);
    ASSERT_TRUE(chordTab);
    checkChordHasNoParens(chordTab);

    // Toggle parentheses for standard staff
    toggleMultipleNoteParen(score, chordStd->notes());

    checkChordHasParens(chordStd, 1);
    checkChordHasParens(chordTab, 1);

    // Check that paren info has been created for both staves
    checkAllNotesHaveParenInfo(chordStd->notes());
    checkAllNotesHaveParenInfo(chordTab->notes());

    Note* middleNoteStd = chordStd->notes().at(2);

    // Break parenthesis group in the middle of standard staff
    toggleSingleNoteParen(score, middleNoteStd);

    checkChordHasParens(chordStd, 2);
    checkChordHasParens(chordTab, 2);
    EXPECT_FALSE(middleNoteStd->parenthesisInfo());

    Note* middleNoteTab = chordTab->notes().at(2);
    EXPECT_FALSE(middleNoteTab->parenthesisInfo());

    checkParenGroupsSplit(chordStd);
    checkParenGroupsSplit(chordTab);

    // Undo, should have 1 parenthesis group again in both staves
    score->undoRedo(true, 0);

    checkChordHasParens(chordStd, 1);
    checkChordHasParens(chordTab, 1);
    checkAllNotesHaveParenInfo(chordStd->notes());
    checkAllNotesHaveParenInfo(chordTab->notes());
}

TEST_F(Engraving_ParenthesesTests, chordParenthesisExtensionsStyleAndOverrides)
{
    MasterScore* score = loadScore(u"single_staff.mscx");
    ASSERT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    Chord* chord = findChordInMeasure(m1, Fraction(0, 1), 0);
    ASSERT_TRUE(chord && !chord->notes().empty());
    toggleSingleNoteParen(score, chord->notes().front());
    score->doLayout();

    const NoteParenthesisInfo* info = chord->notes().front()->parenthesisInfo();
    ASSERT_TRUE(info && info->leftParen() && info->rightParen());
    Parenthesis* left = info->leftParen();
    Parenthesis* right = info->rightParen();
    const double scale = left->spatium() * left->ldata()->intrinsicMag();
    const double baseStartY = left->ldata()->startY();
    const double baseHeight = left->ldata()->height();

    EXPECT_NEAR(left->ldata()->baseHeight(), baseHeight, 1e-6);
    EXPECT_NEAR(left->ldata()->endPointThickness(), 0.05, 1e-6);
    EXPECT_FALSE(left->ldata()->hasShoulderWidth);
    EXPECT_GT(left->minTopExtension().val(), -99.0);

    // Independent vertical extensions + symmetric clamping
    left->setTopExtension(0.5_sp);
    left->setBottomExtension(0.25_sp);
    score->doLayout();
    EXPECT_NEAR(left->ldata()->baseHeight(), baseHeight, 1e-6);
    EXPECT_NEAR(left->ldata()->startY(), baseStartY - 0.5 * scale, 1e-5);
    EXPECT_NEAR(left->ldata()->height(), baseHeight + 0.75 * scale, 1e-5);

    left->setTopExtension(-5.0_sp);
    left->setBottomExtension(-5.0_sp);
    score->doLayout();
    EXPECT_NEAR(left->ldata()->height(), Parenthesis::MIN_CLAMPED_HEIGHT.val() * scale, 1e-5);
    EXPECT_NEAR(left->ldata()->baseHeight(), baseHeight, 1e-6);

    // Local round geometry override activates populateStyleLayoutValues
    left->setTopExtension(0.0_sp);
    left->setBottomExtension(0.0_sp);
    left->setProperty(Pid::PARENTHESIS_END_WIDTH, 0.09_sp);
    left->setPropertyFlags(Pid::PARENTHESIS_END_WIDTH, PropertyFlags::UNSTYLED);
    score->doLayout();
    EXPECT_TRUE(left->ldata()->hasShoulderWidth);
    EXPECT_NEAR(left->ldata()->endPointThickness(), 0.09, 1e-6);

    // Score-level curvature override also activates populateStyleLayoutValues on styled partner
    score->style().set(Sid::parenthesisCurvature, 0.35);
    score->styleChanged();
    score->doLayout();
    EXPECT_TRUE(right->ldata()->hasShoulderWidth);

    // Bracket style: sharp 3-rect shape + compact hook pair separation (not 1sp)
    left->setParenthesisStyle(ParenthesisStyle::BRACKET);
    right->setParenthesisStyle(ParenthesisStyle::BRACKET);
    left->setBracketHookLen(1.2_sp);
    right->setBracketHookLen(1.2_sp);
    score->doLayout();
    EXPECT_NEAR(left->ldata()->endPointThickness(), 0.0, 1e-6);
    EXPECT_EQ(left->shape().elements().size(), 3u);
    const double expectedPairPad = std::max(0.2 * left->spatium(),
                                            score->style().styleS(Sid::parenthesisInternalPadding).val() * left->spatium())
                                   * ((left->mag() + right->mag()) * 0.5);
    EXPECT_NEAR(right->pos().x() - left->pos().x(), expectedPairPad, 1e-3);

    delete score;
}

TEST_F(Engraving_ParenthesesTests, harmonyParenthesisExtensionsSmuflFallbackAndBrackets)
{
    MasterScore* score = loadScore(u"single_staff.mscx");
    ASSERT_TRUE(score);

    Segment* seg = score->firstMeasure()->findSegment(SegmentType::ChordRest, Fraction(0, 1));
    ASSERT_TRUE(seg);
    Harmony* harmony = Factory::createHarmony(seg);
    harmony->setTrack(0);
    harmony->setHarmony(u"Cmaj7");
    seg->add(harmony);
    harmony->setParenthesesMode(ParenthesesMode::BOTH, false, false);
    score->doLayout();

    Parenthesis* left = harmony->leftParen();
    Parenthesis* right = harmony->rightParen();
    ASSERT_TRUE(left && right);

    const double sp = left->spatium();
    const double baseHeight = left->ldata()->height();
    EXPECT_GT(baseHeight, 0.0);
    EXPECT_NEAR(left->ldata()->baseHeight(), baseHeight, 1e-6);
    EXPECT_EQ(left->ldata()->symId(), SymId::noSym);
    EXPECT_NEAR(left->ldata()->endPointThickness(), 0.03, 1e-6);

    // Extreme negative extension clamps cleanly without NaN
    left->setTopExtension(-5.0_sp);
    left->setBottomExtension(-5.0_sp);
    score->doLayout();
    EXPECT_TRUE(std::isfinite(left->ldata()->midPointThickness()));
    EXPECT_NEAR(left->ldata()->height(), Parenthesis::MIN_CLAMPED_HEIGHT.val() * sp, 1e-5);

    // SMuFL mode: only active for default PARENTHESIS with zero extensions and no overrides
    left->setTopExtension(0.0_sp);
    left->setBottomExtension(0.0_sp);
    score->style().set(Sid::harmonyParenUseSmuflSym, true);
    score->doLayout();
    EXPECT_NE(left->ldata()->symId(), SymId::noSym);
    EXPECT_GT(left->ldata()->baseHeight(), 0.0);
    EXPECT_GT(left->minTopExtension().val(), -99.0);

    // Vertical extension bypasses SMuFL and falls back to vector layout
    left->setTopExtension(0.4_sp);
    score->doLayout();
    EXPECT_EQ(left->ldata()->symId(), SymId::noSym);
    EXPECT_TRUE(left->ldata()->hasShoulderWidth);

    // Local geometry override bypasses SMuFL even at zero extension
    left->setTopExtension(0.0_sp);
    left->setProperty(Pid::PARENTHESIS_END_WIDTH, 0.08_sp);
    left->setPropertyFlags(Pid::PARENTHESIS_END_WIDTH, PropertyFlags::UNSTYLED);
    score->doLayout();
    EXPECT_EQ(left->ldata()->symId(), SymId::noSym);
    EXPECT_NEAR(left->ldata()->endPointThickness(), 0.08, 1e-6);

    // Bracket style bypasses SMuFL and uses 3-rect bracket shape
    left->setParenthesisStyle(ParenthesisStyle::BRACKET);
    right->setParenthesisStyle(ParenthesisStyle::BRACKET);
    score->doLayout();
    EXPECT_EQ(left->ldata()->symId(), SymId::noSym);
    EXPECT_NEAR(left->ldata()->endPointThickness(), 0.0, 1e-6);
    EXPECT_EQ(left->shape().elements().size(), 3u);

    delete score;
}

TEST_F(Engraving_ParenthesesTests, courtesySignatureParenthesesExtensionsAndBrackets)
{
    MasterScore* score = loadScore(u"single_staff.mscx");
    ASSERT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    Measure* m2 = m1 ? m1->nextMeasure() : nullptr;
    ASSERT_TRUE(m1 && m2);

    m1->setRepeatStart(true);
    m2->setRepeatEnd(true);
    score->invalidateRepeatList();

    // Add KeySig change in m2 so repeat-end courtesy KeySig gets a paired left/right parenthesis
    Segment* ksSeg = m2->getSegment(SegmentType::KeySig, m2->tick());
    KeySig* ks = Factory::createKeySig(ksSeg);
    ks->setKey(Key::G);
    ks->setTrack(0);
    ksSeg->add(ks);
    score->staff(0)->setKey(m2->tick(), ks->keySigEvent());

    score->style().set(Sid::showCourtesiesRepeats, true);
    score->style().set(Sid::useParensRepeatCourtesies, true);
    score->doLayout();

    Segment* ksAnnounce = m2->findSegmentR(SegmentType::KeySigRepeatAnnounce, m2->ticks());
    ASSERT_TRUE(ksAnnounce && ksAnnounce->element(0));
    KeySig* courtesyKs = toKeySig(ksAnnounce->element(0));
    Parenthesis* left = courtesyKs->leftParen();
    Parenthesis* right = courtesyKs->rightParen();
    ASSERT_TRUE(left && right);

    const double sp = left->spatium();
    const double baseStartY = left->ldata()->startY();
    const double baseHeight = left->ldata()->height();
    EXPECT_GT(baseHeight, 0.0);
    EXPECT_NEAR(left->ldata()->baseHeight(), baseHeight, 1e-6);
    EXPECT_GT(left->minTopExtension().val(), -99.0);
    EXPECT_GT(left->minBottomExtension().val(), -99.0);

    // Vertical extensions + symmetric clamping across MeasureLayout -> ParenthesisLayout
    left->setTopExtension(0.5_sp);
    left->setBottomExtension(0.25_sp);
    score->doLayout();
    EXPECT_NEAR(left->ldata()->baseHeight(), baseHeight, 1e-6);
    EXPECT_NEAR(left->ldata()->startY(), baseStartY - 0.5 * sp, 1e-5);
    EXPECT_NEAR(left->ldata()->height(), baseHeight + 0.75 * sp, 1e-5);

    left->setTopExtension(-10.0_sp);
    left->setBottomExtension(-10.0_sp);
    score->doLayout();
    EXPECT_NEAR(left->ldata()->height(), Parenthesis::MIN_CLAMPED_HEIGHT.val() * sp, 1e-5);

    // Score-level BRACKET style for clefs/signatures
    left->setTopExtension(0.0_sp);
    left->setBottomExtension(0.0_sp);
    score->style().set(Sid::parenthesisStyleClefsSignaturesAndBarlines, ParenthesisStyle::BRACKET);
    score->styleChanged();
    score->doLayout();
    EXPECT_EQ(left->parenthesisStyle(), ParenthesisStyle::BRACKET);
    EXPECT_NEAR(left->ldata()->endPointThickness(), 0.0, 1e-6);
    EXPECT_EQ(left->shape().elements().size(), 3u);
    EXPECT_LT(left->pos().x(), right->pos().x());

    // Switching back to default PARENTHESIS cleanly restores PARENTHESIS_END_WIDTH
    score->style().set(Sid::parenthesisStyleClefsSignaturesAndBarlines, ParenthesisStyle::PARENTHESIS);
    score->styleChanged();
    score->doLayout();
    EXPECT_NEAR(left->ldata()->endPointThickness(), Parenthesis::PARENTHESIS_END_WIDTH, 1e-6);

    // Also verify split courtesy Clef (leftParen) + TimeSig (rightParen) with BRACKET + extensions
    Segment* clefSeg = m2->getSegment(SegmentType::Clef, m2->tick());
    Clef* clef = Factory::createClef(clefSeg);
    clef->setClefType(ClefType::F);
    clef->setTrack(0);
    clefSeg->add(clef);
    score->staff(0)->setClef(clef);

    Segment* tsSeg = m2->getSegment(SegmentType::TimeSig, m2->tick());
    TimeSig* ts = Factory::createTimeSig(tsSeg);
    ts->setSig(Fraction(3, 4));
    ts->setTrack(0);
    tsSeg->add(ts);
    score->sigmap()->add(m2->tick().ticks(), SigEvent(Fraction(3, 4)));

    score->style().set(Sid::parenthesisStyleClefsSignaturesAndBarlines, ParenthesisStyle::BRACKET);
    score->styleChanged();
    score->doLayout();

    Segment* clefAnnounce = m2->findSegmentR(SegmentType::ClefRepeatAnnounce, m2->ticks());
    Segment* tsAnnounce = m2->findSegmentR(SegmentType::TimeSigRepeatAnnounce, m2->ticks());
    ASSERT_TRUE(clefAnnounce && clefAnnounce->element(0));
    ASSERT_TRUE(tsAnnounce && tsAnnounce->element(0));
    Parenthesis* clefLeft = clefAnnounce->element(0)->leftParen();
    Parenthesis* tsRight = tsAnnounce->element(0)->rightParen();
    ASSERT_TRUE(clefLeft && !clefAnnounce->element(0)->rightParen());
    ASSERT_TRUE(tsRight && !tsAnnounce->element(0)->leftParen());
    EXPECT_EQ(clefLeft->shape().elements().size(), 3u);
    EXPECT_EQ(tsRight->shape().elements().size(), 3u);
    EXPECT_GT(clefLeft->ldata()->baseHeight(), 0.0);
    EXPECT_GT(tsRight->ldata()->baseHeight(), 0.0);

    delete score;
}

TEST_F(Engraving_ParenthesesTests, generatedParenthesesNotSerializedRoundtrip)
{
    MasterScore* score = loadScore(u"single_staff.mscx");
    ASSERT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    Measure* m2 = m1 ? m1->nextMeasure() : nullptr;
    ASSERT_TRUE(m1 && m2);

    Segment* seg1 = m1->findSegment(SegmentType::ChordRest, Fraction(0, 1));
    Segment* seg2 = m2->findSegment(SegmentType::ChordRest, m2->tick());
    ASSERT_TRUE(seg1 && seg2);

    // Harmony 1: single-sided layout-generated left parenthesis (must NOT serialize <parentheses>left</parentheses>)
    Harmony* harmonyGenOnly = Factory::createHarmony(seg1);
    harmonyGenOnly->setTrack(0);
    harmonyGenOnly->setHarmony(u"Cmaj7");
    seg1->add(harmonyGenOnly);
    harmonyGenOnly->setParenthesesMode(ParenthesesMode::LEFT, /*addToLinked*/ false, /*generated*/ true);
    ASSERT_TRUE(harmonyGenOnly->leftParen() && harmonyGenOnly->leftParen()->generated());
    ASSERT_FALSE(harmonyGenOnly->rightParen());

    // Harmony 2: mixed user left + layout-generated right (must persist only left)
    Harmony* harmonyMixed = Factory::createHarmony(seg2);
    harmonyMixed->setTrack(0);
    harmonyMixed->setHarmony(u"G7");
    seg2->add(harmonyMixed);
    harmonyMixed->setParenthesesMode(ParenthesesMode::BOTH, /*addToLinked*/ false, /*generated*/ false);
    ASSERT_TRUE(harmonyMixed->leftParen() && harmonyMixed->rightParen());
    harmonyMixed->rightParen()->setGenerated(true);
    ASSERT_TRUE(harmonyMixed->leftParen() && !harmonyMixed->leftParen()->generated());
    ASSERT_TRUE(harmonyMixed->rightParen() && harmonyMixed->rightParen()->generated());

    // Chord with one generated ParenGroup and one user ParenGroup (with BRACKET style + top extension)
    Chord* chord = findChordInMeasure(m1, Fraction(0, 1), 0);
    ASSERT_TRUE(chord);

    Articulation* articGen = Factory::createArticulation(chord);
    articGen->setSymId(SymId::articStaccatoAbove);
    articGen->setTrack(chord->track());
    chord->add(articGen);

    Articulation* articUser = Factory::createArticulation(chord);
    articUser->setSymId(SymId::articAccentAbove);
    articUser->setTrack(chord->track());
    chord->add(articUser);

    EditParentheses::addParenthesisGroup(chord, { articGen }, /*addToLinked*/ false, /*generated*/ true);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Add user articulation paren"), [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, { articUser }, ParenthesisStyle::BRACKET);
    });
    const ParenthesisGroup* userGroup = chord->findParenthesisGroupForItem(articUser);
    ASSERT_TRUE(userGroup && userGroup->leftParen() && userGroup->rightParen());
    userGroup->leftParen()->setTopExtension(0.4_sp);
    userGroup->rightParen()->setTopExtension(0.4_sp);

    ASSERT_EQ(chord->parenthesisGroups()->size(), 2u);
    score->doLayout();

    const String tmpFile = u"parentheses_generated_roundtrip-test.mscx";
    ASSERT_TRUE(ScoreRW::saveScore(score, tmpFile));
    delete score;

    MasterScore* reloaded = ScoreRW::readScore(tmpFile, /*isAbsolutePath*/ true);
    muse::io::File::remove(tmpFile);
    ASSERT_TRUE(reloaded);

    Measure* rm1 = reloaded->firstMeasure();
    Measure* rm2 = rm1 ? rm1->nextMeasure() : nullptr;
    ASSERT_TRUE(rm1 && rm2);

    Harmony* rHarmonyGenOnly = nullptr;
    for (EngravingItem* el : rm1->findSegment(SegmentType::ChordRest, Fraction(0, 1))->annotations()) {
        if (el->isHarmony()) {
            rHarmonyGenOnly = toHarmony(el);
            break;
        }
    }
    ASSERT_TRUE(rHarmonyGenOnly);
    EXPECT_FALSE(rHarmonyGenOnly->leftParen());
    EXPECT_FALSE(rHarmonyGenOnly->rightParen());
    EXPECT_EQ(rHarmonyGenOnly->parenthesesMode(), ParenthesesMode::NONE);

    Harmony* rHarmonyMixed = nullptr;
    for (EngravingItem* el : rm2->findSegment(SegmentType::ChordRest, rm2->tick())->annotations()) {
        if (el->isHarmony()) {
            rHarmonyMixed = toHarmony(el);
            break;
        }
    }
    ASSERT_TRUE(rHarmonyMixed);
    ASSERT_TRUE(rHarmonyMixed->leftParen());
    EXPECT_FALSE(rHarmonyMixed->leftParen()->generated());
    EXPECT_FALSE(rHarmonyMixed->rightParen());
    EXPECT_EQ(rHarmonyMixed->parenthesesMode(), ParenthesesMode::LEFT);

    Chord* rChord = findChordInMeasure(rm1, Fraction(0, 1), 0);
    ASSERT_TRUE(rChord && rChord->parenthesisGroups());
    ASSERT_EQ(rChord->parenthesisGroups()->size(), 1u);

    const ParenthesisGroup* rGroup = rChord->parenthesisGroups()->front();
    ASSERT_TRUE(rGroup && rGroup->leftParen() && rGroup->rightParen());
    EXPECT_FALSE(rGroup->leftParen()->generated());
    EXPECT_EQ(rGroup->leftParen()->parenthesisStyle(), ParenthesisStyle::BRACKET);
    EXPECT_EQ(rGroup->leftParen()->topExtension(), 0.4_sp);
    ASSERT_EQ(rGroup->size(), 1u);
    EXPECT_EQ(toArticulation(rGroup->elements().front())->symId(), SymId::articAccentAbove);

    delete reloaded;
}

TEST_F(Engraving_ParenthesesTests, undoRemoveElementManagedParenthesesSyncedAndIsolated)
{
    MasterScore* score = loadScore(u"single_staff.mscx");
    ASSERT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    Chord* chord = findChordInMeasure(m1, Fraction(0, 1), 0);
    ASSERT_TRUE(chord && !chord->notes().empty());
    Note* note = chord->notes().front();

    // 1) NoteParenthesisInfo: direct Score::undoRemoveElement (synced pair vs isolated single side)
    toggleSingleNoteParen(score, note);
    ASSERT_EQ(chord->noteParentheses().size(), 1u);
    const NoteParenthesisInfo* noteInfo = note->parenthesisInfo();
    ASSERT_TRUE(noteInfo && noteInfo->leftParen() && noteInfo->rightParen());
    EXPECT_EQ(noteInfo->leftParen()->targetItem(), note);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Remove synced note paren"), [&](Transaction&) {
        score->undoRemoveElement(noteInfo->leftParen());
    });
    EXPECT_TRUE(chord->noteParentheses().empty());
    EXPECT_FALSE(note->parenthesisInfo());

    // Undo restores full pair
    score->undoRedo(true, nullptr);
    ASSERT_EQ(chord->noteParentheses().size(), 1u);
    noteInfo = note->parenthesisInfo();
    ASSERT_TRUE(noteInfo && noteInfo->leftParen() && noteInfo->rightParen());
    EXPECT_TRUE(noteInfo->leftParen()->syncPair());

    // Isolate left parenthesis and remove only that side via undoRemoveElement
    Parenthesis* isolatedNoteLeft = noteInfo->leftParen();
    score->select(isolatedNoteLeft);
    score->selection().setParenthesisIsolated(isolatedNoteLeft, true);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Remove isolated note paren"), [&](Transaction&) {
        score->undoRemoveElement(isolatedNoteLeft);
    });
    ASSERT_EQ(chord->noteParentheses().size(), 1u);
    noteInfo = note->parenthesisInfo();
    ASSERT_TRUE(noteInfo);
    EXPECT_FALSE(noteInfo->leftParen());
    ASSERT_TRUE(noteInfo->rightParen());
    EXPECT_FALSE(noteInfo->rightParen()->syncPair());

    // Undo restores both sides and syncPair == true
    score->undoRedo(true, nullptr);
    noteInfo = note->parenthesisInfo();
    ASSERT_TRUE(noteInfo && noteInfo->leftParen() && noteInfo->rightParen());
    EXPECT_TRUE(noteInfo->leftParen()->syncPair());
    EXPECT_TRUE(noteInfo->rightParen()->syncPair());

    // 2) ParenthesisGroup on articulation: direct Score::undoRemoveElement (synced vs isolated)
    Articulation* artic = Factory::createArticulation(chord);
    artic->setSymId(SymId::articAccentAbove);
    artic->setTrack(chord->track());
    chord->add(artic);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Add articulation paren"), [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, { artic });
    });
    const ParenthesisGroup* group = chord->findParenthesisGroupForItem(artic);
    ASSERT_TRUE(group && group->leftParen() && group->rightParen());
    EXPECT_EQ(group->leftParen()->enclosingGroup(), group);
    EXPECT_EQ(group->leftParen()->targetItem(), artic);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Remove synced group paren"), [&](Transaction&) {
        score->undoRemoveElement(group->leftParen());
    });
    EXPECT_TRUE(chord->parenthesisGroups()->empty());

    score->undoRedo(true, nullptr);
    group = chord->findParenthesisGroupForItem(artic);
    ASSERT_TRUE(group && group->leftParen() && group->rightParen());

    Parenthesis* isolatedGroupLeft = group->leftParen();
    score->select(isolatedGroupLeft);
    score->selection().setParenthesisIsolated(isolatedGroupLeft, true);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Remove isolated group paren"), [&](Transaction&) {
        score->undoRemoveElement(isolatedGroupLeft);
    });
    group = chord->findParenthesisGroupForItem(artic);
    ASSERT_TRUE(group);
    EXPECT_FALSE(group->leftParen());
    ASSERT_TRUE(group->rightParen());
    EXPECT_FALSE(group->rightParen()->syncPair());

    score->undoRedo(true, nullptr);
    group = chord->findParenthesisGroupForItem(artic);
    ASSERT_TRUE(group && group->leftParen() && group->rightParen());
    EXPECT_TRUE(group->leftParen()->syncPair());
    EXPECT_TRUE(group->rightParen()->syncPair());

    delete score;
}

TEST_F(Engraving_ParenthesesTests, chordCloneSetsNoteParenthesisTrack)
{
    MasterScore* score = loadScore(u"linked_staff.mscx");
    ASSERT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    Chord* chordTab = findChordInMeasure(m1, Fraction(0, 1), 4);
    ASSERT_TRUE(chordTab && !chordTab->notes().empty());
    ASSERT_EQ(chordTab->track(), 4u);

    toggleSingleNoteParen(score, chordTab->notes().front());

    Articulation* artic = Factory::createArticulation(chordTab);
    artic->setSymId(SymId::articAccentAbove);
    artic->setTrack(chordTab->track());
    chordTab->add(artic);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Add tab articulation paren"), [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, { artic });
    });

    ASSERT_EQ(chordTab->noteParentheses().size(), 1u);
    ASSERT_EQ(chordTab->parenthesisGroups()->size(), 1u);

    Chord* cloned = toChord(chordTab->clone());
    ASSERT_TRUE(cloned);
    ASSERT_EQ(cloned->noteParentheses().size(), 1u);
    const NoteParenthesisInfo* clonedNoteInfo = cloned->noteParentheses().front();
    ASSERT_TRUE(clonedNoteInfo && clonedNoteInfo->leftParen() && clonedNoteInfo->rightParen());
    EXPECT_EQ(clonedNoteInfo->leftParen()->track(), chordTab->track());
    EXPECT_EQ(clonedNoteInfo->rightParen()->track(), chordTab->track());

    ASSERT_EQ(cloned->parenthesisGroups()->size(), 1u);
    const ParenthesisGroup* clonedGroup = cloned->parenthesisGroups()->front();
    ASSERT_TRUE(clonedGroup && clonedGroup->leftParen() && clonedGroup->rightParen());
    EXPECT_EQ(clonedGroup->leftParen()->track(), chordTab->track());
    EXPECT_EQ(clonedGroup->rightParen()->track(), chordTab->track());

    delete cloned;
    delete score;
}

TEST_F(Engraving_ParenthesesTests, bracketExtremeClampingAndDegenerateHookMetrics)
{
    MasterScore* score = loadScore(u"single_staff.mscx");
    ASSERT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    Chord* chord = findChordInMeasure(m1, Fraction(0, 1), 0);
    ASSERT_TRUE(chord);

    Articulation* artic = Factory::createArticulation(chord);
    artic->setSymId(SymId::articAccentAbove);
    artic->setTrack(chord->track());
    chord->add(artic);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Add bracket articulation paren"), [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, { artic }, ParenthesisStyle::BRACKET);
    });
    const ParenthesisGroup* group = chord->findParenthesisGroupForItem(artic);
    ASSERT_TRUE(group && group->leftParen() && group->rightParen());

    Parenthesis* left = group->leftParen();
    Parenthesis* right = group->rightParen();

    // Force clamped minimum height (0.25sp), lineWidth > 0.5 * height (0.50sp > 0.125sp), and hookLen = 0sp (< lineWidth)
    for (Parenthesis* paren : { left, right }) {
        paren->setTopExtension(-5.0_sp);
        paren->setBottomExtension(-5.0_sp);
        paren->setProperty(Pid::PARENTHESIS_BRACKET_LINE_WIDTH, 0.50_sp);
        paren->setPropertyFlags(Pid::PARENTHESIS_BRACKET_LINE_WIDTH, PropertyFlags::UNSTYLED);
        paren->setProperty(Pid::PARENTHESIS_BRACKET_HOOK_LEN, 0.0_sp);
        paren->setPropertyFlags(Pid::PARENTHESIS_BRACKET_HOOK_LEN, PropertyFlags::UNSTYLED);
    }

    score->doLayout();

    const double scale = left->spatium() * left->ldata()->intrinsicMag();
    const double expectedHeight = Parenthesis::MIN_CLAMPED_HEIGHT.val() * scale;
    const double expectedLineWidth = 0.5 * expectedHeight;

    for (const Parenthesis* paren : { left, right }) {
        const Parenthesis::LayoutData* ldata = paren->ldata();
        EXPECT_NEAR(ldata->height(), expectedHeight, 1e-5);
        EXPECT_NEAR(ldata->midPointThickness(), expectedLineWidth, 1e-5);
        EXPECT_NEAR(ldata->endPointThickness(), 0.0, 1e-6);

        ASSERT_TRUE(ldata->path.has_value());
        EXPECT_FALSE(ldata->path.value().isEmpty());
        const RectF pathBbox = ldata->path.value().boundingRect();
        EXPECT_TRUE(pathBbox.isValid());
        EXPECT_NEAR(pathBbox.width(), expectedLineWidth, 1e-5);
        EXPECT_NEAR(pathBbox.height(), expectedHeight, 1e-5);

        const Shape shape = paren->shape();
        ASSERT_EQ(shape.elements().size(), 3u);
        for (const ShapeElement& elem : shape.elements()) {
            EXPECT_TRUE(elem.isValid());
            EXPECT_TRUE(std::isfinite(elem.x()) && std::isfinite(elem.y()));
            EXPECT_GT(elem.width(), 0.0);
            EXPECT_GT(elem.height(), 0.0);
        }
        EXPECT_NEAR(shape.bbox().width(), expectedLineWidth, 1e-5);
        EXPECT_NEAR(shape.bbox().height(), expectedHeight, 1e-5);
    }

    EXPECT_LT(left->pos().x(), right->pos().x());

    delete score;
}

TEST_F(Engraving_ParenthesesTests, harmonyLayoutDataResetAcrossSmuflBracketAndRoundTransitions)
{
    MasterScore* score = loadScore(u"single_staff.mscx");
    ASSERT_TRUE(score);

    Segment* seg = score->firstMeasure()->findSegment(SegmentType::ChordRest, Fraction(0, 1));
    ASSERT_TRUE(seg);

    Harmony* harmony = Factory::createHarmony(seg);
    harmony->setTrack(0);
    harmony->setHarmony(u"Dm7");
    seg->add(harmony);
    harmony->setParenthesesMode(ParenthesesMode::BOTH, /*addToLinked*/ false, /*generated*/ false);

    Parenthesis* left = harmony->leftParen();
    Parenthesis* right = harmony->rightParen();
    ASSERT_TRUE(left && right);

    // 1) SMuFL glyph active for unmodified round parentheses
    score->style().set(Sid::harmonyParenUseSmuflSym, true);
    score->doLayout();
    EXPECT_NE(left->ldata()->symId(), SymId::noSym);
    EXPECT_GT(left->ldata()->symScale(), 0.0);
    EXPECT_FALSE(left->ldata()->path.has_value());
    EXPECT_FALSE(left->ldata()->hasShoulderWidth);

    // 2) Switch to BRACKET: symId/symScale/hasShoulderWidth must reset cleanly
    left->setParenthesisStyle(ParenthesisStyle::BRACKET);
    right->setParenthesisStyle(ParenthesisStyle::BRACKET);
    score->doLayout();
    EXPECT_EQ(left->ldata()->symId(), SymId::noSym);
    EXPECT_NEAR(left->ldata()->symScale(), 1.0, 1e-6);
    EXPECT_FALSE(left->ldata()->hasShoulderWidth);
    EXPECT_NEAR(left->ldata()->endPointThickness(), 0.0, 1e-6);
    ASSERT_TRUE(left->ldata()->path.has_value());
    EXPECT_FALSE(left->ldata()->path.value().isEmpty());
    EXPECT_EQ(left->shape().elements().size(), 3u);

    // 3) Switch to extended PARENTHESIS: vector fallback sets shoulderWidth & path, keeps symId cleared
    left->setParenthesisStyle(ParenthesisStyle::PARENTHESIS);
    right->setParenthesisStyle(ParenthesisStyle::PARENTHESIS);
    left->setTopExtension(0.3_sp);
    score->doLayout();
    EXPECT_EQ(left->ldata()->symId(), SymId::noSym);
    EXPECT_TRUE(left->ldata()->hasShoulderWidth);
    EXPECT_GT(left->ldata()->endPointThickness(), 0.0);
    ASSERT_TRUE(left->ldata()->path.has_value());
    EXPECT_FALSE(left->ldata()->path.value().isEmpty());

    // 4) Return to unmodified PARENTHESIS with SMuFL enabled: vector path & shoulderWidth must be cleared
    left->setTopExtension(0.0_sp);
    score->doLayout();
    EXPECT_NE(left->ldata()->symId(), SymId::noSym);
    EXPECT_FALSE(left->ldata()->path.has_value());
    EXPECT_FALSE(left->ldata()->hasShoulderWidth);
    EXPECT_NEAR(left->ldata()->endPointThickness(), Parenthesis::PARENTHESIS_END_WIDTH, 1e-6);

    // 5) Disable SMuFL style: returns cleanly to Harmony default vector formula without stale symId/symScale
    score->style().set(Sid::harmonyParenUseSmuflSym, false);
    score->doLayout();
    EXPECT_EQ(left->ldata()->symId(), SymId::noSym);
    EXPECT_NEAR(left->ldata()->symScale(), 1.0, 1e-6);
    EXPECT_TRUE(left->ldata()->hasShoulderWidth);
    EXPECT_NEAR(left->ldata()->endPointThickness(), 0.03, 1e-6);
    ASSERT_TRUE(left->ldata()->path.has_value());
    EXPECT_FALSE(left->ldata()->path.value().isEmpty());

    delete score;
}

TEST_F(Engraving_ParenthesesTests, parenthesisLifecycleDeletionAndDummySafety)
{
    MasterScore* score = loadScore(u"single_staff.mscx");
    ASSERT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    Segment* seg = m1 ? m1->findSegment(SegmentType::ChordRest, Fraction(0, 1)) : nullptr;
    Chord* chord = findChordInMeasure(m1, Fraction(0, 1), 0);
    ASSERT_TRUE(seg && chord && !chord->notes().empty());

    // A1 + A2: Direct host (Harmony) synced deleteItem vs unsynced single-side deleteItem + undo/redo
    Harmony* harmony = Factory::createHarmony(seg);
    harmony->setTrack(0);
    harmony->setHarmony(u"Cmaj7");
    seg->add(harmony);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Add harmony parens"), [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, { harmony });
    });
    ASSERT_TRUE(harmony->leftParen() && harmony->rightParen());

    score->transactionManager()->transaction(TranslatableString::untranslatable("Delete synced harmony paren"), [&](Transaction&) {
        score->deleteItem(harmony->leftParen());
    });
    EXPECT_FALSE(harmony->leftParen());
    EXPECT_FALSE(harmony->rightParen());

    score->undoRedo(true, nullptr);
    ASSERT_TRUE(harmony->leftParen() && harmony->rightParen());

    // Unsync and delete only left side
    score->transactionManager()->transaction(TranslatableString::untranslatable("Unsync and delete left harmony paren"), [&](Transaction&) {
        harmony->leftParen()->undoChangeProperty(Pid::PARENTHESIS_SYNC_PAIR, false);
        score->deleteItem(harmony->leftParen());
    });
    EXPECT_FALSE(harmony->leftParen());
    ASSERT_TRUE(harmony->rightParen());
    EXPECT_FALSE(harmony->rightParen()->syncPair());

    // A3: Deleting the last remaining single-sided parenthesis dissolves both NoteParenthesisInfo and ParenthesisGroup
    Note* note = chord->notes().front();
    toggleSingleNoteParen(score, note);
    ASSERT_EQ(chord->noteParentheses().size(), 1u);
    Parenthesis* noteLeft = note->parenthesisInfo()->leftParen();
    score->select(noteLeft);
    score->selection().setParenthesisIsolated(noteLeft, true);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Remove isolated note left"), [&](Transaction&) {
        score->deleteItem(noteLeft);
    });
    ASSERT_EQ(chord->noteParentheses().size(), 1u);
    ASSERT_FALSE(note->parenthesisInfo()->leftParen());
    ASSERT_TRUE(note->parenthesisInfo()->rightParen());

    score->transactionManager()->transaction(TranslatableString::untranslatable("Delete last note paren"), [&](Transaction&) {
        score->deleteItem(note->parenthesisInfo()->rightParen());
    });
    EXPECT_TRUE(chord->noteParentheses().empty());
    EXPECT_FALSE(note->parenthesisInfo());

    score->undoRedo(true, nullptr);
    ASSERT_EQ(chord->noteParentheses().size(), 1u);
    ASSERT_TRUE(note->parenthesisInfo() && note->parenthesisInfo()->rightParen());

    // A3 + A4: Multi-element ParenthesisGroup shrinks on element deletion and dissolves on last element or last paren
    Articulation* a0 = Factory::createArticulation(chord);
    a0->setSymId(SymId::articStaccatoAbove);
    a0->setAnchor(ArticulationAnchor::TOP);
    a0->setTrack(chord->track());
    chord->add(a0);

    Articulation* a1 = Factory::createArticulation(chord);
    a1->setSymId(SymId::articTenutoAbove);
    a1->setAnchor(ArticulationAnchor::TOP);
    a1->setTrack(chord->track());
    chord->add(a1);

    Articulation* a2 = Factory::createArticulation(chord);
    a2->setSymId(SymId::articAccentAbove);
    a2->setAnchor(ArticulationAnchor::TOP);
    a2->setTrack(chord->track());
    chord->add(a2);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Add group to 3 artics"), [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, { a0, a1, a2 });
    });
    ASSERT_EQ(chord->parenthesisGroups()->size(), 1u);
    EXPECT_EQ(chord->parenthesisGroups()->front()->size(), 3u);

    // Delete host elements one by one
    score->transactionManager()->transaction(TranslatableString::untranslatable("Remove a0"), [&](Transaction&) {
        score->undoRemoveElement(a0);
    });
    ASSERT_EQ(chord->parenthesisGroups()->size(), 1u);
    EXPECT_EQ(chord->parenthesisGroups()->front()->size(), 2u);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Remove a1"), [&](Transaction&) {
        score->undoRemoveElement(a1);
    });
    ASSERT_EQ(chord->parenthesisGroups()->size(), 1u);
    EXPECT_EQ(chord->parenthesisGroups()->front()->size(), 1u);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Remove a2"), [&](Transaction&) {
        score->undoRemoveElement(a2);
    });
    EXPECT_TRUE(chord->parenthesisGroups()->empty());

    // Undo all 3 removals -> group has all 3 elements again
    score->undoRedo(true, nullptr);
    score->undoRedo(true, nullptr);
    score->undoRedo(true, nullptr);
    ASSERT_EQ(chord->parenthesisGroups()->size(), 1u);
    EXPECT_EQ(chord->parenthesisGroups()->front()->size(), 3u);

    // Delete one side isolated, then delete last remaining side -> dissolves group
    Parenthesis* grpLeft = chord->parenthesisGroups()->front()->leftParen();
    score->select(grpLeft);
    score->selection().setParenthesisIsolated(grpLeft, true);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Delete isolated group left"), [&](Transaction&) {
        score->deleteItem(grpLeft);
    });
    ASSERT_EQ(chord->parenthesisGroups()->size(), 1u);
    ASSERT_FALSE(chord->parenthesisGroups()->front()->leftParen());
    ASSERT_TRUE(chord->parenthesisGroups()->front()->rightParen());

    score->transactionManager()->transaction(TranslatableString::untranslatable("Delete last group paren"), [&](Transaction&) {
        score->deleteItem(chord->parenthesisGroups()->front()->rightParen());
    });
    EXPECT_TRUE(chord->parenthesisGroups()->empty());

    // A5: Removing generated group parentheses parks them safely on score->dummy()
    EditParentheses::addParenthesisGroup(chord, { a0 }, /*addToLinked*/ false, /*generated*/ true);
    ASSERT_EQ(chord->parenthesisGroups()->size(), 1u);
    Parenthesis* genLeft = chord->parenthesisGroups()->front()->leftParen();
    Parenthesis* genRight = chord->parenthesisGroups()->front()->rightParen();
    ASSERT_TRUE(genLeft && genRight && genLeft->generated() && genRight->generated());

    EditParentheses::removeSingleGroupParenthesis(chord, genLeft, /*removeFromLinked*/ false);
    EXPECT_EQ(genLeft->ownershipParent(), nullptr);
    EXPECT_EQ(genLeft->parent(), score->dummy());
    ASSERT_EQ(chord->parenthesisGroups()->size(), 1u);
    EXPECT_EQ(chord->parenthesisGroups()->front()->rightParen(), genRight);

    EditParentheses::removeElementsFromParenthesisGroup(chord, { a0 }, /*removeFromLinked*/ false, /*generated*/ true);
    EXPECT_EQ(genRight->ownershipParent(), nullptr);
    EXPECT_EQ(genRight->parent(), score->dummy());
    EXPECT_TRUE(chord->parenthesisGroups()->empty());

    delete score;
}

TEST_F(Engraving_ParenthesesTests, pairSyncIsolationAndResync)
{
    MasterScore* score = loadScore(u"single_staff.mscx");
    ASSERT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    Chord* chord = findChordInMeasure(m1, Fraction(0, 1), 0);
    ASSERT_TRUE(chord);

    Articulation* artic = Factory::createArticulation(chord);
    artic->setSymId(SymId::articAccentAbove);
    artic->setTrack(chord->track());
    chord->add(artic);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Add artic parens"), [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, { artic });
    });
    const ParenthesisGroup* group = chord->findParenthesisGroupForItem(artic);
    ASSERT_TRUE(group && group->leftParen() && group->rightParen());
    Parenthesis* left = group->leftParen();
    Parenthesis* right = group->rightParen();
    ASSERT_TRUE(left->syncPair() && right->syncPair());

    // B1: Synchronized properties mirror to matching partner
    score->transactionManager()->transaction(TranslatableString::untranslatable("Mirror synced properties"), [&](Transaction&) {
        left->undoChangeProperty(Pid::PARENTHESIS_STYLE, ParenthesisStyle::BRACKET, PropertyFlags::UNSTYLED);
        left->undoChangeProperty(Pid::PARENTHESIS_BRACKET_LINE_WIDTH, 0.18_sp, PropertyFlags::UNSTYLED);
        left->undoChangeProperty(Pid::PARENTHESIS_BRACKET_HOOK_LEN, 0.45_sp, PropertyFlags::UNSTYLED);
        left->undoChangeProperty(Pid::PARENTHESIS_TOP_EXTENSION, 0.3_sp);
        left->undoChangeProperty(Pid::PARENTHESIS_BOTTOM_EXTENSION, 0.2_sp);
        left->undoChangeProperty(Pid::VISIBLE, false);
        left->undoChangeProperty(Pid::COLOR, Color::RED);
        left->undoChangeProperty(Pid::AUTOPLACE, false);
        left->undoChangeProperty(Pid::OFFSET, PointF(2.0, -1.0));
    });
    EXPECT_EQ(right->parenthesisStyle(), ParenthesisStyle::BRACKET);
    EXPECT_EQ(right->bracketLineWidth(), 0.18_sp);
    EXPECT_EQ(right->bracketHookLen(), 0.45_sp);
    EXPECT_EQ(right->topExtension(), 0.3_sp);
    EXPECT_EQ(right->bottomExtension(), 0.2_sp);
    EXPECT_FALSE(right->visible());
    EXPECT_EQ(right->color(), Color::RED);
    EXPECT_FALSE(right->autoplace());
    EXPECT_EQ(right->offset(), PointF(2.0, -1.0));

    score->transactionManager()->transaction(TranslatableString::untranslatable("Mirror round properties"), [&](Transaction&) {
        left->undoChangeProperty(Pid::PARENTHESIS_STYLE, ParenthesisStyle::PARENTHESIS, PropertyFlags::UNSTYLED);
        left->undoChangeProperty(Pid::PARENTHESIS_MID_WIDTH, 0.19_sp, PropertyFlags::UNSTYLED);
        left->undoChangeProperty(Pid::PARENTHESIS_END_WIDTH, 0.08_sp, PropertyFlags::UNSTYLED);
        left->undoChangeProperty(Pid::PARENTHESIS_CURVATURE, 0.32, PropertyFlags::UNSTYLED);
    });
    EXPECT_EQ(right->parenthesisStyle(), ParenthesisStyle::PARENTHESIS);
    EXPECT_EQ(right->midWidth(), 0.19_sp);
    EXPECT_EQ(right->endWidth(), 0.08_sp);
    EXPECT_NEAR(right->curvature(), 0.32, 1e-6);

    // B2: Excluded properties must never overwrite partner
    score->transactionManager()->transaction(TranslatableString::untranslatable("Edit excluded properties"), [&](Transaction&) {
        left->undoChangeProperty(Pid::EXCLUDE_FROM_OTHER_PARTS, true);
        left->undoChangeProperty(Pid::HORIZONTAL_DIRECTION, DirectionH::LEFT);
    });
    EXPECT_TRUE(left->excludeFromOtherParts());
    EXPECT_FALSE(right->excludeFromOtherParts());
    EXPECT_EQ(left->direction(), DirectionH::LEFT);
    EXPECT_EQ(right->direction(), DirectionH::RIGHT);

    // B3: Temporary isolation preserves syncPair until an actual edit occurs
    score->select(left);
    score->selection().setParenthesisIsolated(left, true);
    EXPECT_TRUE(left->isIsolatedInSelection());
    score->selection().clearParenthesisIsolation();
    EXPECT_FALSE(left->isIsolatedInSelection());
    EXPECT_TRUE(left->syncPair());
    EXPECT_TRUE(right->syncPair());

    score->select(left);
    score->selection().setParenthesisIsolated(left, true);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Edit isolated left extension"), [&](Transaction&) {
        left->undoChangeProperty(Pid::PARENTHESIS_TOP_EXTENSION, 0.8_sp);
    });
    EXPECT_EQ(left->topExtension(), 0.8_sp);
    EXPECT_EQ(right->topExtension(), 0.3_sp);
    EXPECT_FALSE(left->syncPair());
    EXPECT_FALSE(right->syncPair());

    score->undoRedo(true, nullptr);
    EXPECT_EQ(left->topExtension(), 0.3_sp);
    EXPECT_EQ(right->topExtension(), 0.3_sp);
    EXPECT_TRUE(left->syncPair());
    EXPECT_TRUE(right->syncPair());

    // B4: Re-synchronization (single side adopts partner; both selected uses left as reference) + undo
    score->transactionManager()->transaction(TranslatableString::untranslatable("Diverge unsynced pair"), [&](Transaction&) {
        EditParentheses::setParenthesisSyncPair({ left }, false);
        left->undoChangeProperty(Pid::PARENTHESIS_STYLE, ParenthesisStyle::BRACKET, PropertyFlags::UNSTYLED);
        left->undoChangeProperty(Pid::PARENTHESIS_TOP_EXTENSION, 0.6_sp);
        right->undoChangeProperty(Pid::PARENTHESIS_STYLE, ParenthesisStyle::PARENTHESIS, PropertyFlags::UNSTYLED);
        right->undoChangeProperty(Pid::PARENTHESIS_TOP_EXTENSION, 0.1_sp);
    });
    ASSERT_FALSE(left->syncPair());
    ASSERT_FALSE(right->syncPair());

    // Single side selected (right): adopts matching partner (left)
    score->transactionManager()->transaction(TranslatableString::untranslatable("Resync single selected side"), [&](Transaction&) {
        EditParentheses::setParenthesisSyncPair({ right }, true);
    });
    EXPECT_TRUE(left->syncPair() && right->syncPair());
    EXPECT_EQ(right->parenthesisStyle(), ParenthesisStyle::BRACKET);
    EXPECT_EQ(right->topExtension(), 0.6_sp);

    score->undoRedo(true, nullptr);
    EXPECT_FALSE(left->syncPair() || right->syncPair());
    EXPECT_EQ(right->parenthesisStyle(), ParenthesisStyle::PARENTHESIS);
    EXPECT_EQ(right->topExtension(), 0.1_sp);

    // Both sides selected (even if right comes first in vector): deterministically uses left as reference
    score->transactionManager()->transaction(TranslatableString::untranslatable("Resync both selected sides"), [&](Transaction&) {
        EditParentheses::setParenthesisSyncPair({ right, left }, true);
    });
    EXPECT_TRUE(left->syncPair() && right->syncPair());
    EXPECT_EQ(right->parenthesisStyle(), ParenthesisStyle::BRACKET);
    EXPECT_EQ(right->topExtension(), 0.6_sp);

    score->undoRedo(true, nullptr);
    EXPECT_FALSE(left->syncPair() || right->syncPair());
    EXPECT_EQ(right->parenthesisStyle(), ParenthesisStyle::PARENTHESIS);
    EXPECT_EQ(right->topExtension(), 0.1_sp);

    delete score;
}

TEST_F(Engraving_ParenthesesTests, articulationGroupSplitAndRepeatedUndoRedo)
{
    MasterScore* score = loadScore(u"single_staff.mscx");
    ASSERT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    Chord* chord = findChordInMeasure(m1, Fraction(0, 1), 0);
    ASSERT_TRUE(chord);

    Articulation* a0 = Factory::createArticulation(chord);
    a0->setSymId(SymId::articStaccatoAbove);
    a0->setAnchor(ArticulationAnchor::TOP);
    a0->setTrack(chord->track());
    chord->add(a0);

    Articulation* a1 = Factory::createArticulation(chord);
    a1->setSymId(SymId::articTenutoAbove);
    a1->setAnchor(ArticulationAnchor::TOP);
    a1->setTrack(chord->track());
    chord->add(a1);

    Articulation* a2 = Factory::createArticulation(chord);
    a2->setSymId(SymId::articAccentAbove);
    a2->setAnchor(ArticulationAnchor::TOP);
    a2->setTrack(chord->track());
    chord->add(a2);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Add bracket group"), [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, { a0, a1, a2 }, ParenthesisStyle::BRACKET);
    });
    const ParenthesisGroup* initialGroup = chord->findParenthesisGroupForItem(a0);
    ASSERT_TRUE(initialGroup && initialGroup->leftParen() && initialGroup->rightParen());
    ASSERT_EQ(initialGroup->size(), 3u);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Set extension on group"), [&](Transaction&) {
        initialGroup->leftParen()->undoChangeProperty(Pid::PARENTHESIS_TOP_EXTENSION, 0.35_sp);
    });

    // Split in the middle by removing a1
    score->transactionManager()->transaction(TranslatableString::untranslatable("Split articulation group"), [&](Transaction& tx) {
        EditParentheses::removeParenthesesFromItems(tx, { a1 });
    });

    auto verifySplit = [&]() {
        ASSERT_EQ(chord->parenthesisGroups()->size(), 2u);
        const ParenthesisGroup* g0 = chord->findParenthesisGroupForItem(a0);
        const ParenthesisGroup* g2 = chord->findParenthesisGroupForItem(a2);
        EXPECT_FALSE(chord->findParenthesisGroupForItem(a1));
        ASSERT_TRUE(g0 && g2 && g0 != g2);
        EXPECT_EQ(g0->size(), 1u);
        EXPECT_EQ(g2->size(), 1u);
        ASSERT_TRUE(g0->leftParen() && g0->rightParen() && g2->leftParen() && g2->rightParen());
        EXPECT_EQ(g0->leftParen()->parenthesisStyle(), ParenthesisStyle::BRACKET);
        EXPECT_EQ(g2->leftParen()->parenthesisStyle(), ParenthesisStyle::BRACKET);
        EXPECT_EQ(g0->leftParen()->topExtension(), 0.35_sp);
        EXPECT_EQ(g2->leftParen()->topExtension(), 0.35_sp);
    };

    auto verifyMerged = [&]() {
        ASSERT_EQ(chord->parenthesisGroups()->size(), 1u);
        const ParenthesisGroup* g = chord->parenthesisGroups()->front();
        EXPECT_EQ(g->size(), 3u);
        EXPECT_EQ(chord->findParenthesisGroupForItem(a0), g);
        EXPECT_EQ(chord->findParenthesisGroupForItem(a1), g);
        EXPECT_EQ(chord->findParenthesisGroupForItem(a2), g);
        EXPECT_EQ(g->leftParen()->parenthesisStyle(), ParenthesisStyle::BRACKET);
        EXPECT_EQ(g->leftParen()->topExtension(), 0.35_sp);
    };

    verifySplit();

    // Repeated Undo -> Redo -> Undo cycles must stay leak- and duplicate-free
    for (int cycle = 0; cycle < 2; ++cycle) {
        score->undoRedo(true, nullptr);
        verifyMerged();
        score->undoRedo(false, nullptr);
        verifySplit();
    }

    score->undoRedo(true, nullptr);
    verifyMerged();

    delete score;
}

TEST_F(Engraving_ParenthesesTests, linkedStaffParenthesisGroupAndExcerptIndependence)
{
    MasterScore* score = loadScore(u"linked_staff.mscx");
    ASSERT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    Chord* chordStd = findChordInMeasure(m1, Fraction(0, 1), 0);
    Chord* chordTab = findChordInMeasure(m1, Fraction(0, 1), 4);
    ASSERT_TRUE(chordStd && chordTab);

    // Add linked articulation to standard staff (automatically links to tab staff)
    Articulation* articStd = Factory::createArticulation(chordStd);
    articStd->setSymId(SymId::articAccentAbove);
    articStd->setTrack(chordStd->track());
    score->transactionManager()->transaction(TranslatableString::untranslatable("Add linked articulation"), [&](Transaction&) {
        score->undoAddElement(articStd, /*addToLinkedStaves*/ true);
    });

    Articulation* articTab = toArticulation(articStd->findLinkedInStaff(chordTab->staff()));
    ASSERT_TRUE(articTab);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Add linked artic paren group"), [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, { articStd }, ParenthesisStyle::BRACKET);
    });

    const ParenthesisGroup* groupStd = chordStd->findParenthesisGroupForItem(articStd);
    const ParenthesisGroup* groupTab = chordTab->findParenthesisGroupForItem(articTab);
    ASSERT_TRUE(groupStd && groupStd->leftParen() && groupStd->rightParen());
    ASSERT_TRUE(groupTab && groupTab->leftParen() && groupTab->rightParen());
    EXPECT_TRUE(groupStd->leftParen()->isLinked(groupTab->leftParen()));
    EXPECT_TRUE(groupStd->rightParen()->isLinked(groupTab->rightParen()));
    EXPECT_EQ(groupStd->leftParen()->track(), chordStd->track());
    EXPECT_EQ(groupTab->leftParen()->track(), chordTab->track());
    EXPECT_EQ(groupTab->leftParen()->parenthesisStyle(), ParenthesisStyle::BRACKET);

    // Isolated single-side removal propagates to linked staff and is undoable
    Parenthesis* stdLeft = groupStd->leftParen();
    score->select(stdLeft);
    score->selection().setParenthesisIsolated(stdLeft, true);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Remove linked single paren"), [&](Transaction&) {
        score->deleteItem(stdLeft);
    });
    EXPECT_FALSE(groupStd->leftParen());
    EXPECT_TRUE(groupStd->rightParen());
    EXPECT_FALSE(groupTab->leftParen());
    EXPECT_TRUE(groupTab->rightParen());

    score->undoRedo(true, nullptr);
    ASSERT_TRUE(groupStd->leftParen() && groupTab->leftParen());

    // Unlinking tab chord detaches parenthesis links so later edits on std staff leave tab intact
    score->transactionManager()->transaction(TranslatableString::untranslatable("Unlink tab chord"), [&](Transaction&) {
        chordTab->undoUnlink();
    });
    EXPECT_FALSE(groupStd->leftParen()->isLinked(groupTab->leftParen()));

    score->transactionManager()->transaction(TranslatableString::untranslatable("Remove std paren group"), [&](Transaction& tx) {
        EditParentheses::removeParenthesesFromItems(tx, { articStd });
    });
    EXPECT_TRUE(chordStd->parenthesisGroups()->empty());
    ASSERT_EQ(chordTab->parenthesisGroups()->size(), 1u);

    delete score;
}

TEST_F(Engraving_ParenthesesTests, userParenthesesFullXmlRoundtripAndClipboardPaste)
{
    MasterScore* score = loadScore(u"single_staff.mscx");
    ASSERT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    Segment* seg = m1 ? m1->findSegment(SegmentType::ChordRest, Fraction(0, 1)) : nullptr;
    Chord* chord = findChordInMeasure(m1, Fraction(0, 1), 0);
    ASSERT_TRUE(seg && chord && !chord->notes().empty());

    // E2: Direct host (Harmony) with unsynced heterogeneous pair & full UNSTYLED geometry/appearance overrides
    Harmony* harmony = Factory::createHarmony(seg);
    harmony->setTrack(0);
    harmony->setHarmony(u"Fmaj7");
    seg->add(harmony);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Configure harmony parens"), [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, { harmony });
        Parenthesis* left = harmony->leftParen();
        Parenthesis* right = harmony->rightParen();
        EditParentheses::setParenthesisSyncPair({ left }, false);

        left->undoChangeProperty(Pid::PARENTHESIS_STYLE, ParenthesisStyle::PARENTHESIS, PropertyFlags::UNSTYLED);
        left->undoChangeProperty(Pid::PARENTHESIS_MID_WIDTH, 0.19_sp, PropertyFlags::UNSTYLED);
        left->undoChangeProperty(Pid::PARENTHESIS_END_WIDTH, 0.08_sp, PropertyFlags::UNSTYLED);
        left->undoChangeProperty(Pid::PARENTHESIS_CURVATURE, 0.33, PropertyFlags::UNSTYLED);
        left->undoChangeProperty(Pid::PARENTHESIS_TOP_EXTENSION, 0.4_sp);
        left->undoChangeProperty(Pid::PARENTHESIS_BOTTOM_EXTENSION, -0.1_sp);
        left->undoChangeProperty(Pid::OFFSET, PointF(1.5, -2.5));
        left->undoChangeProperty(Pid::COLOR, Color::BLUE);

        right->undoChangeProperty(Pid::PARENTHESIS_STYLE, ParenthesisStyle::BRACKET, PropertyFlags::UNSTYLED);
        right->undoChangeProperty(Pid::PARENTHESIS_BRACKET_LINE_WIDTH, 0.16_sp, PropertyFlags::UNSTYLED);
        right->undoChangeProperty(Pid::PARENTHESIS_BRACKET_HOOK_LEN, 0.55_sp, PropertyFlags::UNSTYLED);
    });

    // Single-sided user ParenthesisGroup (right side only)
    Articulation* artic = Factory::createArticulation(chord);
    artic->setSymId(SymId::articAccentAbove);
    artic->setTrack(chord->track());
    chord->add(artic);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Add single-sided user group"), [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, { artic }, ParenthesisStyle::BRACKET);
        const ParenthesisGroup* grp = chord->findParenthesisGroupForItem(artic);
        EditParentheses::removeSingleGroupParenthesis(chord, grp->leftParen());
        grp->rightParen()->undoChangeProperty(Pid::PARENTHESIS_BRACKET_HOOK_LEN, 0.48_sp, PropertyFlags::UNSTYLED);
    });

    const String tmpFile = u"parentheses_full_roundtrip-test.mscx";
    ASSERT_TRUE(ScoreRW::saveScore(score, tmpFile));
    MasterScore* reloaded = ScoreRW::readScore(tmpFile, /*isAbsolutePath*/ true);
    muse::io::File::remove(tmpFile);
    ASSERT_TRUE(reloaded);

    Measure* rm1 = reloaded->firstMeasure();
    Harmony* rHarmony = nullptr;
    for (EngravingItem* el : rm1->findSegment(SegmentType::ChordRest, Fraction(0, 1))->annotations()) {
        if (el->isHarmony()) {
            rHarmony = toHarmony(el);
            break;
        }
    }
    ASSERT_TRUE(rHarmony && rHarmony->leftParen() && rHarmony->rightParen());
    const Parenthesis* rLeft = rHarmony->leftParen();
    const Parenthesis* rRight = rHarmony->rightParen();
    EXPECT_FALSE(rLeft->syncPair());
    EXPECT_FALSE(rRight->syncPair());
    EXPECT_EQ(rLeft->parenthesisStyle(), ParenthesisStyle::PARENTHESIS);
    EXPECT_EQ(rLeft->propertyFlags(Pid::PARENTHESIS_MID_WIDTH), PropertyFlags::UNSTYLED);
    EXPECT_EQ(rLeft->midWidth(), 0.19_sp);
    EXPECT_EQ(rLeft->endWidth(), 0.08_sp);
    EXPECT_NEAR(rLeft->curvature(), 0.33, 1e-6);
    EXPECT_EQ(rLeft->topExtension(), 0.4_sp);
    EXPECT_EQ(rLeft->bottomExtension(), -0.1_sp);
    EXPECT_NEAR(rLeft->offset().x(), 1.5, 1e-4);
    EXPECT_NEAR(rLeft->offset().y(), -2.5, 1e-4);
    EXPECT_EQ(rLeft->color(), Color::BLUE);

    EXPECT_EQ(rRight->parenthesisStyle(), ParenthesisStyle::BRACKET);
    EXPECT_EQ(rRight->propertyFlags(Pid::PARENTHESIS_BRACKET_LINE_WIDTH), PropertyFlags::UNSTYLED);
    EXPECT_EQ(rRight->bracketLineWidth(), 0.16_sp);
    EXPECT_EQ(rRight->bracketHookLen(), 0.55_sp);

    Chord* rChord = findChordInMeasure(rm1, Fraction(0, 1), 0);
    ASSERT_TRUE(rChord && rChord->parenthesisGroups() && rChord->parenthesisGroups()->size() == 1u);
    const ParenthesisGroup* rGroup = rChord->parenthesisGroups()->front();
    EXPECT_FALSE(rGroup->leftParen());
    ASSERT_TRUE(rGroup->rightParen());
    EXPECT_EQ(rGroup->rightParen()->parenthesisStyle(), ParenthesisStyle::BRACKET);
    EXPECT_EQ(rGroup->rightParen()->bracketHookLen(), 0.48_sp);

    delete reloaded;

    // E3a: Clipboard paste of a STYLED BRACKET parenthesis into another score whose default is PARENTHESIS
    MasterScore* srcScore = loadScore(u"single_staff.mscx");
    MasterScore* dstScore = loadScore(u"single_staff.mscx");
    ASSERT_TRUE(srcScore && dstScore);

    srcScore->style().set(Sid::parenthesisStyleArticulations, ParenthesisStyle::BRACKET);
    srcScore->styleChanged();
    Chord* srcChord = findChordInMeasure(srcScore->firstMeasure(), Fraction(0, 1), 0);
    Articulation* srcArtic = Factory::createArticulation(srcChord);
    srcArtic->setSymId(SymId::articAccentAbove);
    srcArtic->setTrack(0);
    srcChord->add(srcArtic);
    srcScore->transactionManager()->transaction(TranslatableString::untranslatable("Add styled bracket"), [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, { srcArtic });
    });
    Parenthesis* srcParen = srcChord->findParenthesisGroupForItem(srcArtic)->leftParen();
    ASSERT_EQ(srcParen->parenthesisStyle(), ParenthesisStyle::BRACKET);
    ASSERT_EQ(srcParen->propertyFlags(Pid::PARENTHESIS_STYLE), PropertyFlags::STYLED);

    muse::ByteArray clipData = srcParen->mimeData(PointF());

    Chord* dstChord = findChordInMeasure(dstScore->firstMeasure(), Fraction(0, 1), 0);
    Articulation* dstArtic = Factory::createArticulation(dstChord);
    dstArtic->setSymId(SymId::articAccentAbove);
    dstArtic->setTrack(0);
    dstChord->add(dstArtic);
    dstScore->select(dstArtic);

    bool pasted = false;
    dstScore->transactionManager()->transaction(TranslatableString::untranslatable("Paste parenthesis across scores"),
                                                [&](Transaction& tx) {
        pasted = Paste::pasteSymbol(tx, dstScore, clipData, /*view*/ nullptr);
    });
    EXPECT_TRUE(pasted);
    const ParenthesisGroup* dstGroup = dstChord->findParenthesisGroupForItem(dstArtic);
    ASSERT_TRUE(dstGroup && dstGroup->leftParen() && dstGroup->rightParen());
    EXPECT_EQ(dstGroup->leftParen()->parenthesisStyle(), ParenthesisStyle::BRACKET);
    EXPECT_EQ(dstGroup->rightParen()->parenthesisStyle(), ParenthesisStyle::BRACKET);

    // E3b: Voice move preserves ParenthesisGroup and its properties
    dstScore->transactionManager()->transaction(TranslatableString::untranslatable("Set extension before voice move"), [&](Transaction&) {
        dstGroup->leftParen()->undoChangeProperty(Pid::PARENTHESIS_TOP_EXTENSION, 0.25_sp);
    });
    dstScore->select(dstChord->notes().front());
    dstScore->transactionManager()->transaction(TranslatableString::untranslatable("Move chord to voice 2"), [&](Transaction& tx) {
        EditVoice::changeSelectedElementsVoice(tx, dstScore, /*voice*/ 1);
    });
    Chord* movedChord = findChordInMeasure(dstScore->firstMeasure(), Fraction(0, 1), 1);
    ASSERT_TRUE(movedChord && movedChord->parenthesisGroups() && movedChord->parenthesisGroups()->size() == 1u);
    const ParenthesisGroup* movedGroup = movedChord->parenthesisGroups()->front();
    ASSERT_TRUE(movedGroup && movedGroup->leftParen() && movedGroup->rightParen());
    EXPECT_EQ(movedGroup->leftParen()->parenthesisStyle(), ParenthesisStyle::BRACKET);
    EXPECT_EQ(movedGroup->leftParen()->topExtension(), 0.25_sp);

    delete srcScore;
    delete dstScore;
    delete score;
}

TEST_F(Engraving_ParenthesesTests, prototypeApplyModesTargetFilteringAndMixedToggle)
{
    std::unique_ptr<MasterScore> scoreGuard(loadScore(u"single_staff.mscx"));
    MasterScore* score = scoreGuard.get();
    ASSERT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    Measure* m2 = m1 ? m1->nextMeasure() : nullptr;
    Segment* seg1 = m1 ? m1->findSegment(SegmentType::ChordRest, Fraction(0, 1)) : nullptr;
    Segment* seg2 = m2 ? m2->findSegment(SegmentType::ChordRest, m2->tick()) : nullptr;
    Chord* chord1 = findChordInMeasure(m1, Fraction(0, 1), 0);
    ASSERT_TRUE(seg1 && seg2 && chord1 && !chord1->notes().empty());

    Harmony* h1 = Factory::createHarmony(seg1);
    h1->setTrack(0);
    h1->setHarmony(u"C");
    seg1->add(h1);

    Harmony* h2 = Factory::createHarmony(seg2);
    h2->setTrack(0);
    h2->setHarmony(u"G");
    seg2->add(h2);

    Articulation* artic = Factory::createArticulation(chord1);
    artic->setSymId(SymId::articAccentAbove);
    artic->setTrack(0);
    chord1->add(artic);

    // F1: Single-sided LEFT then RIGHT completion (matching style -> synced; differing style -> unsynced)
    std::unique_ptr<Parenthesis> leftBracket(Factory::createParenthesis(score->dummy()));
    leftBracket->setDirection(DirectionH::LEFT);
    leftBracket->setPaletteMode(ParenthesesMode::LEFT);
    leftBracket->setParenthesisStyle(ParenthesisStyle::BRACKET);
    leftBracket->setTopExtension(0.3_sp);
    leftBracket->setColor(Color::RED);
    EXPECT_EQ(leftBracket->effectiveApplyMode(), ParenthesesMode::LEFT);
    EXPECT_EQ(leftBracket->effectiveApplyMode(ParenthesesMode::BOTH), ParenthesesMode::BOTH);

    std::unique_ptr<Parenthesis> rightBracket(Factory::createParenthesis(score->dummy()));
    rightBracket->setDirection(DirectionH::RIGHT);
    rightBracket->setPaletteMode(ParenthesesMode::RIGHT);
    rightBracket->setParenthesisStyle(ParenthesisStyle::BRACKET);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Apply single-sided matching"), [&](Transaction& tx) {
        EditParentheses::applyParenthesisToItems(tx, { h1 }, leftBracket.get());
    });
    ASSERT_TRUE(h1->leftParen() && !h1->rightParen());
    EXPECT_EQ(h1->leftParen()->parenthesisStyle(), ParenthesisStyle::BRACKET);
    EXPECT_EQ(h1->leftParen()->topExtension(), 0.3_sp);
    EXPECT_EQ(h1->leftParen()->color(), Color::RED);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Complete matching pair"), [&](Transaction& tx) {
        EditParentheses::applyParenthesisToItems(tx, { h1 }, rightBracket.get());
    });
    ASSERT_TRUE(h1->leftParen() && h1->rightParen());
    EXPECT_TRUE(h1->leftParen()->syncPair() && h1->rightParen()->syncPair());
    EXPECT_EQ(h1->rightParen()->parenthesisStyle(), ParenthesisStyle::BRACKET);
    EXPECT_EQ(h1->rightParen()->topExtension(), 0.3_sp);
    EXPECT_EQ(h1->rightParen()->color(), Color::RED);

    // Differing style on opposite side produces an unsynced pair preserving the existing left side
    std::unique_ptr<Parenthesis> leftRound(Factory::createParenthesis(score->dummy()));
    leftRound->setDirection(DirectionH::LEFT);
    leftRound->setSyncPair(false);
    EXPECT_EQ(leftRound->effectiveApplyMode(), ParenthesesMode::LEFT);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Apply differing sides"), [&](Transaction& tx) {
        EditParentheses::applyParenthesisToItems(tx, { h2 }, leftRound.get());
        EditParentheses::applyParenthesisToItems(tx, { h2 }, rightBracket.get());
    });
    ASSERT_TRUE(h2->leftParen() && h2->rightParen());
    EXPECT_FALSE(h2->leftParen()->syncPair() || h2->rightParen()->syncPair());
    EXPECT_EQ(h2->leftParen()->parenthesisStyle(), ParenthesisStyle::PARENTHESIS);
    EXPECT_EQ(h2->rightParen()->parenthesisStyle(), ParenthesisStyle::BRACKET);

    // F2: Target-type filtering and collectTargetsForPrototype (articulation fallback + range semantics)
    std::unique_ptr<Parenthesis> articProto(Factory::createParenthesis(score->dummy()));
    articProto->setPaletteMode(ParenthesesMode::BOTH);
    articProto->setPaletteTargetType(ElementType::ARTICULATION);

    EXPECT_TRUE(EditParentheses::canAcceptParenthesisPrototype(artic, articProto.get()));
    EXPECT_FALSE(EditParentheses::canAcceptParenthesisPrototype(h1, articProto.get()));

    // Selecting the chord's note falls back to the chord's articulation for ARTICULATION prototypes
    score->select(chord1->notes().front());
    const std::vector<EngravingItem*> fallbackTargets = EditParentheses::collectTargetsForPrototype(score, score->selection(),
                                                                                                    articProto.get());
    ASSERT_EQ(fallbackTargets.size(), 1u);
    EXPECT_EQ(fallbackTargets.front(), artic);

    // Range selection: ARTICULATION collects range articulations; universal prototype collects notes only when allowRangeNotes == true
    score->select(m1, SelectType::RANGE, 0);
    const std::vector<EngravingItem*> rangeArticTargets = EditParentheses::collectTargetsForPrototype(score, score->selection(),
                                                                                                      articProto.get());
    ASSERT_EQ(rangeArticTargets.size(), 1u);
    EXPECT_EQ(rangeArticTargets.front(), artic);

    std::unique_ptr<Parenthesis> universalProto(Factory::createParenthesis(score->dummy()));
    universalProto->setPaletteMode(ParenthesesMode::BOTH);
    EXPECT_TRUE(EditParentheses::collectTargetsForPrototype(score, score->selection(), universalProto.get(),
                                                            /*allowRangeNotes*/ false).empty());
    EXPECT_FALSE(EditParentheses::collectTargetsForPrototype(score, score->selection(), universalProto.get(),
                                                             /*allowRangeNotes*/ true).empty());

    // F3: Mixed toggle adds/unifies target style first, then removes on second toggle
    score->transactionManager()->transaction(TranslatableString::untranslatable("Setup mixed toggle state"), [&](Transaction& tx) {
        EditParentheses::removeParenthesesFromItems(tx, { h1, h2 });
        EditParentheses::addParenthesesToItems(tx, { h2 }, ParenthesisStyle::PARENTHESIS);
    });
    ASSERT_FALSE(h1->leftParen());
    ASSERT_TRUE(h2->leftParen() && h2->leftParen()->parenthesisStyle() == ParenthesisStyle::PARENTHESIS);

    score->deselectAll();
    score->select(std::vector<EngravingItem*> { h1, h2 }, SelectType::ADD);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Toggle mixed to BRACKET"), [&](Transaction& tx) {
        EditParentheses::toggleParentheses(tx, score, ParenthesisStyle::BRACKET);
    });
    ASSERT_TRUE(h1->leftParen() && h1->rightParen() && h2->leftParen() && h2->rightParen());
    EXPECT_EQ(h1->leftParen()->parenthesisStyle(), ParenthesisStyle::BRACKET);
    EXPECT_EQ(h2->leftParen()->parenthesisStyle(), ParenthesisStyle::BRACKET);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Toggle uniform BRACKET off"), [&](Transaction& tx) {
        EditParentheses::toggleParentheses(tx, score, ParenthesisStyle::BRACKET);
    });
    EXPECT_FALSE(h1->leftParen() || h1->rightParen());
    EXPECT_FALSE(h2->leftParen() || h2->rightParen());

    score->undoRedo(true, nullptr);
    ASSERT_TRUE(h1->leftParen() && h2->leftParen());
    EXPECT_EQ(h1->leftParen()->parenthesisStyle(), ParenthesisStyle::BRACKET);
    EXPECT_EQ(h2->leftParen()->parenthesisStyle(), ParenthesisStyle::BRACKET);
}

TEST_F(Engraving_ParenthesesTests, nineCategoryStyleResolutionAndStyledVsUnstyled)
{
    std::unique_ptr<MasterScore> scoreGuard(loadScore(u"single_staff.mscx"));
    MasterScore* score = scoreGuard.get();
    ASSERT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    Measure* m2 = m1 ? m1->nextMeasure() : nullptr;
    Segment* seg1 = m1 ? m1->findSegment(SegmentType::ChordRest, Fraction(0, 1)) : nullptr;
    Segment* seg2 = m2 ? m2->findSegment(SegmentType::ChordRest, m2->tick()) : nullptr;
    Chord* chord = findChordInMeasure(m1, Fraction(0, 1), 0);
    ASSERT_TRUE(seg1 && seg2 && chord && !chord->notes().empty());

    auto checkCategorySid = [&](EngravingItem* owner, Sid expectedSid) {
        std::unique_ptr<Parenthesis> p(Factory::createParenthesis(owner));
        EXPECT_EQ(p->getPropertyStyle(Pid::PARENTHESIS_STYLE), expectedSid);
    };

    // 1. Notes & rests
    checkCategorySid(chord->notes().front(), Sid::parenthesisStyleNotesAndRests);

    // 2. Accidentals
    std::unique_ptr<Accidental> acc(Factory::createAccidental(chord->notes().front()));
    checkCategorySid(acc.get(), Sid::parenthesisStyleAccidentals);

    // 3. Articulations
    std::unique_ptr<Articulation> artic(Factory::createArticulation(chord));
    checkCategorySid(artic.get(), Sid::parenthesisStyleArticulations);

    // 4. Dynamics
    std::unique_ptr<Dynamic> dyn(Factory::createDynamic(seg1));
    checkCategorySid(dyn.get(), Sid::parenthesisStyleDynamics);

    // 5. Tempo & expression
    std::unique_ptr<TempoText> tempo(Factory::createTempoText(seg1));
    checkCategorySid(tempo.get(), Sid::parenthesisStyleTempoAndExpression);

    // 6. Lines & slurs (Arpeggio)
    std::unique_ptr<Arpeggio> arp(Factory::createArpeggio(chord));
    checkCategorySid(arp.get(), Sid::parenthesisStyleLinesAndSlurs);

    // 7. Clefs, signatures & barlines
    std::unique_ptr<Clef> clef(Factory::createClef(seg1));
    checkCategorySid(clef.get(), Sid::parenthesisStyleClefsSignaturesAndBarlines);

    // 8. Chord symbols & fretboards
    Harmony* hStyled = Factory::createHarmony(seg1);
    hStyled->setTrack(0);
    hStyled->setHarmony(u"Am");
    seg1->add(hStyled);
    checkCategorySid(hStyled, Sid::parenthesisStyleChordSymbolsAndFretboards);

    // 9. Other elements
    std::unique_ptr<StaffText> staffText(Factory::createStaffText(seg1));
    checkCategorySid(staffText.get(), Sid::parenthesisStyleOther);

    // Verify STYLED updates on styleChanged() while UNSTYLED remains immune
    Harmony* hUnstyled = Factory::createHarmony(seg2);
    hUnstyled->setTrack(0);
    hUnstyled->setHarmony(u"Em");
    seg2->add(hUnstyled);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Add harmony parens for style check"),
                                             [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, { hStyled, hUnstyled });
        hUnstyled->leftParen()->undoChangeProperty(Pid::PARENTHESIS_STYLE, ParenthesisStyle::PARENTHESIS, PropertyFlags::UNSTYLED);
    });
    ASSERT_EQ(hStyled->leftParen()->propertyFlags(Pid::PARENTHESIS_STYLE), PropertyFlags::STYLED);
    ASSERT_EQ(hUnstyled->leftParen()->propertyFlags(Pid::PARENTHESIS_STYLE), PropertyFlags::UNSTYLED);

    score->style().set(Sid::parenthesisStyleChordSymbolsAndFretboards, ParenthesisStyle::BRACKET);
    score->styleChanged();
    EXPECT_EQ(hStyled->leftParen()->parenthesisStyle(), ParenthesisStyle::BRACKET);
    EXPECT_EQ(hStyled->rightParen()->parenthesisStyle(), ParenthesisStyle::BRACKET);
    EXPECT_EQ(hUnstyled->leftParen()->parenthesisStyle(), ParenthesisStyle::PARENTHESIS);
    EXPECT_EQ(hUnstyled->rightParen()->parenthesisStyle(), ParenthesisStyle::PARENTHESIS);
}

TEST_F(Engraving_ParenthesesTests, roundCurvatureZeroAndNarrowSymbolPairCentering)
{
    MasterScore* score = loadScore(u"single_staff.mscx");
    ASSERT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    Chord* chord = findChordInMeasure(m1, Fraction(0, 1), 0);
    ASSERT_TRUE(chord);

    Articulation* staccato = Factory::createArticulation(chord);
    staccato->setSymId(SymId::articStaccatoAbove);
    staccato->setAnchor(ArticulationAnchor::TOP);
    staccato->setTrack(chord->track());
    chord->add(staccato);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Add staccato parens"), [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, { staccato }, ParenthesisStyle::PARENTHESIS);
    });
    const ParenthesisGroup* group = chord->findParenthesisGroupForItem(staccato);
    ASSERT_TRUE(group && group->leftParen() && group->rightParen());
    Parenthesis* left = group->leftParen();
    Parenthesis* right = group->rightParen();

    // G5a: Round pair around narrow staccato symbol stays non-overlapping and centered
    score->doLayout();
    const RectF symBox = staccato->ldata()->bbox().translated(staccato->pos());
    const RectF roundLeftBox = left->ldata()->bbox().translated(left->pos());
    const RectF roundRightBox = right->ldata()->bbox().translated(right->pos());
    EXPECT_LT(roundLeftBox.right(), symBox.left());
    EXPECT_GT(roundRightBox.left(), symBox.right());
    const double symCenterX = symBox.center().x();
    EXPECT_NEAR(symCenterX - roundLeftBox.left(), roundRightBox.right() - symCenterX, 0.1 * left->spatium());

    // G3a: curvature == 0.0 and midWidth < endWidth produce a finite vertical stroke-driven geometry
    for (Parenthesis* paren : { left, right }) {
        paren->setProperty(Pid::PARENTHESIS_CURVATURE, 0.0);
        paren->setPropertyFlags(Pid::PARENTHESIS_CURVATURE, PropertyFlags::UNSTYLED);
        paren->setProperty(Pid::PARENTHESIS_MID_WIDTH, 0.02_sp);
        paren->setPropertyFlags(Pid::PARENTHESIS_MID_WIDTH, PropertyFlags::UNSTYLED);
        paren->setProperty(Pid::PARENTHESIS_END_WIDTH, 0.12_sp);
        paren->setPropertyFlags(Pid::PARENTHESIS_END_WIDTH, PropertyFlags::UNSTYLED);
    }
    score->doLayout();
    for (const Parenthesis* paren : { left, right }) {
        ASSERT_TRUE(paren->ldata()->path.has_value());
        EXPECT_FALSE(paren->ldata()->path.value().isEmpty());
        const RectF pathRect = paren->ldata()->path.value().boundingRect();
        EXPECT_TRUE(std::isfinite(pathRect.width()) && std::isfinite(pathRect.height()));
        EXPECT_GT(pathRect.height(), 0.0);
        EXPECT_TRUE(paren->ldata()->bbox().isValid());
        EXPECT_GT(paren->ldata()->bbox().width(), 0.0);
        EXPECT_TRUE(std::isfinite(paren->ldata()->shoulderWidth()));
        EXPECT_GT(paren->shape().elements().size(), 0u);
    }

    // G3b: curvature == 0.0 with thick midWidth > endWidth produces a finite filled path and valid bbox
    for (Parenthesis* paren : { left, right }) {
        paren->setProperty(Pid::PARENTHESIS_MID_WIDTH, 0.35_sp);
        paren->setPropertyFlags(Pid::PARENTHESIS_MID_WIDTH, PropertyFlags::UNSTYLED);
        paren->setProperty(Pid::PARENTHESIS_END_WIDTH, 0.05_sp);
        paren->setPropertyFlags(Pid::PARENTHESIS_END_WIDTH, PropertyFlags::UNSTYLED);
    }
    score->doLayout();
    for (const Parenthesis* paren : { left, right }) {
        ASSERT_TRUE(paren->ldata()->path.has_value());
        EXPECT_FALSE(paren->ldata()->path.value().isEmpty());
        EXPECT_TRUE(paren->ldata()->path.value().boundingRect().isValid());
        EXPECT_TRUE(paren->ldata()->bbox().isValid());
        EXPECT_GT(paren->ldata()->bbox().width(), 0.0);
        EXPECT_TRUE(std::isfinite(paren->ldata()->shoulderWidth()));
        EXPECT_GT(paren->shape().elements().size(), 0u);
    }

    // G5b: Square brackets with long hooks around narrow staccato keep hooks separated and symbol centered
    for (Parenthesis* paren : { left, right }) {
        paren->setParenthesisStyle(ParenthesisStyle::BRACKET);
        paren->setProperty(Pid::PARENTHESIS_BRACKET_HOOK_LEN, 1.0_sp);
        paren->setPropertyFlags(Pid::PARENTHESIS_BRACKET_HOOK_LEN, PropertyFlags::UNSTYLED);
    }
    score->doLayout();
    const RectF brkLeftBox = left->ldata()->bbox().translated(left->pos());
    const RectF brkRightBox = right->ldata()->bbox().translated(right->pos());
    EXPECT_LT(left->pos().x(), right->pos().x());
    EXPECT_LT(brkLeftBox.right(), brkRightBox.left());
    EXPECT_NEAR(symCenterX - brkLeftBox.left(), brkRightBox.right() - symCenterX, 0.1 * left->spatium());

    delete score;
}
