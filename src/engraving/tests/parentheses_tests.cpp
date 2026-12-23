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

#include <set>

#include "engraving/dom/accidental.h"
#include "engraving/dom/ambitus.h"
#include "engraving/dom/arpeggio.h"
#include "engraving/dom/articulation.h"
#include "engraving/dom/bagpembell.h"
#include "engraving/dom/barline.h"
#include "engraving/dom/beam.h"
#include "engraving/dom/box.h"
#include "engraving/dom/breath.h"
#include "engraving/dom/capo.h"
#include "engraving/dom/chord.h"
#include "engraving/dom/chordbracket.h"
#include "engraving/dom/chordline.h"
#include "engraving/dom/clef.h"
#include "engraving/dom/dynamic.h"
#include "engraving/dom/excerpt.h"
#include "engraving/dom/expression.h"
#include "engraving/dom/factory.h"
#include "engraving/dom/fermata.h"
#include "engraving/dom/figuredbass.h"
#include "engraving/dom/fingering.h"
#include "engraving/dom/fret.h"
#include "engraving/dom/glissando.h"
#include "engraving/dom/gradualtempochange.h"
#include "engraving/dom/guitarbend.h"
#include "engraving/dom/hairpin.h"
#include "engraving/dom/hammeronpulloff.h"
#include "engraving/dom/harmonicmark.h"
#include "engraving/dom/harmony.h"
#include "engraving/dom/harppedaldiagram.h"
#include "engraving/dom/hook.h"
#include "engraving/dom/instrchange.h"
#include "engraving/dom/instrumentname.h"
#include "engraving/dom/jump.h"
#include "engraving/dom/keysig.h"
#include "engraving/dom/laissezvib.h"
#include "engraving/dom/layoutbreak.h"
#include "engraving/dom/letring.h"
#include "engraving/dom/lyrics.h"
#include "engraving/dom/marker.h"
#include "engraving/dom/masterscore.h"
#include "engraving/dom/measure.h"
#include "engraving/dom/measurenumber.h"
#include "engraving/dom/measurerepeat.h"
#include "engraving/dom/mmrest.h"
#include "engraving/dom/mmrestrange.h"
#include "engraving/dom/note.h"
#include "engraving/dom/notedot.h"
#include "engraving/dom/noteline.h"
#include "engraving/dom/ornament.h"
#include "engraving/dom/ottava.h"
#include "engraving/dom/palmmute.h"
#include "engraving/dom/parenthesis.h"
#include "engraving/dom/part.h"
#include "engraving/dom/partialtie.h"
#include "engraving/dom/pedal.h"
#include "engraving/dom/pickscrape.h"
#include "engraving/dom/playcounttext.h"
#include "engraving/dom/playtechannotation.h"
#include "engraving/dom/rasgueado.h"
#include "engraving/dom/rehearsalmark.h"
#include "engraving/dom/rest.h"
#include "engraving/dom/segment.h"
#include "engraving/dom/sig.h"
#include "engraving/dom/slur.h"
#include "engraving/dom/soundflag.h"
#include "engraving/dom/spanner.h"
#include "engraving/dom/staff.h"
#include "engraving/dom/stafftext.h"
#include "engraving/dom/stavesharinglabel.h"
#include "engraving/dom/stem.h"
#include "engraving/dom/sticking.h"
#include "engraving/dom/stringtunings.h"
#include "engraving/dom/symbol.h"
#include "engraving/dom/system.h"
#include "engraving/dom/systemtext.h"
#include "engraving/dom/tapping.h"
#include "engraving/dom/tempotext.h"
#include "engraving/dom/text.h"
#include "engraving/dom/textline.h"
#include "engraving/dom/tie.h"
#include "engraving/dom/timesig.h"
#include "engraving/dom/tremolosinglechord.h"
#include "engraving/dom/tremolotwochord.h"
#include "engraving/dom/trill.h"
#include "engraving/dom/tripletfeel.h"
#include "engraving/dom/tuplet.h"
#include "engraving/dom/vibrato.h"
#include "engraving/dom/volta.h"
#include "engraving/dom/whammybar.h"

#include "engraving/editing/addremoveelement.h"
#include "engraving/editing/editdata.h"
#include "engraving/editing/editparentheses.h"
#include "engraving/editing/editpart.h"
#include "engraving/editing/editvoice.h"
#include "engraving/editing/paste.h"
#include "engraving/editing/transaction/transaction.h"

#include "engraving/rendering/paintoptions.h"
#include "engraving/rendering/score/layoutcontext.h"
#include "engraving/rendering/score/parenthesislayout.h"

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

    static MasterScore* readXmlScore(const std::string& xml, const String& fileName)
    {
        muse::ByteArray data(xml.data(), xml.size());
        if (!muse::io::File::writeFile(fileName, data)) {
            return nullptr;
        }
        MasterScore* score = ScoreRW::readScore(fileName, /*isAbsolutePath*/ true);
        muse::io::File::remove(fileName);
        return score;
    }

    static size_t countChordNoteParenGroups(const Chord* chord)
    {
        std::set<const ParenthesisGroup*> groups;
        for (const Note* note : chord->notes()) {
            if (const ParenthesisGroup* group = note->elementParenthesisGroup()) {
                groups.insert(group);
            }
        }
        return groups.size();
    }

    static void checkChordHasNoParens(Chord* chord)
    {
        EXPECT_EQ(countChordNoteParenGroups(chord), 0u);
    }

    static void checkChordHasParens(Chord* chord, size_t count)
    {
        EXPECT_EQ(countChordNoteParenGroups(chord), count);
    }

    static void checkAllNotesHaveParenInfo(const std::vector<Note*>& notes)
    {
        for (const Note* note : notes) {
            EXPECT_TRUE(note->elementParenthesisGroup());
        }
    }

    static void checkNoNotesHaveParenInfo(const std::vector<Note*>& notes)
    {
        for (const Note* note : notes) {
            EXPECT_FALSE(note->elementParenthesisGroup());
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

        EXPECT_TRUE(n0->elementParenthesisGroup() == n1->elementParenthesisGroup());
        EXPECT_TRUE(n3->elementParenthesisGroup() == n4->elementParenthesisGroup());
        EXPECT_FALSE(n0->elementParenthesisGroup() == n4->elementParenthesisGroup());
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

    // Check that paren group has been created
    ASSERT_TRUE(note->elementParenthesisGroup());

    undoAndCheckRemoved(score, singleNoteChord);

    // Check that paren group has been removed
    EXPECT_FALSE(note->elementParenthesisGroup());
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

    ASSERT_TRUE(noteStd->elementParenthesisGroup());
    ASSERT_TRUE(noteTab->elementParenthesisGroup());

    EXPECT_TRUE(noteStd->elementParenthesisGroup()->leftParen()->isLinked(noteTab->elementParenthesisGroup()->leftParen()));
    EXPECT_TRUE(noteStd->elementParenthesisGroup()->rightParen()->isLinked(noteTab->elementParenthesisGroup()->rightParen()));

    undoAndCheckRemovedLinked(score, singleNoteChordStd, singleNoteChordTab);

    // Check that paren group has been removed
    EXPECT_FALSE(noteStd->elementParenthesisGroup());
    EXPECT_FALSE(noteTab->elementParenthesisGroup());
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

    // Assert that these 2 notes have no paren group
    EXPECT_FALSE(notes.at(notes.size() - 2)->elementParenthesisGroup());
    EXPECT_FALSE(notes.at(notes.size() - 1)->elementParenthesisGroup());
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
    EXPECT_FALSE(middleNote->elementParenthesisGroup());

    Note* n0 = chord->notes().at(0);
    Note* n1 = chord->notes().at(1);
    Note* n3 = chord->notes().at(3);
    Note* n4 = chord->notes().at(4);

    EXPECT_TRUE(n0->elementParenthesisGroup() == n1->elementParenthesisGroup());
    EXPECT_TRUE(n3->elementParenthesisGroup() == n4->elementParenthesisGroup());
    EXPECT_FALSE(n0->elementParenthesisGroup() == n4->elementParenthesisGroup());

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
    EXPECT_FALSE(middleNoteStd->elementParenthesisGroup());

    Note* middleNoteTab = chordTab->notes().at(2);
    EXPECT_FALSE(middleNoteTab->elementParenthesisGroup());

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

    const ParenthesisGroup* info = chord->notes().front()->elementParenthesisGroup();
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

    // Outer Harmony parentheses are always drawn vector paths even when Sid::harmonyParenUseSmuflSym is true
    left->setTopExtension(0.0_sp);
    left->setBottomExtension(0.0_sp);
    score->style().set(Sid::harmonyParenUseSmuflSym, true);
    score->doLayout();
    EXPECT_FALSE(left->supportsSmuflSymbol());
    EXPECT_EQ(left->ldata()->symId(), SymId::noSym);
    EXPECT_GT(left->ldata()->baseHeight(), 0.0);
    EXPECT_GT(left->minTopExtension().val(), -99.0);

    // Vertical extension applies cleanly to vector layout
    left->setTopExtension(0.4_sp);
    score->doLayout();
    EXPECT_EQ(left->ldata()->symId(), SymId::noSym);
    EXPECT_TRUE(left->ldata()->hasShoulderWidth);

    // Local geometry override applies directly to vector path
    left->setTopExtension(0.0_sp);
    left->setProperty(Pid::PARENTHESIS_END_WIDTH, 0.08_sp);
    left->setPropertyFlags(Pid::PARENTHESIS_END_WIDTH, PropertyFlags::UNSTYLED);
    score->doLayout();
    EXPECT_EQ(left->ldata()->symId(), SymId::noSym);
    EXPECT_NEAR(left->ldata()->endPointThickness(), 0.08, 1e-6);

    // Bracket style uses 3-rect bracket shape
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
    EXPECT_FALSE(courtesyKs->leftParen() || courtesyKs->rightParen());
    const ParenthesisGroup* ksGroup = courtesyKs->elementParenthesisGroup();
    ASSERT_TRUE(ksGroup);
    Parenthesis* left = ksGroup->leftParen();
    Parenthesis* right = ksGroup->rightParen();
    ASSERT_TRUE(left && right);
    EXPECT_EQ(left->matchingParenthesis(), right);
    EXPECT_EQ(right->matchingParenthesis(), left);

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
    const ParenthesisGroup* splitGroup = clefAnnounce->element(0)->elementParenthesisGroup();
    ASSERT_TRUE(splitGroup);
    EXPECT_EQ(tsAnnounce->element(0)->elementParenthesisGroup(), splitGroup);
    Parenthesis* clefLeft = splitGroup->leftParen();
    Parenthesis* tsRight = splitGroup->rightParen();
    ASSERT_TRUE(clefLeft && tsRight);
    EXPECT_EQ(clefLeft->matchingParenthesis(), tsRight);
    EXPECT_FALSE(clefAnnounce->element(0)->leftParen() || clefAnnounce->element(0)->rightParen());
    EXPECT_FALSE(tsAnnounce->element(0)->leftParen() || tsAnnounce->element(0)->rightParen());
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

    // 1) Measure-owned note ParenthesisGroup: direct Score::undoRemoveElement (synced pair vs isolated single side)
    toggleSingleNoteParen(score, note);
    ASSERT_EQ(countChordNoteParenGroups(chord), 1u);
    const ParenthesisGroup* noteInfo = note->elementParenthesisGroup();
    ASSERT_TRUE(noteInfo && noteInfo->leftParen() && noteInfo->rightParen());
    EXPECT_EQ(noteInfo->leftParen()->targetItem(), note);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Remove synced note paren"), [&](Transaction&) {
        score->undoRemoveElement(noteInfo->leftParen());
    });
    EXPECT_EQ(countChordNoteParenGroups(chord), 0u);
    EXPECT_FALSE(note->elementParenthesisGroup());

    // Undo restores full pair
    score->undoRedo(true, nullptr);
    ASSERT_EQ(countChordNoteParenGroups(chord), 1u);
    noteInfo = note->elementParenthesisGroup();
    ASSERT_TRUE(noteInfo && noteInfo->leftParen() && noteInfo->rightParen());
    EXPECT_TRUE(noteInfo->leftParen()->syncPair());

    // Isolate left parenthesis and remove only that side via undoRemoveElement
    Parenthesis* isolatedNoteLeft = noteInfo->leftParen();
    score->select(isolatedNoteLeft);
    score->selection().setParenthesisIsolated(isolatedNoteLeft, true);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Remove isolated note paren"), [&](Transaction&) {
        score->undoRemoveElement(isolatedNoteLeft);
    });
    ASSERT_EQ(countChordNoteParenGroups(chord), 1u);
    noteInfo = note->elementParenthesisGroup();
    ASSERT_TRUE(noteInfo);
    EXPECT_FALSE(noteInfo->leftParen());
    ASSERT_TRUE(noteInfo->rightParen());
    EXPECT_FALSE(noteInfo->rightParen()->syncPair());

    // Undo restores both sides and syncPair == true
    score->undoRedo(true, nullptr);
    noteInfo = note->elementParenthesisGroup();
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

    ASSERT_EQ(countChordNoteParenGroups(chordTab), 1u);
    ASSERT_EQ(chordTab->parenthesisGroups()->size(), 1u);

    // Chord::clone preserves Chord-owned ParenthesisGroup tracks (articulations)
    Chord* cloned = toChord(chordTab->clone());
    ASSERT_TRUE(cloned);
    ASSERT_EQ(cloned->parenthesisGroups()->size(), 1u);
    const ParenthesisGroup* clonedGroup = cloned->parenthesisGroups()->front();
    ASSERT_TRUE(clonedGroup && clonedGroup->leftParen() && clonedGroup->rightParen());
    EXPECT_EQ(clonedGroup->leftParen()->track(), chordTab->track());
    EXPECT_EQ(clonedGroup->rightParen()->track(), chordTab->track());

    // Measure::clone preserves Measure-owned note ParenthesisGroup tracks and remaps member pointers
    Measure* clonedMeasure = toMeasure(m1->clone());
    ASSERT_TRUE(clonedMeasure && clonedMeasure->parenthesisGroups());
    Chord* clonedTabChord = findChordInMeasure(clonedMeasure, Fraction(0, 1), 4);
    ASSERT_TRUE(clonedTabChord && !clonedTabChord->notes().empty());
    const ParenthesisGroup* clonedNoteGroup = clonedMeasure->findParenthesisGroupForItem(clonedTabChord->notes().front());
    ASSERT_TRUE(clonedNoteGroup && clonedNoteGroup->leftParen() && clonedNoteGroup->rightParen());
    EXPECT_EQ(clonedNoteGroup->leftParen()->track(), chordTab->track());
    EXPECT_EQ(clonedNoteGroup->rightParen()->track(), chordTab->track());

    delete clonedMeasure;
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
    std::unique_ptr<MasterScore> scoreGuard(loadScore(u"single_staff.mscx"));
    MasterScore* score = scoreGuard.get();
    ASSERT_TRUE(score);

    Segment* seg = score->firstMeasure()->findSegment(SegmentType::ChordRest, Fraction(0, 1));
    ASSERT_TRUE(seg);

    Harmony* harmony = Factory::createHarmony(seg);
    harmony->setTrack(0);
    harmony->setHarmony(u"Dm7(b9)");
    seg->add(harmony);
    harmony->setParenthesesMode(ParenthesesMode::BOTH, /*addToLinked*/ false, /*generated*/ false);

    Parenthesis* outerLeft = harmony->leftParen();
    Parenthesis* outerRight = harmony->rightParen();
    ASSERT_TRUE(outerLeft && outerRight);
    ASSERT_EQ(harmony->internalParentheses()->size(), 2u);
    Parenthesis* left = harmony->internalParentheses()->items()[0].paren;
    Parenthesis* right = harmony->internalParentheses()->items()[1].paren;
    ASSERT_TRUE(left && right);

    // 1) SMuFL glyph active for internal round parentheses; outer parentheses stay drawn vector
    score->style().set(Sid::harmonyParenUseSmuflSym, true);
    score->styleChanged();
    score->doLayout();
    EXPECT_EQ(outerLeft->ldata()->symId(), SymId::noSym);
    EXPECT_TRUE(outerLeft->ldata()->path.has_value());
    EXPECT_EQ(left->ldata()->symId(), SymId::csymParensLeftTall);
    EXPECT_EQ(right->ldata()->symId(), SymId::csymParensRightTall);
    EXPECT_GT(left->ldata()->symScale(), 0.0);
    EXPECT_FALSE(left->ldata()->path.has_value());
    EXPECT_FALSE(left->ldata()->hasShoulderWidth);

    // 2) Switch internal parens to BRACKET while SMuFL is enabled -> uses csymBracketLeftTall / RightTall (no silent fallback)
    left->setParenthesisStyle(ParenthesisStyle::BRACKET);
    left->setPropertyFlags(Pid::PARENTHESIS_STYLE, PropertyFlags::UNSTYLED);
    right->setParenthesisStyle(ParenthesisStyle::BRACKET);
    right->setPropertyFlags(Pid::PARENTHESIS_STYLE, PropertyFlags::UNSTYLED);
    score->doLayout();
    EXPECT_EQ(left->ldata()->symId(), SymId::csymBracketLeftTall);
    EXPECT_EQ(right->ldata()->symId(), SymId::csymBracketRightTall);
    EXPECT_FALSE(left->ldata()->path.has_value());

    // 3) Disable SMuFL on internal BRACKET -> symId/symScale reset cleanly and 3-rect vector bracket renders
    score->style().set(Sid::harmonyParenUseSmuflSym, false);
    score->styleChanged();
    score->doLayout();
    EXPECT_EQ(left->ldata()->symId(), SymId::noSym);
    EXPECT_NEAR(left->ldata()->symScale(), 1.0, 1e-6);
    EXPECT_FALSE(left->ldata()->hasShoulderWidth);
    EXPECT_NEAR(left->ldata()->endPointThickness(), 0.0, 1e-6);
    ASSERT_TRUE(left->ldata()->path.has_value());
    EXPECT_FALSE(left->ldata()->path.value().isEmpty());
    EXPECT_EQ(left->shape().elements().size(), 3u);

    // 4) Switch to extended PARENTHESIS with SMuFL off -> vector path + shoulderWidth, symId stays cleared
    left->setParenthesisStyle(ParenthesisStyle::PARENTHESIS);
    right->setParenthesisStyle(ParenthesisStyle::PARENTHESIS);
    left->setTopExtension(0.3_sp);
    score->doLayout();
    EXPECT_EQ(left->ldata()->symId(), SymId::noSym);
    EXPECT_TRUE(left->ldata()->hasShoulderWidth);
    EXPECT_GT(left->ldata()->endPointThickness(), 0.0);
    ASSERT_TRUE(left->ldata()->path.has_value());
    EXPECT_FALSE(left->ldata()->path.value().isEmpty());

    // 5) Re-enable SMuFL style -> vector path & shoulderWidth cleared, SMuFL glyph scales with extension
    score->style().set(Sid::harmonyParenUseSmuflSym, true);
    score->styleChanged();
    score->doLayout();
    EXPECT_EQ(left->ldata()->symId(), SymId::csymParensLeftTall);
    EXPECT_FALSE(left->ldata()->path.has_value());
    EXPECT_FALSE(left->ldata()->hasShoulderWidth);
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

    // A3: Deleting the last remaining single-sided parenthesis dissolves both Measure and Chord ParenthesisGroups
    Note* note = chord->notes().front();
    toggleSingleNoteParen(score, note);
    ASSERT_EQ(countChordNoteParenGroups(chord), 1u);
    Parenthesis* noteLeft = note->elementParenthesisGroup()->leftParen();
    score->select(noteLeft);
    score->selection().setParenthesisIsolated(noteLeft, true);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Remove isolated note left"), [&](Transaction&) {
        score->deleteItem(noteLeft);
    });
    ASSERT_EQ(countChordNoteParenGroups(chord), 1u);
    ASSERT_FALSE(note->elementParenthesisGroup()->leftParen());
    ASSERT_TRUE(note->elementParenthesisGroup()->rightParen());

    score->transactionManager()->transaction(TranslatableString::untranslatable("Delete last note paren"), [&](Transaction&) {
        score->deleteItem(note->elementParenthesisGroup()->rightParen());
    });
    EXPECT_EQ(countChordNoteParenGroups(chord), 0u);
    EXPECT_FALSE(note->elementParenthesisGroup());

    score->undoRedo(true, nullptr);
    ASSERT_EQ(countChordNoteParenGroups(chord), 1u);
    ASSERT_TRUE(note->elementParenthesisGroup() && note->elementParenthesisGroup()->rightParen());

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

// =========================================================================
// Block 1 Lastenheft Tests (T1.1 - T1.7)
// =========================================================================

TEST_F(Engraving_ParenthesesTests, crossVoiceAndCrossStaffNoteRestGroups)
{
    // T1.1: Part-scoped cross-voice & cross-staff Note+Rest groups with mixed durations,
    // separate Part isolation, visual bounds excluding stems, and MMRest/gap-rest exclusion.
    static const char* XML
        =
            R"xml(<?xml version="1.0" encoding="UTF-8"?>
<museScore version="5.00">
  <Score>
    <Division>480</Division>
    <Part id="1">
      <Staff id="1"><StaffType group="pitched"><name>stdNormal</name></StaffType></Staff>
      <Staff id="2"><StaffType group="pitched"><name>stdNormal</name></StaffType></Staff>
      <trackName>Piano</trackName>
      <Instrument id="piano"><trackName>Piano</trackName></Instrument>
    </Part>
    <Part id="2">
      <Staff id="3"><StaffType group="pitched"><name>stdNormal</name></StaffType></Staff>
      <trackName>Violin</trackName>
      <Instrument id="violin"><trackName>Violin</trackName></Instrument>
    </Part>
    <Staff id="1">
      <Measure>
        <voice>
          <TimeSig><sigN>4</sigN><sigD>4</sigD></TimeSig>
          <Chord><dots>1</dots><durationType>half</durationType><Note><pitch>72</pitch><tpc>14</tpc></Note></Chord>
          <Rest><durationType>quarter</durationType></Rest>
        </voice>
        <voice>
          <Chord><durationType>16th</durationType><Note><pitch>64</pitch><tpc>18</tpc></Note></Chord>
          <Rest><durationType>16th</durationType></Rest>
          <Rest><durationType>eighth</durationType></Rest>
          <Rest><durationType>quarter</durationType></Rest>
          <Rest><durationType>half</durationType></Rest>
        </voice>
      </Measure>
      <Measure>
        <voice>
          <Chord><durationType>quarter</durationType><Note><pitch>72</pitch><tpc>14</tpc></Note></Chord>
          <Rest><durationType>quarter</durationType></Rest>
          <Rest><durationType>half</durationType></Rest>
        </voice>
      </Measure>
      <Measure><voice><Rest><durationType>measure</durationType><duration>4/4</duration></Rest></voice></Measure>
      <Measure><voice><Rest><durationType>measure</durationType><duration>4/4</duration></Rest></voice></Measure>
    </Staff>
    <Staff id="2">
      <Measure>
        <voice>
          <Clef><concertClefType>F</concertClefType><transposingClefType>F</transposingClefType></Clef>
          <TimeSig><sigN>4</sigN><sigD>4</sigD></TimeSig>
          <Chord><durationType>quarter</durationType><Note><pitch>48</pitch><tpc>14</tpc></Note></Chord>
          <Rest><durationType>quarter</durationType></Rest>
          <Rest><durationType>half</durationType></Rest>
        </voice>
      </Measure>
      <Measure>
        <voice>
          <Rest><durationType>quarter</durationType></Rest>
          <Rest><durationType>quarter</durationType></Rest>
          <Rest><durationType>half</durationType></Rest>
        </voice>
      </Measure>
      <Measure><voice><Rest><durationType>measure</durationType><duration>4/4</duration></Rest></voice></Measure>
      <Measure><voice><Rest><durationType>measure</durationType><duration>4/4</duration></Rest></voice></Measure>
    </Staff>
    <Staff id="3">
      <Measure>
        <voice>
          <TimeSig><sigN>4</sigN><sigD>4</sigD></TimeSig>
          <Chord><durationType>quarter</durationType><Note><pitch>67</pitch><tpc>15</tpc></Note></Chord>
          <Rest><durationType>quarter</durationType></Rest>
          <Rest><durationType>half</durationType></Rest>
        </voice>
      </Measure>
      <Measure><voice><Rest><durationType>measure</durationType><duration>4/4</duration></Rest></voice></Measure>
      <Measure><voice><Rest><durationType>measure</durationType><duration>4/4</duration></Rest></voice></Measure>
      <Measure><voice><Rest><durationType>measure</durationType><duration>4/4</duration></Rest></voice></Measure>
    </Staff>
  </Score>
</museScore>
)xml";

    std::unique_ptr<MasterScore> score(readXmlScore(XML, u"t11_cross_staff.mscx"));
    ASSERT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    ASSERT_TRUE(m1);

    Chord* chV1 = m1->findChord(Fraction(0, 1), 0); // Piano staff 0, voice 1 (dotted half C5)
    Chord* chV2 = m1->findChord(Fraction(0, 1), 1); // Piano staff 0, voice 2 (16th E4)
    Chord* chS1 = m1->findChord(Fraction(0, 1), 4); // Piano staff 1, voice 1 (quarter C3)
    Chord* chP2 = m1->findChord(Fraction(0, 1), 8); // Violin staff 2, voice 1 (quarter G4)
    ASSERT_TRUE(chV1 && chV2 && chS1 && chP2);

    Note* nV1 = chV1->notes().front();
    Note* nV2 = chV2->notes().front();
    Note* nS1 = chS1->notes().front();
    Note* nP2 = chP2->notes().front();

    score->transactionManager()->transaction(TranslatableString::untranslatable("Group cross-staff & part 2"), [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, { nV1, nV2, nS1, nP2 });
    });
    score->doLayout();

    const ParenthesisGroup* pianoGroup = nV1->elementParenthesisGroup();
    const ParenthesisGroup* violinGroup = nP2->elementParenthesisGroup();
    ASSERT_TRUE(pianoGroup && violinGroup);
    EXPECT_EQ(nV2->elementParenthesisGroup(), pianoGroup);
    EXPECT_EQ(nS1->elementParenthesisGroup(), pianoGroup);
    EXPECT_NE(pianoGroup, violinGroup);
    EXPECT_EQ(pianoGroup->size(), 3u);
    EXPECT_EQ(violinGroup->size(), 1u);

    // Full vertical span across staves (noteheads only, not stems) and horizontal clearance past rightmost dot/head
    const Parenthesis* pLeft = pianoGroup->leftParen();
    const Parenthesis* pRight = pianoGroup->rightParen();
    ASSERT_TRUE(pLeft && pRight);
    EXPECT_NEAR(pLeft->ldata()->height(), pRight->ldata()->height(), 1e-4);

    const RectF pLeftPage = pLeft->ldata()->bbox().translated(pLeft->pagePos());
    const RectF pRightPage = pRight->ldata()->bbox().translated(pRight->pagePos());
    const RectF topHeadPage = nV1->ldata()->bbox().translated(nV1->pagePos());
    const RectF botHeadPage = nS1->ldata()->bbox().translated(nS1->pagePos());

    EXPECT_LT(pLeftPage.top(), topHeadPage.top());
    EXPECT_GT(pLeftPage.bottom(), botHeadPage.bottom());
    // Stems do not inflate group vertical span (expected span = head-to-head + 0.5sp padding)
    const double expectedHeadSpan = (botHeadPage.bottom() - topHeadPage.top()) + 0.5 * pLeft->spatium();
    EXPECT_NEAR(pLeft->ldata()->height(), expectedHeadSpan, 0.35 * pLeft->spatium());

    ASSERT_FALSE(nV1->dots().empty());
    const NoteDot* dotV1 = nV1->dots().front();
    const RectF dotPage = dotV1->ldata()->bbox().translated(dotV1->pagePos());
    EXPECT_GT(pRightPage.right(), dotPage.right());
    EXPECT_FALSE(pRight->shape().translated(pRight->pagePos()).intersects(dotPage));
    EXPECT_LT(pLeftPage.right(), std::min({ topHeadPage.left(), botHeadPage.left(),
                                            nV2->ldata()->bbox().translated(nV2->pagePos()).left() }));

    // Mixed Note + Rest group on measure 2 at tick 0 (same Part, across staves)
    Measure* m2 = m1->nextMeasure();
    ASSERT_TRUE(m2);
    Chord* m2Chord = m2->findChord(m2->tick(), 0);
    Segment* m2Seg = m2->findSegment(SegmentType::ChordRest, m2->tick());
    ASSERT_TRUE(m2Chord && m2Seg);
    Rest* m2Rest = toRest(m2Seg->element(4));
    ASSERT_TRUE(m2Rest);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Group Note + Rest"), [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, { m2Chord->notes().front(), m2Rest });
    });
    const ParenthesisGroup* mixedGroup = m2Chord->notes().front()->elementParenthesisGroup();
    ASSERT_TRUE(mixedGroup);
    EXPECT_EQ(m2Rest->elementParenthesisGroup(), mixedGroup);
    EXPECT_EQ(mixedGroup->size(), 2u);

    // Gap rests and MMRest are excluded from canHaveParentheses
    m2Rest->setGap(true);
    EXPECT_FALSE(EditParentheses::canHaveParentheses(m2Rest));
    m2Rest->setGap(false);
    EXPECT_TRUE(EditParentheses::canHaveParentheses(m2Rest));

    score->style().set(Sid::createMultiMeasureRests, true);
    score->doLayout();
    Measure* m3 = m2->nextMeasure();
    ASSERT_TRUE(m3);
    Measure* mmMeasure = m3->mmRest();
    ASSERT_TRUE(mmMeasure);
    Segment* mmSeg = mmMeasure->first(SegmentType::ChordRest);
    ASSERT_TRUE(mmSeg);
    EngravingItem* mmItem = mmSeg->element(0);
    ASSERT_TRUE(mmItem && mmItem->isMMRest());
    EXPECT_FALSE(EditParentheses::canHaveParentheses(mmItem));
}

TEST_F(Engraving_ParenthesesTests, automaticGroupSplitOnTickDivergenceAndUndoRedo)
{
    // T1.2: Diverging start ticks auto-split a cross-voice group with full property preservation,
    // atomic Undo/Redo restoration, and gradual shrinking/dissolution on member deletion.
    static const char* XML
        =
            R"xml(<?xml version="1.0" encoding="UTF-8"?>
<museScore version="5.00">
  <Score>
    <Division>480</Division>
    <Part id="1">
      <Staff id="1"><StaffType group="pitched"><name>stdNormal</name></StaffType></Staff>
      <trackName>Piano</trackName>
      <Instrument id="piano"><trackName>Piano</trackName></Instrument>
    </Part>
    <Staff id="1">
      <Measure>
        <voice>
          <TimeSig><sigN>4</sigN><sigD>4</sigD></TimeSig>
          <Chord>
            <durationType>quarter</durationType>
            <Note><pitch>72</pitch><tpc>14</tpc></Note>
            <Note><pitch>76</pitch><tpc>18</tpc></Note>
          </Chord>
          <Rest><durationType>quarter</durationType></Rest>
          <Rest><durationType>half</durationType></Rest>
        </voice>
        <voice>
          <Chord><durationType>quarter</durationType><Note><pitch>60</pitch><tpc>14</tpc></Note></Chord>
          <Rest><durationType>quarter</durationType></Rest>
          <Rest><durationType>half</durationType></Rest>
        </voice>
      </Measure>
    </Staff>
  </Score>
</museScore>
)xml";

    std::unique_ptr<MasterScore> score(readXmlScore(XML, u"t12_auto_split.mscx"));
    ASSERT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    Chord* chV1 = m1->findChord(Fraction(0, 1), 0);
    Chord* chV2 = m1->findChord(Fraction(0, 1), 1);
    Segment* segQ = m1->findSegment(SegmentType::ChordRest, Fraction(1, 4));
    ASSERT_TRUE(chV1 && chV2 && segQ);
    ASSERT_EQ(chV1->notes().size(), 2u);
    Rest* restV2 = toRest(segQ->element(1));
    ASSERT_TRUE(restV2);

    Note* nV1Low = chV1->notes().at(0);
    Note* nV1High = chV1->notes().at(1);
    Note* nV2 = chV2->notes().front();

    // Group all 3 notes across voice 1 & voice 2 with custom bracket properties + unsynced pair
    score->transactionManager()->transaction(TranslatableString::untranslatable("Group cross-voice with custom bracket"),
                                             [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, { nV1Low, nV1High, nV2 }, ParenthesisStyle::BRACKET);
        const ParenthesisGroup* grp = nV1Low->elementParenthesisGroup();
        ASSERT_TRUE(grp && grp->leftParen() && grp->rightParen());
        grp->leftParen()->undoChangeProperty(Pid::PARENTHESIS_TOP_EXTENSION, 0.3_sp);
        grp->leftParen()->undoChangeProperty(Pid::PARENTHESIS_BRACKET_LINE_WIDTH, 0.14_sp, PropertyFlags::UNSTYLED);
        EditParentheses::setParenthesisSyncPair({ grp->leftParen() }, false);
    });

    const ParenthesisGroup* unified = nV1Low->elementParenthesisGroup();
    ASSERT_TRUE(unified);
    EXPECT_EQ(nV1High->elementParenthesisGroup(), unified);
    EXPECT_EQ(nV2->elementParenthesisGroup(), unified);

    // Shift chV2 from tick 0 to tick 1/4 inside a single undoable transaction (ChangeParent preserves exact Undo/Redo)
    Segment* seg0 = m1->findSegment(SegmentType::ChordRest, Fraction(0, 1));
    ASSERT_TRUE(seg0);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Shift voice 2 chord to beat 2"), [&](Transaction&) {
        score->undo(new RemoveElement(restV2));
        score->undo(new ChangeParent(chV2, segQ, 0));
        Rest* newRest0 = Factory::createRest(seg0, TDuration(DurationType::V_QUARTER));
        newRest0->setTrack(1);
        score->undo(new AddElement(newRest0));
        m1->triggerLayout();
    });

    const ParenthesisGroup* gV1 = nV1Low->elementParenthesisGroup();
    const ParenthesisGroup* gV2 = nV2->elementParenthesisGroup();
    ASSERT_TRUE(gV1 && gV2);
    EXPECT_EQ(nV1High->elementParenthesisGroup(), gV1);
    EXPECT_NE(gV1, gV2);
    EXPECT_EQ(gV1->size(), 2u);
    EXPECT_EQ(gV2->size(), 1u);

    // Split groups inherit all style/geometry/sync properties
    for (const ParenthesisGroup* grp : { gV1, gV2 }) {
        ASSERT_TRUE(grp->leftParen() && grp->rightParen());
        EXPECT_EQ(grp->leftParen()->parenthesisStyle(), ParenthesisStyle::BRACKET);
        EXPECT_EQ(grp->leftParen()->topExtension(), 0.3_sp);
        EXPECT_EQ(grp->leftParen()->bracketLineWidth(), 0.14_sp);
        EXPECT_EQ(grp->leftParen()->propertyFlags(Pid::PARENTHESIS_BRACKET_LINE_WIDTH), PropertyFlags::UNSTYLED);
        EXPECT_FALSE(grp->leftParen()->syncPair());
        EXPECT_FALSE(grp->rightParen()->syncPair());
    }

    // Undo restores the original single unified group
    score->undoRedo(/*undo*/ true, nullptr);
    const ParenthesisGroup* restored = nV1Low->elementParenthesisGroup();
    ASSERT_TRUE(restored);
    EXPECT_EQ(nV1High->elementParenthesisGroup(), restored);
    EXPECT_EQ(nV2->elementParenthesisGroup(), restored);
    EXPECT_EQ(restored->size(), 3u);

    // Redo splits them again
    score->undoRedo(/*undo*/ false, nullptr);
    ASSERT_TRUE(nV1Low->elementParenthesisGroup() && nV2->elementParenthesisGroup());
    EXPECT_NE(nV1Low->elementParenthesisGroup(), nV2->elementParenthesisGroup());

    // Undo back to unified 3-note group, then delete members one by one until dissolution
    score->undoRedo(/*undo*/ true, nullptr);
    ASSERT_EQ(nV1Low->elementParenthesisGroup()->size(), 3u);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Remove nV1High"), [&](Transaction&) {
        score->undoRemoveElement(nV1High);
    });
    ASSERT_TRUE(nV1Low->elementParenthesisGroup());
    EXPECT_EQ(nV1Low->elementParenthesisGroup()->size(), 2u);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Remove nV1Low"), [&](Transaction&) {
        score->deleteItem(nV1Low);
    });
    ASSERT_TRUE(nV2->elementParenthesisGroup());
    EXPECT_EQ(nV2->elementParenthesisGroup()->size(), 1u);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Remove last member nV2"), [&](Transaction&) {
        score->deleteItem(nV2);
    });
    EXPECT_TRUE(m1->parenthesisGroups()->empty());
}

