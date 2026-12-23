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

#include "engraving/dom/articulation.h"
#include "engraving/dom/chord.h"
#include "engraving/dom/clef.h"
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
#include "engraving/dom/timesig.h"

#include "engraving/editing/editparentheses.h"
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