TEST_F(Engraving_ParenthesesTests, accidentalParenthesesIndependenceAndGrouping)
{
    // T1.3: Complete separation between chord/note parens and accidental parens ((#)♩),
    // multi-accidental grouping across chord/voices, independent deletion, and ornament accidental parens.
    static const char* XML
        =
            R"xml(<?xml version="1.0" encoding="UTF-8"?>
<museScore version="5.00">
  <Score>
    <Division>480</Division>
    <Part id="1">
      <Staff id="1"><StaffType group="pitched"><name>stdNormal</name></StaffType></Staff>
      <trackName>Piano</trackName>
      <Instrument id="piano"><trackName>Piano</trackName></Instrument>
    </Part>
    <Staff id="1">
      <Measure>
        <voice>
          <TimeSig><sigN>4</sigN><sigD>4</sigD></TimeSig>
          <Chord>
            <durationType>quarter</durationType>
            <Note>
              <Accidental><subtype>accidentalSharp</subtype></Accidental>
              <pitch>61</pitch><tpc>21</tpc>
            </Note>
            <Note>
              <Accidental><subtype>accidentalSharp</subtype></Accidental>
              <pitch>66</pitch><tpc>20</tpc>
            </Note>
          </Chord>
          <Chord>
            <durationType>quarter</durationType>
            <Note>
              <Accidental><subtype>accidentalFlat</subtype></Accidental>
              <pitch>70</pitch><tpc>12</tpc>
            </Note>
          </Chord>
          <Rest><durationType>half</durationType></Rest>
        </voice>
        <voice>
          <Chord>
            <durationType>quarter</durationType>
            <Note>
              <Accidental><subtype>accidentalSharp</subtype></Accidental>
              <pitch>56</pitch><tpc>22</tpc>
            </Note>
          </Chord>
          <Rest><durationType>quarter</durationType></Rest>
          <Rest><durationType>half</durationType></Rest>
        </voice>
      </Measure>
    </Staff>
  </Score>
</museScore>
)xml";

    std::unique_ptr<MasterScore> score(readXmlScore(XML, u"t13_accidentals.mscx"));
    ASSERT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    Chord* ch1 = m1->findChord(Fraction(0, 1), 0);
    Chord* ch2 = m1->findChord(Fraction(1, 4), 0);
    Chord* chV2 = m1->findChord(Fraction(0, 1), 1);
    ASSERT_TRUE(ch1 && ch2 && chV2 && ch1->notes().size() == 2u);

    Note* n1 = ch1->notes().at(0);
    Note* n2 = ch1->notes().at(1);
    Accidental* acc1 = n1->accidental();
    Accidental* acc2 = n2->accidental();
    Accidental* accV2 = chV2->notes().front()->accidental();
    Note* nBeat2 = ch2->notes().front();
    Accidental* accBeat2 = nBeat2->accidental();
    ASSERT_TRUE(acc1 && acc2 && accV2 && accBeat2);

    // 1) Parenthesizing chord encloses accidentals without marking them parenthesized
    score->transactionManager()->transaction(TranslatableString::untranslatable("Parenthesize chord"), [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, { n1, n2 });
    });
    score->doLayout();

    EXPECT_FALSE(acc1->hasParentheses());
    EXPECT_FALSE(acc1->elementParenthesisGroup());
    EXPECT_FALSE(acc1->leftParen());
    EXPECT_FALSE(acc1->rightParen());
    const ParenthesisGroup* chordGrp = n1->elementParenthesisGroup();
    ASSERT_TRUE(chordGrp && chordGrp->leftParen());
    const RectF chordLeftBefore = chordGrp->leftParen()->ldata()->bbox().translated(chordGrp->leftParen()->pagePos());
    const RectF acc1BoxBefore = acc1->ldata()->bbox().translated(acc1->pagePos());
    EXPECT_LT(chordLeftBefore.right(), acc1BoxBefore.left());

    // 2) Independently parenthesizing acc1 inside already-parenthesized chord keeps both non-overlapping ((#)♩)
    score->transactionManager()->transaction(TranslatableString::untranslatable("Parenthesize acc1"), [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, { acc1 });
    });
    score->doLayout();

    const ParenthesisGroup* acc1Grp = acc1->elementParenthesisGroup();
    ASSERT_TRUE(acc1Grp && acc1Grp->leftParen() && acc1Grp->rightParen());
    EXPECT_NE(acc1Grp, chordGrp);
    EXPECT_TRUE(acc1->hasParentheses());

    const RectF chordLeft = chordGrp->leftParen()->ldata()->bbox().translated(chordGrp->leftParen()->pagePos());
    const RectF accLeft = acc1Grp->leftParen()->ldata()->bbox().translated(acc1Grp->leftParen()->pagePos());
    const RectF accBox = acc1->ldata()->bbox().translated(acc1->pagePos());
    const RectF accRight = acc1Grp->rightParen()->ldata()->bbox().translated(acc1Grp->rightParen()->pagePos());
    const RectF noteBox = n1->ldata()->bbox().translated(n1->pagePos());
    EXPECT_LT(chordLeft.right(), accLeft.left());
    EXPECT_LT(accLeft.right(), accBox.left());
    EXPECT_LT(accBox.right(), accRight.left());
    EXPECT_LT(accRight.right(), noteBox.left());

    // 3) Reverse order on beat 2: parenthesize accidental first, then parenthesize note -> both survive independently
    score->transactionManager()->transaction(TranslatableString::untranslatable("Parenthesize accBeat2 then nBeat2"),
                                             [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, { accBeat2 }, ParenthesisStyle::BRACKET);
        EditParentheses::addParenthesesToItems(tx, { nBeat2 }, ParenthesisStyle::PARENTHESIS);
    });
    score->doLayout();
    ASSERT_TRUE(accBeat2->elementParenthesisGroup() && nBeat2->elementParenthesisGroup());
    EXPECT_NE(accBeat2->elementParenthesisGroup(), nBeat2->elementParenthesisGroup());
    EXPECT_EQ(accBeat2->parenthesisStyle(), ParenthesisStyle::BRACKET);
    EXPECT_EQ(nBeat2->elementParenthesisGroup()->leftParen()->parenthesisStyle(), ParenthesisStyle::PARENTHESIS);

    // 4) Multi-accidental group across chord & voices at tick 0; deleting accidental paren leaves chord paren intact
    score->transactionManager()->transaction(TranslatableString::untranslatable("Group acc1+acc2+accV2"), [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, { acc1, acc2, accV2 });
    });
    const ParenthesisGroup* multiAccGrp = acc1->elementParenthesisGroup();
    ASSERT_TRUE(multiAccGrp);
    EXPECT_EQ(acc2->elementParenthesisGroup(), multiAccGrp);
    EXPECT_EQ(accV2->elementParenthesisGroup(), multiAccGrp);
    EXPECT_EQ(multiAccGrp->size(), 3u);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Delete accidental group paren"), [&](Transaction&) {
        score->deleteItem(multiAccGrp->leftParen());
    });
    EXPECT_FALSE(acc1->hasParentheses());
    EXPECT_FALSE(acc2->hasParentheses());
    EXPECT_FALSE(accV2->hasParentheses());
    EXPECT_TRUE(n1->elementParenthesisGroup() && n2->elementParenthesisGroup());

    // 5) Ornament-owned accidental uses direct leftParen/rightParen (not Measure group) and lays out cleanly
    Ornament* orn = Factory::createOrnament(ch2);
    orn->setSymId(SymId::ornamentTurn);
    orn->setShowAccidental(OrnamentShowAccidental::ALWAYS);
    orn->setTrack(ch2->track());
    ch2->add(orn);
    score->doLayout();
    Accidental* ornAcc = orn->accidentalAbove();
    ASSERT_TRUE(ornAcc);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Parenthesize ornament accidental"),
                                             [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, { ornAcc });
    });
    score->doLayout();
    EXPECT_FALSE(ornAcc->elementParenthesisGroup());
    ASSERT_TRUE(ornAcc->leftParen() && ornAcc->rightParen());
    EXPECT_TRUE(ornAcc->hasParentheses());
    EXPECT_TRUE(ornAcc->leftParen()->ldata()->bbox().isValid());
    EXPECT_TRUE(ornAcc->rightParen()->ldata()->bbox().isValid());
}

TEST_F(Engraving_ParenthesesTests, restParenthesesFullMeasureCenteringAndLedgerLineUpdate)
{
    // T1.4: Full-measure rest stays centered with parens; multi-voice whole rest switching to
    // restWholeLegerLine refreshes its shape so parentheses clear the ledger line without overlap.
    static const char* XML
        =
            R"xml(<?xml version="1.0" encoding="UTF-8"?>
<museScore version="5.00">
  <Score>
    <Division>480</Division>
    <Part id="1">
      <Staff id="1"><StaffType group="pitched"><name>stdNormal</name></StaffType></Staff>
      <trackName>Piano</trackName>
      <Instrument id="piano"><trackName>Piano</trackName></Instrument>
    </Part>
    <Staff id="1">
      <Measure>
        <voice>
          <TimeSig><sigN>4</sigN><sigD>4</sigD></TimeSig>
          <Rest><durationType>measure</durationType><duration>4/4</duration></Rest>
        </voice>
      </Measure>
      <Measure>
        <voice>
          <Rest><durationType>whole</durationType></Rest>
        </voice>
        <voice>
          <Chord><durationType>whole</durationType><Note><pitch>76</pitch><tpc>18</tpc></Note></Chord>
        </voice>
      </Measure>
    </Staff>
  </Score>
</museScore>
)xml";

    std::unique_ptr<MasterScore> score(readXmlScore(XML, u"t14_rests.mscx"));
    ASSERT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    Measure* m2 = m1 ? m1->nextMeasure() : nullptr;
    ASSERT_TRUE(m1 && m2);

    Segment* seg1 = m1->first(SegmentType::ChordRest);
    Segment* seg2 = m2->first(SegmentType::ChordRest);
    ASSERT_TRUE(seg1 && seg2);
    Rest* fullRest = toRest(seg1->element(0));
    Rest* shiftedRest = toRest(seg2->element(0));
    ASSERT_TRUE(fullRest && shiftedRest);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Parenthesize rests"), [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, { fullRest });
        EditParentheses::addParenthesesToItems(tx, { shiftedRest });
    });
    score->doLayout();

    // 1) Full-measure rest: parens clear rest symmetrically and remain centered in measure content area
    const ParenthesisGroup* fullGrp = fullRest->elementParenthesisGroup();
    ASSERT_TRUE(fullGrp && fullGrp->leftParen() && fullGrp->rightParen());
    const RectF fullRestBox = fullRest->ldata()->bbox().translated(fullRest->pagePos());
    const RectF fullLeftBox = fullGrp->leftParen()->ldata()->bbox().translated(fullGrp->leftParen()->pagePos());
    const RectF fullRightBox = fullGrp->rightParen()->ldata()->bbox().translated(fullGrp->rightParen()->pagePos());
    EXPECT_LT(fullLeftBox.right(), fullRestBox.left());
    EXPECT_GT(fullRightBox.left(), fullRestBox.right());
    EXPECT_NEAR(fullRestBox.left() - fullLeftBox.right(), fullRightBox.left() - fullRestBox.right(), 0.25 * fullRest->spatium());

    // 2) Multi-voice whole rest pushed above staff -> ledger-line glyph width cleared by parens
    const ParenthesisGroup* shiftGrp = shiftedRest->elementParenthesisGroup();
    ASSERT_TRUE(shiftGrp && shiftGrp->leftParen() && shiftGrp->rightParen());
    EXPECT_EQ(shiftedRest->ldata()->sym, SymId::restWholeLegerLine);
    const RectF shiftRestBox = shiftedRest->ldata()->bbox().translated(shiftedRest->pagePos());
    const RectF shiftLeftBox = shiftGrp->leftParen()->ldata()->bbox().translated(shiftGrp->leftParen()->pagePos());
    const RectF shiftRightBox = shiftGrp->rightParen()->ldata()->bbox().translated(shiftGrp->rightParen()->pagePos());
    EXPECT_LT(shiftLeftBox.right(), shiftRestBox.left());
    EXPECT_GT(shiftRightBox.left(), shiftRestBox.right());
}

TEST_F(Engraving_ParenthesesTests, stemAndNoteDotParenthesesLayoutAndRoundtrip)
{
    // T1.5: Stem parens (unbeamed up/down + seconds, beamed 16ths, 2-chord tremolo, hooked 8th)
    // and NoteDot independent parens on notes & rests + outer ( ♩ (.) ) enclosure + XML roundtrip.
    static const char* XML
        =
            R"xml(<?xml version="1.0" encoding="UTF-8"?>
<museScore version="5.00">
  <Score>
    <Division>480</Division>
    <Part id="1">
      <Staff id="1"><StaffType group="pitched"><name>stdNormal</name></StaffType></Staff>
      <trackName>Piano</trackName>
      <Instrument id="piano"><trackName>Piano</trackName></Instrument>
    </Part>
    <Staff id="1">
      <Measure>
        <voice>
          <TimeSig><sigN>4</sigN><sigD>4</sigD></TimeSig>
          <Chord>
            <durationType>quarter</durationType>
            <Note><pitch>60</pitch><tpc>14</tpc></Note>
            <Note><pitch>62</pitch><tpc>16</tpc></Note>
          </Chord>
          <Chord>
            <durationType>quarter</durationType>
            <Note><pitch>74</pitch><tpc>16</tpc></Note>
            <Note><pitch>76</pitch><tpc>18</tpc></Note>
          </Chord>
          <Chord>
            <durationType>16th</durationType>
            <Note><pitch>60</pitch><tpc>14</tpc></Note>
          </Chord>
          <Chord>
            <durationType>16th</durationType>
            <Note><pitch>67</pitch><tpc>15</tpc></Note>
          </Chord>
          <Rest><durationType>eighth</durationType></Rest>
          <Chord>
            <durationType>eighth</durationType>
            <Note><pitch>64</pitch><tpc>18</tpc></Note>
          </Chord>
          <Rest><durationType>eighth</durationType></Rest>
        </voice>
      </Measure>
      <Measure>
        <voice>
          <Chord>
            <dots>2</dots>
            <durationType>quarter</durationType>
            <Note><pitch>69</pitch><tpc>17</tpc></Note>
          </Chord>
          <Rest><durationType>16th</durationType></Rest>
          <Rest><dots>1</dots><durationType>quarter</durationType></Rest>
          <Rest><durationType>eighth</durationType></Rest>
        </voice>
      </Measure>
      <Measure>
        <voice>
          <Chord>
            <durationType>half</durationType>
            <TremoloTwoChord><subtype>c16</subtype></TremoloTwoChord>
            <Note><pitch>60</pitch><tpc>14</tpc></Note>
          </Chord>
          <Chord>
            <durationType>half</durationType>
            <Note><pitch>64</pitch><tpc>18</tpc></Note>
          </Chord>
        </voice>
      </Measure>
    </Staff>
  </Score>
</museScore>
)xml";

    std::unique_ptr<MasterScore> score(readXmlScore(XML, u"t15_stem_dot.mscx"));
    ASSERT_TRUE(score);
    score->doLayout();

    Measure* m1 = score->firstMeasure();
    Measure* m2 = m1->nextMeasure();
    Measure* m3 = m2->nextMeasure();
    ASSERT_TRUE(m1 && m2 && m3);

    Chord* chUp = m1->findChord(Fraction(0, 1), 0);          // second C4+D4 stem up
    Chord* chDown = m1->findChord(Fraction(1, 4), 0);        // second D5+E5 stem down
    Chord* chBeam1 = m1->findChord(Fraction(2, 4), 0);       // beamed 16th #1
    Chord* chHook = m1->findChord(Fraction(3, 4), 0);        // unbeamed 8th with Hook
    Chord* chDot = m2->findChord(m2->tick(), 0);             // double-dotted quarter note
    Segment* restDotSeg = m2->findSegment(SegmentType::ChordRest, m2->tick() + Fraction(1, 2));
    Rest* restDot = restDotSeg ? toRest(restDotSeg->element(0)) : nullptr;
    Chord* chTrem = m3->findChord(m3->tick(), 0);            // 2-chord tremolo
    ASSERT_TRUE(chUp && chDown && chBeam1 && chHook && chDot && restDot && chTrem);
    ASSERT_TRUE(chUp->stem() && chDown->stem() && chBeam1->stem() && chHook->stem() && chTrem->stem());
    ASSERT_TRUE(chBeam1->beam() && chHook->hook() && chTrem->tremoloTwoChord());
    ASSERT_EQ(chDot->notes().front()->dots().size(), 2u);
    ASSERT_TRUE(restDot->dot(0));

    NoteDot* noteDot1 = chDot->notes().front()->dots().at(0);
    NoteDot* restDot0 = restDot->dot(0);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Parenthesize stems & dots"), [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, { chUp->stem(), chDown->stem(), chBeam1->stem(), chHook->stem(), chTrem->stem() });
        EditParentheses::addParenthesesToItems(tx, { noteDot1 }, ParenthesisStyle::BRACKET);
        EditParentheses::addParenthesesToItems(tx, { restDot0 }, ParenthesisStyle::PARENTHESIS);
        EditParentheses::addParenthesesToItems(tx, { chDot->notes().front() });
        EditParentheses::addParenthesesToItems(tx, { restDot });
    });
    score->doLayout();

    const double eps = 0.05 * chUp->spatium();

    // 1) Stem-up with second cluster: parens do not cut into highest notehead
    ASSERT_TRUE(chUp->stem()->leftParen() && chUp->stem()->rightParen());
    {
        double minNoteTop = std::numeric_limits<double>::max();
        for (const Note* n : chUp->notes()) {
            minNoteTop = std::min(minNoteTop, n->ldata()->bbox().translated(n->pagePos()).top());
        }
        const RectF lp = chUp->stem()->leftParen()->ldata()->bbox().translated(chUp->stem()->leftParen()->pagePos());
        EXPECT_LE(lp.bottom(), minNoteTop + eps);
        EXPECT_GT(lp.height(), 0.0);
    }

    // 2) Stem-down with second cluster: parens do not cut into lowest notehead
    ASSERT_TRUE(chDown->stem()->leftParen() && chDown->stem()->rightParen());
    {
        double maxNoteBottom = std::numeric_limits<double>::lowest();
        for (const Note* n : chDown->notes()) {
            maxNoteBottom = std::max(maxNoteBottom, n->ldata()->bbox().translated(n->pagePos()).bottom());
        }
        const RectF lp = chDown->stem()->leftParen()->ldata()->bbox().translated(chDown->stem()->leftParen()->pagePos());
        EXPECT_GE(lp.top(), maxNoteBottom - eps);
        EXPECT_GT(lp.height(), 0.0);
    }

    // 3) Beamed 16th stem: paren stays strictly between notehead and beam inner edge
    ASSERT_TRUE(chBeam1->stem()->leftParen() && chBeam1->stem()->rightParen());
    {
        const RectF lp = chBeam1->stem()->leftParen()->ldata()->bbox().translated(chBeam1->stem()->leftParen()->pagePos());
        const RectF beamBox = chBeam1->beam()->ldata()->bbox().translated(chBeam1->beam()->pagePos());
        const RectF noteBox = chBeam1->notes().front()->ldata()->bbox().translated(chBeam1->notes().front()->pagePos());
        EXPECT_GT(lp.height(), 0.0);
        EXPECT_GE(lp.top(), beamBox.top() - eps);
        EXPECT_LE(lp.bottom(), noteBox.top() + eps);
    }

    // 4) 2-chord tremolo stem: valid positive height clamped between notehead and tremolo strokes
    ASSERT_TRUE(chTrem->stem()->leftParen() && chTrem->stem()->rightParen());
    {
        const RectF lp = chTrem->stem()->leftParen()->ldata()->bbox().translated(chTrem->stem()->leftParen()->pagePos());
        const RectF noteBox = chTrem->notes().front()->ldata()->bbox().translated(chTrem->notes().front()->pagePos());
        EXPECT_GT(lp.height(), 0.0);
        EXPECT_LE(lp.bottom(), noteBox.top() + eps);
    }

    // 5) Unbeamed 8th with Hook: parens enclose both stem and flag horizontally & vertically without cutting notehead
    ASSERT_TRUE(chHook->stem()->leftParen() && chHook->stem()->rightParen());
    {
        const RectF lp = chHook->stem()->leftParen()->ldata()->bbox().translated(chHook->stem()->leftParen()->pagePos());
        const RectF rp = chHook->stem()->rightParen()->ldata()->bbox().translated(chHook->stem()->rightParen()->pagePos());
        const RectF hookBox = chHook->hook()->ldata()->bbox().translated(chHook->hook()->pagePos());
        const RectF noteBox = chHook->notes().front()->ldata()->bbox().translated(chHook->notes().front()->pagePos());
        EXPECT_LT(lp.right(), hookBox.left());
        EXPECT_GT(rp.left(), hookBox.right());
        EXPECT_LE(lp.top(), hookBox.top() + eps);
        EXPECT_LE(lp.bottom(), noteBox.top() + eps);
    }

    // 6) NoteDot independent parens + outer ( ♩ (.) ) enclosure on Note and Rest
    ASSERT_TRUE(noteDot1->leftParen() && noteDot1->rightParen());
    ASSERT_TRUE(restDot0->leftParen() && restDot0->rightParen());
    const ParenthesisGroup* outerNoteGrp = chDot->notes().front()->elementParenthesisGroup();
    const ParenthesisGroup* outerRestGrp = restDot->elementParenthesisGroup();
    ASSERT_TRUE(outerNoteGrp && outerNoteGrp->rightParen() && outerRestGrp && outerRestGrp->rightParen());

    const RectF dotRight = noteDot1->rightParen()->ldata()->bbox().translated(noteDot1->rightParen()->pagePos());
    const RectF outerNoteRight = outerNoteGrp->rightParen()->ldata()->bbox().translated(outerNoteGrp->rightParen()->pagePos());
    EXPECT_GT(outerNoteRight.left(), dotRight.right());

    const RectF rDotRight = restDot0->rightParen()->ldata()->bbox().translated(restDot0->rightParen()->pagePos());
    const RectF outerRestRight = outerRestGrp->rightParen()->ldata()->bbox().translated(outerRestGrp->rightParen()->pagePos());
    EXPECT_GT(outerRestRight.right(), rDotRight.right());
    EXPECT_FALSE(outerRestGrp->rightParen()->shape().translated(outerRestGrp->rightParen()->pagePos()).intersects(
                     restDot0->rightParen()->shape().translated(restDot0->rightParen()->pagePos())));

    // 7) XML roundtrip preserves Stem and NoteDot parentheses
    const String tmpFile = u"t15_roundtrip.mscx";
    ASSERT_TRUE(ScoreRW::saveScore(score.get(), tmpFile));
    std::unique_ptr<MasterScore> reloaded(ScoreRW::readScore(tmpFile, /*isAbsolutePath*/ true));
    muse::io::File::remove(tmpFile);
    ASSERT_TRUE(reloaded);

    Measure* rm1 = reloaded->firstMeasure();
    Measure* rm2 = rm1 ? rm1->nextMeasure() : nullptr;
    ASSERT_TRUE(rm1 && rm2);
    Chord* rChUp = rm1->findChord(Fraction(0, 1), 0);
    Chord* rChDot = rm2->findChord(rm2->tick(), 0);
    Segment* rRestDotSeg = rm2->findSegment(SegmentType::ChordRest, rm2->tick() + Fraction(1, 2));
    Rest* rRestDot = rRestDotSeg ? toRest(rRestDotSeg->element(0)) : nullptr;
    ASSERT_TRUE(rChUp && rChUp->stem() && rChDot && rRestDot);
    EXPECT_TRUE(rChUp->stem()->leftParen() && rChUp->stem()->rightParen());
    ASSERT_FALSE(rChDot->notes().front()->dots().empty());
    ASSERT_TRUE(rChDot->notes().front()->dots().at(0)->leftParen());
    EXPECT_EQ(rChDot->notes().front()->dots().at(0)->leftParen()->parenthesisStyle(), ParenthesisStyle::BRACKET);
    ASSERT_TRUE(rRestDot->dot(0));
    EXPECT_TRUE(rRestDot->dot(0)->leftParen() && rRestDot->dot(0)->rightParen());
}

TEST_F(Engraving_ParenthesesTests, bracketHookPosAndAccidentalSmuflScalingAndGrips)
{
    // T1.6: Pid::BRACKET_HOOK_POS (AUTO/UP/DOWN) shapes, pair sync, XML roundtrip;
    // Accidental SMuFL mode (no silent vector fallback, x-y symmetric scaling, padding Sid, centered BBox grips).
    static const char* XML
        =
            R"xml(<?xml version="1.0" encoding="UTF-8"?>
<museScore version="5.00">
  <Score>
    <Division>480</Division>
    <Part id="1">
      <Staff id="1"><StaffType group="pitched"><name>stdNormal</name></StaffType></Staff>
      <trackName>Piano</trackName>
      <Instrument id="piano"><trackName>Piano</trackName></Instrument>
    </Part>
    <Staff id="1">
      <Measure>
        <voice>
          <TimeSig><sigN>4</sigN><sigD>4</sigD></TimeSig>
          <Chord>
            <durationType>quarter</durationType>
            <Note>
              <Accidental><subtype>accidentalSharp</subtype></Accidental>
              <pitch>61</pitch><tpc>21</tpc>
            </Note>
          </Chord>
          <Rest><durationType>quarter</durationType></Rest>
          <Rest><durationType>half</durationType></Rest>
        </voice>
      </Measure>
    </Staff>
  </Score>
</museScore>
)xml";

    std::unique_ptr<MasterScore> score(readXmlScore(XML, u"t16_hooks_smufl.mscx"));
    ASSERT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    Chord* chord = m1->findChord(Fraction(0, 1), 0);
    ASSERT_TRUE(chord && !chord->notes().empty());
    Note* note = chord->notes().front();
    Accidental* acc = note->accidental();
    ASSERT_TRUE(acc);

    // Part A: Bracket HookPos (AUTO -> UP -> DOWN) + sync + roundtrip
    score->transactionManager()->transaction(TranslatableString::untranslatable("Add bracket note parens"), [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, { note }, ParenthesisStyle::BRACKET);
    });
    score->doLayout();
    const ParenthesisGroup* noteGrp = note->elementParenthesisGroup();
    ASSERT_TRUE(noteGrp && noteGrp->leftParen() && noteGrp->rightParen());
    Parenthesis* nLeft = noteGrp->leftParen();
    Parenthesis* nRight = noteGrp->rightParen();

    EXPECT_EQ(nLeft->bracketHookPos(), DirectionV::AUTO);
    EXPECT_EQ(nLeft->shape().elements().size(), 3u);
    EXPECT_EQ(nRight->shape().elements().size(), 3u);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Set HookPos UP"), [&](Transaction&) {
        nLeft->undoChangeProperty(Pid::BRACKET_HOOK_POS, PropertyValue::fromValue(DirectionV::UP));
    });
    score->doLayout();
    EXPECT_EQ(nLeft->bracketHookPos(), DirectionV::UP);
    EXPECT_EQ(nRight->bracketHookPos(), DirectionV::UP);
    EXPECT_EQ(nLeft->shape().elements().size(), 2u);
    EXPECT_EQ(nRight->shape().elements().size(), 2u);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Set HookPos DOWN"), [&](Transaction&) {
        nLeft->undoChangeProperty(Pid::BRACKET_HOOK_POS, PropertyValue::fromValue(DirectionV::DOWN));
    });
    score->doLayout();
    EXPECT_EQ(nLeft->bracketHookPos(), DirectionV::DOWN);
    EXPECT_EQ(nRight->bracketHookPos(), DirectionV::DOWN);
    EXPECT_EQ(nLeft->shape().elements().size(), 2u);

    const String tmpFile = u"t16_roundtrip.mscx";
    ASSERT_TRUE(ScoreRW::saveScore(score.get(), tmpFile));
    std::unique_ptr<MasterScore> reloaded(ScoreRW::readScore(tmpFile, /*isAbsolutePath*/ true));
    muse::io::File::remove(tmpFile);
    ASSERT_TRUE(reloaded);
    Chord* rChord = reloaded->firstMeasure()->findChord(Fraction(0, 1), 0);
    ASSERT_TRUE(rChord && !rChord->notes().empty());
    const ParenthesisGroup* rNoteGrp = rChord->notes().front()->elementParenthesisGroup();
    ASSERT_TRUE(rNoteGrp && rNoteGrp->leftParen() && rNoteGrp->rightParen());
    EXPECT_EQ(rNoteGrp->leftParen()->bracketHookPos(), DirectionV::DOWN);
    EXPECT_EQ(rNoteGrp->rightParen()->bracketHookPos(), DirectionV::DOWN);

    // Part B: Accidental SMuFL mode (default true, PARENTHESIS & BRACKET, no silent fallback, symmetric scaling, padding, grips)
    score->transactionManager()->transaction(TranslatableString::untranslatable("Add accidental parens"), [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, { acc }, ParenthesisStyle::PARENTHESIS);
    });
    score->doLayout();

    const ParenthesisGroup* accGrp = acc->elementParenthesisGroup();
    ASSERT_TRUE(accGrp && accGrp->leftParen() && accGrp->rightParen());
    Parenthesis* aLeft = accGrp->leftParen();
    Parenthesis* aRight = accGrp->rightParen();

    EXPECT_TRUE(aLeft->supportsSmuflSymbol());
    EXPECT_TRUE(aLeft->useSmuflSymbol());
    EXPECT_EQ(aLeft->ldata()->symId(), SymId::accidentalParensLeft);
    EXPECT_EQ(aRight->ldata()->symId(), SymId::accidentalParensRight);
    EXPECT_FALSE(aLeft->ldata()->path.has_value());

    // Shape overrides MUST NOT trigger a silent fallback to vector paths while useSmuflSymbol is true
    aLeft->setProperty(Pid::PARENTHESIS_MID_WIDTH, 0.25_sp);
    aLeft->setPropertyFlags(Pid::PARENTHESIS_MID_WIDTH, PropertyFlags::UNSTYLED);
    aLeft->setProperty(Pid::PARENTHESIS_CURVATURE, 0.45);
    aLeft->setPropertyFlags(Pid::PARENTHESIS_CURVATURE, PropertyFlags::UNSTYLED);
    score->doLayout();
    EXPECT_EQ(aLeft->ldata()->symId(), SymId::accidentalParensLeft);
    EXPECT_FALSE(aLeft->ldata()->path.has_value());

    // Bracket style in SMuFL mode uses accidentalBracketLeft / Right
    aLeft->setParenthesisStyle(ParenthesisStyle::BRACKET);
    aRight->setParenthesisStyle(ParenthesisStyle::BRACKET);
    score->doLayout();
    EXPECT_EQ(aLeft->ldata()->symId(), SymId::accidentalBracketLeft);
    EXPECT_EQ(aRight->ldata()->symId(), SymId::accidentalBracketRight);
    EXPECT_FALSE(aLeft->ldata()->path.has_value());

    // Vertical extension scales SMuFL width and height x-y symmetrically
    const RectF baseBbox = aLeft->ldata()->bbox();
    const double baseScale = aLeft->ldata()->symScale();
    aLeft->setTopExtension(0.5_sp);
    aLeft->setBottomExtension(0.5_sp);
    score->doLayout();
    const RectF extBbox = aLeft->ldata()->bbox();
    EXPECT_GT(aLeft->ldata()->symScale(), baseScale);
    EXPECT_NEAR(extBbox.width() / baseBbox.width(), extBbox.height() / baseBbox.height(), 1e-4);

    // SMuFL grip positions: horizontally centered on bbox.center().x(), vertically top/bottom/center
    EditData ed;
    const std::vector<PointF> grips = aLeft->gripsPositions(ed);
    ASSERT_EQ(grips.size(), 3u);
    const PointF pp = aLeft->pagePos();
    EXPECT_NEAR(grips[0].x(), pp.x() + extBbox.center().x(), 1e-4);
    EXPECT_NEAR(grips[0].y(), pp.y() + extBbox.top(), 1e-4);
    EXPECT_NEAR(grips[1].x(), pp.x() + extBbox.center().x(), 1e-4);
    EXPECT_NEAR(grips[1].y(), pp.y() + extBbox.bottom(), 1e-4);
    EXPECT_NEAR(grips[2].x(), pp.x() + extBbox.center().x(), 1e-4);
    EXPECT_NEAR(grips[2].y(), pp.y() + extBbox.center().y(), 1e-4);

    // Sid::bracketedAccidentalPadding increases horizontal inner gap
    aLeft->setTopExtension(0.0_sp);
    aLeft->setBottomExtension(0.0_sp);
    score->doLayout();
    const double gapDefault = aRight->ldata()->bbox().translated(aRight->pagePos()).left()
                              - aLeft->ldata()->bbox().translated(aLeft->pagePos()).right();
    score->style().set(Sid::bracketedAccidentalPadding, 0.5_sp);
    score->doLayout();
    const double gapWide = aRight->ldata()->bbox().translated(aRight->pagePos()).left()
                           - aLeft->ldata()->bbox().translated(aLeft->pagePos()).right();
    EXPECT_GT(gapWide, gapDefault + 0.3 * aLeft->spatium());

    // Disabling useSmuflSymbol switches cleanly to drawn vector brackets
    aLeft->setUseSmuflSymbol(false);
    aRight->setUseSmuflSymbol(false);
    score->doLayout();
    EXPECT_EQ(aLeft->ldata()->symId(), SymId::noSym);
    ASSERT_TRUE(aLeft->ldata()->path.has_value());
    EXPECT_EQ(aLeft->shape().elements().size(), 3u);
}

TEST_F(Engraving_ParenthesesTests, crossStaffRoundtripPartialPasteAndLegacyReadCompat)
{
    // T1.7: Cross-staff .mscx roundtrip (zero duplicate <ParenGroup>), partial single-staff range
    // copy/paste + Undo, legacy 4.6/5.0/2.06 read-compat, and stateless Pid::ACCIDENTAL_BRACKET adapter.
    static const char* PIANO_XML
        =
            R"xml(<?xml version="1.0" encoding="UTF-8"?>
<museScore version="5.00">
  <Score>
    <Division>480</Division>
    <Part id="1">
      <Staff id="1"><StaffType group="pitched"><name>stdNormal</name></StaffType></Staff>
      <Staff id="2"><StaffType group="pitched"><name>stdNormal</name></StaffType></Staff>
      <trackName>Piano</trackName>
      <Instrument id="piano"><trackName>Piano</trackName></Instrument>
    </Part>
    <Staff id="1">
      <Measure>
        <voice>
          <TimeSig><sigN>4</sigN><sigD>4</sigD></TimeSig>
          <Chord>
            <durationType>quarter</durationType>
            <Note>
              <Accidental><subtype>accidentalSharp</subtype></Accidental>
              <pitch>73</pitch><tpc>21</tpc>
            </Note>
          </Chord>
          <Rest><durationType>quarter</durationType></Rest>
          <Rest><durationType>half</durationType></Rest>
        </voice>
      </Measure>
      <Measure>
        <voice>
          <Rest><durationType>measure</durationType><duration>4/4</duration></Rest>
        </voice>
      </Measure>
    </Staff>
    <Staff id="2">
      <Measure>
        <voice>
          <Clef><concertClefType>F</concertClefType><transposingClefType>F</transposingClefType></Clef>
          <TimeSig><sigN>4</sigN><sigD>4</sigD></TimeSig>
          <Chord><durationType>quarter</durationType><Note><pitch>48</pitch><tpc>14</tpc></Note></Chord>
          <Rest><durationType>quarter</durationType></Rest>
          <Rest><durationType>half</durationType></Rest>
        </voice>
      </Measure>
      <Measure>
        <voice>
          <Rest><durationType>measure</durationType><duration>4/4</duration></Rest>
        </voice>
      </Measure>
    </Staff>
  </Score>
</museScore>
)xml";

    std::unique_ptr<MasterScore> score(readXmlScore(PIANO_XML, u"t17_piano.mscx"));
    ASSERT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    Measure* m2 = m1->nextMeasure();
    ASSERT_TRUE(m1 && m2);
    Chord* chS0 = m1->findChord(Fraction(0, 1), 0);
    Chord* chS1 = m1->findChord(Fraction(0, 1), 4);
    ASSERT_TRUE(chS0 && chS1);
    Note* nS0 = chS0->notes().front();
    Note* nS1 = chS1->notes().front();
    Accidental* accS0 = nS0->accidental();
    ASSERT_TRUE(accS0);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Create cross-staff & accidental groups"),
                                             [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, { nS0, nS1 }, ParenthesisStyle::BRACKET);
        EditParentheses::addParenthesesToItems(tx, { accS0 }, ParenthesisStyle::PARENTHESIS);
    });

    // 1) Save & verify zero duplicate <ParenGroup> tags in saved XML, then reload
    const String tmpFile = u"t17_cross_roundtrip.mscx";
    ASSERT_TRUE(ScoreRW::saveScore(score.get(), tmpFile));
    muse::ByteArray savedBytes;
    ASSERT_TRUE(muse::io::File::readFile(tmpFile, savedBytes));
    const std::string savedXml(reinterpret_cast<const char*>(savedBytes.constData()), savedBytes.size());
    size_t parenGroupTagCount = 0;
    for (size_t pos = 0; (pos = savedXml.find("<ParenGroup>", pos)) != std::string::npos; pos += 12) {
        ++parenGroupTagCount;
    }
    EXPECT_EQ(parenGroupTagCount, 2u); // 1 cross-staff note group + 1 accidental group (NOT duplicated on staff 2)

    std::unique_ptr<MasterScore> reloaded(ScoreRW::readScore(tmpFile, /*isAbsolutePath*/ true));
    muse::io::File::remove(tmpFile);
    ASSERT_TRUE(reloaded);
    Measure* rm1 = reloaded->firstMeasure();
    Chord* rChS0 = rm1->findChord(Fraction(0, 1), 0);
    Chord* rChS1 = rm1->findChord(Fraction(0, 1), 4);
    ASSERT_TRUE(rChS0 && rChS1);
    const ParenthesisGroup* rCrossGrp = rChS0->notes().front()->elementParenthesisGroup();
    ASSERT_TRUE(rCrossGrp);
    EXPECT_EQ(rChS1->notes().front()->elementParenthesisGroup(), rCrossGrp);
    EXPECT_EQ(rCrossGrp->leftParen()->parenthesisStyle(), ParenthesisStyle::BRACKET);
    ASSERT_TRUE(rChS0->notes().front()->accidental()->elementParenthesisGroup());

    // 2) Partial single-staff range copy/paste of cross-staff group (staff 0 only -> measure 2 staff 0) + Undo
    score->deselectAll();
    score->select(m1, SelectType::RANGE, 0);
    muse::ByteArray clipData = score->selection().mimeData();
    ASSERT_FALSE(clipData.empty());

    score->deselectAll();
    score->select(m2, SelectType::RANGE, 0);
    bool pasted = false;
    score->transactionManager()->transaction(TranslatableString::untranslatable("Paste partial cross-staff range"),
                                             [&](Transaction& tx) {
        pasted = Paste::pasteStaffList(tx, score.get(), clipData);
    });
    EXPECT_TRUE(pasted);
    Chord* pastedCh = m2->findChord(m2->tick(), 0);
    ASSERT_TRUE(pastedCh && !pastedCh->notes().empty());
    const ParenthesisGroup* pastedNoteGrp = pastedCh->notes().front()->elementParenthesisGroup();
    ASSERT_TRUE(pastedNoteGrp && pastedNoteGrp->leftParen() && pastedNoteGrp->rightParen());
    EXPECT_EQ(pastedNoteGrp->size(), 1u);
    EXPECT_EQ(pastedNoteGrp->leftParen()->parenthesisStyle(), ParenthesisStyle::BRACKET);
    ASSERT_TRUE(pastedCh->notes().front()->accidental() && pastedCh->notes().front()->accidental()->elementParenthesisGroup());

    score->undoRedo(/*undo*/ true, nullptr);
    EXPECT_TRUE(m2->parenthesisGroups()->empty());

    // 3) Stateless Pid::ACCIDENTAL_BRACKET adapter (0 -> 1 -> 2 -> 0) + Undo/Redo symmetry
    score->transactionManager()->transaction(TranslatableString::untranslatable("Clear accS0 via adapter"), [&](Transaction&) {
        accS0->undoChangeProperty(Pid::ACCIDENTAL_BRACKET, int(AccidentalBracket::NONE));
    });
    EXPECT_EQ(accS0->getProperty(Pid::ACCIDENTAL_BRACKET).toInt(), int(AccidentalBracket::NONE));
    EXPECT_FALSE(accS0->hasParentheses());

    score->transactionManager()->transaction(TranslatableString::untranslatable("Set BRACKET via adapter"), [&](Transaction&) {
        accS0->undoChangeProperty(Pid::ACCIDENTAL_BRACKET, int(AccidentalBracket::BRACKET));
    });
    EXPECT_EQ(accS0->getProperty(Pid::ACCIDENTAL_BRACKET).toInt(), int(AccidentalBracket::BRACKET));
    EXPECT_EQ(accS0->parenthesisStyle(), ParenthesisStyle::BRACKET);

    score->undoRedo(/*undo*/ true, nullptr);
    EXPECT_EQ(accS0->getProperty(Pid::ACCIDENTAL_BRACKET).toInt(), int(AccidentalBracket::NONE));
    score->undoRedo(/*undo*/ false, nullptr);
    EXPECT_EQ(accS0->getProperty(Pid::ACCIDENTAL_BRACKET).toInt(), int(AccidentalBracket::BRACKET));

    // 4) Legacy 4.60 read-compat: <NoteParenGroup><NoteIdx> and <Accidental><bracket>1/2/3 (3=BRACE ignored)
    static const char* LEGACY_460_XML
        =
            R"xml(<?xml version="1.0" encoding="UTF-8"?>
<museScore version="4.60">
  <Score>
    <Division>480</Division>
    <Part id="1">
      <Staff id="1"><StaffType group="pitched"><name>stdNormal</name></StaffType></Staff>
      <trackName>Piano</trackName>
      <Instrument id="piano"><trackName>Piano</trackName></Instrument>
    </Part>
    <Staff id="1">
      <Measure>
        <voice>
          <TimeSig><sigN>4</sigN><sigD>4</sigD></TimeSig>
          <Chord>
            <durationType>quarter</durationType>
            <Note>
              <Accidental><bracket>1</bracket><subtype>accidentalSharp</subtype></Accidental>
              <pitch>61</pitch><tpc>21</tpc>
            </Note>
            <NoteParenGroup>
              <Parenthesis><horizontalDirection>left</horizontalDirection></Parenthesis>
              <Parenthesis><horizontalDirection>right</horizontalDirection></Parenthesis>
              <Notes><NoteIdx>0</NoteIdx></Notes>
            </NoteParenGroup>
          </Chord>
          <Chord>
            <durationType>quarter</durationType>
            <Note>
              <Accidental><bracket>2</bracket><subtype>accidentalFlat</subtype></Accidental>
              <pitch>70</pitch><tpc>12</tpc>
            </Note>
          </Chord>
          <Chord>
            <durationType>quarter</durationType>
            <Note>
              <Accidental><bracket>3</bracket><subtype>accidentalNatural</subtype><role>1</role></Accidental>
              <pitch>64</pitch><tpc>18</tpc>
            </Note>
          </Chord>
          <Rest><durationType>quarter</durationType></Rest>
        </voice>
      </Measure>
    </Staff>
  </Score>
</museScore>
)xml";

    std::unique_ptr<MasterScore> legacy460(readXmlScore(LEGACY_460_XML, u"t17_legacy460.mscx"));
    ASSERT_TRUE(legacy460);
    Measure* lm1 = legacy460->firstMeasure();
    Chord* lc0 = lm1->findChord(Fraction(0, 1), 0);
    Chord* lc1 = lm1->findChord(Fraction(1, 4), 0);
    Chord* lc2 = lm1->findChord(Fraction(2, 4), 0);
    ASSERT_TRUE(lc0 && lc1 && lc2);
    ASSERT_TRUE(lc0->notes().front()->accidental() && lc1->notes().front()->accidental() && lc2->notes().front()->accidental());
    EXPECT_TRUE(lc0->notes().front()->elementParenthesisGroup());
    EXPECT_EQ(lc0->notes().front()->accidental()->parenthesisStyle(), ParenthesisStyle::PARENTHESIS);
    EXPECT_EQ(lc1->notes().front()->accidental()->parenthesisStyle(), ParenthesisStyle::BRACKET);
    EXPECT_FALSE(lc2->notes().front()->accidental()->hasParentheses()); // legacy BRACE (3) ignored

    // 5) Legacy 2.06 read-compat: single-sided <Symbol>noteheadParenthesisLeft
    static const char* LEGACY_206_XML
        =
            R"xml(<?xml version="1.0" encoding="UTF-8"?>
<museScore version="2.06">
  <Score>
    <Division>480</Division>
    <Part>
      <Staff id="1"><StaffType group="pitched"><name>stdNormal</name></StaffType></Staff>
      <trackName>Piano</trackName>
      <Instrument><trackName>Piano</trackName></Instrument>
    </Part>
    <Staff id="1">
      <Measure number="1">
        <TimeSig><sigN>4</sigN><sigD>4</sigD></TimeSig>
        <Chord>
          <durationType>whole</durationType>
          <Note>
            <Symbol><name>noteheadParenthesisLeft</name></Symbol>
            <pitch>60</pitch><tpc>14</tpc>
          </Note>
        </Chord>
      </Measure>
    </Staff>
  </Score>
</museScore>
)xml";

    std::unique_ptr<MasterScore> legacy206(readXmlScore(LEGACY_206_XML, u"t17_legacy206.mscx"));
    ASSERT_TRUE(legacy206);
    Chord* l206Chord = legacy206->firstMeasure()->findChord(Fraction(0, 1), 0);
    ASSERT_TRUE(l206Chord && !l206Chord->notes().empty());
    EXPECT_EQ(l206Chord->notes().front()->parenthesesMode(), ParenthesesMode::LEFT);
}
// =========================================================================
// Block 2 Unit Tests (T2.1 - T2.4)
// =========================================================================

TEST_F(Engraving_ParenthesesTests, signatureAndBarLineParenthesesGroupingSmallParensAndKeySigHeight)
{
    // T2.1 Part 1: Courtesy repeat KeySig height fix, manual contiguous groups + auto-split,
    // Sid::smallParens across all 4 types, and outer TimeSig vector-only roundtrip.
    std::unique_ptr<MasterScore> scoreGuard(loadScore(u"single_staff.mscx"));
    MasterScore* score = scoreGuard.get();
    ASSERT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    Measure* m2 = m1 ? m1->nextMeasure() : nullptr;
    ASSERT_TRUE(m1 && m2);

    m1->setRepeatStart(true);
    m2->setRepeatEnd(true);
    score->invalidateRepeatList();
    score->style().set(Sid::showCourtesiesRepeats, true);
    score->style().set(Sid::useParensRepeatCourtesies, true);

    auto checkCourtesyEnclosesKeySig = [&](const KeySig* ks, const ParenthesisGroup* grp) {
        ASSERT_TRUE(ks && grp && grp->leftParen() && grp->rightParen());
        const RectF ksPage = ks->ldata()->bbox().translated(ks->pagePos());
        const RectF lPage = grp->leftParen()->ldata()->bbox().translated(grp->leftParen()->pagePos());
        const RectF rPage = grp->rightParen()->ldata()->bbox().translated(grp->rightParen()->pagePos());
        EXPECT_LE(lPage.top(), ksPage.top() + 0.05);
        EXPECT_GE(lPage.bottom(), ksPage.bottom() - 0.05);
        EXPECT_LE(rPage.top(), ksPage.top() + 0.05);
        EXPECT_GE(rPage.bottom(), ksPage.bottom() - 0.05);
        EXPECT_EQ(grp->leftParen()->matchingParenthesis(), grp->rightParen());
        EXPECT_EQ(grp->rightParen()->matchingParenthesis(), grp->leftParen());
    };

    // 1) Courtesy KeySig height fix: 1# (G major), 1b (F major), Bass-Clef + Db major (5b), and Clef + KeySig + TimeSig
    Segment* ksSeg = m2->getSegment(SegmentType::KeySig, m2->tick());
    KeySig* ksM2 = Factory::createKeySig(ksSeg);
    ksM2->setKey(Key::G);
    ksM2->setTrack(0);
    ksSeg->add(ksM2);
    score->staff(0)->setKey(m2->tick(), ksM2->keySigEvent());
    score->doLayout();

    Segment* ksAnn = m2->findSegmentR(SegmentType::KeySigRepeatAnnounce, m2->ticks());
    ASSERT_TRUE(ksAnn && ksAnn->element(0));
    KeySig* courtesyKsG = toKeySig(ksAnn->element(0));
    checkCourtesyEnclosesKeySig(courtesyKsG, courtesyKsG->elementParenthesisGroup());

    ksM2->setKey(Key::F);
    score->staff(0)->setKey(m2->tick(), ksM2->keySigEvent());
    score->doLayout();
    ksAnn = m2->findSegmentR(SegmentType::KeySigRepeatAnnounce, m2->ticks());
    ASSERT_TRUE(ksAnn && ksAnn->element(0));
    checkCourtesyEnclosesKeySig(toKeySig(ksAnn->element(0)), ksAnn->element(0)->elementParenthesisGroup());

    // Bass clef + 5 flats (low accidentals) + TimeSig (3-element group with KeySig in the middle)
    Segment* clefSeg2 = m2->getSegment(SegmentType::Clef, m2->tick());
    Clef* bassClef = Factory::createClef(clefSeg2);
    bassClef->setClefType(ClefType::F);
    bassClef->setTrack(0);
    clefSeg2->add(bassClef);
    score->staff(0)->setClef(bassClef);

    ksM2->setKey(Key::D_B);
    score->staff(0)->setKey(m2->tick(), ksM2->keySigEvent());
    score->doLayout();
    ksAnn = m2->findSegmentR(SegmentType::KeySigRepeatAnnounce, m2->ticks());
    Segment* clefAnn = m2->findSegmentR(SegmentType::ClefRepeatAnnounce, m2->ticks());
    ASSERT_TRUE(ksAnn && ksAnn->element(0) && clefAnn && clefAnn->element(0));
    const ParenthesisGroup* bassKsGrp = clefAnn->element(0)->elementParenthesisGroup();
    EXPECT_EQ(ksAnn->element(0)->elementParenthesisGroup(), bassKsGrp);
    checkCourtesyEnclosesKeySig(toKeySig(ksAnn->element(0)), bassKsGrp);

    Segment* tsSeg2 = m2->getSegment(SegmentType::TimeSig, m2->tick());
    TimeSig* tsM2 = Factory::createTimeSig(tsSeg2);
    tsM2->setSig(Fraction(3, 4));
    tsM2->setTrack(0);
    tsSeg2->add(tsM2);
    score->sigmap()->add(m2->tick().ticks(), SigEvent(Fraction(3, 4)));
    score->doLayout();

    clefAnn = m2->findSegmentR(SegmentType::ClefRepeatAnnounce, m2->ticks());
    ksAnn = m2->findSegmentR(SegmentType::KeySigRepeatAnnounce, m2->ticks());
    Segment* tsAnn = m2->findSegmentR(SegmentType::TimeSigRepeatAnnounce, m2->ticks());
    ASSERT_TRUE(clefAnn && ksAnn && tsAnn && clefAnn->element(0) && ksAnn->element(0) && tsAnn->element(0));
    const ParenthesisGroup* tripleCourtesyGrp = clefAnn->element(0)->elementParenthesisGroup();
    ASSERT_TRUE(tripleCourtesyGrp);
    EXPECT_EQ(ksAnn->element(0)->elementParenthesisGroup(), tripleCourtesyGrp);
    EXPECT_EQ(tsAnn->element(0)->elementParenthesisGroup(), tripleCourtesyGrp);
    checkCourtesyEnclosesKeySig(toKeySig(ksAnn->element(0)), tripleCourtesyGrp);

    // 2) Sid::smallParens applies uniformly to courtesy and manual parens on Clef, KeySig, TimeSig, BarLine
    const double courtesySmallH = tripleCourtesyGrp->leftParen()->ldata()->height();
    score->style().set(Sid::smallParens, false);
    score->doLayout();
    const double courtesyLargeH = tripleCourtesyGrp->leftParen()->ldata()->height();
    EXPECT_GT(courtesyLargeH, courtesySmallH);
    score->style().set(Sid::smallParens, true);
    score->doLayout();

    // 3) Manual contiguous grouping on m1 {Clef, TimeSig} (empty C-major KeySig in between is skipped;
    // StartRepeatBarLine follows TimeSig) + automatic split when KeySig becomes non-empty (D major)
    Segment* m1ClefSeg = m1->findSegmentR(SegmentType::HeaderClef, Fraction(0, 1));
    Segment* m1TsSeg = m1->findSegmentR(SegmentType::TimeSig, Fraction(0, 1));
    Segment* m1EndBlSeg = m1->findSegmentR(SegmentType::EndBarLine, m1->ticks());
    ASSERT_TRUE(m1ClefSeg && m1ClefSeg->element(0) && m1TsSeg && m1TsSeg->element(0) && m1EndBlSeg && m1EndBlSeg->element(0));
    Clef* m1Clef = toClef(m1ClefSeg->element(0));
    TimeSig* m1Ts = toTimeSig(m1TsSeg->element(0));
    BarLine* m1EndBl = toBarLine(m1EndBlSeg->element(0));

    score->transactionManager()->transaction(TranslatableString::untranslatable("Group Clef + TimeSig"), [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, { m1Clef, m1Ts }, ParenthesisStyle::BRACKET);
    });
    score->doLayout();
    const ParenthesisGroup* ctGrp = m1Clef->elementParenthesisGroup();
    ASSERT_TRUE(ctGrp && ctGrp->leftParen() && ctGrp->rightParen());
    EXPECT_EQ(m1Ts->elementParenthesisGroup(), ctGrp);
    EXPECT_EQ(ctGrp->size(), 2u);
    EXPECT_EQ(ctGrp->leftParen()->parenthesisStyle(), ParenthesisStyle::BRACKET);
    EXPECT_FALSE(ctGrp->leftParen()->supportsSmuflSymbol());
    EXPECT_EQ(ctGrp->leftParen()->ldata()->symId(), SymId::noSym);

    // Make m1's KeySig non-empty (D major) between HeaderClef and TimeSig -> validateAndSplitParenthesisGroups must split!
    Segment* m1KsSeg = m1->getSegment(SegmentType::KeySig, Fraction(0, 1));
    KeySig* m1Ks = m1KsSeg->element(0) ? toKeySig(m1KsSeg->element(0)) : nullptr;
    if (!m1Ks) {
        m1Ks = Factory::createKeySig(m1KsSeg);
        m1Ks->setTrack(0);
        m1KsSeg->add(m1Ks);
    }
    m1Ks->setKey(Key::D);
    score->staff(0)->setKey(Fraction(0, 1), m1Ks->keySigEvent());
    score->doLayout();

    const ParenthesisGroup* clefSplitGrp = m1Clef->elementParenthesisGroup();
    const ParenthesisGroup* tsSplitGrp = m1Ts->elementParenthesisGroup();
    ASSERT_TRUE(clefSplitGrp && tsSplitGrp);
    EXPECT_NE(clefSplitGrp, tsSplitGrp);
    EXPECT_EQ(clefSplitGrp->size(), 1u);
    EXPECT_EQ(tsSplitGrp->size(), 1u);
    EXPECT_FALSE(m1Ks->elementParenthesisGroup());

    // Selecting non-contiguous {m1Clef, m1Ts} (skipping non-empty D-major m1Ks) keeps them in separate groups;
    // selecting contiguous {m1Clef, m1Ks, m1Ts} merges into a 3-element group
    score->transactionManager()->transaction(TranslatableString::untranslatable("Non-contiguous across KeySig"), [&](Transaction& tx) {
        EditParentheses::removeParenthesesFromItems(tx, { m1Clef, m1Ts });
        EditParentheses::addParenthesesToItems(tx, { m1Clef, m1Ts }, ParenthesisStyle::BRACKET);
    });
    score->doLayout();
    ASSERT_TRUE(m1Clef->elementParenthesisGroup() && m1Ts->elementParenthesisGroup());
    EXPECT_NE(m1Clef->elementParenthesisGroup(), m1Ts->elementParenthesisGroup());

    score->transactionManager()->transaction(TranslatableString::untranslatable("Group Clef + KeySig + TimeSig"), [&](Transaction& tx) {
        EditParentheses::removeParenthesesFromItems(tx, { m1Clef, m1Ts });
        EditParentheses::addParenthesesToItems(tx, { m1Clef, m1Ks, m1Ts }, ParenthesisStyle::PARENTHESIS);
        EditParentheses::addParenthesesToItems(tx, { m1EndBl }, ParenthesisStyle::BRACKET);
    });
    score->doLayout();

    const ParenthesisGroup* m1AllGrp = m1Clef->elementParenthesisGroup();
    const ParenthesisGroup* blGrp = m1EndBl->elementParenthesisGroup();
    ASSERT_TRUE(m1AllGrp && blGrp && m1AllGrp->leftParen() && m1AllGrp->rightParen() && blGrp->leftParen() && blGrp->rightParen());
    EXPECT_EQ(m1Ks->elementParenthesisGroup(), m1AllGrp);
    EXPECT_EQ(m1Ts->elementParenthesisGroup(), m1AllGrp);
    EXPECT_EQ(m1AllGrp->size(), 3u);
    EXPECT_LT(m1AllGrp->leftParen()->pagePos().x(), m1Clef->pagePos().x());
    EXPECT_GT(m1AllGrp->rightParen()->pagePos().x(), m1Ts->pagePos().x());

    // Sid::smallParens also controls manual BarLine + signature group height
    const double blSmallH = blGrp->leftParen()->ldata()->height();
    const double manualSigSmallH = m1AllGrp->leftParen()->ldata()->height();
    score->style().set(Sid::smallParens, false);
    score->doLayout();
    EXPECT_GT(blGrp->leftParen()->ldata()->height(), blSmallH);
    EXPECT_GT(m1AllGrp->leftParen()->ldata()->height(), manualSigSmallH);

    // 4) Single outer TimeSig paren: always vector (ignores Sid::parenthesisTimeSigUseSmuflSym) & survives .mscx roundtrip
    score->style().set(Sid::parenthesisTimeSigUseSmuflSym, true);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Add outer TimeSig paren"), [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, { tsM2 }, ParenthesisStyle::PARENTHESIS);
    });
    score->doLayout();
    const ParenthesisGroup* tsM2Grp = tsM2->elementParenthesisGroup();
    ASSERT_TRUE(tsM2Grp && tsM2Grp->leftParen() && tsM2Grp->rightParen());
    EXPECT_FALSE(tsM2Grp->leftParen()->supportsSmuflSymbol());
    EXPECT_EQ(tsM2Grp->leftParen()->ldata()->symId(), SymId::noSym);
    ASSERT_TRUE(tsM2Grp->leftParen()->ldata()->path.has_value());

    const String tmpFile = u"t21_signatures_barline_roundtrip.mscx";
    ASSERT_TRUE(ScoreRW::saveScore(score, tmpFile));
    std::unique_ptr<MasterScore> reloaded(ScoreRW::readScore(tmpFile, /*isAbsolutePath*/ true));
    muse::io::File::remove(tmpFile);
    ASSERT_TRUE(reloaded);

    Measure* rm1 = reloaded->firstMeasure();
    Measure* rm2 = rm1 ? rm1->nextMeasure() : nullptr;
    ASSERT_TRUE(rm1 && rm2);
    Clef* rClef = toClef(rm1->findSegmentR(SegmentType::HeaderClef, Fraction(0, 1))->element(0));
    KeySig* rKs = toKeySig(rm1->findSegmentR(SegmentType::KeySig, Fraction(0, 1))->element(0));
    TimeSig* rTs1 = toTimeSig(rm1->findSegmentR(SegmentType::TimeSig, Fraction(0, 1))->element(0));
    BarLine* rBl = toBarLine(rm1->findSegmentR(SegmentType::EndBarLine, rm1->ticks())->element(0));
    TimeSig* rTs2 = toTimeSig(rm2->findSegmentR(SegmentType::TimeSig, Fraction(0, 1))->element(0));
    ASSERT_TRUE(rClef && rKs && rTs1 && rBl && rTs2);

    const ParenthesisGroup* rAllGrp = rClef->elementParenthesisGroup();
    ASSERT_TRUE(rAllGrp);
    EXPECT_EQ(rKs->elementParenthesisGroup(), rAllGrp);
    EXPECT_EQ(rTs1->elementParenthesisGroup(), rAllGrp);
    ASSERT_TRUE(rBl->elementParenthesisGroup() && rBl->elementParenthesisGroup()->leftParen());
    EXPECT_EQ(rBl->elementParenthesisGroup()->leftParen()->parenthesisStyle(), ParenthesisStyle::BRACKET);
    ASSERT_TRUE(rTs2->elementParenthesisGroup() && rTs2->elementParenthesisGroup()->leftParen());
    EXPECT_EQ(rTs2->elementParenthesisGroup()->leftParen()->ldata()->symId(), SymId::noSym);
}

TEST_F(Engraving_ParenthesesTests, timeSigInternalParenthesesSmuflEditingAndRoundtrip)
{
    // T2.1 Part 2: Internal TimeSig parentheses ((3+2)/8, 3+(2)/8, 4/(4), [3+2]/8)
    std::unique_ptr<MasterScore> scoreGuard(loadScore(u"single_staff.mscx"));
    MasterScore* score = scoreGuard.get();
    ASSERT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    Segment* tsSeg = m1 ? m1->findSegmentR(SegmentType::TimeSig, Fraction(0, 1)) : nullptr;
    ASSERT_TRUE(tsSeg && tsSeg->element(0));
    TimeSig* ts = toTimeSig(tsSeg->element(0));

    // 1) Default SMuFL mode (Sid::parenthesisTimeSigUseSmuflSym == true) on (3+2)/8
    ts->setSig(Fraction(5, 8));
    ts->setNumeratorString(u"(3+2)");
    ts->setDenominatorString(u"8");
    score->doLayout();

    ASSERT_EQ(ts->internalParentheses()->size(), 2u);
    Parenthesis* left = ts->internalParentheses()->items()[0].paren;
    Parenthesis* right = ts->internalParentheses()->items()[1].paren;
    ASSERT_TRUE(left && right);
    EXPECT_TRUE(left->isInternalParenthesis());
    EXPECT_TRUE(left->supportsSmuflSymbol());
    EXPECT_TRUE(left->useSmuflSymbol());
    EXPECT_EQ(left->matchingParenthesis(), right);
    EXPECT_EQ(right->matchingParenthesis(), left);
    EXPECT_EQ(left->ldata()->symId(), SymId::timeSigParensLeftSmall);
    EXPECT_EQ(right->ldata()->symId(), SymId::timeSigParensRightSmall);
    EXPECT_FALSE(left->ldata()->path.has_value());

    // Verify scanElements discovers internal parens
    std::vector<EngravingItem*> scanned;
    ts->scanElements([&](EngravingItem* el) { scanned.push_back(el); });
    EXPECT_TRUE(muse::contains(scanned, static_cast<EngravingItem*>(left)));
    EXPECT_TRUE(muse::contains(scanned, static_cast<EngravingItem*>(right)));

    // Verify Sid::smallParens does NOT affect internal TimeSig parens
    const double hSmallTrue = left->ldata()->bbox().height();
    score->style().set(Sid::smallParens, false);
    score->doLayout();
    EXPECT_NEAR(left->ldata()->bbox().height(), hSmallTrue, 1e-5);
    score->style().set(Sid::smallParens, true);
    score->doLayout();

    // Verify Sid::parenthesisTimeSigSmuflPadding controls spacing
    const double gapDefault = right->ldata()->bbox().translated(right->pos()).left()
                              - left->ldata()->bbox().translated(left->pos()).right();
    score->style().set(Sid::parenthesisTimeSigSmuflPadding, 0.5_sp);
    score->doLayout();
    const double gapWide = right->ldata()->bbox().translated(right->pos()).left()
                           - left->ldata()->bbox().translated(left->pos()).right();
    EXPECT_GT(gapWide, gapDefault + 0.3 * left->spatium());
    score->style().set(Sid::parenthesisTimeSigSmuflPadding, 0.2_sp);
    score->doLayout();

    // Verify symmetric x-y SMuFL scaling on vertical extension + centered BBox grips
    const RectF baseBbox = left->ldata()->bbox();
    const double baseScale = left->ldata()->symScale();
    left->setTopExtension(0.4_sp);
    left->setBottomExtension(0.4_sp);
    score->doLayout();
    const RectF extBbox = left->ldata()->bbox();
    EXPECT_EQ(left->ldata()->symId(), SymId::timeSigParensLeftSmall);
    EXPECT_GT(left->ldata()->symScale(), baseScale);
    EXPECT_NEAR(extBbox.width() / baseBbox.width(), extBbox.height() / baseBbox.height(), 1e-4);

    EditData ed;
    const std::vector<PointF> grips = left->gripsPositions(ed);
    ASSERT_EQ(grips.size(), 3u);
    const PointF lpp = left->pagePos();
    EXPECT_NEAR(grips[0].x(), lpp.x() + extBbox.center().x(), 1e-4);
    EXPECT_NEAR(grips[0].y(), lpp.y() + extBbox.top(), 1e-4);
    EXPECT_NEAR(grips[1].x(), lpp.x() + extBbox.center().x(), 1e-4);
    EXPECT_NEAR(grips[1].y(), lpp.y() + extBbox.bottom(), 1e-4);
    EXPECT_NEAR(grips[2].x(), lpp.x() + extBbox.center().x(), 1e-4);
    EXPECT_NEAR(grips[2].y(), lpp.y() + extBbox.center().y(), 1e-4);

    // Verify curColor: glows with selected host, own color on direct selection + partner tint
    rendering::PaintOptions opt;
    score->deselectAll();
    const Color normalCol = left->curColor(opt);
    score->select(ts);
    EXPECT_EQ(left->curColor(opt), ts->curColor(opt));
    EXPECT_NE(left->curColor(opt), normalCol);
    score->deselectAll();
    score->select(left);
    EXPECT_EQ(left->curColor(opt), left->EngravingItem::curColor(opt));
    EXPECT_NE(left->curColor(opt), normalCol);
    EXPECT_NE(right->curColor(opt), normalCol);
    EXPECT_NE(right->curColor(opt), left->curColor(opt));
    score->deselectAll();

    // Vector mode when useSmuflSymbol == false
    left->setUseSmuflSymbol(false);
    left->setPropertyFlags(Pid::PARENTHESIS_USE_SMUFL_SYMBOL, PropertyFlags::UNSTYLED);
    right->setUseSmuflSymbol(false);
    right->setPropertyFlags(Pid::PARENTHESIS_USE_SMUFL_SYMBOL, PropertyFlags::UNSTYLED);
    score->doLayout();
    EXPECT_EQ(left->ldata()->symId(), SymId::noSym);
    ASSERT_TRUE(left->ldata()->path.has_value());
    EXPECT_FALSE(left->ldata()->path.value().isEmpty());

    // Restore styled defaults before verifying [3+2]/8 SMuFL tokens and zero-XML hygiene
    left->setTopExtension(0.0_sp);
    left->setBottomExtension(0.0_sp);
    left->setPropertyFlags(Pid::PARENTHESIS_USE_SMUFL_SYMBOL, PropertyFlags::STYLED);
    left->styleChanged();
    right->setPropertyFlags(Pid::PARENTHESIS_USE_SMUFL_SYMBOL, PropertyFlags::STYLED);
    right->styleChanged();

    // 2) Square bracket internal tokens [3+2]/8 in SMuFL mode
    ts->setNumeratorString(u"[3+2]");
    score->doLayout();
    ASSERT_EQ(ts->internalParentheses()->size(), 2u);
    EXPECT_EQ(ts->internalParentheses()->items()[0].paren->parenthesisStyle(), ParenthesisStyle::BRACKET);
    EXPECT_EQ(ts->internalParentheses()->items()[0].paren->ldata()->symId(), SymId::timeSigBracketLeftSmall);
    EXPECT_EQ(ts->internalParentheses()->items()[1].paren->ldata()->symId(), SymId::timeSigBracketRightSmall);

    // 3) XML hygiene: unmodified internal parens emit ZERO <InternalParenthesis> XML; overrides roundtrip
    {
        ts->setNumeratorString(u"(3+2)");
        ts->setDenominatorString(u"(8)");
        score->doLayout();
        const String cleanFile = u"t21_ts_internal_clean.mscx";
        ASSERT_TRUE(ScoreRW::saveScore(score, cleanFile));
        muse::ByteArray xmlBytes;
        ASSERT_TRUE(muse::io::File::readFile(cleanFile, xmlBytes));
        muse::io::File::remove(cleanFile);
        const std::string xmlStr(reinterpret_cast<const char*>(xmlBytes.constData()), xmlBytes.size());
        EXPECT_EQ(xmlStr.find("<InternalParenthesis"), std::string::npos);
    }

    {
        Parenthesis* p0 = ts->internalParentheses()->items()[0].paren;
        Parenthesis* p1 = ts->internalParentheses()->items()[1].paren;
        p0->setParenthesisStyle(ParenthesisStyle::BRACKET);
        p0->setPropertyFlags(Pid::PARENTHESIS_STYLE, PropertyFlags::UNSTYLED);
        p0->setTopExtension(0.35_sp);
        p0->setUseSmuflSymbol(false);
        p0->setPropertyFlags(Pid::PARENTHESIS_USE_SMUFL_SYMBOL, PropertyFlags::UNSTYLED);
        p1->setOffset(PointF(2.0, -1.0));
        score->doLayout();

        const String modFile = u"t21_ts_internal_overrides.mscx";
        ASSERT_TRUE(ScoreRW::saveScore(score, modFile));
        std::unique_ptr<MasterScore> reloaded(ScoreRW::readScore(modFile, /*isAbsolutePath*/ true));
        muse::io::File::remove(modFile);
        ASSERT_TRUE(reloaded);

        TimeSig* rTs = toTimeSig(reloaded->firstMeasure()->findSegmentR(SegmentType::TimeSig, Fraction(0, 1))->element(0));
        ASSERT_TRUE(rTs);
        ASSERT_EQ(rTs->internalParentheses()->size(), 4u);
        Parenthesis* rp0 = rTs->internalParentheses()->items()[0].paren;
        Parenthesis* rp1 = rTs->internalParentheses()->items()[1].paren;
        EXPECT_EQ(rp0->parenthesisStyle(), ParenthesisStyle::BRACKET);
        EXPECT_EQ(rp0->topExtension(), 0.35_sp);
        EXPECT_FALSE(rp0->useSmuflSymbol());
        EXPECT_NEAR(rp1->offset().x(), 2.0, 1e-4);
        EXPECT_NEAR(rp1->offset().y(), -1.0, 1e-4);
    }

    // 4) Interactive deletion updates numeratorString / denominatorString + Undo / Redo (synced & isolated)
    ts->setNumeratorString(u"(3+2)");
    ts->setDenominatorString(u"(8)");
    score->doLayout();
    ASSERT_EQ(ts->internalParentheses()->size(), 4u);

    // Synced pair deletion in numerator: (3+2) -> 3+2
    score->transactionManager()->transaction(TranslatableString::untranslatable("Delete synced TS numerator parens"), [&](Transaction&) {
        score->deleteItem(ts->internalParentheses()->items()[0].paren);
    });
    EXPECT_EQ(ts->numeratorString(), u"3+2");
    EXPECT_EQ(ts->denominatorString(), u"(8)");
    ASSERT_EQ(ts->internalParentheses()->size(), 2u);

    // Undo restores (3+2), Redo removes again
    score->undoRedo(/*undo*/ true, nullptr);
    EXPECT_EQ(ts->numeratorString(), u"(3+2)");
    ASSERT_EQ(ts->internalParentheses()->size(), 4u);
    score->undoRedo(/*undo*/ false, nullptr);
    EXPECT_EQ(ts->numeratorString(), u"3+2");

    // Synced pair deletion in denominator: (8) -> 8
    score->transactionManager()->transaction(TranslatableString::untranslatable("Delete synced TS denom parens"), [&](Transaction&) {
        score->deleteItem(ts->internalParentheses()->items()[0].paren);
    });
    EXPECT_EQ(ts->denominatorString(), u"8");
    EXPECT_EQ(ts->internalParentheses()->size(), 0u);

    // Isolated single-side delete on 3+(2) -> 3+2) + Undo restores 3+(2)
    ts->setNumeratorString(u"3+(2)");
    score->doLayout();
    ASSERT_EQ(ts->internalParentheses()->size(), 2u);
    Parenthesis* singleLeft = ts->internalParentheses()->items()[0].paren;
    score->select(singleLeft);
    score->selection().setParenthesisIsolated(singleLeft, true);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Delete isolated TS paren"), [&](Transaction&) {
        score->deleteItem(singleLeft);
    });
    EXPECT_EQ(ts->numeratorString(), u"3+2)");
    ASSERT_EQ(ts->internalParentheses()->size(), 1u);

    score->undoRedo(/*undo*/ true, nullptr);
    EXPECT_EQ(ts->numeratorString(), u"3+(2)");
    ASSERT_EQ(ts->internalParentheses()->size(), 2u);
}

TEST_F(Engraving_ParenthesesTests, harmonyOuterBracketsAndInteractiveInternalParentheses)
{
    // T2.2: Outer [C7] / (C7) vector-only + syntaxOnly non-mutation;
    // internal C7(b9), nested C7(#11(#13)), polychord C(add9)|G(#11): SMuFL, padding, grips,
    // scanElements, curColor, delete -> text update + Undo/Redo, XML hygiene & override roundtrip.
    std::unique_ptr<MasterScore> scoreGuard(loadScore(u"single_staff.mscx"));
    MasterScore* score = scoreGuard.get();
    ASSERT_TRUE(score);

    Segment* seg = score->firstMeasure()->findSegment(SegmentType::ChordRest, Fraction(0, 1));
    ASSERT_TRUE(seg);

    // 1) Outer [C7] bracket syntax + syntaxOnly non-mutation
    Harmony* hOuter = Factory::createHarmony(seg);
    hOuter->setTrack(0);
    hOuter->setHarmony(u"C7");
    seg->add(hOuter);
    score->doLayout();
    ASSERT_FALSE(hOuter->leftParen() || hOuter->rightParen());

    // Live-typing syntaxOnly check (Harmony::edit) must NOT mutate DOM outer parentheses before endEdit
    {
        EditData liveEd;
        hOuter->startEdit(liveEd);
        liveEd.key = Key_Home;
        hOuter->edit(liveEd);
        liveEd.key = Key_ParenLeft;
        liveEd.s = u"(";
        hOuter->edit(liveEd);
        EXPECT_FALSE(hOuter->leftParen() || hOuter->rightParen());
        hOuter->endEdit(liveEd);
    }

    // Square bracket outer syntax parses as BRACKET and formats back as [C7]
    hOuter->setHarmony(u"[C7]");
    score->style().set(Sid::harmonyParenUseSmuflSym, true);
    score->doLayout();
    ASSERT_TRUE(hOuter->leftParen() && hOuter->rightParen());
    EXPECT_EQ(hOuter->leftParen()->parenthesisStyle(), ParenthesisStyle::BRACKET);
    EXPECT_EQ(hOuter->rightParen()->parenthesisStyle(), ParenthesisStyle::BRACKET);
    EXPECT_FALSE(hOuter->leftParen()->supportsSmuflSymbol());
    EXPECT_EQ(hOuter->leftParen()->ldata()->symId(), SymId::noSym);
    EXPECT_EQ(hOuter->harmonyName(), u"[C7]");
    EXPECT_EQ(hOuter->displayText(), u"C7");

    // 2) Internal parens on C7(b9): default false -> vector; true -> SMuFL + padding + symmetric scaling + centered grips
    score->style().set(Sid::harmonyParenUseSmuflSym, false);
    Harmony* hInt = Factory::createHarmony(seg);
    hInt->setTrack(0);
    hInt->setHarmony(u"C7(b9)");
    seg->add(hInt);
    score->doLayout();

    ASSERT_EQ(hInt->internalParentheses()->size(), 2u);
    Parenthesis* iLeft = hInt->internalParentheses()->items()[0].paren;
    Parenthesis* iRight = hInt->internalParentheses()->items()[1].paren;
    ASSERT_TRUE(iLeft && iRight);
    EXPECT_TRUE(iLeft->isInternalParenthesis());
    EXPECT_TRUE(iLeft->supportsSmuflSymbol());
    EXPECT_FALSE(iLeft->useSmuflSymbol());
    EXPECT_EQ(iLeft->matchingParenthesis(), iRight);
    EXPECT_EQ(iLeft->ldata()->symId(), SymId::noSym);
    ASSERT_TRUE(iLeft->ldata()->path.has_value());

    // Enable SMuFL via local Pid::PARENTHESIS_USE_SMUFL_SYMBOL (pair-synced)
    score->transactionManager()->transaction(TranslatableString::untranslatable("Enable internal Harmony SMuFL"), [&](Transaction&) {
        iLeft->undoChangeProperty(Pid::PARENTHESIS_USE_SMUFL_SYMBOL, true, PropertyFlags::UNSTYLED);
    });
    score->doLayout();
    EXPECT_TRUE(iLeft->useSmuflSymbol() && iRight->useSmuflSymbol());
    EXPECT_EQ(iLeft->ldata()->symId(), SymId::csymParensLeftTall);
    EXPECT_EQ(iRight->ldata()->symId(), SymId::csymParensRightTall);
    EXPECT_FALSE(iLeft->ldata()->path.has_value());

    // Sid::harmonyParenSmuflPadding controls horizontal spacing
    const double gapDefault = iRight->ldata()->bbox().translated(iRight->pos()).left()
                              - iLeft->ldata()->bbox().translated(iLeft->pos()).right();
    score->style().set(Sid::harmonyParenSmuflPadding, 0.5_sp);
    score->doLayout();
    const double gapWide = iRight->ldata()->bbox().translated(iRight->pos()).left()
                           - iLeft->ldata()->bbox().translated(iLeft->pos()).right();
    EXPECT_GT(gapWide, gapDefault + 0.3 * iLeft->spatium());
    score->style().set(Sid::harmonyParenSmuflPadding, 0.2_sp);
    score->doLayout();

    // Vertical extension scales SMuFL x-y symmetrically (no silent fallback) + centered BBox grips
    const RectF baseBbox = iLeft->ldata()->bbox();
    const double baseScale = iLeft->ldata()->symScale();
    iLeft->setTopExtension(0.4_sp);
    iLeft->setBottomExtension(0.4_sp);
    score->doLayout();
    const RectF extBbox = iLeft->ldata()->bbox();
    EXPECT_EQ(iLeft->ldata()->symId(), SymId::csymParensLeftTall);
    EXPECT_GT(iLeft->ldata()->symScale(), baseScale);
    EXPECT_NEAR(extBbox.width() / baseBbox.width(), extBbox.height() / baseBbox.height(), 1e-4);

    EditData ed;
    const std::vector<PointF> grips = iLeft->gripsPositions(ed);
    ASSERT_EQ(grips.size(), 3u);
    const PointF pp = iLeft->pagePos();
    EXPECT_NEAR(grips[0].x(), pp.x() + extBbox.center().x(), 1e-4);
    EXPECT_NEAR(grips[0].y(), pp.y() + extBbox.top(), 1e-4);
    EXPECT_NEAR(grips[1].x(), pp.x() + extBbox.center().x(), 1e-4);
    EXPECT_NEAR(grips[1].y(), pp.y() + extBbox.bottom(), 1e-4);
    EXPECT_NEAR(grips[2].x(), pp.x() + extBbox.center().x(), 1e-4);
    EXPECT_NEAR(grips[2].y(), pp.y() + extBbox.center().y(), 1e-4);

    // scanElements + curColor (host selection glow vs direct selection & partner tint)
    std::vector<EngravingItem*> scanned;
    hInt->scanElements([&](EngravingItem* el) { scanned.push_back(el); });
    EXPECT_TRUE(muse::contains(scanned, static_cast<EngravingItem*>(iLeft)));
    EXPECT_TRUE(muse::contains(scanned, static_cast<EngravingItem*>(iRight)));

    rendering::PaintOptions opt;
    score->deselectAll();
    const Color normalCol = iLeft->curColor(opt);
    score->select(hInt);
    EXPECT_EQ(iLeft->curColor(opt), hInt->curColor(opt));
    EXPECT_NE(iLeft->curColor(opt), normalCol);
    score->deselectAll();
    score->select(iLeft);
    EXPECT_EQ(iLeft->curColor(opt), iLeft->EngravingItem::curColor(opt));
    EXPECT_NE(iLeft->curColor(opt), normalCol);
    EXPECT_NE(iRight->curColor(opt), normalCol);
    EXPECT_NE(iRight->curColor(opt), iLeft->curColor(opt));
    score->deselectAll();

    // 3) Nested parens C7(#11(#13)) + Polychord C(add9)|G(#11)
    Measure* m2 = score->firstMeasure()->nextMeasure();
    Segment* seg2 = m2 ? m2->findSegment(SegmentType::ChordRest, m2->tick()) : nullptr;
    ASSERT_TRUE(seg2);

    Harmony* hNested = Factory::createHarmony(seg2);
    hNested->setTrack(0);
    hNested->setHarmony(u"C7(#11(#13))");
    seg2->add(hNested);

    Harmony* hPoly = Factory::createHarmony(seg2);
    hPoly->setTrack(0);
    hPoly->setHarmony(u"C(add9)|G(#11)");
    seg2->add(hPoly);
    score->doLayout();

    ASSERT_EQ(hNested->internalParentheses()->size(), 4u);
    EXPECT_EQ(hNested->internalParentheses()->items()[0].paren->matchingParenthesis(),
              hNested->internalParentheses()->items()[3].paren);
    EXPECT_EQ(hNested->internalParentheses()->items()[1].paren->matchingParenthesis(),
              hNested->internalParentheses()->items()[2].paren);

    ASSERT_TRUE(hPoly->isPolychord());
    ASSERT_EQ(hPoly->internalParentheses()->size(), 4u);
    Parenthesis* polyTop = hPoly->internalParentheses()->items()[0].paren;
    Parenthesis* polyBot = hPoly->internalParentheses()->items()[2].paren;
    EXPECT_NE(polyTop->pos().y(), polyBot->pos().y());

    // 4) XML hygiene & override roundtrip: unmodified emits ZERO <InternalParenthesis>, overrides survive reload
    {
        const String tmpFile = u"t22_harmony_roundtrip.mscx";
        // hInt has overrides (SMuFL true + topExtension 0.4_sp + BRACKET + offset + unsync)
        iLeft->setParenthesisStyle(ParenthesisStyle::BRACKET);
        iLeft->setPropertyFlags(Pid::PARENTHESIS_STYLE, PropertyFlags::UNSTYLED);
        iLeft->setSyncPair(false);
        iRight->setOffset(PointF(1.5, -0.5));
        score->doLayout();

        ASSERT_TRUE(ScoreRW::saveScore(score, tmpFile));
        muse::ByteArray xmlBytes;
        ASSERT_TRUE(muse::io::File::readFile(tmpFile, xmlBytes));
        const std::string xmlStr(reinterpret_cast<const char*>(xmlBytes.constData()), xmlBytes.size());
        // Only hInt has overrides (not hNested / hPoly) -> exactly 2 <InternalParenthesis entries
        size_t countTags = 0;
        for (size_t pos = xmlStr.find("<InternalParenthesis"); pos != std::string::npos;
             pos = xmlStr.find("<InternalParenthesis", pos + 1)) {
            ++countTags;
        }
        EXPECT_EQ(countTags, 2u);

        std::unique_ptr<MasterScore> reloaded(ScoreRW::readScore(tmpFile, /*isAbsolutePath*/ true));
        muse::io::File::remove(tmpFile);
        ASSERT_TRUE(reloaded);

        Harmony* rOuter = nullptr;
        Harmony* rInt = nullptr;
        for (EngravingItem* el : reloaded->firstMeasure()->findSegment(SegmentType::ChordRest, Fraction(0, 1))->annotations()) {
            if (el->isHarmony()) {
                Harmony* hh = toHarmony(el);
                if (hh->leftParen()) {
                    rOuter = hh;
                } else {
                    rInt = hh;
                }
            }
        }
        ASSERT_TRUE(rOuter && rInt);
        EXPECT_EQ(rOuter->leftParen()->parenthesisStyle(), ParenthesisStyle::BRACKET);
        EXPECT_EQ(rOuter->harmonyName(), u"[C7]");
        ASSERT_EQ(rInt->internalParentheses()->size(), 2u);
        Parenthesis* ri0 = rInt->internalParentheses()->items()[0].paren;
        Parenthesis* ri1 = rInt->internalParentheses()->items()[1].paren;
        EXPECT_EQ(ri0->parenthesisStyle(), ParenthesisStyle::BRACKET);
        EXPECT_EQ(ri0->topExtension(), 0.4_sp);
        EXPECT_TRUE(ri0->useSmuflSymbol());
        EXPECT_FALSE(ri0->syncPair());
        EXPECT_NEAR(ri1->offset().x(), 1.5, 1e-4);
        EXPECT_NEAR(ri1->offset().y(), -0.5, 1e-4);
    }

    // 5) Interactive deletion updates Harmony text + Undo/Redo (synced pair and isolated single side)
    iLeft->setSyncPair(true);
    iRight->setSyncPair(true);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Delete synced Harmony internal parens"),
                                             [&](Transaction&) {
        score->deleteItem(iLeft);
    });
    EXPECT_EQ(hInt->harmonyName(), u"C7b9");
    EXPECT_EQ(hInt->internalParentheses()->size(), 0u);

    score->undoRedo(/*undo*/ true, nullptr);
    EXPECT_EQ(hInt->harmonyName(), u"C7(b9)");
    ASSERT_EQ(hInt->internalParentheses()->size(), 2u);

    score->undoRedo(/*undo*/ false, nullptr);
    EXPECT_EQ(hInt->harmonyName(), u"C7b9");
    score->undoRedo(/*undo*/ true, nullptr);
    ASSERT_EQ(hInt->internalParentheses()->size(), 2u);

    // Isolated single-side delete on C7(b9): removing '(' leaves trailing ')' which parses as outer right paren
    Parenthesis* isoLeft = hInt->internalParentheses()->items()[0].paren;
    score->select(isoLeft);
    score->selection().setParenthesisIsolated(isoLeft, true);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Delete isolated Harmony internal paren"),
                                             [&](Transaction&) {
        score->deleteItem(isoLeft);
    });
    EXPECT_EQ(hInt->harmonyName(), u"C7b9)");
    EXPECT_TRUE(hInt->rightParen() && !hInt->leftParen());

    score->undoRedo(/*undo*/ true, nullptr);
    EXPECT_EQ(hInt->harmonyName(), u"C7(b9)");
    ASSERT_EQ(hInt->internalParentheses()->size(), 2u);

    // Isolated single-side delete on C7(b9)/G: removing '(' keeps ')' as an unmatched internal paren
    hInt->setHarmony(u"C7(b9)/G");
    score->doLayout();
    ASSERT_EQ(hInt->internalParentheses()->size(), 2u);
    Parenthesis* isoMidLeft = hInt->internalParentheses()->items()[0].paren;
    score->select(isoMidLeft);
    score->selection().setParenthesisIsolated(isoMidLeft, true);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Delete isolated mid Harmony internal paren"),
                                             [&](Transaction&) {
        score->deleteItem(isoMidLeft);
    });
    EXPECT_EQ(hInt->harmonyName(), u"C7b9)/G");
    ASSERT_EQ(hInt->internalParentheses()->size(), 1u);

    score->undoRedo(/*undo*/ true, nullptr);
    EXPECT_EQ(hInt->harmonyName(), u"C7(b9)/G");
    ASSERT_EQ(hInt->internalParentheses()->size(), 2u);
}

TEST_F(Engraving_ParenthesesTests, fretDiagramParenthesesLayoutAndFBoxSupport)
{
    // T2.3: FretDiagram full bounds (markers, fretOffset, fingerings), tightened top without markers,
    // excludes embedded Harmony, independent non-overlapping parens on both, ignores SMuFL, FBox layout.
    std::unique_ptr<MasterScore> scoreGuard(loadScore(u"single_staff.mscx"));
    MasterScore* score = scoreGuard.get();
    ASSERT_TRUE(score);

    Segment* seg = score->firstMeasure()->findSegment(SegmentType::ChordRest, Fraction(0, 1));
    ASSERT_TRUE(seg);

    FretDiagram* fd = Factory::createFretDiagram(seg);
    fd->setTrack(0);
    fd->setDot(1, 2);
    fd->setDot(2, 3);
    fd->setDot(3, 1);
    fd->setMarker(0, FretMarkerType::CROSS);
    fd->setMarker(5, FretMarkerType::CIRCLE);
    fd->setFretOffset(3);
    fd->setShowFingering(true);
    fd->setFingering({ 0, 2, 3, 1, 0, 0 });
    fd->setHarmony(u"C7");
    seg->add(fd);
    ASSERT_TRUE(fd->harmony());

    // Style check: FretDiagram ignores Sid::harmonyParenUseSmuflSym and follows Sid::parenthesisStyleChordSymbolsAndFretboards
    score->style().set(Sid::harmonyParenUseSmuflSym, true);
    score->style().set(Sid::parenthesisStyleChordSymbolsAndFretboards, ParenthesisStyle::BRACKET);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Parenthesize FretDiagram and Harmony"),
                                             [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, { fd });
        EditParentheses::addParenthesesToItems(tx, { fd->harmony() });
    });
    score->doLayout();

    Parenthesis* fdL = fd->leftParen();
    Parenthesis* fdR = fd->rightParen();
    Parenthesis* hL = fd->harmony()->leftParen();
    Parenthesis* hR = fd->harmony()->rightParen();
    ASSERT_TRUE(fdL && fdR && hL && hR);

    EXPECT_FALSE(fdL->supportsSmuflSymbol());
    EXPECT_EQ(fdL->ldata()->symId(), SymId::noSym);
    EXPECT_EQ(fdL->parenthesisStyle(), ParenthesisStyle::BRACKET);
    EXPECT_EQ(fdL->shape().elements().size(), 3u);

    // Parens enclose markers, fretOffset and fingerings below, while excluding embedded Harmony above
    const RectF fdLPage = fdL->ldata()->bbox().translated(fdL->pagePos());
    const RectF fdRPage = fdR->ldata()->bbox().translated(fdR->pagePos());
    const RectF fdPage = fd->ldata()->bbox().translated(fd->pagePos());
    const RectF hPage = fd->harmony()->ldata()->bbox().translated(fd->harmony()->pagePos());
    const RectF hLPage = hL->ldata()->bbox().translated(hL->pagePos());
    const RectF hRPage = hR->ldata()->bbox().translated(hR->pagePos());

    // Horizontal: diagram parens sit outside the diagram grid/fretOffset and expand FretDiagram's combined bbox
    EXPECT_NEAR(fdLPage.left(), fdPage.left(), 1e-4);
    EXPECT_NEAR(fdRPage.right(), fdPage.right(), 1e-4);
    EXPECT_LT(fdLPage.right(), fd->pagePos().x());
    EXPECT_GT(fdRPage.left(), fd->pagePos().x() + fd->mainWidth() - 0.1 * fd->spatium());
    // Vertical: diagram parens extend down to include fingering numbers, but stop below embedded Harmony
    EXPECT_GE(fdLPage.bottom(), fdPage.bottom() - 0.15 * fd->spatium());
    for (const FretDiagram::FingeringItem& fi : fd->ldata()->fingeringItems) {
        EXPECT_GE(fdLPage.bottom(), fd->pagePos().y() + fi.pos.y() - 0.1 * fd->spatium());
    }
    EXPECT_GT(fdLPage.top(), hPage.bottom() - 0.05 * fd->spatium());
    // Embedded Harmony parens do not overlap FretDiagram parens
    EXPECT_FALSE(fdLPage.intersects(hLPage));
    EXPECT_FALSE(fdRPage.intersects(hRPage));

    // Removing X/O markers tightens top of FretDiagram parentheses downward toward the nut
    const double topWithMarkers = fdL->ldata()->startY();
    fd->setMarker(0, FretMarkerType::NONE);
    fd->setMarker(5, FretMarkerType::NONE);
    score->doLayout();
    const double topWithoutMarkers = fdL->ldata()->startY();
    EXPECT_GT(topWithoutMarkers, topWithMarkers);

    // FBox support: parenthesized FretDiagram + embedded Harmony lays out cleanly inside FBox
    MeasureBase* insertedBox = score->insertBox(ElementType::FBOX, score->firstMeasure());
    score->doLayout();
    ASSERT_TRUE(insertedBox && insertedBox->isFBox());
    FBox* fbox = toFBox(insertedBox);
    ASSERT_FALSE(fbox->el().empty());
    FretDiagram* boxFd = toFretDiagram(fbox->el().front());
    ASSERT_TRUE(boxFd);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Parenthesize FBox FretDiagram"),
                                             [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, { boxFd });
        if (boxFd->harmony()) {
            EditParentheses::addParenthesesToItems(tx, { boxFd->harmony() });
        }
    });
    score->doLayout();
    ASSERT_TRUE(boxFd->leftParen() && boxFd->rightParen());
    EXPECT_TRUE(boxFd->leftParen()->ldata()->bbox().isValid());
    EXPECT_TRUE(boxFd->rightParen()->ldata()->bbox().isValid());
    EXPECT_GT(fbox->ldata()->bbox().height(), 0.0);
}

TEST_F(Engraving_ParenthesesTests, ornamentFermataAndBreathParenthesesLayoutAndTrillRejection)
{
    // T2.4: Ornament composite parens + independent child Accidental parens + Trill rejection;
    // Fermata over chord & barline (Autoplace + staffSkyline); Breath & Caesura spacing.
    std::unique_ptr<MasterScore> scoreGuard(loadScore(u"single_staff.mscx"));
    MasterScore* score = scoreGuard.get();
    ASSERT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    Measure* m2 = m1 ? m1->nextMeasure() : nullptr;
    ASSERT_TRUE(m1 && m2);

    Chord* ch1 = findChordInMeasure(m1, Fraction(0, 1), 0);
    Chord* ch2 = findChordInMeasure(m2, m2->tick(), 0);
    ASSERT_TRUE(ch1 && ch2);

    // 1) Ornament (Turn) with accidentals above/below: outer composite parens + independent child Accidental parens
    Ornament* orn = Factory::createOrnament(ch1);
    orn->setSymId(SymId::ornamentTurn);
    orn->setShowAccidental(OrnamentShowAccidental::ALWAYS);
    orn->setTrack(ch1->track());
    ch1->add(orn);
    score->doLayout();

    Accidental* ornAcc = orn->accidentalAbove();
    ASSERT_TRUE(ornAcc);

    // Simultaneous selection of Ornament + its child Accidental works cleanly
    score->transactionManager()->transaction(TranslatableString::untranslatable("Parenthesize Ornament and child Accidental"),
                                             [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, { orn, ornAcc });
    });
    score->doLayout();

    const ParenthesisGroup* ornGrp = orn->elementParenthesisGroup();
    ASSERT_TRUE(ornGrp && ornGrp->leftParen() && ornGrp->rightParen());
    ASSERT_TRUE(ornAcc->leftParen() && ornAcc->rightParen());
    EXPECT_FALSE(ornAcc->elementParenthesisGroup());

    const RectF ornLPage = ornGrp->leftParen()->ldata()->bbox().translated(ornGrp->leftParen()->pagePos());
    const RectF ornRPage = ornGrp->rightParen()->ldata()->bbox().translated(ornGrp->rightParen()->pagePos());
    const RectF accLPage = ornAcc->leftParen()->ldata()->bbox().translated(ornAcc->leftParen()->pagePos());
    const RectF accRPage = ornAcc->rightParen()->ldata()->bbox().translated(ornAcc->rightParen()->pagePos());
    const RectF accPage = ornAcc->ldata()->bbox().translated(ornAcc->pagePos());
    const RectF ornSymCenter = orn->ldata()->bbox().translated(orn->pagePos());

    // Child accidental + its parens remain enclosed inside outer Ornament paren pair without overlap
    EXPECT_LE(ornLPage.right(), accLPage.left() + 0.05);
    EXPECT_GE(ornRPage.left(), accRPage.right() - 0.05);
    EXPECT_LE(ornLPage.top(), accLPage.top() + 0.1 * orn->spatium());
    EXPECT_FALSE(ornLPage.intersects(accLPage));
    EXPECT_FALSE(ornRPage.intersects(accRPage));
    // Child accidental with parens stays horizontally centered over the ornament
    EXPECT_NEAR(accPage.center().x(), ornSymCenter.center().x(), 0.25 * orn->spatium());

    // Trill spanner & TrillSegment are supported (Block 2), while Trill::ornament() remains rejected
    Trill* trill = Factory::createTrill(score->dummy());
    trill->setTrack(0);
    trill->setTick(m1->tick());
    trill->setTick2(m2->tick());
    score->addElement(trill);
    score->doLayout();
    EXPECT_TRUE(EditParentheses::canHaveParentheses(trill));
    if (!trill->spannerSegments().empty()) {
        EXPECT_TRUE(EditParentheses::canHaveParentheses(trill->spannerSegments().front()));
    }
    if (trill->ornament()) {
        EXPECT_FALSE(EditParentheses::canHaveParentheses(trill->ornament()));
    }

    // 2) Fermata over chord & over barline: parens move with Autoplace and contribute to staffSkyline
    Segment* seg2 = ch2->segment();
    Fermata* fermChord = Factory::createFermata(seg2);
    fermChord->setSymId(SymId::fermataAbove);
    fermChord->setTrack(0);
    seg2->add(fermChord);

    Segment* endBlSeg = m1->findSegmentR(SegmentType::EndBarLine, m1->ticks());
    ASSERT_TRUE(endBlSeg);
    Fermata* fermBar = Factory::createFermata(endBlSeg);
    fermBar->setSymId(SymId::fermataAbove);
    fermBar->setTrack(0);
    endBlSeg->add(fermBar);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Parenthesize Fermatas"), [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, { fermChord, fermBar });
    });
    score->doLayout();

    ASSERT_TRUE(fermChord->leftParen() && fermChord->rightParen());
    ASSERT_TRUE(fermBar->leftParen() && fermBar->rightParen());
    const double fermLeftBefore = fermChord->leftParen()->pagePos().y();
    const double fermRelYBefore = fermChord->leftParen()->pagePos().y() - fermChord->pagePos().y();

    // Verify Fermata shape includes its parentheses
    const RectF fermShapeBbox = fermChord->shape().bbox();
    EXPECT_LE(fermShapeBbox.left(), fermChord->leftParen()->ldata()->bbox().translated(fermChord->leftParen()->pos()).left() + 0.05);
    EXPECT_GE(fermShapeBbox.right(), fermChord->rightParen()->ldata()->bbox().translated(fermChord->rightParen()->pos()).right() - 0.05);

    // Raise chord pitch high so Autoplace shifts Fermata upward -> parentheses shift together
    ch2->notes().front()->setPitch(84);
    ch2->notes().front()->setTpcFromPitch();
    score->doLayout();
    EXPECT_LT(fermChord->leftParen()->pagePos().y(), fermLeftBefore);
    EXPECT_NEAR(fermChord->leftParen()->pagePos().y() - fermChord->pagePos().y(), fermRelYBefore, 1e-4);

    // 3) Breath (breathMarkComma and caesura): parens included in shape and spaced collision-free before following barline/chord
    Segment* breathSeg1 = m1->getSegment(SegmentType::Breath, ch1->tick() + ch1->actualTicks());
    Breath* breathComma = Factory::createBreath(breathSeg1);
    breathComma->setSymId(SymId::breathMarkComma);
    breathComma->setTrack(0);
    breathSeg1->add(breathComma);

    Segment* breathSeg2 = m2->getSegment(SegmentType::Breath, ch2->tick() + ch2->actualTicks());
    Breath* breathCaesura = Factory::createBreath(breathSeg2);
    breathCaesura->setSymId(SymId::caesura);
    breathCaesura->setTrack(0);
    breathSeg2->add(breathCaesura);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Parenthesize Breaths"), [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, { breathComma, breathCaesura });
    });
    score->doLayout();

    for (Breath* br : { breathComma, breathCaesura }) {
        ASSERT_TRUE(br->leftParen() && br->rightParen());
        const RectF brShape = br->shape().bbox();
        const RectF lLocal = br->leftParen()->ldata()->bbox().translated(br->leftParen()->pos());
        const RectF rLocal = br->rightParen()->ldata()->bbox().translated(br->rightParen()->pos());
        EXPECT_LE(brShape.left(), lLocal.left() + 0.05);
        EXPECT_GE(brShape.right(), rLocal.right() - 0.05);
        // Right paren aligns with Breath's right edge (posX = -bbox().right()) and does not collide with following segment
        if (Segment* nextSeg = br->segment()->next()) {
            if (EngravingItem* nextEl = nextSeg->element(0)) {
                const RectF rPage = br->rightParen()->ldata()->bbox().translated(br->rightParen()->pagePos());
                const RectF nextPage = nextEl->ldata()->bbox().translated(nextEl->pagePos());
                EXPECT_LE(rPage.right(), nextPage.left() + 0.05);
            }
        }
    }
}

TEST_F(Engraving_ParenthesesTests, barLineParenthesesSmallInsetAndHorizontalSpacing)
{
    std::unique_ptr<MasterScore> score(loadScore(u"single_staff.mscx"));
    ASSERT_TRUE(score);
    score->doLayout();

    Measure* m1 = score->firstMeasure();
    ASSERT_TRUE(m1);
    Measure* m2 = m1->nextMeasure();
    ASSERT_TRUE(m2);

    // Ensure measure 2 starts with an accented high note with an accidental to test NON_KERNING & barAccidentalDistance
    Chord* nextChord = m2->findChord(m2->tick(), 0);
    if (!nextChord) {
        Segment* seg2 = m2->first(SegmentType::ChordRest);
        ASSERT_TRUE(seg2);
        score->setNoteRest(seg2, 0, NoteVal(81), Fraction(1, 4)); // A5 above staff
        score->doLayout();
        nextChord = m2->findChord(m2->tick(), 0);
    }
    ASSERT_TRUE(nextChord && !nextChord->notes().empty());
    Note* nextNote = nextChord->notes().front();
    nextNote->setPitch(82); // Bb5 above staff
    nextNote->setTpcFromPitch();
    Accidental* nextAcc = Factory::createAccidental(nextNote);
    nextAcc->setAccidentalType(AccidentalType::FLAT);
    nextNote->add(nextAcc);

    // Put last note of m1 high on ledger lines too so kerning would collide if barline parens were kernable
    Chord* lastChordM1 = nullptr;
    for (Segment* s = m1->first(SegmentType::ChordRest); s; s = s->next(SegmentType::ChordRest)) {
        if (EngravingItem* el = s->element(0); el && el->isChord()) {
            lastChordM1 = toChord(el);
        }
    }
    ASSERT_TRUE(lastChordM1 && !lastChordM1->notes().empty());
    lastChordM1->notes().front()->setPitch(81);
    lastChordM1->notes().front()->setTpcFromPitch();
    score->doLayout();

    Segment* endBlSeg = m1->findSegmentR(SegmentType::EndBarLine, m1->ticks());
    ASSERT_TRUE(endBlSeg);
    BarLine* endBl = toBarLine(endBlSeg->element(0));
    ASSERT_TRUE(endBl);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Parenthesize EndBarLine"), [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, { endBl });
    });
    score->doLayout();

    const ParenthesisGroup* blGrp = endBl->elementParenthesisGroup();
    ASSERT_TRUE(blGrp && blGrp->leftParen() && blGrp->rightParen());
    Parenthesis* blL = blGrp->leftParen();
    Parenthesis* blR = blGrp->rightParen();
    ASSERT_FALSE(blL->ldata()->isSkipDraw());
    ASSERT_FALSE(blR->ldata()->isSkipDraw());

    const double sp = endBl->spatium();
    const double staffTop = endBl->pagePos().y();
    const double staffHeight = score->staff(0)->staffHeight(m1->tick());
    const double staffBottom = staffTop + staffHeight;

    // 1) Under Sid::smallParens == true, barline parens sit cleanly inset inside outer staff lines
    ASSERT_TRUE(score->style().styleB(Sid::smallParens));
    const RectF blLPage = blL->ldata()->bbox().translated(blL->pagePos());
    const RectF blRPage = blR->ldata()->bbox().translated(blR->pagePos());
    EXPECT_GT(blLPage.top(), staffTop + 0.1 * sp);
    EXPECT_LT(blLPage.bottom(), staffBottom - 0.1 * sp);
    EXPECT_LT(blLPage.height(), staffHeight - 0.4 * sp);
    EXPECT_NEAR(blLPage.height(), blRPage.height(), 1e-4);

    // 2) Horizontal clearance from preceding note (high above staff) AND following accidental/note in next measure
    const RectF prevNotePage = lastChordM1->notes().front()->ldata()->bbox().translated(lastChordM1->notes().front()->pagePos());
    const RectF nextAccPage = nextAcc->ldata()->bbox().translated(nextAcc->pagePos());
    const RectF nextNotePage = nextNote->ldata()->bbox().translated(nextNote->pagePos());
    EXPECT_GE(blLPage.left() - prevNotePage.right(), 0.5 * sp);
    EXPECT_GE(nextAccPage.left() - blRPage.right(), 0.3 * sp);
    EXPECT_GE(nextNotePage.left() - blRPage.right(), 0.5 * sp);

    // 3) Under Sid::smallParens == false, barline parens still expand beyond the staff lines
    score->style().set(Sid::smallParens, false);
    score->doLayout();
    const RectF tallLPage = blL->ldata()->bbox().translated(blL->pagePos());
    EXPECT_GT(tallLPage.height(), staffHeight + sp);
}

TEST_F(Engraving_ParenthesesTests, stemParenthesesTightHorizontalPaddingWithAndWithoutHook)
{
    std::unique_ptr<MasterScore> score(loadScore(u"single_staff.mscx"));
    ASSERT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    ASSERT_TRUE(m1);

    // Beat 1: bare quarter note (stem without hook); Beat 2: lone eighth note (stem with hook)
    Segment* seg0 = m1->first(SegmentType::ChordRest);
    ASSERT_TRUE(seg0);
    score->setNoteRest(seg0, 0, NoteVal(67), Fraction(1, 4));
    Segment* seg1 = m1->findSegment(SegmentType::ChordRest, m1->tick() + Fraction(1, 4));
    ASSERT_TRUE(seg1);
    score->setNoteRest(seg1, 0, NoteVal(67), Fraction(1, 8));
    // Follow with an eighth rest so the eighth note stays un-beamed and gets a Hook (flag)
    Segment* seg2 = m1->findSegment(SegmentType::ChordRest, m1->tick() + Fraction(3, 8));
    if (seg2) {
        score->setRest(seg2->tick(), 0, Fraction(1, 8), false, nullptr);
    }
    score->doLayout();

    Chord* bareChord = m1->findChord(m1->tick(), 0);
    Chord* flagChord = m1->findChord(m1->tick() + Fraction(1, 4), 0);
    ASSERT_TRUE(bareChord && bareChord->stem() && !bareChord->hook() && !bareChord->beam());
    ASSERT_TRUE(flagChord && flagChord->stem() && flagChord->hook() && !flagChord->beam());

    Stem* bareStem = bareChord->stem();
    Stem* flagStem = flagChord->stem();
    score->transactionManager()->transaction(TranslatableString::untranslatable("Parenthesize bare and flagged stems"),
                                             [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, { bareStem, flagStem });
    });
    score->doLayout();

    ASSERT_TRUE(bareStem->leftParen() && bareStem->rightParen());
    ASSERT_TRUE(flagStem->leftParen() && flagStem->rightParen());
    const double sp = bareStem->spatium();

    // 1) Bare stem: parentheses hug stem tightly and symmetrically (no 1sp height-inflated gap)
    const RectF bareStemBbox = bareStem->ldata()->bbox().translated(bareStem->pagePos());
    const RectF bareLPage = bareStem->leftParen()->ldata()->bbox().translated(bareStem->leftParen()->pagePos());
    const RectF bareRPage = bareStem->rightParen()->ldata()->bbox().translated(bareStem->rightParen()->pagePos());
    const double bareLeftGap = bareStemBbox.left() - bareLPage.right();
    const double bareRightGap = bareRPage.left() - bareStemBbox.right();
    EXPECT_GT(bareLeftGap, 0.02 * sp);
    EXPECT_LT(bareLeftGap, 0.22 * sp);
    EXPECT_GT(bareRightGap, 0.02 * sp);
    EXPECT_LT(bareRightGap, 0.22 * sp);
    EXPECT_NEAR(bareLeftGap, bareRightGap, 0.08 * sp);

    // 2) Flagged stem: left paren stays tightly hugged to stem (not pulled left by narrow-item centering),
    //    while right paren stays cleanly outside the Hook
    const RectF flagStemBbox = flagStem->ldata()->bbox().translated(flagStem->pagePos());
    const RectF flagHookBbox = flagChord->hook()->ldata()->bbox().translated(flagChord->hook()->pagePos());
    const RectF flagLPage = flagStem->leftParen()->ldata()->bbox().translated(flagStem->leftParen()->pagePos());
    const RectF flagRPage = flagStem->rightParen()->ldata()->bbox().translated(flagStem->rightParen()->pagePos());
    const double flagLeftGap = flagStemBbox.left() - flagLPage.right();
    EXPECT_GT(flagLeftGap, 0.02 * sp);
    EXPECT_LT(flagLeftGap, 0.22 * sp);
    EXPECT_GE(flagRPage.left(), flagHookBbox.right() - 0.1 * sp);
}

TEST_F(Engraving_ParenthesesTests, polychordLowerAndRootlessInternalParenthesesSelectable)
{
    std::unique_ptr<MasterScore> score(loadScore(u"single_staff.mscx"));
    ASSERT_TRUE(score);
    score->doLayout();

    Measure* m1 = score->firstMeasure();
    ASSERT_TRUE(m1);
    Segment* seg0 = m1->first(SegmentType::ChordRest);
    ASSERT_TRUE(seg0);

    // 1) Polychord with rootless lower subchord: A7(b9)|(#13)
    Harmony* polyRootless = Factory::createHarmony(seg0);
    polyRootless->setTrack(0);
    polyRootless->setHarmony(u"A7(b9)|(#13)");
    seg0->add(polyRootless);
    score->doLayout();

    ASSERT_TRUE(polyRootless->isPolychord());
    const InternalParenthesisList* internals = polyRootless->internalParentheses();
    ASSERT_TRUE(internals);
    ASSERT_EQ(internals->size(), 4u);

    // Section 0 = upper row "(b9)", section 1 = lower row "(#13)"
    Parenthesis* upperL = internals->items()[0].paren;
    Parenthesis* upperR = internals->items()[1].paren;
    Parenthesis* lowerL = internals->items()[2].paren;
    Parenthesis* lowerR = internals->items()[3].paren;
    ASSERT_TRUE(upperL && upperR && lowerL && lowerR);

    for (Parenthesis* p : { upperL, upperR, lowerL, lowerR }) {
        EXPECT_FALSE(p->ldata()->isSkipDraw());
        EXPECT_TRUE(p->ldata()->bbox().isValid());
        EXPECT_GT(p->ldata()->bbox().width(), 0.0);
        EXPECT_GT(p->ldata()->bbox().height(), 0.0);
    }

    const RectF upperLPage = upperL->ldata()->bbox().translated(upperL->pagePos());
    const RectF upperRPage = upperR->ldata()->bbox().translated(upperR->pagePos());
    const RectF lowerLPage = lowerL->ldata()->bbox().translated(lowerL->pagePos());
    const RectF lowerRPage = lowerR->ldata()->bbox().translated(lowerR->pagePos());

    // Lower parens sit strictly below upper parens, ordered left-to-right, and hit-test cleanly on their curve
    EXPECT_LT(upperLPage.bottom(), lowerLPage.top() + 0.05);
    EXPECT_LT(upperLPage.right(), upperRPage.left());
    EXPECT_LT(lowerLPage.right(), lowerRPage.left());
    ASSERT_FALSE(lowerL->shape().empty());
    ASSERT_FALSE(lowerR->shape().empty());
    EXPECT_TRUE(lowerL->contains(lowerL->pagePos() + lowerL->shape().elements().front().center()));
    EXPECT_TRUE(lowerR->contains(lowerR->pagePos() + lowerR->shape().elements().front().center()));
    EXPECT_EQ(lowerL->matchingParenthesis(), lowerR);

    // Deleting a lower internal paren removes the lower pair from the chord text; Undo restores it
    const String origPolyName = polyRootless->harmonyName();
    ASSERT_TRUE(origPolyName.endsWith(u"|(#13)"));
    score->transactionManager()->transaction(TranslatableString::untranslatable("Delete lower polychord internal paren"),
                                             [&](Transaction&) {
        score->undoRemoveElement(lowerL);
    });
    score->doLayout();
    EXPECT_TRUE(polyRootless->harmonyName().endsWith(u"|#13"));
    EXPECT_EQ(polyRootless->internalParentheses()->size(), 2u);

    score->undoRedo(/*undo*/ true, nullptr);
    score->doLayout();
    EXPECT_EQ(polyRootless->harmonyName(), origPolyName);
    ASSERT_EQ(polyRootless->internalParentheses()->size(), 4u);
    EXPECT_FALSE(polyRootless->internalParentheses()->items()[2].paren->ldata()->isSkipDraw());

    // 2) Rooted polychord: A7(b9)|G(b13) — both rows align cleanly without cross-row horizontal bleed
    polyRootless->setHarmony(u"A7(b9)|G(b13)");
    score->doLayout();
    ASSERT_EQ(polyRootless->internalParentheses()->size(), 4u);
    for (const InternalParenthesisSlot& slot : polyRootless->internalParentheses()->items()) {
        ASSERT_TRUE(slot.paren);
        EXPECT_FALSE(slot.paren->ldata()->isSkipDraw());
        EXPECT_GT(slot.paren->ldata()->bbox().height(), 0.0);
    }
    const RectF rootedUpperL = polyRootless->internalParentheses()->items()[0].paren->ldata()->bbox()
                               .translated(polyRootless->internalParentheses()->items()[0].paren->pagePos());
    const RectF rootedLowerL = polyRootless->internalParentheses()->items()[2].paren->ldata()->bbox()
                               .translated(polyRootless->internalParentheses()->items()[2].paren->pagePos());
    // Upper row should not be shifted far right by lower row's additionalSpace
    EXPECT_LT(std::abs(rootedUpperL.left() - rootedLowerL.left()), 3.0 * polyRootless->spatium());
}

TEST_F(Engraving_ParenthesesTests, rangeSelectionParenthesesHighlightingAndCopyPasteAllHosts)
{
    std::unique_ptr<MasterScore> score(loadScore(u"single_staff.mscx"));
    ASSERT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    ASSERT_TRUE(m1);
    Measure* m2 = m1->nextMeasure();
    ASSERT_TRUE(m2);

    // Populate measure 1 with a dotted chord in voice 1 + chord in voice 2 + all supported parenthesizable hosts
    Segment* seg0 = m1->first(SegmentType::ChordRest);
    ASSERT_TRUE(seg0);
    score->setNoteRest(seg0, 0, NoteVal(73), Fraction(3, 8)); // dotted quarter C#5 in voice 1
    seg0 = m1->first(SegmentType::ChordRest);
    ASSERT_TRUE(seg0);
    score->setNoteRest(seg0, 1, NoteVal(64), Fraction(1, 4)); // quarter E4 in voice 2
    score->doLayout();

    Chord* chV1 = m1->findChord(m1->tick(), 0);
    Chord* chV2 = m1->findChord(m1->tick(), 1);
    ASSERT_TRUE(chV1 && !chV1->notes().empty() && chV1->stem());
    ASSERT_TRUE(chV2 && !chV2->notes().empty());

    Segment* liveSeg0 = chV1->segment();
    ASSERT_TRUE(liveSeg0);

    Note* nV1 = chV1->notes().front();
    Note* nV2 = chV2->notes().front();
    ASSERT_FALSE(nV1->dots().empty());
    NoteDot* dot = nV1->dots().front();
    Stem* stem = chV1->stem();

    Accidental* acc = nV1->accidental();
    ASSERT_TRUE(acc);

    Articulation* artic = Factory::createArticulation(chV1);
    artic->setSymId(SymId::articAccentAbove);
    chV1->add(artic);

    Ornament* orn = Factory::createOrnament(chV1);
    orn->setSymId(SymId::ornamentTurn);
    orn->setShowAccidental(OrnamentShowAccidental::ALWAYS);
    orn->setTrack(chV1->track());
    chV1->add(orn);

    Harmony* harm = Factory::createHarmony(liveSeg0);
    harm->setTrack(0);
    harm->setHarmony(u"C7");
    liveSeg0->add(harm);

    FretDiagram* fd = Factory::createFretDiagram(liveSeg0);
    fd->setTrack(0);
    liveSeg0->add(fd);

    Fermata* ferm = Factory::createFermata(liveSeg0);
    ASSERT_TRUE(ferm);
    ferm->setSymId(SymId::fermataAbove);
    ferm->setTrack(0);
    liveSeg0->add(ferm);

    Segment* breathSeg = m1->getSegment(SegmentType::Breath, chV1->tick() + chV1->actualTicks());
    Breath* breath = Factory::createBreath(breathSeg);
    breath->setSymId(SymId::breathMarkComma);
    breath->setTrack(0);
    breathSeg->add(breath);

    Segment* midClefSeg = m1->getSegment(SegmentType::Clef, chV1->tick() + chV1->actualTicks());
    Clef* midClef = Factory::createClef(midClefSeg);
    midClef->setClefType(ClefType::F);
    midClef->setTrack(0);
    midClef->setGenerated(false);
    midClefSeg->add(midClef);
    score->doLayout();

    Accidental* ornAcc = orn->accidentalAbove();
    ASSERT_TRUE(ornAcc);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Parenthesize all hosts in measure 1"),
                                             [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, { nV1, nV2 });
        EditParentheses::addParenthesesToItems(tx, { acc, stem, dot, artic, orn, ornAcc, harm, fd, ferm, breath, midClef });
    });
    score->doLayout();

    // 1) Range selection must include and mark as selected the parentheses of ALL selected elements
    score->deselectAll();
    score->select(m1, SelectType::RANGE, 0);
    const std::vector<EngravingItem*>& selElems = score->selection().elements();

    auto expectParensSelected = [&selElems](const EngravingItem* host) {
        ASSERT_TRUE(host);
        if (const ParenthesisGroup* grp = host->elementParenthesisGroup()) {
            ASSERT_TRUE(grp->leftParen() && grp->rightParen());
            EXPECT_TRUE(muse::contains(selElems, static_cast<EngravingItem*>(grp->leftParen())));
            EXPECT_TRUE(muse::contains(selElems, static_cast<EngravingItem*>(grp->rightParen())));
            EXPECT_TRUE(grp->leftParen()->selected());
            EXPECT_TRUE(grp->rightParen()->selected());
        } else {
            ASSERT_TRUE(host->leftParen() && host->rightParen());
            EXPECT_TRUE(muse::contains(selElems, static_cast<EngravingItem*>(host->leftParen())));
            EXPECT_TRUE(muse::contains(selElems, static_cast<EngravingItem*>(host->rightParen())));
            EXPECT_TRUE(host->leftParen()->selected());
            EXPECT_TRUE(host->rightParen()->selected());
        }
    };

    for (const EngravingItem* host : {
        static_cast<const EngravingItem*>(nV1),
        static_cast<const EngravingItem*>(nV2),
        static_cast<const EngravingItem*>(acc),
        static_cast<const EngravingItem*>(stem),
        static_cast<const EngravingItem*>(dot),
        static_cast<const EngravingItem*>(artic),
        static_cast<const EngravingItem*>(orn),
        static_cast<const EngravingItem*>(ornAcc),
        static_cast<const EngravingItem*>(harm),
        static_cast<const EngravingItem*>(fd),
        static_cast<const EngravingItem*>(ferm),
        static_cast<const EngravingItem*>(breath),
        static_cast<const EngravingItem*>(midClef)
    }) {
        expectParensSelected(host);
    }

    // 2) Copy/paste into measure 2 inside a real transaction (must not crash/UAF on direct <parentheses> + <Parenthesis>)
    muse::ByteArray clipData = score->selection().mimeData();
    ASSERT_FALSE(clipData.empty());

    score->deselectAll();
    score->select(m2, SelectType::RANGE, 0);
    bool pasted = false;
    score->transactionManager()->transaction(TranslatableString::untranslatable("Paste range with all parenthesized hosts"),
                                             [&](Transaction& tx) {
        pasted = Paste::pasteStaffList(tx, score.get(), clipData);
    });
    EXPECT_TRUE(pasted);
    score->doLayout();

    Chord* pChV1 = m2->findChord(m2->tick(), 0);
    Chord* pChV2 = m2->findChord(m2->tick(), 1);
    ASSERT_TRUE(pChV1 && !pChV1->notes().empty() && pChV1->stem());
    ASSERT_TRUE(pChV2 && !pChV2->notes().empty());

    // Cross-voice note group, accidental, stem, dot, harmony, fret diagram, fermata, breath, and clef all survived paste
    const ParenthesisGroup* pNoteGrp = pChV1->notes().front()->elementParenthesisGroup();
    ASSERT_TRUE(pNoteGrp && pNoteGrp->leftParen() && pNoteGrp->rightParen());
    EXPECT_EQ(pChV2->notes().front()->elementParenthesisGroup(), pNoteGrp);
    ASSERT_TRUE(pChV1->notes().front()->accidental());
    EXPECT_TRUE(pChV1->notes().front()->accidental()->elementParenthesisGroup());
    EXPECT_TRUE(pChV1->stem()->leftParen() && pChV1->stem()->rightParen());
    ASSERT_FALSE(pChV1->notes().front()->dots().empty());
    EXPECT_TRUE(pChV1->notes().front()->dots().front()->leftParen() && pChV1->notes().front()->dots().front()->rightParen());

    Segment* pSeg0 = m2->findSegment(SegmentType::ChordRest, m2->tick());
    ASSERT_TRUE(pSeg0);
    bool foundHarm = false;
    bool foundFd = false;
    bool foundFerm = false;
    for (EngravingItem* ann : pSeg0->annotations()) {
        if (ann->isHarmony()) {
            foundHarm = ann->leftParen() && ann->rightParen();
        } else if (ann->isFretDiagram()) {
            foundFd = ann->leftParen() && ann->rightParen();
        } else if (ann->isFermata()) {
            foundFerm = ann->leftParen() && ann->rightParen();
        }
    }
    EXPECT_TRUE(foundHarm);
    EXPECT_TRUE(foundFd);
    EXPECT_TRUE(foundFerm);

    // 3) Pasting OVER already-parenthesized measure 2 again + Undo/Redo must remain completely clean under ASan
    score->deselectAll();
    score->select(m2, SelectType::RANGE, 0);
    bool pastedAgain = false;
    score->transactionManager()->transaction(TranslatableString::untranslatable("Paste over existing parenthesized measure"),
                                             [&](Transaction& tx) {
        pastedAgain = Paste::pasteStaffList(tx, score.get(), clipData);
    });
    EXPECT_TRUE(pastedAgain);
    score->doLayout();

    score->undoRedo(/*undo*/ true, nullptr);
    score->doLayout();
    score->undoRedo(/*undo*/ false, nullptr);
    score->doLayout();
    score->undoRedo(/*undo*/ true, nullptr);
    score->undoRedo(/*undo*/ true, nullptr);
    score->doLayout();
    EXPECT_TRUE(m2->parenthesisGroups()->empty());
}

TEST_F(Engraving_ParenthesesTests, palettePrototypeFilteringAndGhostLayout)
{
    std::unique_ptr<MasterScore> score(loadScore(u"single_staff.mscx"));
    ASSERT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    ASSERT_TRUE(m1);

    Segment* seg0 = m1->first(SegmentType::ChordRest);
    ASSERT_TRUE(seg0);
    score->setNoteRest(seg0, 0, NoteVal(73), Fraction(1, 4)); // C#5 quarter note with sharp accidental
    score->doLayout();

    Chord* ch = m1->findChord(m1->tick(), 0);
    ASSERT_TRUE(ch && !ch->notes().empty());
    Note* note = ch->notes().front();
    Accidental* acc = note->accidental();
    ASSERT_TRUE(acc);

    Segment* chordSeg = ch->segment();
    ASSERT_TRUE(chordSeg);

    Articulation* artic = Factory::createArticulation(ch);
    artic->setSymId(SymId::articAccentAbove);
    artic->setTrack(0);
    ch->add(artic);

    Tapping* tapping = Factory::createTapping(ch);
    tapping->setHand(TappingHand::RIGHT);
    tapping->setTrack(0);
    ch->add(tapping);

    Ornament* orn = Factory::createOrnament(ch);
    orn->setSymId(SymId::ornamentTurn);
    orn->setTrack(0);
    ch->add(orn);

    Trill* trill = Factory::createTrill(score->dummy());
    trill->setTrillType(TrillType::TRILL_LINE);
    trill->setTrack(0);
    trill->setTrack2(0);
    trill->setTick(m1->tick());
    trill->setTick2(m1->tick() + Fraction(1, 4));
    score->addElement(trill);

    Fermata* fermata = Factory::createFermata(chordSeg);
    fermata->setSymId(SymId::fermataAbove);
    fermata->setTrack(0);
    chordSeg->add(fermata);

    Segment* breathSeg = m1->getSegment(SegmentType::Breath, ch->tick() + ch->actualTicks());
    Breath* breath = Factory::createBreath(breathSeg);
    breath->setSymId(SymId::breathMarkComma);
    breath->setTrack(0);
    breathSeg->add(breath);

    Harmony* harm = Factory::createHarmony(chordSeg);
    harm->setTrack(0);
    harm->setHarmony(u"C7");
    chordSeg->add(harm);

    Segment* ksSeg = m1->getSegment(SegmentType::KeySig, m1->tick());
    KeySig* ks = toKeySig(ksSeg->element(0));
    if (!ks) {
        ks = Factory::createKeySig(ksSeg);
        ks->setTrack(0);
        ksSeg->add(ks);
    }
    ks->setKey(Key::D);

    score->doLayout();

    Segment* clefSeg = m1->first(SegmentType::HeaderClef);
    ASSERT_TRUE(clefSeg);
    Clef* clef = toClef(clefSeg->element(0));
    ASSERT_TRUE(clef);

    Segment* tsSeg = m1->first(SegmentType::TimeSig);
    ASSERT_TRUE(tsSeg);
    TimeSig* ts = toTimeSig(tsSeg->element(0));
    ASSERT_TRUE(ts);

    Segment* blSeg = m1->findSegment(SegmentType::EndBarLine, m1->endTick());
    ASSERT_TRUE(blSeg);
    BarLine* barLine = toBarLine(blSeg->element(0));
    ASSERT_TRUE(barLine);

    auto makeProto = [&score](ElementType targetType, ParenthesisStyle style = ParenthesisStyle::PARENTHESIS) {
        std::unique_ptr<Parenthesis> proto(Factory::createParenthesis(score->dummy()));
        proto->setPaletteMode(ParenthesesMode::BOTH);
        proto->setPaletteTargetType(targetType);
        proto->setParenthesisStyle(style);
        return proto;
    };

    const auto noteProto = makeProto(ElementType::NOTE);
    const auto accProto = makeProto(ElementType::ACCIDENTAL);
    const auto clefProto = makeProto(ElementType::CLEF);
    const auto keysigProto = makeProto(ElementType::KEYSIG);
    const auto timesigProto = makeProto(ElementType::TIMESIG);
    const auto articProto = makeProto(ElementType::ARTICULATION);
    const auto ornProto = makeProto(ElementType::ORNAMENT);
    const auto fermataProto = makeProto(ElementType::FERMATA);
    const auto barlineProto = makeProto(ElementType::BAR_LINE);

    // 1) canAcceptParenthesisPrototype strict filtering for all 9 typed prototypes
    EXPECT_TRUE(EditParentheses::canAcceptParenthesisPrototype(note, noteProto.get()));
    EXPECT_FALSE(EditParentheses::canAcceptParenthesisPrototype(acc, noteProto.get()));
    EXPECT_FALSE(EditParentheses::canAcceptParenthesisPrototype(harm, noteProto.get()));

    EXPECT_TRUE(EditParentheses::canAcceptParenthesisPrototype(acc, accProto.get()));
    EXPECT_FALSE(EditParentheses::canAcceptParenthesisPrototype(note, accProto.get()));
    EXPECT_FALSE(EditParentheses::canAcceptParenthesisPrototype(ks, accProto.get()));

    EXPECT_TRUE(EditParentheses::canAcceptParenthesisPrototype(clef, clefProto.get()));
    EXPECT_FALSE(EditParentheses::canAcceptParenthesisPrototype(ks, clefProto.get()));
    EXPECT_FALSE(EditParentheses::canAcceptParenthesisPrototype(ts, clefProto.get()));
    EXPECT_FALSE(EditParentheses::canAcceptParenthesisPrototype(barLine, clefProto.get()));

    EXPECT_TRUE(EditParentheses::canAcceptParenthesisPrototype(ks, keysigProto.get()));
    EXPECT_FALSE(EditParentheses::canAcceptParenthesisPrototype(acc, keysigProto.get()));

    EXPECT_TRUE(EditParentheses::canAcceptParenthesisPrototype(ts, timesigProto.get()));
    EXPECT_FALSE(EditParentheses::canAcceptParenthesisPrototype(clef, timesigProto.get()));

    // Articulations palette accepts Articulation and Tapping, strictly excluding Ornament
    EXPECT_TRUE(EditParentheses::canAcceptParenthesisPrototype(artic, articProto.get()));
    EXPECT_TRUE(EditParentheses::canAcceptParenthesisPrototype(tapping, articProto.get()));
    EXPECT_FALSE(EditParentheses::canAcceptParenthesisPrototype(orn, articProto.get()));

    // Ornaments palette accepts chord-owned Ornament, strictly excluding Articulation, Tapping, and Trill spanners
    EXPECT_TRUE(EditParentheses::canAcceptParenthesisPrototype(orn, ornProto.get()));
    EXPECT_FALSE(EditParentheses::canAcceptParenthesisPrototype(artic, ornProto.get()));
    EXPECT_FALSE(EditParentheses::canAcceptParenthesisPrototype(tapping, ornProto.get()));
    EXPECT_FALSE(EditParentheses::canAcceptParenthesisPrototype(trill, ornProto.get()));
    if (Ornament* trillOrn = trill->ornament()) {
        EXPECT_FALSE(EditParentheses::canAcceptParenthesisPrototype(trillOrn, ornProto.get()));
    }

    // Breaths & pauses palette (FERMATA targetType) accepts both Fermata and Breath
    EXPECT_TRUE(EditParentheses::canAcceptParenthesisPrototype(fermata, fermataProto.get()));
    EXPECT_TRUE(EditParentheses::canAcceptParenthesisPrototype(breath, fermataProto.get()));
    EXPECT_FALSE(EditParentheses::canAcceptParenthesisPrototype(artic, fermataProto.get()));

    EXPECT_TRUE(EditParentheses::canAcceptParenthesisPrototype(barLine, barlineProto.get()));
    EXPECT_FALSE(EditParentheses::canAcceptParenthesisPrototype(clef, barlineProto.get()));

    // 2) Mixed list selection filtering
    score->deselectAll();
    score->select(std::vector<EngravingItem*> {
        note, acc, clef, ks, ts, barLine, artic, tapping, orn, fermata, breath, harm
    }, SelectType::ADD);

    EXPECT_EQ(EditParentheses::collectTargetsForPrototype(score.get(), score->selection(), noteProto.get()),
              (std::vector<EngravingItem*> { note }));
    EXPECT_EQ(EditParentheses::collectTargetsForPrototype(score.get(), score->selection(), accProto.get()),
              (std::vector<EngravingItem*> { acc }));
    EXPECT_EQ(EditParentheses::collectTargetsForPrototype(score.get(), score->selection(), clefProto.get()),
              (std::vector<EngravingItem*> { clef }));
    EXPECT_EQ(EditParentheses::collectTargetsForPrototype(score.get(), score->selection(), keysigProto.get()),
              (std::vector<EngravingItem*> { ks }));
    EXPECT_EQ(EditParentheses::collectTargetsForPrototype(score.get(), score->selection(), timesigProto.get()),
              (std::vector<EngravingItem*> { ts }));
    EXPECT_EQ(EditParentheses::collectTargetsForPrototype(score.get(), score->selection(), barlineProto.get()),
              (std::vector<EngravingItem*> { barLine }));

    const std::vector<EngravingItem*> listArtics = EditParentheses::collectTargetsForPrototype(score.get(), score->selection(),
                                                                                               articProto.get());
    EXPECT_EQ(listArtics.size(), 2u);
    EXPECT_TRUE(muse::contains(listArtics, static_cast<EngravingItem*>(artic)));
    EXPECT_TRUE(muse::contains(listArtics, static_cast<EngravingItem*>(tapping)));
    EXPECT_FALSE(muse::contains(listArtics, static_cast<EngravingItem*>(orn)));

    EXPECT_EQ(EditParentheses::collectTargetsForPrototype(score.get(), score->selection(), ornProto.get()),
              (std::vector<EngravingItem*> { orn }));

    const std::vector<EngravingItem*> listFermatas = EditParentheses::collectTargetsForPrototype(score.get(), score->selection(),
                                                                                                 fermataProto.get());
    EXPECT_EQ(listFermatas.size(), 2u);
    EXPECT_TRUE(muse::contains(listFermatas, static_cast<EngravingItem*>(fermata)));
    EXPECT_TRUE(muse::contains(listFermatas, static_cast<EngravingItem*>(breath)));

    // 3) Single selection + note fallback for Accidental / Articulation / Ornament / Fermata
    score->deselectAll();
    score->select(note);
    EXPECT_EQ(EditParentheses::collectTargetsForPrototype(score.get(), score->selection(), accProto.get()),
              (std::vector<EngravingItem*> { acc }));
    EXPECT_EQ(EditParentheses::collectTargetsForPrototype(score.get(), score->selection(), ornProto.get()),
              (std::vector<EngravingItem*> { orn }));
    EXPECT_EQ(EditParentheses::collectTargetsForPrototype(score.get(), score->selection(), fermataProto.get()),
              (std::vector<EngravingItem*> { fermata }));
    const std::vector<EngravingItem*> fallbackArtics = EditParentheses::collectTargetsForPrototype(score.get(), score->selection(),
                                                                                                   articProto.get());
    EXPECT_EQ(fallbackArtics.size(), 2u);
    EXPECT_TRUE(muse::contains(fallbackArtics, static_cast<EngravingItem*>(artic)));
    EXPECT_TRUE(muse::contains(fallbackArtics, static_cast<EngravingItem*>(tapping)));

    // Existing Parenthesis selection matches its target host's typed prototype
    score->transactionManager()->transaction(TranslatableString::untranslatable("Parenthesize clef"), [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, { clef });
    });
    score->doLayout();
    const ParenthesisGroup* clefGrp = clef->elementParenthesisGroup();
    ASSERT_TRUE(clefGrp && clefGrp->leftParen());
    score->deselectAll();
    score->select(clefGrp->leftParen());
    EXPECT_EQ(EditParentheses::collectTargetsForPrototype(score.get(), score->selection(), clefProto.get()),
              (std::vector<EngravingItem*> { clefGrp->leftParen() }));
    EXPECT_TRUE(EditParentheses::collectTargetsForPrototype(score.get(), score->selection(), keysigProto.get()).empty());

    // 4) Range selection filtering across all 9 typed prototypes
    score->deselectAll();
    score->select(m1, SelectType::RANGE, 0);

    EXPECT_EQ(EditParentheses::collectTargetsForPrototype(score.get(), score->selection(), noteProto.get()),
              (std::vector<EngravingItem*> { note }));
    EXPECT_EQ(EditParentheses::collectTargetsForPrototype(score.get(), score->selection(), accProto.get()),
              (std::vector<EngravingItem*> { acc }));
    EXPECT_EQ(EditParentheses::collectTargetsForPrototype(score.get(), score->selection(), clefProto.get()),
              (std::vector<EngravingItem*> { clef }));
    EXPECT_EQ(EditParentheses::collectTargetsForPrototype(score.get(), score->selection(), keysigProto.get()),
              (std::vector<EngravingItem*> { ks }));
    EXPECT_EQ(EditParentheses::collectTargetsForPrototype(score.get(), score->selection(), timesigProto.get()),
              (std::vector<EngravingItem*> { ts }));
    EXPECT_EQ(EditParentheses::collectTargetsForPrototype(score.get(), score->selection(), barlineProto.get()),
              (std::vector<EngravingItem*> { barLine }));

    const std::vector<EngravingItem*> rangeArtics = EditParentheses::collectTargetsForPrototype(score.get(), score->selection(),
                                                                                                articProto.get());
    EXPECT_EQ(rangeArtics.size(), 2u);
    EXPECT_TRUE(muse::contains(rangeArtics, static_cast<EngravingItem*>(artic)));
    EXPECT_TRUE(muse::contains(rangeArtics, static_cast<EngravingItem*>(tapping)));
    EXPECT_FALSE(muse::contains(rangeArtics, static_cast<EngravingItem*>(orn)));

    EXPECT_EQ(EditParentheses::collectTargetsForPrototype(score.get(), score->selection(), ornProto.get()),
              (std::vector<EngravingItem*> { orn }));

    const std::vector<EngravingItem*> rangeFermatas = EditParentheses::collectTargetsForPrototype(score.get(), score->selection(),
                                                                                                  fermataProto.get());
    EXPECT_EQ(rangeFermatas.size(), 2u);
    EXPECT_TRUE(muse::contains(rangeFermatas, static_cast<EngravingItem*>(fermata)));
    EXPECT_TRUE(muse::contains(rangeFermatas, static_cast<EngravingItem*>(breath)));

    // 5) layoutPaletteParenthesis multi-symbol, single-symbol, and no-ghost checks for () and []
    rendering::score::LayoutContext ctx(score.get());
    struct GhostExpectation {
        ElementType targetType;
        std::vector<SymId> expectedSyms;
    };
    const std::vector<GhostExpectation> ghostCases {
        { ElementType::NOTE, { SymId::noteheadBlack } },
        { ElementType::ACCIDENTAL, { SymId::accidentalSharp } },
        { ElementType::CLEF, { SymId::gClef } },
        { ElementType::TIMESIG, { SymId::timeSig4, SymId::timeSig4 } },
        { ElementType::KEYSIG, { SymId::accidentalSharp, SymId::accidentalSharp, SymId::accidentalSharp } },
        { ElementType::ARTICULATION, { SymId::articAccentAbove } },
        { ElementType::FERMATA, { SymId::fermataAbove } },
        { ElementType::ORNAMENT, { SymId::ornamentTurn } },
        { ElementType::BAR_LINE, {} },
    };

    for (const GhostExpectation& gc : ghostCases) {
        for (ParenthesisStyle style : { ParenthesisStyle::PARENTHESIS, ParenthesisStyle::BRACKET }) {
            auto proto = makeProto(gc.targetType, style);
            rendering::score::ParenthesisLayout::layoutPaletteParenthesis(proto.get(), proto->mutldata(), ctx);

            const Parenthesis::LayoutData* ldata = proto->ldata();
            ASSERT_TRUE(ldata);
            EXPECT_FALSE(ldata->path().isEmpty());
            const RectF bbox = ldata->bbox();
            EXPECT_TRUE(bbox.isValid());
            EXPECT_TRUE(std::isfinite(bbox.x()) && std::isfinite(bbox.y())
                        && std::isfinite(bbox.width()) && std::isfinite(bbox.height()));
            EXPECT_GT(bbox.width(), 0.0);
            EXPECT_GT(bbox.height(), 0.0);

            const auto& ghosts = ldata->paletteGhostSymbols.value();
            ASSERT_EQ(ghosts.size(), gc.expectedSyms.size());
            for (size_t i = 0; i < gc.expectedSyms.size(); ++i) {
                EXPECT_EQ(ghosts[i].symId, gc.expectedSyms[i]);
                EXPECT_TRUE(std::isfinite(ghosts[i].pos.x()) && std::isfinite(ghosts[i].pos.y()));
            }
            if (gc.targetType == ElementType::TIMESIG) {
                EXPECT_LT(ghosts[0].pos.y(), ghosts[1].pos.y());
            } else if (gc.targetType == ElementType::KEYSIG) {
                EXPECT_LT(ghosts[0].pos.x(), ghosts[1].pos.x());
                EXPECT_LT(ghosts[1].pos.x(), ghosts[2].pos.x());
                EXPECT_LT(ghosts[0].pos.y(), ghosts[1].pos.y());
                EXPECT_LT(ghosts[2].pos.y(), ghosts[0].pos.y());
            }
        }
    }
}

TEST_F(Engraving_ParenthesesTests, supportsSmuflSymbolMatrix)
{
    std::unique_ptr<MasterScore> score(loadScore(u"single_staff.mscx"));
    ASSERT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    ASSERT_TRUE(m1);

    Segment* seg0 = m1->first(SegmentType::ChordRest);
    ASSERT_TRUE(seg0);
    score->setNoteRest(seg0, 0, NoteVal(73), Fraction(3, 8)); // dotted C#5
    score->doLayout();

    Chord* ch = m1->findChord(m1->tick(), 0);
    ASSERT_TRUE(ch && !ch->notes().empty() && ch->stem());
    Note* note = ch->notes().front();
    Accidental* noteAcc = note->accidental();
    ASSERT_TRUE(noteAcc);
    ASSERT_FALSE(note->dots().empty());
    NoteDot* dot = note->dots().front();
    Stem* stem = ch->stem();

    Rest* rest = nullptr;
    for (Segment* s = m1->first(SegmentType::ChordRest); s; s = s->next(SegmentType::ChordRest)) {
        if (EngravingItem* e = s->element(0); e && e->isRest()) {
            rest = toRest(e);
            break;
        }
    }
    ASSERT_TRUE(rest);

    Segment* chordSeg = ch->segment();
    ASSERT_TRUE(chordSeg);

    Articulation* artic = Factory::createArticulation(ch);
    artic->setSymId(SymId::articAccentAbove);
    artic->setTrack(0);
    ch->add(artic);

    Ornament* orn = Factory::createOrnament(ch);
    orn->setSymId(SymId::ornamentTurn);
    orn->setShowAccidental(OrnamentShowAccidental::ALWAYS);
    orn->setTrack(0);
    ch->add(orn);

    Harmony* harm = Factory::createHarmony(chordSeg);
    harm->setTrack(0);
    harm->setHarmony(u"C7(b9)");
    chordSeg->add(harm);

    FretDiagram* fd = Factory::createFretDiagram(chordSeg);
    fd->setTrack(0);
    chordSeg->add(fd);

    Fermata* fermata = Factory::createFermata(chordSeg);
    fermata->setSymId(SymId::fermataAbove);
    fermata->setTrack(0);
    chordSeg->add(fermata);

    Segment* breathSeg = m1->getSegment(SegmentType::Breath, ch->tick() + ch->actualTicks());
    Breath* breath = Factory::createBreath(breathSeg);
    breath->setSymId(SymId::breathMarkComma);
    breath->setTrack(0);
    breathSeg->add(breath);

    Segment* ksSeg = m1->getSegment(SegmentType::KeySig, m1->tick());
    KeySig* ks = toKeySig(ksSeg->element(0));
    if (!ks) {
        ks = Factory::createKeySig(ksSeg);
        ks->setTrack(0);
        ksSeg->add(ks);
    }
    ks->setKey(Key::D);

    Segment* tsSeg = m1->first(SegmentType::TimeSig);
    ASSERT_TRUE(tsSeg);
    TimeSig* ts = toTimeSig(tsSeg->element(0));
    ASSERT_TRUE(ts);
    ts->setSig(Fraction(5, 8));
    ts->setNumeratorString(u"(3+2)");

    score->doLayout();

    Accidental* ornAcc = orn->accidentalAbove();
    ASSERT_TRUE(ornAcc);

    Clef* clef = toClef(m1->first(SegmentType::HeaderClef)->element(0));
    ASSERT_TRUE(clef);
    Segment* blSeg = m1->findSegment(SegmentType::EndBarLine, m1->endTick());
    ASSERT_TRUE(blSeg);
    BarLine* barLine = toBarLine(blSeg->element(0));
    ASSERT_TRUE(barLine);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Parenthesize all hosts"), [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, { note });
        EditParentheses::addParenthesesToItems(tx, { rest });
        EditParentheses::addParenthesesToItems(tx, { noteAcc });
        EditParentheses::addParenthesesToItems(tx, { ornAcc });
        EditParentheses::addParenthesesToItems(tx, { stem });
        EditParentheses::addParenthesesToItems(tx, { dot });
        EditParentheses::addParenthesesToItems(tx, { clef });
        EditParentheses::addParenthesesToItems(tx, { ks });
        EditParentheses::addParenthesesToItems(tx, { ts });
        EditParentheses::addParenthesesToItems(tx, { barLine });
        EditParentheses::addParenthesesToItems(tx, { harm });
        EditParentheses::addParenthesesToItems(tx, { fd });
        EditParentheses::addParenthesesToItems(tx, { artic });
        EditParentheses::addParenthesesToItems(tx, { orn });
        EditParentheses::addParenthesesToItems(tx, { fermata });
        EditParentheses::addParenthesesToItems(tx, { breath });
    });
    score->doLayout();

    auto expectHostSmuflSupport = [](const EngravingItem* host, bool expected) {
        ASSERT_TRUE(host);
        const Parenthesis* left = nullptr;
        const Parenthesis* right = nullptr;
        if (const ParenthesisGroup* grp = host->elementParenthesisGroup()) {
            left = grp->leftParen();
            right = grp->rightParen();
        } else {
            left = host->leftParen();
            right = host->rightParen();
        }
        ASSERT_TRUE(left && right) << "Missing parentheses on host type " << static_cast<int>(host->type());
        EXPECT_EQ(left->supportsSmuflSymbol(), expected) << "Left paren host type " << static_cast<int>(host->type());
        EXPECT_EQ(right->supportsSmuflSymbol(), expected) << "Right paren host type " << static_cast<int>(host->type());
    };

    // Accidentals (note-owned & ornament-owned) support SMuFL
    expectHostSmuflSupport(noteAcc, true);
    expectHostSmuflSupport(ornAcc, true);

    // Internal TimeSig and internal Harmony parentheses support SMuFL
    ASSERT_EQ(ts->internalParentheses()->size(), 2u);
    for (const InternalParenthesisSlot& slot : ts->internalParentheses()->items()) {
        ASSERT_TRUE(slot.paren);
        EXPECT_TRUE(slot.paren->supportsSmuflSymbol());
    }
    ASSERT_EQ(harm->internalParentheses()->size(), 2u);
    for (const InternalParenthesisSlot& slot : harm->internalParentheses()->items()) {
        ASSERT_TRUE(slot.paren);
        EXPECT_TRUE(slot.paren->supportsSmuflSymbol());
    }

    // Outer TimeSig and outer Harmony parentheses + all other hosts must NOT support SMuFL
    for (const EngravingItem* host : {
        static_cast<const EngravingItem*>(ts),
        static_cast<const EngravingItem*>(harm),
        static_cast<const EngravingItem*>(note),
        static_cast<const EngravingItem*>(rest),
        static_cast<const EngravingItem*>(stem),
        static_cast<const EngravingItem*>(dot),
        static_cast<const EngravingItem*>(clef),
        static_cast<const EngravingItem*>(ks),
        static_cast<const EngravingItem*>(barLine),
        static_cast<const EngravingItem*>(fd),
        static_cast<const EngravingItem*>(artic),
        static_cast<const EngravingItem*>(orn),
        static_cast<const EngravingItem*>(fermata),
        static_cast<const EngravingItem*>(breath)
    }) {
        expectHostSmuflSupport(host, false);
    }
}

TEST_F(Engraving_ParenthesesTests, keySigLineStartNoGapBehindFirstNote)
{
    // Regression test for Bug 2: parenthesizing a KeySig at the start of system 1 or system 2
    // must not leak its Parenthesis shapes into the first ChordRest segment's staffShape.
    std::unique_ptr<MasterScore> score(loadScore(u"single_staff.mscx"));
    ASSERT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    Measure* m2 = m1 ? m1->nextMeasure() : nullptr;
    ASSERT_TRUE(m1 && m2);

    LayoutBreak* lineBreak = Factory::createLayoutBreak(m1);
    lineBreak->setLayoutBreakType(LayoutBreakType::LINE);
    m1->add(lineBreak);

    score->setNoteRest(m1->first(SegmentType::ChordRest), 0, NoteVal(60), Fraction(1, 4));
    score->setNoteRest(m1->findSegment(SegmentType::ChordRest, m1->tick() + Fraction(1, 4)), 0, NoteVal(62), Fraction(1, 4));
    score->setNoteRest(m2->first(SegmentType::ChordRest), 0, NoteVal(64), Fraction(1, 4));
    score->setNoteRest(m2->findSegment(SegmentType::ChordRest, m2->tick() + Fraction(1, 4)), 0, NoteVal(65), Fraction(1, 4));

    Segment* m1KsSeg = m1->getSegment(SegmentType::KeySig, m1->tick());
    KeySig* m1Ks = m1KsSeg->element(0) ? toKeySig(m1KsSeg->element(0)) : nullptr;
    if (!m1Ks) {
        m1Ks = Factory::createKeySig(m1KsSeg);
        m1Ks->setTrack(0);
        m1KsSeg->add(m1Ks);
    }
    m1Ks->setKey(Key::F_S);
    score->staff(0)->setKey(m1->tick(), m1Ks->keySigEvent());
    score->doLayout();

    ASSERT_NE(m1->system(), m2->system());

    auto measureFirstNoteGap = [](Measure* m) -> double {
        Chord* c1 = m->findChord(m->tick(), 0);
        Chord* c2 = m->findChord(m->tick() + Fraction(1, 4), 0);
        if (!c1 || !c2) {
            return -1.0;
        }
        return c2->pagePos().x() - c1->pagePos().x();
    };

    const double gapM1Before = measureFirstNoteGap(m1);
    const double gapM2Before = measureFirstNoteGap(m2);
    ASSERT_GT(gapM1Before, 0.0);
    ASSERT_GT(gapM2Before, 0.0);

    Segment* ksSeg1 = m1->findSegment(SegmentType::KeySig, m1->tick());
    Segment* ksSeg2 = m2->findSegment(SegmentType::KeySig, m2->tick());
    ASSERT_TRUE(ksSeg1 && ksSeg2);
    KeySig* ks1 = toKeySig(ksSeg1->element(0));
    KeySig* ks2 = toKeySig(ksSeg2->element(0));
    ASSERT_TRUE(ks1 && ks2);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Parenthesize line-start KeySigs"),
                                             [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, { ks1, ks2 });
    });
    score->doLayout();

    for (auto [m, ks, gapBefore] : { std::tuple { m1, ks1, gapM1Before }, std::tuple { m2, ks2, gapM2Before } }) {
        const ParenthesisGroup* grp = ks->elementParenthesisGroup();
        ASSERT_TRUE(grp && grp->leftParen() && grp->rightParen());

        Segment* firstCR = m->first(SegmentType::ChordRest);
        ASSERT_TRUE(firstCR);
        for (const ShapeElement& se : firstCR->staffShape(0).elements()) {
            EXPECT_NE(se.item(), grp->leftParen());
            EXPECT_NE(se.item(), grp->rightParen());
        }

        const double gapAfter = measureFirstNoteGap(m);
        EXPECT_LE(gapAfter, gapBefore + 0.5 * ks->spatium());

        Chord* firstChord = m->findChord(m->tick(), 0);
        ASSERT_TRUE(firstChord && !firstChord->notes().empty());
        const RectF ksRPage = grp->rightParen()->ldata()->bbox().translated(grp->rightParen()->pagePos());
        const RectF notePage = firstChord->notes().front()->ldata()->bbox().translated(firstChord->notes().front()->pagePos());
        EXPECT_LT(ksRPage.right(), notePage.left());
    }
}

TEST_F(Engraving_ParenthesesTests, palettePrototypeScalingForFullStaffTargets)
{
    // Regression test for Bug 3: KeySig, TimeSig, and BarLine palette prototypes scale up
    // to match ~4sp full-staff palette symbols while compact targets stay ~2sp.
    std::unique_ptr<MasterScore> score(loadScore(u"single_staff.mscx"));
    ASSERT_TRUE(score);

    rendering::score::LayoutContext ctx(score.get());
    const double sp = score->style().spatium();

    auto layoutProto = [&](ElementType targetType, ParenthesisStyle style) {
        std::unique_ptr<Parenthesis> proto(Factory::createParenthesis(score->dummy()));
        proto->setPaletteMode(ParenthesesMode::BOTH);
        proto->setPaletteTargetType(targetType);
        proto->setParenthesisStyle(style);
        rendering::score::ParenthesisLayout::layoutPaletteParenthesis(proto.get(), proto->mutldata(), ctx);
        return proto;
    };

    for (ParenthesisStyle style : { ParenthesisStyle::PARENTHESIS, ParenthesisStyle::BRACKET }) {
        for (ElementType tallType : { ElementType::KEYSIG, ElementType::TIMESIG, ElementType::BAR_LINE }) {
            auto proto = layoutProto(tallType, style);
            EXPECT_GE(proto->ldata()->bbox().height(), 3.5 * sp);
            const auto& ghosts = proto->ldata()->paletteGhostSymbols.value();
            if (tallType == ElementType::KEYSIG) {
                ASSERT_EQ(ghosts.size(), 3u);
                EXPECT_EQ(ghosts[0].symId, SymId::accidentalSharp);
                EXPECT_EQ(ghosts[1].symId, SymId::accidentalSharp);
                EXPECT_EQ(ghosts[2].symId, SymId::accidentalSharp);
            } else if (tallType == ElementType::TIMESIG) {
                ASSERT_EQ(ghosts.size(), 2u);
                EXPECT_EQ(ghosts[0].symId, SymId::timeSig4);
                EXPECT_EQ(ghosts[1].symId, SymId::timeSig4);
            } else {
                EXPECT_TRUE(ghosts.empty());
            }
        }

        for (ElementType compactType : { ElementType::NOTE, ElementType::ORNAMENT }) {
            auto proto = layoutProto(compactType, style);
            EXPECT_GE(proto->ldata()->bbox().height(), 1.8 * sp);
            EXPECT_LE(proto->ldata()->bbox().height(), 2.5 * sp);
        }

        for (ElementType mediumType : { ElementType::ACCIDENTAL, ElementType::DYNAMIC }) {
            auto proto = layoutProto(mediumType, style);
            EXPECT_GE(proto->ldata()->bbox().height(), 2.7 * sp);
            EXPECT_LE(proto->ldata()->bbox().height(), 3.3 * sp);
        }
    }
}

TEST_F(Engraving_ParenthesesTests, internalTimeSigVerticalExtensionsPreserveDigitY)
{
    // Regression test for Bug 5: changing topExtension / bottomExtension on internal TimeSig
    // parentheses must stretch only the parentheses, keeping numerator/denominator Y invariant.
    std::unique_ptr<MasterScore> score(loadScore(u"single_staff.mscx"));
    ASSERT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    ASSERT_TRUE(m1);
    Segment* tsSeg = m1->first(SegmentType::TimeSig);
    ASSERT_TRUE(tsSeg);
    TimeSig* ts = toTimeSig(tsSeg->element(0));
    ASSERT_TRUE(ts);

    auto verifyCase = [&](const Fraction& sig, const String& numStr, const String& denStr, TimeSigPlacement placement) {
        score->style().set(Sid::timeSigPlacement, placement);
        ts->setSig(sig);
        ts->setNumeratorString(numStr);
        ts->setDenominatorString(denStr);
        score->doLayout();

        ASSERT_GE(ts->internalParentheses()->size(), 2u);
        Parenthesis* pLeft = ts->internalParentheses()->items()[0].paren;
        ASSERT_TRUE(pLeft);

        const double origPzY = ts->ldata()->pz.y();
        const double origPnY = ts->ldata()->pn.y();
        const double origTsY = ts->ldata()->pos().y();
        const double origParenH = pLeft->ldata()->height();
        const double spScale = pLeft->spatium() * pLeft->ldata()->intrinsicMag();

        score->transactionManager()->transaction(TranslatableString::untranslatable("Extend internal TimeSig paren"),
                                                 [&](Transaction&) {
            pLeft->undoChangeProperty(Pid::PARENTHESIS_TOP_EXTENSION, 1.5_sp);
            pLeft->undoChangeProperty(Pid::PARENTHESIS_BOTTOM_EXTENSION, 1.5_sp);
        });
        score->doLayout();

        EXPECT_TRUE(muse::RealIsEqual(ts->ldata()->pz.y(), origPzY));
        EXPECT_TRUE(muse::RealIsEqual(ts->ldata()->pn.y(), origPnY));
        EXPECT_TRUE(muse::RealIsEqual(ts->ldata()->pos().y(), origTsY));
        EXPECT_NEAR(pLeft->ldata()->height() - origParenH, 3.0 * spScale, 1e-3);

        score->transactionManager()->transaction(TranslatableString::untranslatable("Reset internal TimeSig paren"),
                                                 [&](Transaction&) {
            pLeft->undoChangeProperty(Pid::PARENTHESIS_TOP_EXTENSION, 0.0_sp);
            pLeft->undoChangeProperty(Pid::PARENTHESIS_BOTTOM_EXTENSION, 0.0_sp);
        });
        score->doLayout();
    };

    verifyCase(Fraction(5, 8), u"(3+2)", u"8", TimeSigPlacement::NORMAL);
    verifyCase(Fraction(4, 4), u"4", u"(4)", TimeSigPlacement::NORMAL);
    verifyCase(Fraction(5, 8), u"(3+2)", u"8", TimeSigPlacement::ABOVE_STAVES);
}

TEST_F(Engraving_ParenthesesTests, dynamicsPalettePrototypeFilteringAndGhost)
{
    std::unique_ptr<MasterScore> score(loadScore(u"single_staff.mscx"));
    ASSERT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    ASSERT_TRUE(m1);
    Segment* seg0 = m1->first(SegmentType::ChordRest);
    ASSERT_TRUE(seg0);
    score->setNoteRest(seg0, 0, NoteVal(60), Fraction(1, 4));
    score->doLayout();

    Chord* ch = m1->findChord(m1->tick(), 0);
    ASSERT_TRUE(ch && !ch->notes().empty());
    Note* note = ch->notes().front();
    Segment* chordSeg = ch->segment();

    Dynamic* dyn = Factory::createDynamic(chordSeg);
    dyn->setDynamicType(DynamicType::F);
    dyn->setTrack(0);
    chordSeg->add(dyn);

    Expression* expr = Factory::createExpression(chordSeg);
    expr->setPlainText(u"dolce");
    expr->setTrack(0);
    chordSeg->add(expr);

    StaffText* st = Factory::createStaffText(chordSeg);
    st->setPlainText(u"pizz.");
    st->setTrack(0);
    chordSeg->add(st);
    score->doLayout();

    std::unique_ptr<Parenthesis> dynProto(Factory::createParenthesis(score->dummy()));
    dynProto->setPaletteMode(ParenthesesMode::BOTH);
    dynProto->setPaletteTargetType(ElementType::DYNAMIC);
    dynProto->setParenthesisStyle(ParenthesisStyle::PARENTHESIS);

    // 1) Strict prototype acceptance filtering
    EXPECT_TRUE(EditParentheses::canAcceptParenthesisPrototype(dyn, dynProto.get()));
    EXPECT_FALSE(EditParentheses::canAcceptParenthesisPrototype(note, dynProto.get()));
    EXPECT_FALSE(EditParentheses::canAcceptParenthesisPrototype(expr, dynProto.get()));
    EXPECT_FALSE(EditParentheses::canAcceptParenthesisPrototype(st, dynProto.get()));

    // 2) Mixed list selection, segment convenience fallback, and RANGE selection
    score->deselectAll();
    score->select(std::vector<EngravingItem*> { note, dyn, expr, st }, SelectType::ADD);
    EXPECT_EQ(EditParentheses::collectTargetsForPrototype(score.get(), score->selection(), dynProto.get()),
              (std::vector<EngravingItem*> { dyn }));

    score->deselectAll();
    score->select(note);
    EXPECT_EQ(EditParentheses::collectTargetsForPrototype(score.get(), score->selection(), dynProto.get()),
              (std::vector<EngravingItem*> { dyn }));

    score->deselectAll();
    score->select(m1, SelectType::RANGE, 0);
    EXPECT_EQ(EditParentheses::collectTargetsForPrototype(score.get(), score->selection(), dynProto.get()),
              (std::vector<EngravingItem*> { dyn }));

    // 3) Palette ghost symbol is SymId::dynamicForte
    rendering::score::LayoutContext ctx(score.get());
    rendering::score::ParenthesisLayout::layoutPaletteParenthesis(dynProto.get(), dynProto->mutldata(), ctx);
    const auto& ghosts = dynProto->ldata()->paletteGhostSymbols.value();
    ASSERT_EQ(ghosts.size(), 1u);
    EXPECT_EQ(ghosts[0].symId, SymId::dynamicForte);
    EXPECT_TRUE(dynProto->ldata()->bbox().isValid());
}
TEST_F(Engraving_ParenthesesTests, phase3NonSpannerEnablementStyleAndExclusions)
{
    std::unique_ptr<MasterScore> score(loadScore(u"single_staff.mscx"));
    ASSERT_TRUE(score);

    const std::vector<std::pair<ElementType, Sid> > enabledTypes {
        { ElementType::DYNAMIC, Sid::parenthesisStyleDynamics },
        { ElementType::TEMPO_TEXT, Sid::parenthesisStyleTempoAndExpression },
        { ElementType::EXPRESSION, Sid::parenthesisStyleTempoAndExpression },
        { ElementType::TRIPLET_FEEL, Sid::parenthesisStyleTempoAndExpression },
        { ElementType::TUPLET, Sid::parenthesisStyleLinesAndSlurs },
        { ElementType::ARPEGGIO, Sid::parenthesisStyleLinesAndSlurs },
        { ElementType::CHORD_BRACKET, Sid::parenthesisStyleLinesAndSlurs },
        { ElementType::STAFF_TEXT, Sid::parenthesisStyleOther },
        { ElementType::SYSTEM_TEXT, Sid::parenthesisStyleOther },
        { ElementType::REHEARSAL_MARK, Sid::parenthesisStyleOther },
        { ElementType::MARKER, Sid::parenthesisStyleOther },
        { ElementType::JUMP, Sid::parenthesisStyleOther },
        { ElementType::LYRICS, Sid::parenthesisStyleOther },
        { ElementType::FINGERING, Sid::parenthesisStyleOther },
        { ElementType::STICKING, Sid::parenthesisStyleOther },
        { ElementType::PLAYTECH_ANNOTATION, Sid::parenthesisStyleOther },
        { ElementType::INSTRUMENT_CHANGE, Sid::parenthesisStyleOther },
        { ElementType::FIGURED_BASS, Sid::parenthesisStyleOther },
        { ElementType::PLAY_COUNT_TEXT, Sid::parenthesisStyleOther },
        { ElementType::CAPO, Sid::parenthesisStyleOther },
        { ElementType::SOUND_FLAG, Sid::parenthesisStyleOther },
        { ElementType::STRING_TUNINGS, Sid::parenthesisStyleOther },
        { ElementType::HARP_DIAGRAM, Sid::parenthesisStyleOther },
        { ElementType::SYMBOL, Sid::parenthesisStyleOther },
        { ElementType::FSYMBOL, Sid::parenthesisStyleOther },
        { ElementType::AMBITUS, Sid::parenthesisStyleOther },
        { ElementType::CHORDLINE, Sid::parenthesisStyleOther },
        { ElementType::TREMOLO_SINGLECHORD, Sid::parenthesisStyleOther },
        { ElementType::BAGPIPE_EMBELLISHMENT, Sid::parenthesisStyleOther },
        { ElementType::MEASURE_REPEAT, Sid::parenthesisStyleOther },
    };

    for (const auto& [elType, expectedSid] : enabledTypes) {
        std::unique_ptr<EngravingItem> item(Factory::createItem(elType, score->dummy()));
        ASSERT_TRUE(item) << "Failed to create ElementType " << static_cast<int>(elType);
        EXPECT_TRUE(EditParentheses::canHaveParentheses(item.get())) << "ElementType " << static_cast<int>(elType);

        std::unique_ptr<Parenthesis> probe(Factory::createParenthesis(item.get()));
        EXPECT_EQ(probe->getPropertyStyle(Pid::PARENTHESIS_STYLE), expectedSid)
            << "Wrong style Sid for ElementType " << static_cast<int>(elType);
    }

    // Excluded structure/frame/sub-text types must remain rejected
    for (ElementType excludedType : {
        ElementType::TEXT,
        ElementType::INSTRUMENT_NAME,
        ElementType::MEASURE_NUMBER,
        ElementType::MMREST_RANGE,
        ElementType::STAVE_SHARING_LABEL
    }) {
        std::unique_ptr<EngravingItem> item(Factory::createItem(excludedType, score->dummy()));
        ASSERT_TRUE(item);
        EXPECT_FALSE(EditParentheses::canHaveParentheses(item.get())) << "Must reject ElementType " << static_cast<int>(excludedType);
    }
}

TEST_F(Engraving_ParenthesesTests, phase3NonSpannerLiveLayoutRoundtripAndUndo)
{
    std::unique_ptr<MasterScore> score(loadScore(u"single_staff.mscx"));
    ASSERT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    Measure* m2 = m1 ? m1->nextMeasure() : nullptr;
    ASSERT_TRUE(m1 && m2);

    score->setNoteRest(m1->first(SegmentType::ChordRest), 0, NoteVal(60), Fraction(1, 4));
    score->doLayout();

    Chord* ch = m1->findChord(m1->tick(), 0);
    ASSERT_TRUE(ch && !ch->notes().empty());
    Note* note = ch->notes().front();
    Segment* chordSeg = ch->segment();

    Dynamic* dyn = Factory::createDynamic(chordSeg);
    dyn->setDynamicType(DynamicType::F);
    dyn->setTrack(0);
    chordSeg->add(dyn);

    StaffText* framedText = Factory::createStaffText(chordSeg);
    framedText->setPlainText(u"Box");
    framedText->setFrameType(FrameType::RECTANGLE);
    framedText->setTrack(0);
    chordSeg->add(framedText);

    Lyrics* lyr = Factory::createLyrics(ch);
    lyr->setPlainText(u"la");
    lyr->setTrack(0);
    ch->add(lyr);

    Fingering* fing = Factory::createFingering(note);
    fing->setPlainText(u"3");
    fing->setTrack(0);
    note->add(fing);

    Arpeggio* arp = Factory::createArpeggio(ch);
    arp->setArpeggioType(ArpeggioType::NORMAL);
    arp->setTrack(0);
    ch->add(arp);

    ChordBracket* cb = Factory::createChordBracket(ch);
    cb->setTrack(0);
    ch->add(cb);

    TremoloSingleChord* trem = Factory::createTremoloSingleChord(ch);
    trem->setTremoloType(TremoloType::R16);
    trem->setTrack(0);
    ch->add(trem);

    Segment* ambSeg = m1->getSegment(SegmentType::Ambitus, m1->tick());
    Ambitus* amb = Factory::createAmbitus(ambSeg);
    amb->setTrack(0);
    ambSeg->add(amb);

    Symbol* sym = toSymbol(Factory::createItem(ElementType::SYMBOL, note));
    sym->setSym(SymId::fermataAbove);
    sym->setTrack(0);
    note->add(sym);

    Segment* m2Seg = m2->first(SegmentType::ChordRest);
    ASSERT_TRUE(m2Seg);
    if (EngravingItem* oldEl = m2Seg->element(0)) {
        m2Seg->remove(oldEl);
        delete oldEl;
    }
    MeasureRepeat* mr = Factory::createMeasureRepeat(m2Seg);
    mr->setNumMeasures(1);
    mr->setTicks(m2->ticks());
    mr->setDurationType(DurationType::V_MEASURE);
    mr->setTrack(0);
    m2Seg->add(mr);

    Hairpin* hp = toHairpin(Factory::createItem(ElementType::HAIRPIN, score->dummy()));
    hp->setHairpinType(HairpinType::CRESC_HAIRPIN);
    hp->setTrack(0);
    hp->setTrack2(0);
    hp->setTick(m1->tick());
    hp->setTick2(m1->endTick());
    score->addElement(hp);
    score->doLayout();

    ASSERT_FALSE(hp->spannerSegments().empty());
    const double hpStartXBefore = hp->spannerSegments().front()->pagePos().x();

    const std::vector<EngravingItem*> liveHosts { dyn, framedText, lyr, fing, arp, cb, trem, amb, sym, mr };
    score->transactionManager()->transaction(TranslatableString::untranslatable("Parenthesize Phase 3 non-spanners"),
                                             [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, liveHosts);
    });
    score->doLayout();

    EXPECT_TRUE(m2->parenthesisGroups()->empty());
    EXPECT_FALSE(mr->elementParenthesisGroup());
    EXPECT_GT(hp->spannerSegments().front()->pagePos().x(), hpStartXBefore);

    for (EngravingItem* host : liveHosts) {
        ASSERT_TRUE(host->leftParen() && host->rightParen()) << host->typeName();
        EXPECT_FALSE(host->leftParen()->ldata()->isSkipDraw());
        EXPECT_TRUE(host->leftParen()->ldata()->bbox().isValid());
        EXPECT_GT(host->leftParen()->ldata()->bbox().height(), 0.0);
        EXPECT_LT(host->leftParen()->pagePos().x(), host->rightParen()->pagePos().x());

        std::vector<EngravingItem*> scanned;
        host->scanElements([&](EngravingItem* e) { scanned.push_back(e); });
        EXPECT_TRUE(muse::contains(scanned, static_cast<EngravingItem*>(host->leftParen()))) << host->typeName();
        EXPECT_TRUE(muse::contains(scanned, static_cast<EngravingItem*>(host->rightParen()))) << host->typeName();
    }

    const RectF frameBbox = framedText->ldata()->frame;
    EXPECT_LE(framedText->leftParen()->ldata()->bbox().translated(framedText->leftParen()->pos()).right(), frameBbox.left() + 0.05);
    EXPECT_GE(framedText->rightParen()->ldata()->bbox().translated(framedText->rightParen()->pos()).left(), frameBbox.right() - 0.05);

    const String tmpFile = u"phase3_block1_roundtrip.mscx";
    ASSERT_TRUE(ScoreRW::saveScore(score.get(), tmpFile));
    std::unique_ptr<MasterScore> reloaded(ScoreRW::readScore(tmpFile, /*isAbsolutePath*/ true));
    muse::io::File::remove(tmpFile);
    ASSERT_TRUE(reloaded);

    Measure* rm1 = reloaded->firstMeasure();
    Measure* rm2 = rm1 ? rm1->nextMeasure() : nullptr;
    ASSERT_TRUE(rm1 && rm2);
    Chord* rch = rm1->findChord(rm1->tick(), 0);
    ASSERT_TRUE(rch && rch->arpeggio() && rch->tremoloSingleChord());
    EXPECT_TRUE(rch->arpeggio()->leftParen() && rch->arpeggio()->rightParen());
    EXPECT_TRUE(rch->tremoloSingleChord()->leftParen() && rch->tremoloSingleChord()->rightParen());
    ASSERT_FALSE(rch->lyrics().empty());
    EXPECT_TRUE(rch->lyrics().front()->leftParen() && rch->lyrics().front()->rightParen());
    MeasureRepeat* rmr = toMeasureRepeat(rm2->first(SegmentType::ChordRest)->element(0));
    ASSERT_TRUE(rmr && rmr->isMeasureRepeat());
    EXPECT_TRUE(rmr->leftParen() && rmr->rightParen());

    score->undoRedo(/*undo*/ true, nullptr);
    score->doLayout();
    for (EngravingItem* host : liveHosts) {
        EXPECT_FALSE(host->leftParen());
        EXPECT_FALSE(host->rightParen());
    }
    score->undoRedo(/*undo*/ false, nullptr);
    score->doLayout();
    for (EngravingItem* host : liveHosts) {
        EXPECT_TRUE(host->leftParen() && host->rightParen());
    }
}

TEST_F(Engraving_ParenthesesTests, systemObjectParenthesesReplicationHideEmptyStavesAndExcerptSync)
{
    static const std::string xml
        =
            R"XML(<?xml version="1.0" encoding="UTF-8"?>
<museScore version="5.00">
  <Score>
    <Part id="1"><Staff id="1"><StaffType group="pitched"><name>stdNormal</name></StaffType></Staff><Instrument/></Part>
    <Part id="2"><Staff id="2"><StaffType group="pitched"><name>stdNormal</name></StaffType></Staff><Instrument/></Part>
    <Part id="3"><Staff id="3"><StaffType group="pitched"><name>stdNormal</name></StaffType></Staff><Instrument/></Part>
    <Staff id="1">
      <Measure><voice><TimeSig><sigN>4</sigN><sigD>4</sigD></TimeSig><Rest><durationType>measure</durationType><duration>4/4</duration></Rest></voice></Measure>
      <Measure><voice><Rest><durationType>measure</durationType><duration>4/4</duration></Rest></voice></Measure>
    </Staff>
    <Staff id="2">
      <Measure><voice><TimeSig><sigN>4</sigN><sigD>4</sigD></TimeSig><Chord><durationType>whole</durationType><Note><pitch>60</pitch><tpc>14</tpc></Note></Chord></voice></Measure>
      <Measure><voice><Rest><durationType>measure</durationType><duration>4/4</duration></Rest></voice></Measure>
    </Staff>
    <Staff id="3">
      <Measure><voice><TimeSig><sigN>4</sigN><sigD>4</sigD></TimeSig><Chord><durationType>whole</durationType><Note><pitch>64</pitch><tpc>18</tpc></Note></Chord></voice></Measure>
      <Measure><voice><Chord><durationType>whole</durationType><Note><pitch>67</pitch><tpc>15</tpc></Note></Chord></voice></Measure>
    </Staff>
  </Score>
</museScore>)XML";

    std::unique_ptr<MasterScore> score(readXmlScore(xml, u"phase3_sysobj_test.mscx"));
    ASSERT_TRUE(score);
    ASSERT_EQ(score->nstaves(), 3u);
    score->doLayout();

    Excerpt* excerpt = Excerpt::createExcerptsFromParts({ score->parts().at(2) }, score.get()).front();
    ASSERT_TRUE(excerpt);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Setup system object staff and excerpt"),
                                             [&](Transaction& tx) {
        EditPart::addSystemObjects(tx, score.get(), { score->staff(2) });
        score->initAndAddExcerpt(excerpt, false);
    });
    score->doLayout();
    Score* exScore = excerpt->excerptScore();
    ASSERT_TRUE(exScore);

    Measure* m1 = score->firstMeasure();
    Segment* seg1 = m1 ? m1->first(SegmentType::ChordRest) : nullptr;
    ASSERT_TRUE(seg1);

    TempoText* tempo0 = Factory::createTempoText(seg1);
    tempo0->setPlainText(u"Allegro");
    tempo0->setTrack(0);

    RehearsalMark* mark0 = Factory::createRehearsalMark(seg1);
    mark0->setPlainText(u"A");
    mark0->setTrack(0);

    SystemText* sysTxt0 = Factory::createSystemText(seg1);
    sysTxt0->setPlainText(u"rit.");
    sysTxt0->setTrack(0);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Add system objects"), [&](Transaction&) {
        score->undoAddElement(tempo0);
        score->undoAddElement(mark0);
        score->undoAddElement(sysTxt0);
    });
    score->doLayout();

    auto findLinkedOnStaff = [](const EngravingItem* src, const Staff* targetStaff) -> EngravingItem* {
        return src ? src->findLinkedInStaff(targetStaff) : nullptr;
    };

    EngravingItem* tempo2 = findLinkedOnStaff(tempo0, score->staff(2));
    EngravingItem* mark2 = findLinkedOnStaff(mark0, score->staff(2));
    EngravingItem* sysTxt2 = findLinkedOnStaff(sysTxt0, score->staff(2));
    EngravingItem* tempoEx = tempo0->findLinkedInScore(exScore);
    EngravingItem* markEx = mark0->findLinkedInScore(exScore);
    EngravingItem* sysTxtEx = sysTxt0->findLinkedInScore(exScore);
    ASSERT_TRUE(tempo2 && mark2 && sysTxt2 && tempoEx && markEx && sysTxtEx);

    // 1) Adding parentheses on Staff 0 replicates synchronously to Staff 2 and Excerpt with matching tracks
    score->transactionManager()->transaction(TranslatableString::untranslatable("Parenthesize system objects"),
                                             [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, { tempo0, mark0, sysTxt0 });
    });
    score->doLayout();
    exScore->doLayout();

    for (EngravingItem* copy : { static_cast<EngravingItem*>(tempo0), static_cast<EngravingItem*>(mark0),
                                 static_cast<EngravingItem*>(sysTxt0), tempo2, mark2, sysTxt2, tempoEx, markEx, sysTxtEx }) {
        ASSERT_TRUE(copy->leftParen() && copy->rightParen()) << copy->typeName();
        EXPECT_EQ(copy->leftParen()->track(), copy->track());
        EXPECT_EQ(copy->rightParen()->track(), copy->track());
    }

    // 2) Editing parenthesis style propagates across systemObjectStaves and Excerpt
    score->transactionManager()->transaction(TranslatableString::untranslatable("Switch system object parens to bracket"),
                                             [&](Transaction&) {
        tempo0->leftParen()->undoChangeProperty(Pid::PARENTHESIS_STYLE, ParenthesisStyle::BRACKET, PropertyFlags::UNSTYLED);
    });
    score->doLayout();
    exScore->doLayout();
    EXPECT_EQ(tempo2->leftParen()->parenthesisStyle(), ParenthesisStyle::BRACKET);
    EXPECT_EQ(tempoEx->leftParen()->parenthesisStyle(), ParenthesisStyle::BRACKET);

    // 3) Hide empty staves: Staff 0 is empty -> Staff 0's TempoText migrates to Staff 1 (effectiveStaffIdx == 1)
    score->style().set(Sid::hideEmptyStaves, true);
    score->style().set(Sid::dontHideStavesInFirstSystem, false);
    score->doLayout();

    EXPECT_EQ(tempo0->effectiveStaffIdx(), 1u);
    EXPECT_EQ(tempo0->leftParen()->effectiveStaffIdx(), 1u);
    EXPECT_EQ(tempo0->rightParen()->effectiveStaffIdx(), 1u);
    EXPECT_TRUE(tempo0->leftParen()->collectForDrawing());
    EXPECT_TRUE(tempo0->rightParen()->collectForDrawing());

    // 4) On Measure 2 (System 2 where Staff 0 & Staff 1 are hidden), Staff 2's system object is omitted (nidx)
    LayoutBreak* lb = Factory::createLayoutBreak(m1);
    lb->setLayoutBreakType(LayoutBreakType::LINE);
    m1->add(lb);

    Measure* m2 = m1->nextMeasure();
    Segment* seg2 = m2 ? m2->first(SegmentType::ChordRest) : nullptr;
    ASSERT_TRUE(seg2);
    SystemText* m2Sys0 = Factory::createSystemText(seg2);
    m2Sys0->setPlainText(u"molto");
    m2Sys0->setTrack(0);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Add parenthesized m2 system text"),
                                             [&](Transaction& tx) {
        score->undoAddElement(m2Sys0);
        EditParentheses::addParenthesesToItems(tx, { m2Sys0 });
    });
    score->doLayout();

    EngravingItem* m2Sys2 = findLinkedOnStaff(m2Sys0, score->staff(2));
    ASSERT_TRUE(m2Sys2 && m2Sys2->leftParen() && m2Sys0->leftParen());
    EXPECT_EQ(m2Sys0->effectiveStaffIdx(), 2u);
    EXPECT_EQ(m2Sys0->leftParen()->effectiveStaffIdx(), 2u);
    EXPECT_TRUE(m2Sys0->leftParen()->collectForDrawing());
    EXPECT_EQ(m2Sys2->effectiveStaffIdx(), muse::nidx);
    EXPECT_EQ(m2Sys2->leftParen()->effectiveStaffIdx(), muse::nidx);
    EXPECT_FALSE(m2Sys2->leftParen()->collectForDrawing());

    // 5) Deleting parentheses removes across all systemObjectStaves and Excerpt; Undo restores
    score->transactionManager()->transaction(TranslatableString::untranslatable("Remove system object parens"),
                                             [&](Transaction& tx) {
        EditParentheses::removeParenthesesFromItems(tx, { tempo0 });
    });
    EXPECT_FALSE(tempo0->leftParen());
    EXPECT_FALSE(tempo2->leftParen());
    EXPECT_FALSE(tempoEx->leftParen());

    score->undoRedo(/*undo*/ true, nullptr);
    EXPECT_TRUE(tempo0->leftParen() && tempo0->rightParen());
    EXPECT_TRUE(tempo2->leftParen() && tempo2->rightParen());
    EXPECT_TRUE(tempoEx->leftParen() && tempoEx->rightParen());
}

TEST_F(Engraving_ParenthesesTests, phase3SpannerAndSlurTieEnablementAndCategorySid)
{
    std::unique_ptr<MasterScore> score(loadScore(u"single_staff.mscx"));
    ASSERT_TRUE(score);

    const std::vector<std::pair<ElementType, Sid> > enabledSpanners {
        { ElementType::HAIRPIN, Sid::parenthesisStyleLinesAndSlurs },
        { ElementType::PEDAL, Sid::parenthesisStyleLinesAndSlurs },
        { ElementType::OTTAVA, Sid::parenthesisStyleLinesAndSlurs },
        { ElementType::VOLTA, Sid::parenthesisStyleLinesAndSlurs },
        { ElementType::TEXTLINE, Sid::parenthesisStyleLinesAndSlurs },
        { ElementType::GRADUAL_TEMPO_CHANGE, Sid::parenthesisStyleTempoAndExpression },
        { ElementType::TRILL, Sid::parenthesisStyleLinesAndSlurs },
        { ElementType::VIBRATO, Sid::parenthesisStyleLinesAndSlurs },
        { ElementType::LET_RING, Sid::parenthesisStyleLinesAndSlurs },
        { ElementType::PALM_MUTE, Sid::parenthesisStyleLinesAndSlurs },
        { ElementType::WHAMMY_BAR, Sid::parenthesisStyleLinesAndSlurs },
        { ElementType::PICK_SCRAPE, Sid::parenthesisStyleLinesAndSlurs },
        { ElementType::RASGUEADO, Sid::parenthesisStyleLinesAndSlurs },
        { ElementType::HARMONIC_MARK, Sid::parenthesisStyleLinesAndSlurs },
        { ElementType::GLISSANDO, Sid::parenthesisStyleLinesAndSlurs },
        { ElementType::NOTELINE, Sid::parenthesisStyleLinesAndSlurs },
        { ElementType::LYRICSLINE, Sid::parenthesisStyleLinesAndSlurs },
        { ElementType::GUITAR_BEND, Sid::parenthesisStyleLinesAndSlurs },
        { ElementType::SLUR, Sid::parenthesisStyleLinesAndSlurs },
        { ElementType::TIE, Sid::parenthesisStyleLinesAndSlurs },
        { ElementType::PARTIAL_TIE, Sid::parenthesisStyleLinesAndSlurs },
        { ElementType::LAISSEZ_VIB, Sid::parenthesisStyleLinesAndSlurs },
    };

    for (const auto& [elType, expectedSid] : enabledSpanners) {
        std::unique_ptr<EngravingItem> item(Factory::createItem(elType, score->dummy()));
        ASSERT_TRUE(item) << "Failed to create ElementType " << static_cast<int>(elType);
        EXPECT_TRUE(EditParentheses::canHaveParentheses(item.get())) << "ElementType " << static_cast<int>(elType);

        std::unique_ptr<Parenthesis> probe(Factory::createParenthesis(item.get()));
        EXPECT_EQ(probe->getPropertyStyle(Pid::PARENTHESIS_STYLE), expectedSid)
            << "Wrong style Sid for ElementType " << static_cast<int>(elType);
    }

    // GuitarBendHold is owned by GuitarBend
    std::unique_ptr<GuitarBend> probeBend(toGuitarBend(Factory::createItem(ElementType::GUITAR_BEND, score->dummy())));
    std::unique_ptr<GuitarBendHold> probeHold(new GuitarBendHold(probeBend.get()));
    EXPECT_TRUE(EditParentheses::canHaveParentheses(probeHold.get()));
    std::unique_ptr<Parenthesis> holdParenProbe(Factory::createParenthesis(probeHold.get()));
    EXPECT_EQ(holdParenProbe->getPropertyStyle(Pid::PARENTHESIS_STYLE), Sid::parenthesisStyleLinesAndSlurs);
}

TEST_F(Engraving_ParenthesesTests, phase3SpannerOwnershipInteractionPasteAndRoundtrip)
{
    std::unique_ptr<MasterScore> score(loadScore(u"single_staff.mscx"));
    ASSERT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    Measure* m2 = m1 ? m1->nextMeasure() : nullptr;
    ASSERT_TRUE(m1 && m2);
    score->setNoteRest(m1->first(SegmentType::ChordRest), 0, NoteVal(60), Fraction(1, 2));
    score->setNoteRest(m1->findSegmentR(SegmentType::ChordRest, Fraction(1, 2)), 0, NoteVal(64), Fraction(1, 2));
    score->setNoteRest(m2->first(SegmentType::ChordRest), 0, NoteVal(64), Fraction(1, 2));
    score->doLayout();

    Chord* c1 = m1->findChord(m1->tick(), 0);
    Chord* c2 = m1->findChord(m1->tick() + Fraction(1, 2), 0);
    Chord* c3 = m2->findChord(m2->tick(), 0);
    ASSERT_TRUE(c1 && c2 && c3);

    auto addSpan = [&](ElementType type) -> Spanner* {
        Spanner* sp = toSpanner(Factory::createItem(type, score->dummy()));
        sp->setTrack(0);
        sp->setTrack2(0);
        sp->setTick(m1->tick());
        sp->setTick2(m2->tick());
        score->addElement(sp);
        return sp;
    };

    Hairpin* hp = toHairpin(addSpan(ElementType::HAIRPIN));
    hp->setHairpinType(HairpinType::CRESC_HAIRPIN);
    Hairpin* crescLine = toHairpin(addSpan(ElementType::HAIRPIN));
    crescLine->setHairpinType(HairpinType::CRESC_LINE);
    Spanner* pedal = addSpan(ElementType::PEDAL);
    Spanner* ottava = addSpan(ElementType::OTTAVA);
    Spanner* trill = addSpan(ElementType::TRILL);

    Slur* slur = toSlur(Factory::createItem(ElementType::SLUR, score->dummy()));
    slur->setTrack(0);
    slur->setTrack2(0);
    slur->setStartElement(c1);
    slur->setEndElement(c2);
    slur->setTick(c1->tick());
    slur->setTick2(c2->tick());
    score->addElement(slur);

    Tie* tie = Factory::createTie(c2->notes().front());
    tie->setTrack(0);
    tie->setTrack2(0);
    tie->setStartNote(c2->notes().front());
    tie->setEndNote(c3->notes().front());
    score->addElement(tie);
    score->doLayout();

    const std::vector<Spanner*> liveSpanners { hp, crescLine, pedal, ottava, trill, slur, tie };
    std::vector<EngravingItem*> segTargets;
    for (Spanner* sp : liveSpanners) {
        ASSERT_FALSE(sp->spannerSegments().empty()) << sp->typeName();
        SpannerSegment* seg = sp->frontSegment();
        EXPECT_EQ(EditParentheses::canonicalTarget(seg), static_cast<EngravingItem*>(sp));
        EXPECT_TRUE(EditParentheses::canHaveParentheses(seg));
        segTargets.push_back(seg);
    }

    score->transactionManager()->transaction(TranslatableString::untranslatable("Parenthesize spanners"), [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, segTargets);
    });
    score->doLayout();

    for (Spanner* sp : liveSpanners) {
        ASSERT_TRUE(sp->leftParen() && sp->rightParen()) << sp->typeName();
        EXPECT_EQ(sp->leftParen()->ownershipParentItem(), static_cast<EngravingItem*>(sp));
        EXPECT_EQ(sp->leftParen()->matchingParenthesis(), sp->rightParen());
        EXPECT_TRUE(sp->leftParen()->syncPair());
        EXPECT_EQ(sp->leftParen()->layoutParent(), static_cast<EngravingItem*>(sp->frontSegment()));
        EXPECT_EQ(sp->rightParen()->layoutParent(), static_cast<EngravingItem*>(sp->backSegment()));
        EXPECT_TRUE(sp->leftParen()->ldata()->bbox().isValid());
        EXPECT_FALSE(muse::contains(sp->accessibleChildren(), static_cast<EngravingItem*>(sp->leftParen())));
        EXPECT_TRUE(muse::contains(sp->frontSegment()->accessibleChildren(), static_cast<EngravingItem*>(sp->leftParen())));
        EXPECT_EQ(sp->leftParen()->accessibleParentItem(), static_cast<EngravingItem*>(sp->frontSegment()));
    }

    score->deselectAll();
    score->select(m1, SelectType::RANGE, 0);
    EXPECT_TRUE(muse::contains(score->selection().elements(), static_cast<EngravingItem*>(hp->leftParen())));
    EXPECT_TRUE(muse::contains(score->selection().elements(), static_cast<EngravingItem*>(hp->rightParen())));

    // Alt+Click isolation, isolated delete, Undo/Redo, synced delete
    score->deselectAll();
    score->select(hp->leftParen());
    score->selection().setParenthesisIsolated(hp->leftParen(), true);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Isolated delete"), [&](Transaction&) {
        score->undoRemoveElement(hp->leftParen());
    });
    EXPECT_FALSE(hp->leftParen());
    ASSERT_TRUE(hp->rightParen());
    EXPECT_FALSE(hp->rightParen()->syncPair());

    score->undoRedo(/*undo*/ true, nullptr);
    ASSERT_TRUE(hp->leftParen() && hp->rightParen());
    EXPECT_TRUE(hp->leftParen()->syncPair());

    score->transactionManager()->transaction(TranslatableString::untranslatable("Synced delete"), [&](Transaction&) {
        score->undoRemoveElement(hp->leftParen());
    });
    EXPECT_FALSE(hp->leftParen() || hp->rightParen());

    // Paste copied parenthesis onto SpannerSegment & XML roundtrip
    muse::ByteArray clipData = slur->leftParen()->mimeData(PointF());
    score->deselectAll();
    score->select(hp->frontSegment());
    bool pasted = false;
    score->transactionManager()->transaction(TranslatableString::untranslatable("Paste on Hairpin"), [&](Transaction& tx) {
        pasted = Paste::pasteSymbol(tx, score.get(), clipData, /*view*/ nullptr);
    });
    EXPECT_TRUE(pasted);
    ASSERT_TRUE(hp->leftParen() && hp->rightParen());

    const String tmpFile = u"phase3_block2_spanner_roundtrip.mscx";
    ASSERT_TRUE(ScoreRW::saveScore(score.get(), tmpFile));
    std::unique_ptr<MasterScore> reloaded(ScoreRW::readScore(tmpFile, /*isAbsolutePath*/ true));
    muse::io::File::remove(tmpFile);
    ASSERT_TRUE(reloaded);

    int foundWithParens = 0;
    for (const auto& [tick, sp] : reloaded->spanner()) {
        UNUSED(tick);
        if (sp->leftParen() && sp->rightParen()) {
            ++foundWithParens;
        }
    }
    EXPECT_GE(foundWithParens, 5);
}

TEST_F(Engraving_ParenthesesTests, phase3SpannerAndSlurTieGeometryInvariants)
{
    std::unique_ptr<MasterScore> score(loadScore(u"single_staff.mscx"));
    ASSERT_TRUE(score);

    Measure* m1 = score->firstMeasure();
    Measure* m2 = m1 ? m1->nextMeasure() : nullptr;
    ASSERT_TRUE(m1 && m2);

    // Wide 2-octave jump for diagonal Glissando / NoteLine & long sloped Slur
    score->setNoteRest(m1->first(SegmentType::ChordRest), 0, NoteVal(60), Fraction(1, 2));
    score->setNoteRest(m1->findSegmentR(SegmentType::ChordRest, Fraction(1, 2)), 0, NoteVal(84), Fraction(1, 2));
    score->setNoteRest(m2->first(SegmentType::ChordRest), 0, NoteVal(64), Fraction(1, 2));
    score->setNoteRest(m2->findSegmentR(SegmentType::ChordRest, Fraction(1, 2)), 0, NoteVal(64), Fraction(1, 2));
    score->doLayout();

    Chord* c1 = m1->findChord(m1->tick(), 0);
    Chord* c2 = m1->findChord(m1->tick() + Fraction(1, 2), 0);
    Chord* c3 = m2->findChord(m2->tick(), 0);
    Chord* c4 = m2->findChord(m2->tick() + Fraction(1, 2), 0);
    ASSERT_TRUE(c1 && c2 && c3 && c4);
    Note* n1 = c1->notes().front();
    Note* n2 = c2->notes().front();
    Note* n3 = c3->notes().front();
    Note* n4 = c4->notes().front();

    // 1) Diagonal Glissando across 2 octaves: parens stay compact around parenthesisMinHeight
    Glissando* gliss = Factory::createGlissando(n1);
    gliss->setNoteSpan(n1, n2);
    score->addElement(gliss);

    // 2) Wedge crescendo Hairpin: closed tip compact vs open end >= hairpinHeight
    Hairpin* hp = toHairpin(Factory::createItem(ElementType::HAIRPIN, score->dummy()));
    hp->setHairpinType(HairpinType::CRESC_HAIRPIN);
    hp->setTrack(0);
    hp->setTrack2(0);
    hp->setTick(m1->tick());
    hp->setTick2(m2->endTick());
    score->addElement(hp);

    // 3) Long sloped Slur vs compact Tie & LaissezVib
    Slur* longSlur = toSlur(Factory::createItem(ElementType::SLUR, score->dummy()));
    longSlur->setTrack(0);
    longSlur->setTrack2(0);
    longSlur->setStartElement(c1);
    longSlur->setEndElement(c2);
    longSlur->setTick(c1->tick());
    longSlur->setTick2(c2->tick());
    score->addElement(longSlur);

    Tie* tie = Factory::createTie(n3);
    tie->setTrack(0);
    tie->setTrack2(0);
    tie->setStartNote(n3);
    tie->setEndNote(n4);
    score->addElement(tie);

    LaissezVib* lv = Factory::createLaissezVib(n4);
    lv->setTrack(0);
    lv->setStartNote(n4);
    score->addElement(lv);
    score->doLayout();

    score->transactionManager()->transaction(TranslatableString::untranslatable("Parenthesize geometry spanners"),
                                             [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, { gliss, hp, longSlur, tie, lv });
    });
    score->doLayout();

    const double sp = score->style().spatium();
    const double minH = score->style().styleS(Sid::parenthesisMinHeight).val() * sp;

    // Diagonal Glissando: both parens compact (~minH), far smaller than the 2-octave diagonal bbox height
    ASSERT_TRUE(gliss->leftParen() && gliss->rightParen());
    ASSERT_FALSE(gliss->spannerSegments().empty());
    EXPECT_GT(gliss->frontSegment()->ldata()->bbox().height(), 3.0 * sp);
    EXPECT_NEAR(gliss->leftParen()->ldata()->height(), minH, 0.25 * sp);
    EXPECT_NEAR(gliss->rightParen()->ldata()->height(), minH, 0.25 * sp);
    EXPECT_GT(std::abs(gliss->leftParen()->pagePos().y() - gliss->rightParen()->pagePos().y()), 2.0 * sp);

    // Wedge Hairpin (Group 2): both ends share the open-end height (>= hairpinHeight) and identical vertical alignment
    ASSERT_TRUE(hp->leftParen() && hp->rightParen());
    const double hpHeight = hp->hairpinHeight().val() * sp;
    EXPECT_GE(hp->leftParen()->ldata()->height(), hpHeight);
    EXPECT_GE(hp->rightParen()->ldata()->height(), hpHeight);
    EXPECT_NEAR(hp->leftParen()->ldata()->height(), hp->rightParen()->ldata()->height(), 1e-4);
    EXPECT_NEAR(hp->leftParen()->ldata()->startY(), hp->rightParen()->ldata()->startY(), 1e-4);

    // Long sloped Slur: endpoints sit at different Y near start/end anchors with compact height
    ASSERT_TRUE(longSlur->leftParen() && longSlur->rightParen());
    EXPECT_NEAR(longSlur->leftParen()->ldata()->height(), minH, 0.25 * sp);
    EXPECT_NEAR(longSlur->rightParen()->ldata()->height(), minH, 0.25 * sp);
    EXPECT_GT(std::abs(longSlur->leftParen()->pagePos().y() - longSlur->rightParen()->pagePos().y()), 1.5 * sp);

    // Tie & LaissezVib: valid parens that do not collide with the start/end notehead centers
    ASSERT_TRUE(tie->leftParen() && tie->rightParen());
    EXPECT_TRUE(tie->leftParen()->ldata()->bbox().isValid());
    EXPECT_TRUE(tie->rightParen()->ldata()->bbox().isValid());
    EXPECT_LT(tie->leftParen()->pagePos().x(), tie->rightParen()->pagePos().x());
    const RectF n3Box = n3->ldata()->bbox().translated(n3->pagePos());
    const RectF tieLBox = tie->leftParen()->ldata()->bbox().translated(tie->leftParen()->pagePos());
    EXPECT_FALSE(tieLBox.contains(n3Box.center()));

    ASSERT_TRUE(lv->leftParen() && lv->rightParen());
    EXPECT_TRUE(lv->leftParen()->ldata()->bbox().isValid());
    EXPECT_TRUE(lv->rightParen()->ldata()->bbox().isValid());
    EXPECT_LT(lv->leftParen()->pagePos().x(), lv->rightParen()->pagePos().x());
    const RectF n4Box = n4->ldata()->bbox().translated(n4->pagePos());
    const RectF lvLBox = lv->leftParen()->ldata()->bbox().translated(lv->leftParen()->pagePos());
    EXPECT_FALSE(lvLBox.contains(n4Box.center()));
}

TEST_F(Engraving_ParenthesesTests, phase3SpannerSystemBreaksRepeatAndSingleSided)
{
    static const std::string xml
        =
            R"XML(<?xml version="1.0" encoding="UTF-8"?>
<museScore version="5.00">
  <Score>
    <Part id="1"><Staff id="1"><StaffType group="pitched"><name>stdNormal</name></StaffType></Staff><Instrument/></Part>
    <Staff id="1">
      <Measure><voice><TimeSig><sigN>4</sigN><sigD>4</sigD></TimeSig><Chord><durationType>whole</durationType><Note><pitch>60</pitch><tpc>14</tpc></Note></Chord></voice><LayoutBreak><subtype>line</subtype></LayoutBreak></Measure>
      <Measure><voice><Chord><durationType>whole</durationType><Note><pitch>62</pitch><tpc>16</tpc></Note></Chord></voice><LayoutBreak><subtype>line</subtype></LayoutBreak></Measure>
      <Measure><voice><Chord><durationType>whole</durationType><Note><pitch>64</pitch><tpc>18</tpc></Note></Chord></voice></Measure>
    </Staff>
  </Score>
</museScore>)XML";

    std::unique_ptr<MasterScore> score(readXmlScore(xml, u"phase3_sysbreak_spanner.mscx"));
    ASSERT_TRUE(score);
    score->doLayout();
    ASSERT_EQ(score->systems().size(), 3u);

    Measure* m1 = score->firstMeasure();
    Measure* m2 = m1 ? m1->nextMeasure() : nullptr;
    Measure* m3 = m2 ? m2->nextMeasure() : nullptr;
    ASSERT_TRUE(m1 && m2 && m3);

    Hairpin* hp = toHairpin(Factory::createItem(ElementType::HAIRPIN, score->dummy()));
    hp->setHairpinType(HairpinType::CRESC_HAIRPIN);
    hp->setTrack(0);
    hp->setTrack2(0);
    hp->setTick(m1->tick());
    hp->setTick2(m3->endTick());
    score->addElement(hp);

    Ottava* ottava = toOttava(Factory::createItem(ElementType::OTTAVA, score->dummy()));
    ottava->setTrack(0);
    ottava->setTrack2(0);
    ottava->setTick(m1->tick());
    ottava->setTick2(m3->endTick());
    score->addElement(ottava);

    Chord* c1 = m1->findChord(m1->tick(), 0);
    Chord* c3 = m3->findChord(m3->tick(), 0);
    ASSERT_TRUE(c1 && c3);
    Slur* slur = toSlur(Factory::createItem(ElementType::SLUR, score->dummy()));
    slur->setTrack(0);
    slur->setTrack2(0);
    slur->setStartElement(c1);
    slur->setEndElement(c3);
    slur->setTick(c1->tick());
    slur->setTick2(c3->tick());
    score->addElement(slur);
    score->doLayout();

    ASSERT_EQ(hp->spannerSegments().size(), 3u);
    ASSERT_EQ(ottava->spannerSegments().size(), 3u);
    ASSERT_EQ(slur->spannerSegments().size(), 3u);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Parenthesize 3-system spanners"), [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, { hp, ottava, slur });
    });
    score->doLayout();

    // 1) Default false: only BEGIN/END have canonical parens, zero generated break parens
    EXPECT_FALSE(score->style().styleB(Sid::parenthesisRepeatAtSystemBreak));
    for (Spanner* sp : { static_cast<Spanner*>(hp), static_cast<Spanner*>(ottava) }) {
        EXPECT_NEAR(sp->leftParen()->ldata()->height(), sp->rightParen()->ldata()->height(), 1e-4);
        EXPECT_NEAR(sp->leftParen()->ldata()->startY(), sp->rightParen()->ldata()->startY(), 1e-4);
    }

    // 2) Enable true: generated break parens appear across BEGIN/MIDDLE/END and sync properties
    score->style().set(Sid::parenthesisRepeatAtSystemBreak, true);
    score->doLayout();
    for (Spanner* sp : { static_cast<Spanner*>(hp), static_cast<Spanner*>(ottava) }) {
        EXPECT_NEAR(sp->leftParen()->ldata()->height(), sp->rightParen()->ldata()->height(), 1e-4);
        EXPECT_NEAR(sp->leftParen()->ldata()->startY(), sp->rightParen()->ldata()->startY(), 1e-4);
    }

    score->transactionManager()->transaction(TranslatableString::untranslatable("Switch to brackets"), [&](Transaction&) {
        hp->leftParen()->undoChangeProperty(Pid::PARENTHESIS_STYLE, ParenthesisStyle::BRACKET, PropertyFlags::UNSTYLED);
    });
    score->doLayout();
    EXPECT_EQ(hp->rightParen()->parenthesisStyle(), ParenthesisStyle::BRACKET);
    EXPECT_EQ(hp->segmentAt(0)->rightParen()->parenthesisStyle(), ParenthesisStyle::BRACKET);
    EXPECT_EQ(hp->segmentAt(1)->leftParen()->parenthesisStyle(), ParenthesisStyle::BRACKET);
    EXPECT_EQ(hp->segmentAt(2)->leftParen()->parenthesisStyle(), ParenthesisStyle::BRACKET);

    // 0 bytes of generated break <Parenthesis> tags in XML (only 2 canonical parens x 3 spanners = 6)
    const String tmpFile = u"phase3_sysbreak_spanner_out.mscx";
    ASSERT_TRUE(ScoreRW::saveScore(score.get(), tmpFile));
    muse::ByteArray xmlBytes;
    ASSERT_TRUE(muse::io::File::readFile(tmpFile, xmlBytes));
    muse::io::File::remove(tmpFile);
    const std::string savedXml(xmlBytes.constChar(), xmlBytes.size());
    size_t parenTagCount = 0;
    for (size_t pos = 0; (pos = savedXml.find("<Parenthesis>", pos)) != std::string::npos; pos += 13) {
        ++parenTagCount;
    }
    EXPECT_EQ(parenTagCount, 6u);

    // 3) Single-sided spanner paren (LEFT only) must NOT repeat at breaks or invent a right side
    score->deselectAll();
    score->select(ottava->rightParen());
    score->selection().setParenthesisIsolated(ottava->rightParen(), true);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Remove right Ottava paren"), [&](Transaction&) {
        score->undoRemoveElement(ottava->rightParen());
    });
    score->doLayout();
    ASSERT_TRUE(ottava->leftParen() && !ottava->rightParen());
    EXPECT_EQ(ottava->leftParen()->spannerSegment(), ottava->segmentAt(0));
    for (SpannerSegment* seg : ottava->spannerSegments()) {
        EXPECT_FALSE(seg->leftParen() || seg->rightParen());
    }

    // 4) Resetting parenthesisRepeatAtSystemBreak to false cleans all generated break parens
    score->style().set(Sid::parenthesisRepeatAtSystemBreak, false);
    score->doLayout();
    for (SpannerSegment* seg : hp->spannerSegments()) {
        EXPECT_FALSE(seg->leftParen() || seg->rightParen());
    }
}

TEST_F(Engraving_ParenthesesTests, phase3SystemSpannerReplicationAndExcerptSync)
{
    static const std::string xml
        =
            R"XML(<?xml version="1.0" encoding="UTF-8"?>
<museScore version="5.00">
  <Score>
    <Part id="1"><Staff id="1"><StaffType group="pitched"><name>stdNormal</name></StaffType></Staff><Instrument/></Part>
    <Part id="2"><Staff id="2"><StaffType group="pitched"><name>stdNormal</name></StaffType></Staff><Instrument/></Part>
    <Staff id="1">
      <Measure><voice><TimeSig><sigN>4</sigN><sigD>4</sigD></TimeSig><Chord><durationType>whole</durationType><Note><pitch>60</pitch><tpc>14</tpc></Note></Chord></voice></Measure>
      <Measure><voice><Chord><durationType>whole</durationType><Note><pitch>62</pitch><tpc>16</tpc></Note></Chord></voice></Measure>
    </Staff>
    <Staff id="2">
      <Measure><voice><TimeSig><sigN>4</sigN><sigD>4</sigD></TimeSig><Chord><durationType>whole</durationType><Note><pitch>64</pitch><tpc>18</tpc></Note></Chord></voice></Measure>
      <Measure><voice><Chord><durationType>whole</durationType><Note><pitch>67</pitch><tpc>15</tpc></Note></Chord></voice></Measure>
    </Staff>
  </Score>
</museScore>)XML";

    std::unique_ptr<MasterScore> score(readXmlScore(xml, u"phase3_sysspanner_test.mscx"));
    ASSERT_TRUE(score);
    ASSERT_EQ(score->nstaves(), 2u);
    score->doLayout();

    Excerpt* excerpt = Excerpt::createExcerptsFromParts({ score->parts().at(1) }, score.get()).front();
    ASSERT_TRUE(excerpt);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Setup system object staff and excerpt"),
                                             [&](Transaction& tx) {
        EditPart::addSystemObjects(tx, score.get(), { score->staff(1) });
        score->initAndAddExcerpt(excerpt, false);
    });
    score->doLayout();
    Score* exScore = excerpt->excerptScore();
    ASSERT_TRUE(exScore);

    Measure* m1 = score->firstMeasure();
    Measure* m2 = m1 ? m1->nextMeasure() : nullptr;
    ASSERT_TRUE(m1 && m2);

    Volta* volta0 = toVolta(Factory::createItem(ElementType::VOLTA, score->dummy()));
    volta0->setTrack(0);
    volta0->setTrack2(0);
    volta0->setTick(m1->tick());
    volta0->setTick2(m2->tick());
    volta0->setEndings({ 1 });
    volta0->setText(u"1.");

    GradualTempoChange* gtc0 = toGradualTempoChange(Factory::createItem(ElementType::GRADUAL_TEMPO_CHANGE, score->dummy()));
    gtc0->setTrack(0);
    gtc0->setTrack2(0);
    gtc0->setTick(m1->tick());
    gtc0->setTick2(m2->endTick());
    gtc0->setBeginText(u"rit.");

    score->transactionManager()->transaction(TranslatableString::untranslatable("Add system spanners"), [&](Transaction&) {
        score->undoAddElement(volta0);
        score->undoAddElement(gtc0);
    });
    score->doLayout();
    exScore->doLayout();

    EngravingItem* volta1 = volta0->findLinkedInStaff(score->staff(1));
    EngravingItem* voltaEx = volta0->findLinkedInScore(exScore);
    EngravingItem* gtc1 = gtc0->findLinkedInStaff(score->staff(1));
    EngravingItem* gtcEx = gtc0->findLinkedInScore(exScore);
    ASSERT_TRUE(volta1 && voltaEx && gtc1 && gtcEx);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Parenthesize system spanners"), [&](Transaction& tx) {
        EditParentheses::addParenthesesToItems(tx, { volta0, gtc0 });
    });
    score->doLayout();
    exScore->doLayout();

    for (EngravingItem* copy : { static_cast<EngravingItem*>(volta0), volta1, voltaEx,
                                 static_cast<EngravingItem*>(gtc0), gtc1, gtcEx }) {
        ASSERT_TRUE(copy->leftParen() && copy->rightParen()) << copy->typeName();
        EXPECT_EQ(copy->leftParen()->track(), copy->track());
    }

    score->transactionManager()->transaction(TranslatableString::untranslatable("Style system spanner parens"), [&](Transaction&) {
        gtc0->leftParen()->undoChangeProperty(Pid::PARENTHESIS_STYLE, ParenthesisStyle::BRACKET, PropertyFlags::UNSTYLED);
    });
    EXPECT_EQ(gtc1->leftParen()->parenthesisStyle(), ParenthesisStyle::BRACKET);
    EXPECT_EQ(gtcEx->leftParen()->parenthesisStyle(), ParenthesisStyle::BRACKET);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Remove system spanner parens"), [&](Transaction& tx) {
        EditParentheses::removeParenthesesFromItems(tx, { volta0, gtc0 });
    });
    EXPECT_FALSE(volta0->leftParen() || volta1->leftParen() || voltaEx->leftParen());
    EXPECT_FALSE(gtc0->leftParen() || gtc1->leftParen() || gtcEx->leftParen());
}

TEST_F(Engraving_ParenthesesTests, phase3RangePassageSinglePositionFallback)
{
    static const std::string xml
        =
            R"XML(<?xml version="1.0" encoding="UTF-8"?>
<museScore version="5.00">
  <Score>
    <Part id="1"><Staff id="1"><StaffType group="pitched"><name>stdNormal</name></StaffType></Staff><Instrument/></Part>
    <Staff id="1">
      <Measure><voice>
        <TimeSig><sigN>4</sigN><sigD>4</sigD></TimeSig>
        <Chord><durationType>quarter</durationType><Note><pitch>60</pitch><tpc>14</tpc></Note></Chord>
        <Chord><durationType>quarter</durationType><Note><pitch>62</pitch><tpc>16</tpc></Note></Chord>
        <Chord><durationType>quarter</durationType><Note><pitch>64</pitch><tpc>18</tpc></Note></Chord>
        <Chord><durationType>quarter</durationType><Note><pitch>65</pitch><tpc>13</tpc></Note></Chord>
      </voice></Measure>
    </Staff>
  </Score>
</museScore>)XML";

    std::unique_ptr<MasterScore> score(readXmlScore(xml, u"phase3_range_single_pos.mscx"));
    ASSERT_TRUE(score);
    score->doLayout();

    Measure* m1 = score->firstMeasure();
    ASSERT_TRUE(m1);
    Segment* seg0 = m1->findSegment(SegmentType::ChordRest, Fraction(0, 1));
    Segment* seg1 = m1->findSegment(SegmentType::ChordRest, Fraction(1, 4));
    ASSERT_TRUE(seg0 && seg1);

    Chord* c0 = toChord(seg0->element(0));
    ASSERT_TRUE(c0 && !c0->notes().empty());
    Note* n0 = c0->notes().front();

    // Select 1-position RANGE [0, 1/4): startTick == endTick == 0
    score->selection().setRange(seg0, seg1, 0, 1);
    ASSERT_TRUE(score->selection().isRange());

    std::unique_ptr<Parenthesis> universalPair(Factory::createParenthesis(score->dummy()));
    universalPair->setPaletteMode(ParenthesesMode::BOTH);
    universalPair->setParenthesisStyle(ParenthesisStyle::PARENTHESIS);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Apply universal range single pos"), [&](Transaction& tx) {
        const auto applied = EditParentheses::applyParenthesisToRange(tx, score.get(), score->selection(), universalPair.get());
        EXPECT_FALSE(applied.empty());
    });
    score->doLayout();

    const ParenthesisGroup* group = n0->elementParenthesisGroup();
    ASSERT_TRUE(group);
    ASSERT_TRUE(group->leftParen() && group->rightParen());
    EXPECT_TRUE(group->leftParen()->syncPair());
    EXPECT_TRUE(group->rightParen()->syncPair());
    EXPECT_FALSE(group->leftParen()->spanStaff());
    EXPECT_FALSE(group->rightParen()->spanStaff());
    EXPECT_EQ(group->leftParen()->spanStavesAbove(), 0);
    EXPECT_EQ(group->leftParen()->spanStavesBelow(), 0);
    EXPECT_LT(group->leftParen()->ldata()->height(), 3.0 * score->style().spatium());

    // Toggle removes the coupled single-position pair, and toggling again re-adds a non-spanStaff pair
    score->selection().setRange(seg0, seg1, 0, 1);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Toggle off single pos"), [&](Transaction& tx) {
        EditParentheses::toggleParentheses(tx, score.get(), ParenthesisStyle::PARENTHESIS);
    });
    EXPECT_EQ(n0->elementParenthesisGroup(), nullptr);

    score->selection().setRange(seg0, seg1, 0, 1);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Toggle on single pos"), [&](Transaction& tx) {
        EditParentheses::toggleParentheses(tx, score.get(), ParenthesisStyle::BRACKET);
    });
    const ParenthesisGroup* toggledGroup = n0->elementParenthesisGroup();
    ASSERT_TRUE(toggledGroup && toggledGroup->leftParen() && toggledGroup->rightParen());
    EXPECT_EQ(toggledGroup->leftParen()->parenthesisStyle(), ParenthesisStyle::BRACKET);
    EXPECT_TRUE(toggledGroup->leftParen()->syncPair());
    EXPECT_FALSE(toggledGroup->leftParen()->spanStaff());
}

TEST_F(Engraving_ParenthesesTests, phase3RangePassageMultiPositionOptionA)
{
    static const std::string xml
        =
            R"XML(<?xml version="1.0" encoding="UTF-8"?>
<museScore version="5.00">
  <Score>
    <Part id="1"><Staff id="1"><StaffType group="pitched"><name>stdNormal</name></StaffType></Staff><Instrument/></Part>
    <Staff id="1">
      <Measure><voice>
        <TimeSig><sigN>4</sigN><sigD>4</sigD></TimeSig>
        <Chord><durationType>quarter</durationType><Note><pitch>60</pitch><tpc>14</tpc></Note></Chord>
        <Chord><durationType>quarter</durationType><Note><pitch>62</pitch><tpc>16</tpc></Note></Chord>
        <Chord><durationType>quarter</durationType><Note><pitch>64</pitch><tpc>18</tpc></Note></Chord>
        <Chord><durationType>quarter</durationType><Note><pitch>65</pitch><tpc>13</tpc></Note></Chord>
      </voice></Measure>
      <Measure><voice>
        <Chord><durationType>quarter</durationType><Note><pitch>67</pitch><tpc>15</tpc></Note></Chord>
        <Chord><durationType>quarter</durationType><Note><pitch>69</pitch><tpc>17</tpc></Note></Chord>
        <Chord><durationType>quarter</durationType><Note><pitch>71</pitch><tpc>19</tpc></Note></Chord>
        <Chord><durationType>quarter</durationType><Note><pitch>72</pitch><tpc>14</tpc></Note></Chord>
      </voice></Measure>
    </Staff>
  </Score>
</museScore>)XML";

    std::unique_ptr<MasterScore> score(readXmlScore(xml, u"phase3_range_option_a.mscx"));
    ASSERT_TRUE(score);
    score->doLayout();

    Measure* m1 = score->firstMeasure();
    Measure* m2 = m1 ? m1->nextMeasure() : nullptr;
    ASSERT_TRUE(m1 && m2);

    Segment* startSeg = m1->findSegment(SegmentType::ChordRest, Fraction(0, 1));
    Segment* midSeg = m1->findSegment(SegmentType::ChordRest, Fraction(1, 4));
    Segment* endAnchorSeg = m2->findSegment(SegmentType::ChordRest, Fraction(6, 4));
    Segment* endBoundSeg = m2->findSegment(SegmentType::ChordRest, Fraction(7, 4));
    ASSERT_TRUE(startSeg && midSeg && endAnchorSeg && endBoundSeg);

    Note* startNote = toChord(startSeg->element(0))->notes().front();
    Note* midNote = toChord(midSeg->element(0))->notes().front();
    Note* endNote = toChord(endAnchorSeg->element(0))->notes().front();
    ASSERT_TRUE(startNote && midNote && endNote);

    // 1) Universal BOTH prototype creates 2 independent single-sided spanStaff groups (Option A)
    score->selection().setRange(startSeg, endBoundSeg, 0, 1);
    std::unique_ptr<Parenthesis> universalBoth(Factory::createParenthesis(score->dummy()));
    universalBoth->setPaletteMode(ParenthesesMode::BOTH);
    universalBoth->setParenthesisStyle(ParenthesisStyle::PARENTHESIS);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Apply passage parens"), [&](Transaction& tx) {
        const auto applied = EditParentheses::applyParenthesisToRange(tx, score.get(), score->selection(), universalBoth.get());
        EXPECT_EQ(applied.size(), 2u);
    });
    score->doLayout();

    const ParenthesisGroup* startGroup = startNote->elementParenthesisGroup();
    const ParenthesisGroup* endGroup = endNote->elementParenthesisGroup();
    ASSERT_TRUE(startGroup && endGroup);
    EXPECT_NE(startGroup, endGroup);
    EXPECT_EQ(midNote->elementParenthesisGroup(), nullptr);

    ASSERT_TRUE(startGroup->leftParen() && !startGroup->rightParen());
    ASSERT_TRUE(!endGroup->leftParen() && endGroup->rightParen());
    EXPECT_EQ(startGroup->leftParen()->matchingParenthesis(), nullptr);
    EXPECT_EQ(endGroup->rightParen()->matchingParenthesis(), nullptr);

    for (const Parenthesis* p : { startGroup->leftParen(), endGroup->rightParen() }) {
        EXPECT_TRUE(p->spanStaff());
        EXPECT_EQ(p->spanStavesAbove(), 0);
        EXPECT_EQ(p->spanStavesBelow(), 0);
        EXPECT_EQ(p->topExtension(), 0.0_sp);
        EXPECT_EQ(p->bottomExtension(), 0.0_sp);
    }

    // No syncPair coupling between start and end passage parentheses
    score->transactionManager()->transaction(TranslatableString::untranslatable("Edit start only"), [&](Transaction&) {
        startGroup->leftParen()->undoChangeProperty(Pid::PARENTHESIS_STYLE, ParenthesisStyle::BRACKET, PropertyFlags::UNSTYLED);
    });
    EXPECT_EQ(startGroup->leftParen()->parenthesisStyle(), ParenthesisStyle::BRACKET);
    EXPECT_EQ(endGroup->rightParen()->parenthesisStyle(), ParenthesisStyle::PARENTHESIS);

    // Undo both transactions back to clean state
    score->undoRedo(true, 0);
    score->undoRedo(true, 0);
    EXPECT_EQ(startNote->elementParenthesisGroup(), nullptr);
    EXPECT_EQ(endNote->elementParenthesisGroup(), nullptr);

    // 2) Single-sided universal palette icons '(' and ']' set only their respective boundary
    std::unique_ptr<Parenthesis> universalLeft(Factory::createParenthesis(score->dummy()));
    universalLeft->setDirection(DirectionH::LEFT);
    universalLeft->setPaletteMode(ParenthesesMode::LEFT);
    universalLeft->setParenthesisStyle(ParenthesisStyle::PARENTHESIS);

    std::unique_ptr<Parenthesis> universalRight(Factory::createParenthesis(score->dummy()));
    universalRight->setDirection(DirectionH::RIGHT);
    universalRight->setPaletteMode(ParenthesesMode::RIGHT);
    universalRight->setParenthesisStyle(ParenthesisStyle::BRACKET);

    score->selection().setRange(startSeg, endBoundSeg, 0, 1);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Apply LEFT passage paren"), [&](Transaction& tx) {
        const auto applied = EditParentheses::applyParenthesisToRange(tx, score.get(), score->selection(), universalLeft.get());
        EXPECT_EQ(applied.size(), 1u);
    });
    ASSERT_TRUE(startNote->elementParenthesisGroup() && startNote->elementParenthesisGroup()->leftParen());
    EXPECT_EQ(endNote->elementParenthesisGroup(), nullptr);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Apply RIGHT passage bracket"), [&](Transaction& tx) {
        const auto applied = EditParentheses::applyParenthesisToRange(tx, score.get(), score->selection(), universalRight.get());
        EXPECT_EQ(applied.size(), 1u);
    });
    ASSERT_TRUE(startNote->elementParenthesisGroup() && startNote->elementParenthesisGroup()->leftParen());
    EXPECT_EQ(startNote->elementParenthesisGroup()->leftParen()->parenthesisStyle(), ParenthesisStyle::PARENTHESIS);
    ASSERT_TRUE(endNote->elementParenthesisGroup() && endNote->elementParenthesisGroup()->rightParen());
    EXPECT_EQ(endNote->elementParenthesisGroup()->rightParen()->parenthesisStyle(), ParenthesisStyle::BRACKET);

    // 3) Toggle via '(' / '[' adds/switches and removes cleanly
    score->selection().setRange(startSeg, endBoundSeg, 0, 1);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Toggle to BRACKET"), [&](Transaction& tx) {
        EditParentheses::toggleParentheses(tx, score.get(), ParenthesisStyle::BRACKET);
    });
    ASSERT_TRUE(startNote->elementParenthesisGroup() && startNote->elementParenthesisGroup()->leftParen());
    ASSERT_TRUE(endNote->elementParenthesisGroup() && endNote->elementParenthesisGroup()->rightParen());
    EXPECT_EQ(startNote->elementParenthesisGroup()->leftParen()->parenthesisStyle(), ParenthesisStyle::BRACKET);
    EXPECT_EQ(endNote->elementParenthesisGroup()->rightParen()->parenthesisStyle(), ParenthesisStyle::BRACKET);

    score->selection().setRange(startSeg, endBoundSeg, 0, 1);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Toggle BRACKET off"), [&](Transaction& tx) {
        EditParentheses::toggleParentheses(tx, score.get(), ParenthesisStyle::BRACKET);
    });
    EXPECT_EQ(startNote->elementParenthesisGroup(), nullptr);
    EXPECT_EQ(endNote->elementParenthesisGroup(), nullptr);
}

TEST_F(Engraving_ParenthesesTests, phase3RangePassageSustainedNoteAnchor)
{
    static const std::string xml
        =
            R"XML(<?xml version="1.0" encoding="UTF-8"?>
<museScore version="5.00">
  <Score>
    <Part id="1">
      <Staff id="1"><StaffType group="pitched"><name>stdNormal</name></StaffType></Staff>
      <Staff id="2"><StaffType group="pitched"><name>stdNormal</name></StaffType><defaultClef>F</defaultClef></Staff>
      <Instrument/>
    </Part>
    <Staff id="1">
      <Measure><voice>
        <TimeSig><sigN>4</sigN><sigD>4</sigD></TimeSig>
        <Chord><durationType>quarter</durationType><Note><pitch>60</pitch><tpc>14</tpc></Note></Chord>
        <Chord><durationType>quarter</durationType><Note><pitch>64</pitch><tpc>18</tpc></Note></Chord>
        <Chord><durationType>quarter</durationType><Note><pitch>67</pitch><tpc>15</tpc></Note></Chord>
        <Chord><durationType>quarter</durationType><Note><pitch>72</pitch><tpc>14</tpc></Note></Chord>
      </voice></Measure>
      <Measure><voice>
        <Chord><durationType>whole</durationType><Note><pitch>67</pitch><tpc>15</tpc></Note></Chord>
      </voice></Measure>
    </Staff>
    <Staff id="2">
      <Measure><voice>
        <TimeSig><sigN>4</sigN><sigD>4</sigD></TimeSig>
        <Chord><durationType>whole</durationType><Note><pitch>48</pitch><tpc>14</tpc></Note></Chord>
      </voice></Measure>
      <Measure><voice>
        <Chord><durationType>quarter</durationType><Note><pitch>48</pitch><tpc>14</tpc></Note></Chord>
        <Chord><durationType>quarter</durationType><Note><pitch>50</pitch><tpc>16</tpc></Note></Chord>
        <Chord><durationType>quarter</durationType><Note><pitch>52</pitch><tpc>18</tpc></Note></Chord>
        <Chord><durationType>quarter</durationType><Note><pitch>55</pitch><tpc>15</tpc></Note></Chord>
      </voice></Measure>
    </Staff>
  </Score>
</museScore>)XML";

    std::unique_ptr<MasterScore> score(readXmlScore(xml, u"phase3_range_sustained_anchor.mscx"));
    ASSERT_TRUE(score);
    ASSERT_EQ(score->nstaves(), 2u);
    score->doLayout();

    Measure* m1 = score->firstMeasure();
    Measure* m2 = m1 ? m1->nextMeasure() : nullptr;
    ASSERT_TRUE(m1 && m2);

    // At m1 beat 2 (tick 1/4), LH is sustaining its whole note from beat 1; RH has a new quarter note.
    // At m2 beat 4 (tick 7/4), RH is sustaining its whole note from beat 1; LH has a new quarter note.
    Segment* startSeg = m1->findSegment(SegmentType::ChordRest, Fraction(1, 4));
    Segment* endSeg = m2->findSegment(SegmentType::ChordRest, Fraction(7, 4));
    ASSERT_TRUE(startSeg && endSeg);

    Note* rhStartNote = toChord(startSeg->element(0))->notes().front();
    Note* lhEndNote = toChord(endSeg->element(4))->notes().front();
    ASSERT_TRUE(rhStartNote && lhEndNote);

    score->selection().setRange(startSeg, nullptr, 0, 2);
    std::unique_ptr<Parenthesis> universalBracket(Factory::createParenthesis(score->dummy()));
    universalBracket->setPaletteMode(ParenthesesMode::BOTH);
    universalBracket->setParenthesisStyle(ParenthesisStyle::BRACKET);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Apply sustained-note passage brackets"),
                                             [&](Transaction& tx) {
        const auto applied = EditParentheses::applyParenthesisToRange(tx, score.get(), score->selection(), universalBracket.get());
        EXPECT_EQ(applied.size(), 2u);
    });
    score->doLayout();

    const ParenthesisGroup* startGroup = rhStartNote->elementParenthesisGroup();
    const ParenthesisGroup* endGroup = lhEndNote->elementParenthesisGroup();
    ASSERT_TRUE(startGroup && startGroup->leftParen() && !startGroup->rightParen());
    ASSERT_TRUE(endGroup && !endGroup->leftParen() && endGroup->rightParen());

    EXPECT_EQ(startGroup->size(), 1u);
    EXPECT_TRUE(startGroup->leftParen()->spanStaff());
    EXPECT_EQ(startGroup->leftParen()->spanStavesAbove(), 0);
    EXPECT_EQ(startGroup->leftParen()->spanStavesBelow(), 1);

    EXPECT_EQ(endGroup->size(), 1u);
    EXPECT_TRUE(endGroup->rightParen()->spanStaff());
    EXPECT_EQ(endGroup->rightParen()->spanStavesAbove(), 1);
    EXPECT_EQ(endGroup->rightParen()->spanStavesBelow(), 0);

    // Both brackets vertically span both Piano staves (RH top to LH bottom) and sit outside their anchored edge notes
    const System* sys = m1->system();
    ASSERT_TRUE(sys && sys->staves().size() >= 2u);
    const double twoStaffSpan = (sys->staff(1)->y() + score->staff(1)->staffHeight(m1->tick())) - sys->staff(0)->y();
    EXPECT_GE(startGroup->leftParen()->ldata()->height(), twoStaffSpan);
    EXPECT_GE(endGroup->rightParen()->ldata()->height(), twoStaffSpan);
    EXPECT_LT(startGroup->leftParen()->pagePos().x(), rhStartNote->pagePos().x());
    EXPECT_GT(endGroup->rightParen()->pagePos().x(), lhEndNote->pagePos().x());
}

TEST_F(Engraving_ParenthesesTests, phase3RangePassagePartBoundariesAndLedgerOverhang)
{
    static const std::string xml
        =
            R"XML(<?xml version="1.0" encoding="UTF-8"?>
<museScore version="5.00">
  <Score>
    <Part id="1"><Staff id="1"><StaffType group="pitched"><name>stdNormal</name></StaffType></Staff><Instrument/></Part>
    <Part id="2">
      <Staff id="2"><StaffType group="pitched"><name>stdNormal</name></StaffType></Staff>
      <Staff id="3"><StaffType group="pitched"><name>stdNormal</name></StaffType><defaultClef>F</defaultClef></Staff>
      <Instrument/>
    </Part>
    <Part id="3"><Staff id="4"><StaffType group="pitched"><name>stdNormal</name></StaffType><defaultClef>F</defaultClef></Staff><Instrument/></Part>
    <Staff id="1">
      <Measure><voice><TimeSig><sigN>4</sigN><sigD>4</sigD></TimeSig><Chord><durationType>half</durationType><Note><pitch>69</pitch><tpc>17</tpc></Note></Chord><Chord><durationType>half</durationType><Note><pitch>71</pitch><tpc>19</tpc></Note></Chord></voice></Measure>
      <Measure><voice><Chord><durationType>half</durationType><Note><pitch>72</pitch><tpc>14</tpc></Note></Chord><Chord><durationType>half</durationType><Note><pitch>74</pitch><tpc>16</tpc></Note></Chord></voice></Measure>
    </Staff>
    <Staff id="2">
      <Measure><voice><TimeSig><sigN>4</sigN><sigD>4</sigD></TimeSig><Chord><durationType>half</durationType><Note><pitch>84</pitch><tpc>14</tpc></Note></Chord><Chord><durationType>half</durationType><Note><pitch>72</pitch><tpc>14</tpc></Note></Chord></voice></Measure>
      <Measure><voice><Chord><durationType>half</durationType><Note><pitch>74</pitch><tpc>16</tpc></Note></Chord><Chord><durationType>half</durationType><Note><pitch>76</pitch><tpc>18</tpc></Note></Chord></voice></Measure>
    </Staff>
    <Staff id="3">
      <Measure><voice><TimeSig><sigN>4</sigN><sigD>4</sigD></TimeSig><Chord><durationType>half</durationType><Note><pitch>36</pitch><tpc>14</tpc></Note></Chord><Chord><durationType>half</durationType><Note><pitch>48</pitch><tpc>14</tpc></Note></Chord></voice></Measure>
      <Measure><voice><Chord><durationType>half</durationType><Note><pitch>50</pitch><tpc>16</tpc></Note></Chord><Chord><durationType>half</durationType><Note><pitch>52</pitch><tpc>18</tpc></Note></Chord></voice></Measure>
    </Staff>
    <Staff id="4">
      <Measure><voice><TimeSig><sigN>4</sigN><sigD>4</sigD></TimeSig><Chord><durationType>half</durationType><Note><pitch>48</pitch><tpc>14</tpc></Note></Chord><Chord><durationType>half</durationType><Note><pitch>50</pitch><tpc>16</tpc></Note></Chord></voice></Measure>
      <Measure><voice><Chord><durationType>half</durationType><Note><pitch>52</pitch><tpc>18</tpc></Note></Chord><Chord><durationType>half</durationType><Note><pitch>55</pitch><tpc>15</tpc></Note></Chord></voice></Measure>
    </Staff>
  </Score>
</museScore>)XML";

    std::unique_ptr<MasterScore> score(readXmlScore(xml, u"phase3_range_part_boundaries.mscx"));
    ASSERT_TRUE(score);
    ASSERT_EQ(score->nstaves(), 4u);
    ASSERT_EQ(score->parts().size(), 3u);
    score->doLayout();

    Measure* m1 = score->firstMeasure();
    Measure* m2 = m1 ? m1->nextMeasure() : nullptr;
    ASSERT_TRUE(m1 && m2);
    Segment* startSeg = m1->findSegment(SegmentType::ChordRest, Fraction(0, 1));
    Segment* endSeg = m2->findSegment(SegmentType::ChordRest, Fraction(6, 4));
    ASSERT_TRUE(startSeg && endSeg);

    score->selection().setRange(startSeg, nullptr, 0, 4);
    std::unique_ptr<Parenthesis> universalPair(Factory::createParenthesis(score->dummy()));
    universalPair->setPaletteMode(ParenthesesMode::BOTH);
    universalPair->setParenthesisStyle(ParenthesisStyle::PARENTHESIS);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Apply multi-part passage parens"),
                                             [&](Transaction& tx) {
        const auto applied = EditParentheses::applyParenthesisToRange(tx, score.get(), score->selection(), universalPair.get());
        EXPECT_EQ(applied.size(), 6u);
    });
    score->doLayout();

    Note* vlnStart = toChord(startSeg->element(0))->notes().front();
    Note* pnoRhStart = toChord(startSeg->element(4))->notes().front();
    Note* pnoLhStart = toChord(startSeg->element(8))->notes().front();
    Note* celloStart = toChord(startSeg->element(12))->notes().front();

    Note* vlnEnd = toChord(endSeg->element(0))->notes().front();
    Note* pnoRhEnd = toChord(endSeg->element(4))->notes().front();
    Note* pnoLhEnd = toChord(endSeg->element(8))->notes().front();
    Note* celloEnd = toChord(endSeg->element(12))->notes().front();

    const ParenthesisGroup* vlnStartGrp = vlnStart->elementParenthesisGroup();
    const ParenthesisGroup* pnoStartGrp = pnoRhStart->elementParenthesisGroup();
    const ParenthesisGroup* celloStartGrp = celloStart->elementParenthesisGroup();
    ASSERT_TRUE(vlnStartGrp && pnoStartGrp && celloStartGrp);
    EXPECT_EQ(pnoStartGrp, pnoLhStart->elementParenthesisGroup());
    EXPECT_NE(vlnStartGrp, pnoStartGrp);
    EXPECT_NE(pnoStartGrp, celloStartGrp);

    const ParenthesisGroup* vlnEndGrp = vlnEnd->elementParenthesisGroup();
    const ParenthesisGroup* pnoEndGrp = pnoRhEnd->elementParenthesisGroup();
    const ParenthesisGroup* celloEndGrp = celloEnd->elementParenthesisGroup();
    ASSERT_TRUE(vlnEndGrp && pnoEndGrp && celloEndGrp);
    EXPECT_EQ(pnoEndGrp, pnoLhEnd->elementParenthesisGroup());
    EXPECT_NE(vlnEndGrp, pnoEndGrp);
    EXPECT_NE(pnoEndGrp, celloEndGrp);

    // Violin & Cello span 1 staff each; Piano spans RH + LH plus C6/C2 ledger-line overhang
    EXPECT_EQ(vlnStartGrp->leftParen()->spanStavesAbove(), 0);
    EXPECT_EQ(vlnStartGrp->leftParen()->spanStavesBelow(), 0);
    EXPECT_EQ(pnoStartGrp->leftParen()->spanStavesAbove(), 0);
    EXPECT_EQ(pnoStartGrp->leftParen()->spanStavesBelow(), 1);
    EXPECT_EQ(celloStartGrp->leftParen()->spanStavesAbove(), 0);
    EXPECT_EQ(celloStartGrp->leftParen()->spanStavesBelow(), 0);

    const System* sys = m1->system();
    ASSERT_TRUE(sys && sys->staves().size() >= 4u);
    const double sp = score->style().spatium();
    EXPECT_LT(vlnStartGrp->leftParen()->ldata()->height(), 6.0 * sp);
    EXPECT_LT(celloStartGrp->leftParen()->ldata()->height(), 6.0 * sp);

    const double pnoTopY = sys->staff(1)->y();
    const double pnoBottomY = sys->staff(2)->y() + score->staff(2)->staffHeight(m1->tick());
    const Parenthesis* pnoLeft = pnoStartGrp->leftParen();
    const double pnoParenTop = pnoLeft->ldata()->startY();
    const double pnoParenBottom = pnoLeft->ldata()->startY() + pnoLeft->ldata()->height();
    EXPECT_LT(pnoParenTop, pnoTopY - sp);
    EXPECT_GT(pnoParenBottom, pnoBottomY + sp);
}

TEST_F(Engraving_ParenthesesTests, phase3RangePassageHideEmptyStavesSpacingExcerptAndXmlRoundtrip)
{
    static const std::string xml
        =
            R"XML(<?xml version="1.0" encoding="UTF-8"?>
<museScore version="5.00">
  <Score>
    <Part id="1">
      <Staff id="1"><StaffType group="pitched"><name>stdNormal</name></StaffType></Staff>
      <Staff id="2"><StaffType group="pitched"><name>stdNormal</name></StaffType><defaultClef>F</defaultClef></Staff>
      <Instrument/>
    </Part>
    <Staff id="1">
      <Measure><voice>
        <TimeSig><sigN>4</sigN><sigD>4</sigD></TimeSig>
        <Chord><durationType>quarter</durationType><Note><pitch>60</pitch><tpc>14</tpc></Note></Chord>
        <Chord><durationType>quarter</durationType><Note><pitch>62</pitch><tpc>16</tpc></Note></Chord>
        <Chord><durationType>quarter</durationType><Note><pitch>64</pitch><tpc>18</tpc></Note></Chord>
        <Chord><durationType>quarter</durationType><Note><pitch>65</pitch><tpc>13</tpc></Note></Chord>
      </voice></Measure>
      <Measure><voice>
        <Chord><durationType>quarter</durationType><Note><pitch>67</pitch><tpc>15</tpc></Note></Chord>
        <Chord><durationType>quarter</durationType><Note><pitch>69</pitch><tpc>17</tpc></Note></Chord>
        <Chord><durationType>quarter</durationType><Note><pitch>71</pitch><tpc>19</tpc></Note></Chord>
        <Chord><durationType>quarter</durationType><Note><pitch>72</pitch><tpc>14</tpc></Note></Chord>
      </voice></Measure>
    </Staff>
    <Staff id="2">
      <Measure><voice>
        <TimeSig><sigN>4</sigN><sigD>4</sigD></TimeSig>
        <Rest><durationType>measure</durationType><duration>4/4</duration></Rest>
      </voice></Measure>
      <Measure><voice>
        <Rest><durationType>measure</durationType><duration>4/4</duration></Rest>
      </voice></Measure>
    </Staff>
  </Score>
</museScore>)XML";

    std::unique_ptr<MasterScore> score(readXmlScore(xml, u"phase3_range_hide_excerpt_xml.mscx"));
    ASSERT_TRUE(score);
    ASSERT_EQ(score->nstaves(), 2u);
    score->doLayout();

    Measure* m1 = score->firstMeasure();
    Measure* m2 = m1 ? m1->nextMeasure() : nullptr;
    ASSERT_TRUE(m1 && m2);

    // Select [m1 beat 2 .. m2 beat 4] across both Piano staves:
    // at m1 beat 2, LH has no element (whole rest starts at beat 1), so leftParen anchors on RH with spanStavesBelow == 1
    Segment* startSeg = m1->findSegment(SegmentType::ChordRest, Fraction(1, 4));
    Segment* midSeg = m1->findSegment(SegmentType::ChordRest, Fraction(2, 4));
    Segment* endSeg = m2->findSegment(SegmentType::ChordRest, Fraction(7, 4));
    ASSERT_TRUE(startSeg && midSeg && endSeg);

    Note* rhStartNote = toChord(startSeg->element(0))->notes().front();
    Note* rhMidNote = toChord(midSeg->element(0))->notes().front();
    Note* rhEndNote = toChord(endSeg->element(0))->notes().front();
    ASSERT_TRUE(rhStartNote && rhMidNote && rhEndNote);

    score->selection().setRange(startSeg, nullptr, 0, 2);
    std::unique_ptr<Parenthesis> universalBracket(Factory::createParenthesis(score->dummy()));
    universalBracket->setPaletteMode(ParenthesesMode::BOTH);
    universalBracket->setParenthesisStyle(ParenthesisStyle::BRACKET);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Apply Piano passage brackets"), [&](Transaction& tx) {
        const auto applied = EditParentheses::applyParenthesisToRange(tx, score.get(), score->selection(), universalBracket.get());
        EXPECT_EQ(applied.size(), 2u);
    });
    score->doLayout();

    const ParenthesisGroup* startGroup = rhStartNote->elementParenthesisGroup();
    const ParenthesisGroup* endGroup = rhEndNote->elementParenthesisGroup();
    ASSERT_TRUE(startGroup && startGroup->leftParen());
    ASSERT_TRUE(endGroup && endGroup->rightParen());
    Parenthesis* startParen = startGroup->leftParen();
    Parenthesis* endParen = endGroup->rightParen();

    // 1) HorizontalSpacing: Segment::createShape reserves space for startParen on BOTH spanned staves (0 and 1)
    auto shapeHasParen = [](const Shape& sh, const Parenthesis* p) {
        return std::any_of(sh.elements().begin(), sh.elements().end(), [p](const ShapeElement& se) {
            return se.item() == p;
        });
    };
    EXPECT_TRUE(shapeHasParen(startSeg->staffShape(0), startParen));
    EXPECT_TRUE(shapeHasParen(startSeg->staffShape(1), startParen));

    // 2) Hide empty staves reduces vertical height to the remaining visible RH staff
    const double sp = score->style().spatium();
    const double twoStaffHeight = startParen->ldata()->height();
    score->style().set(Sid::hideEmptyStaves, true);
    score->style().set(Sid::dontHideStavesInFirstSystem, false);
    score->parts().front()->setHideStavesWhenIndividuallyEmpty(true);
    score->doLayout();

    ASSERT_TRUE(m1->system() && m1->system()->staves().size() >= 2u);
    EXPECT_FALSE(m1->system()->staff(1)->show());
    const double hiddenHeight = startParen->ldata()->height();
    EXPECT_LT(hiddenHeight, twoStaffHeight - 3.0 * sp);
    EXPECT_LT(hiddenHeight, 6.0 * sp);

    score->style().set(Sid::hideEmptyStaves, false);
    score->doLayout();
    EXPECT_NEAR(startParen->ldata()->height(), twoStaffHeight, 1e-4);

    // 3) Excerpt cloning: 2-staff Piano excerpt preserves spanStavesBelow == 1; 1-staff linked staff clamps to 0
    Excerpt* pianoExcerpt = Excerpt::createExcerptsFromParts({ score->parts().front() }, score.get()).front();
    ASSERT_TRUE(pianoExcerpt);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Create Piano excerpt"), [&](Transaction&) {
        score->initAndAddExcerpt(pianoExcerpt, false);
    });
    Score* exScore = pianoExcerpt->excerptScore();
    ASSERT_TRUE(exScore);
    exScore->doLayout();
    const EngravingItem* exStartNote = rhStartNote->findLinkedInScore(exScore);
    ASSERT_TRUE(exStartNote && exStartNote->elementParenthesisGroup() && exStartNote->elementParenthesisGroup()->leftParen());
    const Parenthesis* exStartParen = exStartNote->elementParenthesisGroup()->leftParen();
    EXPECT_TRUE(exStartParen->spanStaff());
    EXPECT_EQ(exStartParen->spanStavesAbove(), 0);
    EXPECT_EQ(exStartParen->spanStavesBelow(), 1);

    // Single-staff clone of RH (staff 0 -> new linked staff) clamps spanStavesBelow to 0 while keeping spanStaff == true
    Staff* linkedSingleStaff = Factory::createStaff(score->parts().front());
    linkedSingleStaff->setPart(score->parts().front());
    score->transactionManager()->transaction(TranslatableString::untranslatable("Clone single linked staff"), [&](Transaction&) {
        score->undoInsertStaff(linkedSingleStaff, 2, false);
        Excerpt::cloneStaff(score->staff(0), linkedSingleStaff);
    });
    score->doLayout();
    const EngravingItem* linkedRhStartNote = rhStartNote->findLinkedInStaff(linkedSingleStaff);
    ASSERT_TRUE(linkedRhStartNote && linkedRhStartNote->elementParenthesisGroup()
                && linkedRhStartNote->elementParenthesisGroup()->leftParen());
    const Parenthesis* linkedStartParen = linkedRhStartNote->elementParenthesisGroup()->leftParen();
    EXPECT_TRUE(linkedStartParen->spanStaff());
    EXPECT_EQ(linkedStartParen->spanStavesAbove(), 0);
    EXPECT_EQ(linkedStartParen->spanStavesBelow(), 0);

    // Undo the temporary linked staff insertion before XML roundtrip so score stays a clean 2-staff Piano
    score->undoRedo(true, 0);
    score->doLayout();

    // 4) XML roundtrip & 0-byte default churn (add a normal non-spanStaff notehead pair + set spanStavesAbove=1 on endParen)
    score->transactionManager()->transaction(TranslatableString::untranslatable("Add regular note paren and spanAbove"),
                                             [&](Transaction& tx) {
        EditParentheses::addParenthesesToNotes(tx, { rhMidNote });
        endParen->undoChangeProperty(Pid::PARENTHESIS_SPAN_STAVES_ABOVE, 1);
    });

    const String tmpFile = u"phase3_range_spanstaff_out.mscx";
    ASSERT_TRUE(ScoreRW::saveScore(score.get(), tmpFile));
    muse::ByteArray xmlBytes;
    ASSERT_TRUE(muse::io::File::readFile(tmpFile, xmlBytes));
    const std::string savedXml(xmlBytes.constChar(), xmlBytes.size());

    EXPECT_NE(savedXml.find("<spanStaff>1</spanStaff>"), std::string::npos);
    EXPECT_NE(savedXml.find("<spanStavesBelow>1</spanStavesBelow>"), std::string::npos);
    EXPECT_NE(savedXml.find("<spanStavesAbove>1</spanStavesAbove>"), std::string::npos);
    EXPECT_EQ(savedXml.find("<spanStaff>0</spanStaff>"), std::string::npos);
    EXPECT_EQ(savedXml.find("<spanStavesAbove>0</spanStavesAbove>"), std::string::npos);
    EXPECT_EQ(savedXml.find("<spanStavesBelow>0</spanStavesBelow>"), std::string::npos);

    std::unique_ptr<MasterScore> reloaded(ScoreRW::readScore(tmpFile, /*isAbsolutePath*/ true));
    muse::io::File::remove(tmpFile);
    ASSERT_TRUE(reloaded);
    reloaded->doLayout();

    Measure* rm1 = reloaded->firstMeasure();
    Measure* rm2 = rm1 ? rm1->nextMeasure() : nullptr;
    ASSERT_TRUE(rm1 && rm2);
    Note* rStartNote = toChord(rm1->findSegment(SegmentType::ChordRest, Fraction(1, 4))->element(0))->notes().front();
    Note* rMidNote = toChord(rm1->findSegment(SegmentType::ChordRest, Fraction(2, 4))->element(0))->notes().front();
    Note* rEndNote = toChord(rm2->findSegment(SegmentType::ChordRest, Fraction(7, 4))->element(0))->notes().front();

    ASSERT_TRUE(rStartNote->elementParenthesisGroup() && rStartNote->elementParenthesisGroup()->leftParen());
    EXPECT_TRUE(rStartNote->elementParenthesisGroup()->leftParen()->spanStaff());
    EXPECT_EQ(rStartNote->elementParenthesisGroup()->leftParen()->spanStavesAbove(), 0);
    EXPECT_EQ(rStartNote->elementParenthesisGroup()->leftParen()->spanStavesBelow(), 1);

    ASSERT_TRUE(rEndNote->elementParenthesisGroup() && rEndNote->elementParenthesisGroup()->rightParen());
    EXPECT_TRUE(rEndNote->elementParenthesisGroup()->rightParen()->spanStaff());
    EXPECT_EQ(rEndNote->elementParenthesisGroup()->rightParen()->spanStavesAbove(), 1);
    EXPECT_EQ(rEndNote->elementParenthesisGroup()->rightParen()->spanStavesBelow(), 1);

    ASSERT_TRUE(rMidNote->elementParenthesisGroup() && rMidNote->elementParenthesisGroup()->leftParen());
    EXPECT_FALSE(rMidNote->elementParenthesisGroup()->leftParen()->spanStaff());
    EXPECT_EQ(rMidNote->elementParenthesisGroup()->leftParen()->spanStavesAbove(), 0);
    EXPECT_EQ(rMidNote->elementParenthesisGroup()->leftParen()->spanStavesBelow(), 0);
}
