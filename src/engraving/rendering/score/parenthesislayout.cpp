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

#include "parenthesislayout.h"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <optional>
#include <set>

#include "dom/accidental.h"
#include "dom/articulation.h"
#include "dom/barline.h"
#include "dom/beam.h"
#include "dom/chord.h"
#include "dom/clef.h"
#include "dom/factory.h"
#include "dom/fret.h"
#include "dom/guitarbend.h"
#include "dom/hairpin.h"
#include "dom/harmony.h"
#include "dom/hook.h"
#include "dom/keysig.h"
#include "dom/ledgerline.h"
#include "dom/line.h"
#include "dom/lyrics.h"
#include "dom/measure.h"
#include "dom/note.h"
#include "dom/notedot.h"
#include "dom/parenthesis.h"
#include "dom/rest.h"
#include "dom/score.h"
#include "dom/segment.h"
#include "dom/slurtie.h"
#include "dom/spanner.h"
#include "dom/staff.h"
#include "dom/stafflines.h"
#include "dom/stem.h"
#include "dom/system.h"
#include "dom/text.h"
#include "dom/textlinebase.h"
#include "dom/timesig.h"
#include "dom/tremolotwochord.h"
#include "dom/trill.h"
#include "dom/tuplet.h"
#include "dom/vibrato.h"
#include "horizontalspacing.h"

using namespace mu::engraving;
using namespace mu::engraving::rendering::score;

namespace {
constexpr Spatium MAX_MID_THICKNESS = 0.2_sp;

struct BracketMetrics {
    double lineWidth = 0.0;
    double hookLen = 0.0;
};

staff_idx_t groupMinVStaffIdx(const ParenthesisGroup* group)
{
    staff_idx_t minIdx = muse::nidx;
    if (!group) {
        return minIdx;
    }
    for (const EngravingItem* el : group->elements()) {
        if (!el || el->ldata()->isSkipDraw()) {
            continue;
        }
        const staff_idx_t idx = el->vStaffIdx();
        if (idx != muse::nidx && (minIdx == muse::nidx || idx < minIdx)) {
            minIdx = idx;
        }
    }
    return minIdx;
}

bool isStaffVisibleInMeasure(const Measure* measure, staff_idx_t staffIdx)
{
    if (!measure || staffIdx == muse::nidx) {
        return false;
    }
    const Score* score = measure->score();
    if (!score || staffIdx >= score->nstaves()) {
        return false;
    }
    const Staff* staff = score->staff(staffIdx);
    if (!staff || !staff->show()) {
        return false;
    }
    const System* system = measure->system();
    if (system && staffIdx < system->staves().size() && !system->staff(staffIdx)->show()) {
        return false;
    }
    return true;
}

PointF posRelativeToOwner(const EngravingItem* item, const EngravingItem* owner, staff_idx_t preSpacingAnchorStaff = muse::nidx)
{
    if (owner && owner->isMeasure()) {
        const Measure* measure = toMeasure(owner);
        if (measure->system()) {
            return item->pagePos() - measure->pagePos();
        }
        // Pre-spacing pass (before System exists): walk local pos up to Measure and add staff Y
        PointF pos;
        for (const EngravingItem* cur = item; cur && cur != owner; cur = cur->layoutParent()) {
            pos += cur->pos();
        }
        const staff_idx_t vIdx = item->vStaffIdx();
        if (vIdx != muse::nidx && vIdx < measure->mstaves().size()) {
            pos.ry() += measure->staffLines(vIdx)->y();
            if (preSpacingAnchorStaff != muse::nidx && vIdx > preSpacingAnchorStaff) {
                pos.ry() += static_cast<double>(vIdx - preSpacingAnchorStaff) * 8.0 * measure->spatium();
            }
        }
        return pos;
    }

    PointF pos;
    for (const EngravingItem* cur = item; cur && cur != owner; cur = cur->layoutParent()) {
        pos += cur->pos();
    }
    return pos;
}

const Segment* segmentForElement(const EngravingItem* el)
{
    for (const EngravingItem* cur = el; cur; cur = cur->layoutParent()) {
        if (cur->isSegment()) {
            return toSegment(cur);
        }
    }
    return nullptr;
}

PointF segmentOriginInMeasure(const Measure* measure, const Segment* seg, staff_idx_t staffIdx)
{
    double y = 0.0;
    if (measure && staffIdx != muse::nidx && staffIdx < measure->mstaves().size()) {
        y = measure->staffLines(staffIdx)->y();
        if (measure->system() && staffIdx < measure->system()->staves().size()) {
            y += measure->system()->staff(staffIdx)->y();
        }
    }
    return PointF(seg ? seg->pos().x() : 0.0, y);
}

bool isNoteRestGroup(const ParenthesisGroup* group)
{
    if (!group || group->empty()) {
        return false;
    }
    return std::any_of(group->elements().begin(), group->elements().end(), [](const EngravingItem* el) {
        return el && !el->isMeasureRepeat() && (el->isNote() || el->isRest());
    });
}

bool isAccidentalGroup(const ParenthesisGroup* group)
{
    if (!group || group->empty()) {
        return false;
    }
    return std::all_of(group->elements().begin(), group->elements().end(), [](const EngravingItem* el) {
        return el && el->isAccidental();
    });
}

bool isSignatureOrBarLineGroup(const ParenthesisGroup* group)
{
    if (!group || group->empty()) {
        return false;
    }
    return std::all_of(group->elements().begin(), group->elements().end(), [](const EngravingItem* el) {
        return el && (el->isClef() || el->isKeySig() || el->isTimeSig() || el->isBarLine());
    });
}

struct SignatureGroupBounds {
    double top = 0.0;
    double bottom = 0.0;
    double left = 0.0;
    double right = 0.0;
    double maxMag = 1.0;
    bool valid = false;
};

// Compute unified vertical/horizontal bounds for manual and courtesy Clef/KeySig/TimeSig/BarLine groups.
// Under Sid::smallParens == true, iterate all visible members without the legacy -0.25sp KeySig/BarLine trim
// so low/high key-signature accidentals and barlines are never clipped; under smallParens == false, span at least
// the full staff height [0, staffHeight] united with all member bboxes plus 1sp overhang above and below.
SignatureGroupBounds computeSignatureGroupBounds(const EngravingItem* owner, const std::vector<EngravingItem*>& elements,
                                                 const LayoutContext& ctx)
{
    SignatureGroupBounds bounds;
    if (!owner || elements.empty()) {
        return bounds;
    }

    bool hasVisibleNonSkipped = false;
    for (const EngravingItem* el : elements) {
        if (el && el->visible() && !el->ldata()->isSkipDraw()
            && (!el->isTimeSig() || toTimeSig(el)->showOnThisStaff())) {
            hasVisibleNonSkipped = true;
            break;
        }
    }

    std::vector<const EngravingItem*> activeElements;
    activeElements.reserve(elements.size());
    staff_idx_t anchorStaff = muse::nidx;
    for (const EngravingItem* el : elements) {
        if (!el || el->ldata()->isSkipDraw()) {
            continue;
        }
        if (el->isTimeSig() && !toTimeSig(el)->showOnThisStaff()) {
            continue;
        }
        if (hasVisibleNonSkipped && !el->visible()) {
            continue;
        }
        if (anchorStaff == muse::nidx) {
            anchorStaff = el->vStaffIdx();
        }
        activeElements.push_back(el);
    }

    if (activeElements.empty()) {
        return bounds;
    }

    const bool isSmallParens = ctx.conf().styleB(Sid::smallParens);
    const bool isNonNormalTimeSig = std::all_of(activeElements.begin(), activeElements.end(), [](const EngravingItem* el) {
        return el->isTimeSig() && toTimeSig(el)->timeSigPlacement() != TimeSigPlacement::NORMAL;
    });

    double top = DBL_MAX;
    double bottom = -DBL_MAX;
    double left = DBL_MAX;
    double right = -DBL_MAX;
    double maxMag = 0.0;
    double refSpatium = activeElements.front()->spatium();

    for (const EngravingItem* el : activeElements) {
        const RectF localBbox = el->isBarLine()
                                ? (el->shape().empty() ? el->ldata()->bbox() : el->shape().bbox())
                                : el->ldata()->bbox();
        if (!localBbox.isValid() || (muse::RealIsNull(localBbox.width()) && muse::RealIsNull(localBbox.height()))) {
            continue;
        }

        const PointF relPos = (owner == el) ? PointF() : posRelativeToOwner(el, owner, anchorStaff);
        const RectF elRect = localBbox.translated(relPos);
        const double sp = el->spatium();
        refSpatium = sp;
        maxMag = std::max(maxMag, el->isBarLine() ? el->ldata()->mag() : el->mag());

        left = std::min(left, elRect.left());
        right = std::max(right, elRect.right());

        double elTop = elRect.top();
        double elBottom = elRect.bottom();
        if (isSmallParens) {
            if (el->isKeySig()) {
                elTop -= 0.15 * sp;
                elBottom += 0.15 * sp;
            } else if (el->isClef()) {
                const double trim = std::min(0.25 * sp, 0.25 * elRect.height());
                elTop += trim;
                elBottom -= trim;
            } else if (el->isBarLine()) {
                // Keep small barline parentheses inset inside the outer staff lines
                const double trim = std::min(0.35 * sp, 0.25 * elRect.height());
                elTop += trim;
                elBottom -= trim;
            }
        }

        top = std::min(top, elTop);
        bottom = std::max(bottom, elBottom);
    }

    if (top >= bottom || !std::isfinite(top) || !std::isfinite(bottom)) {
        return bounds;
    }

    if (!isSmallParens) {
        if (!isNonNormalTimeSig) {
            double staffBaseY = 0.0;
            if (owner->isMeasure()) {
                const Measure* m = toMeasure(owner);
                if (anchorStaff != muse::nidx && anchorStaff < m->mstaves().size()) {
                    staffBaseY = m->staffLines(anchorStaff)->y();
                    if (m->system() && anchorStaff < m->system()->staves().size()) {
                        staffBaseY += m->system()->staff(anchorStaff)->y();
                    }
                }
            } else {
                staffBaseY = -owner->pos().y();
            }

            const Staff* st = activeElements.front()->staff();
            const double staffHeight = st ? st->staffHeight(activeElements.front()->tick()) : 4.0 * refSpatium;
            top = std::min(top, staffBaseY);
            bottom = std::max(bottom, staffBaseY + staffHeight);
        }
        top -= refSpatium;
        bottom += refSpatium;
    }

    bounds.top = top;
    bounds.bottom = bottom;
    bounds.left = left;
    bounds.right = right;
    bounds.maxMag = maxMag > 0.0 ? maxMag : 1.0;
    bounds.valid = true;
    return bounds;
}

std::optional<double> validMinHorizontalDistance(const Shape& f, const Shape& s, double spatium)
{
    const double dist = HorizontalSpacing::minHorizontalDistance(f, s, spatium);
    if (!std::isfinite(dist) || dist <= -0.5 * DBL_MAX) {
        return std::nullopt;
    }
    return dist;
}

bool isStandalonePalettePrototype(const Parenthesis* item)
{
    if (!item || !item->score() || !item->score()->isPaletteScore()) {
        return false;
    }

    const EngravingItem* owner = item->ownershipParentItem();
    return !owner || owner->type() == ElementType::DUMMY;
}

struct PaletteParenthesisMetrics {
    double baseHeightSp = 2.0;
    double ghostHeightRatio = 0.50;
    double ghostMaxWidthRatio = 0.85;
};

// Scale parenthesis prototypes so cells match neighboring palette icons.
PaletteParenthesisMetrics paletteMetricsForTarget(ElementType targetType)
{
    switch (targetType) {
    case ElementType::CLEF:
        return { 6.0, 0.88, 0.85 };
    case ElementType::KEYSIG:
        return { 4.8, 0.85, 1.15 };
    case ElementType::TIMESIG:
        return { 3.8, 0.80, 0.85 };
    case ElementType::BAR_LINE:
        return { 3.8, 0.55, 0.85 };
    case ElementType::ACCIDENTAL:
        return { 3.0, 0.78, 0.85 };
    case ElementType::DYNAMIC:
        return { 2.8, 0.78, 0.85 };
    case ElementType::FERMATA:
        return { 2.4, 0.58, 1.00 };
    case ElementType::ORNAMENT:
        return { 2.0, 0.55, 1.05 };
    case ElementType::NOTE:
    case ElementType::ARTICULATION:
    default:
        return {};
    }
}

std::vector<Parenthesis::PaletteGhostSymbol> paletteGhostSymbolsForTarget(const Parenthesis* item, ElementType targetType)
{
    switch (targetType) {
    case ElementType::NOTE:
        return { { SymId::noteheadBlack, PointF() } };
    case ElementType::ACCIDENTAL:
        return { { SymId::accidentalSharp, PointF() } };
    case ElementType::CLEF:
        return { { SymId::gClef, PointF() } };
    case ElementType::TIMESIG: {
        // Stack two '4' glyphs like a 5-line 4/4 time signature in SingleLayout
        const RectF numRect = item->symBbox(SymId::timeSig4);
        const double halfH = 0.5 * numRect.height();
        return {
            { SymId::timeSig4, PointF(0.0, -halfH) },
            { SymId::timeSig4, PointF(0.0, halfH) }
        };
    }
    case ElementType::KEYSIG: {
        // A-major treble key signature (F#5 on line 0, C#5 on line 3, G#5 on line -1)
        const double sp = item->spatium();
        const double sharpWidth = item->symWidth(SymId::accidentalSharp);
        const double gap = item->style().styleS(Sid::keysigAccidentalDistance).toAbsolute(sp);

        const std::array<double, 3> sharpY { 0.0, 1.5 * sp, -0.5 * sp };
        std::vector<Parenthesis::PaletteGhostSymbol> result;
        result.reserve(sharpY.size());

        double x = 0.0;
        for (size_t i = 0; i < sharpY.size(); ++i) {
            const double y = sharpY[i];
            if (i > 0) {
                x += sharpWidth + gap;
                const double prevY = sharpY[i - 1];
                if (y > prevY) {
                    const PointF cutout = item->symSmuflAnchor(SymId::accidentalSharp, SmuflAnchorId::cutOutNW);
                    const double currentCutoutY = y + cutout.y();
                    const double previousCutoutY = prevY + item->symSmuflAnchor(SymId::accidentalSharp, SmuflAnchorId::cutOutSE).y();
                    if (currentCutoutY > previousCutoutY) {
                        x -= cutout.x();
                    }
                } else if (y < prevY) {
                    const PointF cutout = item->symSmuflAnchor(SymId::accidentalSharp, SmuflAnchorId::cutOutSW);
                    const double currentCutoutY = y + cutout.y();
                    const double previousCutoutY = prevY + item->symSmuflAnchor(SymId::accidentalSharp, SmuflAnchorId::cutOutNE).y();
                    if (currentCutoutY < previousCutoutY) {
                        x -= cutout.x();
                    }
                }
            }
            result.push_back({ SymId::accidentalSharp, PointF(x, y) });
        }
        return result;
    }
    case ElementType::ARTICULATION:
        return { { SymId::articAccentAbove, PointF() } };
    case ElementType::FERMATA:
        return { { SymId::fermataAbove, PointF() } };
    case ElementType::ORNAMENT:
        return { { SymId::ornamentTurn, PointF() } };
    case ElementType::DYNAMIC:
        return { { SymId::dynamicForte, PointF() } };
    case ElementType::BAR_LINE:
    default:
        return {};
    }
}

double effectiveRoundMidPointThickness(const Parenthesis* item, const Parenthesis::LayoutData* ldata)
{
    const double spatium = item->spatium();
    const double intrinsicMag = ldata->intrinsicMag();
    const double endThickness = std::max(Parenthesis::MIN_LINE_WIDTH.val(), item->endWidth().val()) * spatium * intrinsicMag;
    const double localMidThickness = std::max(Parenthesis::MIN_LINE_WIDTH.val(), item->midWidth().val()) * spatium * intrinsicMag;
    const double localMidLimit = 2.0 * std::max(0.0, localMidThickness - endThickness) / 1.5;
    const double maxMidPointThickness = std::max(MAX_MID_THICKNESS.toAbsolute(spatium), localMidLimit);
    return std::min(ldata->midPointThickness.value(), maxMidPointThickness);
}

// Clamp lineWidth to at most half the height so opposing hooks never overlap on compact brackets,
// and ensure hookLen is at least lineWidth so the vertical spine remains visible.
BracketMetrics computeBracketMetrics(const Parenthesis* item, double height, double scale)
{
    const double rawLineWidth = std::max(Parenthesis::MIN_LINE_WIDTH.val(), item->bracketLineWidth().val()) * scale;
    const double lineWidth = height > 0.0 ? std::clamp(rawLineWidth, 0.0, 0.5 * height) : rawLineWidth;
    const double hookLen = std::max(item->bracketHookLen().val() * scale, lineWidth);
    return { lineWidth, hookLen };
}

void appendRoundParenthesisPath(PainterPath& path, double xTip, double height, double shoulderX, double midPointThickness,
                                bool leftSide)
{
    const double shoulderYOffset = 0.2 * height;
    const double direction = leftSide ? -1.0 : 1.0;
    const double shoulderForX = xTip + direction * (shoulderX + midPointThickness);
    const double shoulderBackX = xTip + direction * (shoulderX - midPointThickness);

    const PointF topPt(xTip, 0.0);
    const PointF bottomPt(xTip, height);
    const PointF bezier1for(shoulderForX, shoulderYOffset);
    const PointF bezier2for(shoulderForX, height - shoulderYOffset);
    const PointF bezier1back(shoulderBackX, height - shoulderYOffset);
    const PointF bezier2back(shoulderBackX, shoulderYOffset);

    path.moveTo(topPt);
    path.cubicTo(bezier1for, bezier2for, bottomPt);
    path.cubicTo(bezier1back, bezier2back, topPt);
}

void appendBracketPath(PainterPath& path, double xTip, double height, double lineWidth, double hookLen, bool leftSide,
                       DirectionV hookPos = DirectionV::AUTO)
{
    const double direction = leftSide ? -1.0 : 1.0;
    const double outerX = xTip + direction * hookLen;
    const double innerX = xTip + direction * (hookLen - lineWidth);

    if (hookPos == DirectionV::UP) {
        // Above hook only (Gamma shape)
        path.moveTo(PointF(xTip, 0.0));
        path.lineTo(PointF(outerX, 0.0));
        path.lineTo(PointF(outerX, height));
        path.lineTo(PointF(innerX, height));
        path.lineTo(PointF(innerX, lineWidth));
        path.lineTo(PointF(xTip, lineWidth));
        path.closeSubpath();
        return;
    }

    if (hookPos == DirectionV::DOWN) {
        // Below hook only (L shape)
        path.moveTo(PointF(outerX, 0.0));
        path.lineTo(PointF(outerX, height));
        path.lineTo(PointF(xTip, height));
        path.lineTo(PointF(xTip, height - lineWidth));
        path.lineTo(PointF(innerX, height - lineWidth));
        path.lineTo(PointF(innerX, 0.0));
        path.closeSubpath();
        return;
    }

    path.moveTo(PointF(xTip, 0.0));
    path.lineTo(PointF(outerX, 0.0));
    path.lineTo(PointF(outerX, height));
    path.lineTo(PointF(xTip, height));
    path.lineTo(PointF(xTip, height - lineWidth));
    path.lineTo(PointF(innerX, height - lineWidth));
    path.lineTo(PointF(innerX, lineWidth));
    path.lineTo(PointF(xTip, lineWidth));
    path.closeSubpath();
}

std::optional<double> innerBeamEdgeYInStemCoords(const Stem* stem, const Chord* chord, const LayoutContext& ctx)
{
    if (!stem || !chord || !chord->measure() || !chord->measure()->system()) {
        return std::nullopt;
    }

    const bool stemUp = stem->up();
    const PointF stemPagePos = stem->pagePos();
    const double halfStemW = 0.5 * stem->lineWidthMag();
    std::optional<double> innerEdgeY;

    auto accumulateSegments = [&](const std::vector<BeamSegment*>& segments, const PointF& containerPagePos, double beamWidth) {
        const double stemCenterX = stemPagePos.x() - containerPagePos.x();
        for (const BeamSegment* bs : segments) {
            if (!bs) {
                continue;
            }
            const double x1 = bs->line.x1();
            const double x2 = bs->line.x2();
            const double minX = std::min(x1, x2);
            const double maxX = std::max(x1, x2);
            if (stemCenterX < minX - halfStemW - 1.0 || stemCenterX > maxX + halfStemW + 1.0) {
                continue;
            }
            const double dx = x2 - x1;
            const double clampedX = std::clamp(stemCenterX, minX, maxX);
            const double t = muse::RealIsNull(dx) ? 0.0 : (clampedX - x1) / dx;
            const double yInContainer = bs->line.y1() + t * (bs->line.y2() - bs->line.y1());
            const double slope = muse::RealIsNull(dx) ? 0.0 : std::abs((bs->line.y2() - bs->line.y1()) / dx);
            const double halfThick = (0.5 * beamWidth) / std::cos(std::atan(slope));
            const double edgeInContainer = stemUp ? (yInContainer + halfThick) : (yInContainer - halfThick);
            const double edgeInStem = (containerPagePos.y() + edgeInContainer) - stemPagePos.y();
            if (!innerEdgeY.has_value()) {
                innerEdgeY = edgeInStem;
            } else if (stemUp) {
                // Up-stem: beam is above notehead; innermost beam edge has the largest Y (closest to notehead)
                innerEdgeY = std::max(*innerEdgeY, edgeInStem);
            } else {
                // Down-stem: beam is below notehead; innermost beam edge has the smallest Y (closest to notehead)
                innerEdgeY = std::min(*innerEdgeY, edgeInStem);
            }
        }
    };

    if (const Beam* beam = chord->beam(); beam && !beam->beamSegments().empty()) {
        accumulateSegments(beam->beamSegments(), beam->pagePos(), beam->beamWidth());
    }
    if (const TremoloTwoChord* trem = chord->tremoloTwoChord(); trem && !trem->beamSegments().empty()) {
        accumulateSegments(trem->beamSegments(), trem->pagePos(), ctx.conf().styleAbsolute(Sid::beamWidth));
    }

    return innerEdgeY;
}

struct SpannerParenAnchor {
    RectF rect;
    double refY = 0.0; // vertical reference axis (spanner line Y at this end) for Group 2 alignment
    double mag = 1.0;
    double intrinsicMag = 1.0;
    double customPadding = -1.0;
    int verticalBias = 0; // -1 = extend upward, +1 = extend downward, 0 = symmetric
    bool valid = false;
};

void copySpannerBreakParenProperties(Parenthesis* dst, const Parenthesis* src, const SpannerSegment* seg)
{
    if (!dst || !src || !seg) {
        return;
    }

    auto copyStyled = [dst, src](Pid pid) {
        dst->setPropertyFlags(pid, src->propertyFlags(pid));
        if (!src->isStyled(pid)) {
            dst->setProperty(pid, src->getProperty(pid));
        }
    };

    dst->setTrack(seg->track());
    dst->setVisible(src->visible());
    dst->setColor(src->color());
    dst->setZ(src->z());
    dst->setAutoplace(src->autoplace());
    dst->setOffset(src->offset());
    dst->setTopExtension(src->topExtension());
    dst->setBottomExtension(src->bottomExtension());
    dst->setBracketHookPos(src->bracketHookPos());
    dst->setUseSmuflSymbol(false);
    dst->setGenerated(true);
    dst->setSelectable(false);

    copyStyled(Pid::PARENTHESIS_STYLE);
    copyStyled(Pid::PARENTHESIS_MID_WIDTH);
    copyStyled(Pid::PARENTHESIS_END_WIDTH);
    copyStyled(Pid::PARENTHESIS_CURVATURE);
    copyStyled(Pid::PARENTHESIS_BRACKET_LINE_WIDTH);
    copyStyled(Pid::PARENTHESIS_BRACKET_HOOK_LEN);
    dst->styleChanged();
}

void syncGeneratedBreakParen(SpannerSegment* seg, DirectionH side, const Parenthesis* source, bool needed)
{
    if (!seg) {
        return;
    }

    Parenthesis* existing = (side == DirectionH::LEFT) ? seg->leftParen() : seg->rightParen();
    if (!needed || !source) {
        if (existing && existing->generated()) {
            if (existing->selected() && seg->score()) {
                seg->score()->deselect(existing);
            }
            seg->remove(existing);
            delete existing;
        }
        return;
    }

    if (!existing) {
        existing = Factory::createParenthesis(seg);
        existing->setDirection(side);
        existing->setGenerated(true);
        existing->setSelectable(false);
        seg->add(existing);
    }

    copySpannerBreakParenProperties(existing, source, seg);
}

// Group 1: horizontally & vertically variable spanners with symmetric endpoints (sized/placed independently per end).
// Group 2: predominantly horizontal spanners with asymmetric ends (unified height & Y relative to line across all segments).
bool isEndpointAnchoredSpanner(const Spanner* spanner)
{
    if (!spanner) {
        return false;
    }

    if (spanner->isSlurTie()
        || spanner->isGlissando()
        || spanner->isNoteLine()
        || spanner->isGuitarBend()
        || spanner->isGuitarBendHold()) {
        return true;
    }

    if (spanner->isTextLine() && toSLine(spanner)->diagonal()) {
        return true;
    }

    return false;
}

// Group 2 (and diagonal TextLine): TextLineBase, Ottava, Pedal, Volta, GradualTempoChange, etc.
SpannerParenAnchor computeTextLineAnchor(const TextLineBaseSegment* seg, DirectionH side)
{
    const double mag = seg->mag();
    const double sp = seg->spatium();
    const TextLineBase* tl = seg->textLineBase();
    const auto* ld = seg->ldata();
    const bool isDiagonal = tl && tl->diagonal();

    auto uniteBounds = [](RectF& dst, bool& hasDst, const RectF& other) {
        if (!hasDst) {
            dst = other;
            hasDst = true;
            return;
        }
        dst = RectF(PointF(std::min(dst.left(), other.left()), std::min(dst.top(), other.top())),
                    PointF(std::max(dst.right(), other.right()), std::max(dst.bottom(), other.bottom())));
    };

    if (side == DirectionH::LEFT) {
        RectF r;
        bool hasRect = false;
        if (const Text* text = seg->text(); text && !text->empty() && text->ldata()->bbox().isValid()) {
            uniteBounds(r, hasRect, text->ldata()->bbox().translated(text->pos()));
        }
        if (seg->isSingleBeginType() && tl && tl->beginHookType() != HookType::NONE) {
            if (!ld->beginArrow.empty()) {
                uniteBounds(r, hasRect, ld->beginArrow.boundingRect());
            } else if (ld->npoints >= 2 && std::abs(ld->points[1].x() - ld->points[0].x()) <= 1.5 * sp) {
                uniteBounds(r, hasRect, RectF(ld->points[0], ld->points[1]).normalized());
            }
        }
        if (ld->npoints >= 1) {
            uniteBounds(r, hasRect, RectF(ld->points[0], ld->points[0]));
        } else if (!hasRect) {
            r = RectF(PointF(), PointF());
        }
        return { r, 0.0, mag, 1.0, -1.0, 0, true };
    }

    RectF r;
    bool hasRect = false;
    if (seg->isSingleEndType()) {
        if (const Text* endText = seg->endText(); endText && !endText->empty() && endText->ldata()->bbox().isValid()) {
            uniteBounds(r, hasRect, endText->ldata()->bbox().translated(endText->pos()));
        }
        if (tl && tl->endHookType() != HookType::NONE) {
            if (!ld->endArrow.empty()) {
                uniteBounds(r, hasRect, ld->endArrow.boundingRect());
            } else if (ld->npoints >= 2
                       && std::abs(ld->points[ld->npoints - 1].x() - ld->points[ld->npoints - 2].x()) <= 1.5 * sp) {
                uniteBounds(r, hasRect, RectF(ld->points[ld->npoints - 2], ld->points[ld->npoints - 1]).normalized());
            }
        }
    }
    const int npts = ld->npoints;
    if (npts >= 2) {
        uniteBounds(r, hasRect, RectF(ld->points[npts - 1], ld->points[npts - 1]));
    } else if (!hasRect) {
        const PointF endPt = seg->pos2();
        r = RectF(endPt, endPt);
    }
    const double refY = isDiagonal ? seg->pos2().y() : 0.0;
    return { r, refY, mag, 1.0, -1.0, 0, true };
}

SpannerParenAnchor computeTrillAnchor(const TrillSegment* seg, DirectionH side)
{
    RectF r = seg->ldata()->bbox();
    if (!r.isValid()) {
        return {};
    }

    if (side == DirectionH::LEFT && seg->isSingleBeginType()) {
        if (const Accidental* acc = seg->trill()->accidental();
            acc && acc->visible() && !acc->ldata()->isSkipDraw() && acc->ldata()->bbox().isValid()) {
            r = r.united(acc->ldata()->bbox().translated(acc->pos()));
        }
    }

    return { r, 0.0, seg->mag(), 1.0, -1.0, 0, true };
}

// Group 2: Hairpin (line-type delegates to TextLineBase; wedge uses prong endpoints & centerline refY)
SpannerParenAnchor computeHairpinAnchor(const HairpinSegment* seg, DirectionH side)
{
    const Hairpin* hp = seg->hairpin();
    if (hp->isLineType()) {
        return computeTextLineAnchor(seg, side);
    }

    const auto* ld = seg->ldata();
    RectF r;
    double refY = 0.0;
    bool hasAnchor = false;
    if (ld->npoints >= 4) {
        if (side == DirectionH::LEFT) {
            r = RectF(ld->points[0], ld->points[2]).normalized();
            refY = 0.5 * (ld->points[0].y() + ld->points[2].y());
        } else {
            r = RectF(ld->points[1], ld->points[3]).normalized();
            refY = 0.5 * (ld->points[1].y() + ld->points[3].y());
        }
        hasAnchor = true;
    } else {
        r = ld->bbox();
        hasAnchor = r.isValid();
    }

    auto uniteBounds = [&r, &hasAnchor](const RectF& other) {
        if (!hasAnchor) {
            r = other;
            hasAnchor = true;
            return;
        }
        r = RectF(PointF(std::min(r.left(), other.left()), std::min(r.top(), other.top())),
                  PointF(std::max(r.right(), other.right()), std::max(r.bottom(), other.bottom())));
    };

    if (seg->drawCircledTip() && seg->circledTipRadius() > 0.0) {
        const bool tipOnThisSide = (side == DirectionH::LEFT && hp->hairpinType() == HairpinType::CRESC_HAIRPIN && seg->isSingleBeginType())
                                   || (side == DirectionH::RIGHT && hp->hairpinType() == HairpinType::DIM_HAIRPIN
                                       && seg->isSingleEndType());
        if (tipOnThisSide) {
            const double rad = seg->circledTipRadius();
            const PointF c = seg->circledTip();
            uniteBounds(RectF(c.x() - rad, c.y() - rad, 2.0 * rad, 2.0 * rad));
        }
    }

    if (side == DirectionH::LEFT) {
        if (const Text* text = seg->text(); text && !text->empty() && text->ldata()->bbox().isValid()) {
            uniteBounds(text->ldata()->bbox().translated(text->pos()));
        }
    } else if (seg->isSingleEndType()) {
        if (const Text* endText = seg->endText(); endText && !endText->empty() && endText->ldata()->bbox().isValid()) {
            uniteBounds(endText->ldata()->bbox().translated(endText->pos()));
        }
    }

    return { r, refY, seg->mag(), 1.0, -1.0, 0, hasAnchor };
}

// Group 1: Diagonal and curved lines (Glissando, NoteLine, GuitarBend, GuitarBendHold)
SpannerParenAnchor computeDiagonalLineAnchor(const LineSegment* seg, DirectionH side)
{
    const double mag = seg->mag();
    const double sp = seg->spatium();
    const PointF p1(0.0, 0.0);
    const PointF p2 = seg->pos2();

    if (seg->isGuitarBendSegment()) {
        const GuitarBendSegment* bendSeg = toGuitarBendSegment(seg);
        const RectF segBox = bendSeg->ldata()->bbox();
        if (std::hypot(p2.x() - p1.x(), p2.y() - p1.y()) < 0.1 * sp && segBox.isValid()) {
            const double x = (side == DirectionH::LEFT) ? segBox.left() : segBox.right();
            return { RectF(PointF(x, segBox.top()), PointF(x, segBox.bottom())), 0.0, mag, 1.0, -1.0, 0, true };
        }
        if (side == DirectionH::LEFT) {
            return { RectF(p1, p1), p1.y(), mag, 1.0, -1.0, 0, true };
        }
        RectF r(p2, p2);
        if (!bendSeg->ldata()->arrow().empty()) {
            r = r.united(bendSeg->ldata()->arrow().boundingRect());
        }
        if (const GuitarBendText* bt = bendSeg->bendText(); bt && !bt->empty() && bt->ldata()->bbox().isValid()) {
            r = r.united(bt->ldata()->bbox().translated(bt->pos()));
        }
        return { r, p2.y(), mag, 1.0, -1.0, 0, true };
    }

    if (seg->isNoteLineSegment()) {
        const TextLineBaseSegment* tlSeg = toTextLineBaseSegment(seg);
        if (side == DirectionH::LEFT) {
            RectF r(p1, p1);
            if (const Text* text = tlSeg->text(); text && !text->empty() && text->ldata()->bbox().isValid()) {
                r = r.united(text->ldata()->bbox().translated(text->pos()));
            }
            return { r, p1.y(), mag, 1.0, -1.0, 0, true };
        }
        RectF r(p2, p2);
        if (tlSeg->isSingleEndType()) {
            if (const Text* endText = tlSeg->endText(); endText && !endText->empty() && endText->ldata()->bbox().isValid()) {
                r = r.united(endText->ldata()->bbox().translated(endText->pos()));
            }
        }
        return { r, p2.y(), mag, 1.0, -1.0, 0, true };
    }

    const PointF pt = (side == DirectionH::LEFT) ? p1 : p2;
    return { RectF(pt, pt), pt.y(), mag, 1.0, -1.0, 0, true };
}

// Group 1: Slurs and ties — anchored independently at their start/end points (SMuFL LaissezVib uses its local glyph bbox)
SpannerParenAnchor computeSlurTieAnchor(const SlurTieSegment* seg, DirectionH side)
{
    const double mag = seg->mag();
    const double sp = seg->spatium();
    const bool isTieFamily = seg->isTieSegment() || seg->isPartialTieSegment() || seg->isLaissezVibSegment();
    const double customPad = isTieFamily
                             ? std::min(0.1 * sp, seg->style().styleS(Sid::parenthesisInternalPadding).val() * sp)
                             : -1.0;
    const int bias = isTieFamily ? (seg->slurTie()->up() ? -1 : 1) : 0;

    if (seg->isLaissezVibSegment() && seg->style().styleB(Sid::laissezVibUseSmuflSym)) {
        const RectF segBox = seg->ldata()->bbox();
        if (segBox.isValid()) {
            const double x = (side == DirectionH::LEFT) ? segBox.left() : segBox.right();
            return { RectF(PointF(x, segBox.top()), PointF(x, segBox.bottom())), 0.0, mag, 1.0, customPad, bias, true };
        }
    }

    const PointF pt = (side == DirectionH::LEFT) ? seg->ups(Grip::START).pos() : seg->ups(Grip::END).pos();
    return { RectF(pt, pt), pt.y(), mag, 1.0, customPad, bias, true };
}

SpannerParenAnchor computeSpannerParenAnchor(const SpannerSegment* seg, DirectionH side)
{
    if (!seg || seg->ldata()->isSkipDraw()) {
        return {};
    }

    if (seg->isSlurTieSegment()) {
        return computeSlurTieAnchor(toSlurTieSegment(seg), side);
    }
    if (seg->isHairpinSegment()) {
        return computeHairpinAnchor(toHairpinSegment(seg), side);
    }
    if (seg->isGlissandoSegment() || seg->isNoteLineSegment() || seg->isGuitarBendSegment() || seg->isGuitarBendHoldSegment()) {
        return computeDiagonalLineAnchor(toLineSegment(seg), side);
    }
    if (seg->isTrillSegment()) {
        return computeTrillAnchor(toTrillSegment(seg), side);
    }
    if (seg->isTextLineBaseSegment()) {
        return computeTextLineAnchor(toTextLineBaseSegment(seg), side);
    }

    const RectF segBox = seg->ldata()->bbox();
    if (!segBox.isValid()) {
        return {};
    }
    return { segBox, 0.0, seg->mag(), 1.0, -1.0, 0, true };
}
} // namespace

void ParenthesisLayout::layoutParentheses(const EngravingItem* parent, const LayoutContext& ctx)
{
    if (!parent) {
        return;
    }

    // Layout parentheses surrounding an engraving item. Handle padding and placement
    Parenthesis* leftParen = parent->leftParen();
    Parenthesis* rightParen = parent->rightParen();

    if (leftParen || rightParen) {
        if (leftParen) {
            layoutParenthesis(leftParen, leftParen->mutldata(), ctx);
        }

        if (rightParen) {
            layoutParenthesis(rightParen, rightParen->mutldata(), ctx);
        }

        bool itemAddToSkyline = parent->autoplace() && !parent->ldata()->isSkipDraw();
        Shape dummyItemShape = getParentShape(parent);

        layoutParentheses(leftParen, rightParen, dummyItemShape, itemAddToSkyline, ctx);
    }

    if (!parent->isChord() && !parent->isMeasure() && parent->parenthesisGroups()) {
        layoutElementParenthesisGroups(parent, ctx);
    }
}

void ParenthesisLayout::layoutSpannerParentheses(Spanner* spanner, const LayoutContext& ctx)
{
    if (!spanner) {
        return;
    }

    Parenthesis* leftCanon = spanner->leftParen();
    Parenthesis* rightCanon = spanner->rightParen();
    if (!leftCanon && !rightCanon) {
        bool hasAnyBreak = false;
        for (const SpannerSegment* seg : spanner->spannerSegments()) {
            if (seg && ((seg->leftParen() && seg->leftParen()->generated())
                        || (seg->rightParen() && seg->rightParen()->generated()))) {
                hasAnyBreak = true;
                break;
            }
        }
        if (!hasAnyBreak) {
            return;
        }
    }

    SpannerSegment* firstSeg = nullptr;
    SpannerSegment* lastSeg = nullptr;
    for (SpannerSegment* seg : spanner->spannerSegments()) {
        if (!seg || !seg->system()) {
            continue;
        }
        if (seg->isSingleBeginType() && !firstSeg) {
            firstSeg = seg;
        }
        if (seg->isSingleEndType()) {
            lastSeg = seg;
        }
    }

    if (leftCanon) {
        leftCanon->setSpannerSegment(firstSeg);
    }
    if (rightCanon) {
        rightCanon->setSpannerSegment(lastSeg);
    }

    // System-break continuation parentheses apply only to complete canonical pairs (left + right)
    const bool repeatAtBreak = ctx.conf().styleB(Sid::parenthesisRepeatAtSystemBreak) && leftCanon && rightCanon;
    const bool endpointAnchored = isEndpointAnchoredSpanner(spanner);

    struct VerticalSpan {
        double top = 0.0;
        double bottom = 0.0;
    };

    auto computeVerticalSpan = [&ctx](double rawTop, double rawBottom, int verticalBias, double intrinsicMag,
                                      const Parenthesis* paren) -> VerticalSpan {
        const double sp = paren->spatium();
        const double rawHeight = rawBottom - rawTop;
        double ext = ctx.conf().styleS(Sid::parenthesisVerticalExtension).val() * sp * intrinsicMag;
        if (rawHeight < 0.5 * sp * intrinsicMag) {
            ext *= std::clamp(rawHeight / (0.5 * sp * intrinsicMag), 0.5, 1.0);
        }

        double top = rawTop - (verticalBias > 0 ? std::min(ext, 0.1 * sp * intrinsicMag) : ext);
        double bottom = rawBottom + (verticalBias < 0 ? std::min(ext, 0.1 * sp * intrinsicMag) : ext);
        const double minH = std::max(ctx.conf().styleS(Sid::parenthesisMinHeight).val(),
                                     Parenthesis::MIN_CLAMPED_HEIGHT.val()) * sp * intrinsicMag;
        if (bottom - top < minH) {
            if (verticalBias < 0) {
                bottom = rawBottom + std::min(ext, 0.1 * sp * intrinsicMag);
                top = bottom - minH;
            } else if (verticalBias > 0) {
                top = rawTop - std::min(ext, 0.1 * sp * intrinsicMag);
                bottom = top + minH;
            } else {
                const double cy = 0.5 * (top + bottom);
                top = cy - 0.5 * minH;
                bottom = cy + 0.5 * minH;
            }
        }
        return { top, bottom };
    };

    // Group 2: unify raw vertical bounds relative to each end's reference axis (refY) across ALL placed segments
    // BEFORE applying extension / minHeight, so both ends (and any system-break parens) share the exact same height
    // and vertical alignment relative to the spanner line.
    std::optional<VerticalSpan> unifiedRelSpan;
    const Parenthesis* refParen = leftCanon ? leftCanon : rightCanon;
    if (!endpointAnchored && refParen) {
        double rawRelTop = DBL_MAX;
        double rawRelBottom = -DBL_MAX;
        double refIntrinsicMag = 1.0;
        bool hasRaw = false;

        for (const SpannerSegment* seg : spanner->spannerSegments()) {
            if (!seg || !seg->system()) {
                continue;
            }
            for (DirectionH side : { DirectionH::LEFT, DirectionH::RIGHT }) {
                const SpannerParenAnchor a = computeSpannerParenAnchor(seg, side);
                if (!a.valid) {
                    continue;
                }
                rawRelTop = std::min(rawRelTop, a.rect.top() - a.refY);
                rawRelBottom = std::max(rawRelBottom, a.rect.bottom() - a.refY);
                refIntrinsicMag = a.intrinsicMag;
                hasRaw = true;
            }
        }

        if (hasRaw) {
            unifiedRelSpan = computeVerticalSpan(rawRelTop, rawRelBottom, /*verticalBias*/ 0, refIntrinsicMag, refParen);
        }
    }

    auto resolveSpan = [&](const SpannerParenAnchor& anchor, const Parenthesis* paren) -> VerticalSpan {
        if (!anchor.valid || !paren) {
            return {};
        }
        if (unifiedRelSpan.has_value()) {
            return { anchor.refY + unifiedRelSpan->top, anchor.refY + unifiedRelSpan->bottom };
        }
        return computeVerticalSpan(anchor.rect.top(), anchor.rect.bottom(), anchor.verticalBias, anchor.intrinsicMag, paren);
    };

    auto applyLayout = [&ctx](Parenthesis* paren, const SpannerParenAnchor& anchor, DirectionH side, VerticalSpan span) {
        if (!paren) {
            return;
        }
        Parenthesis::LayoutData* ldata = paren->mutldata();
        ldata->setIsSkipDraw(false);
        ldata->setPos(PointF());
        ldata->reset();

        if (!anchor.valid) {
            ldata->setIsSkipDraw(true);
            ldata->setShape(Shape());
            return;
        }

        const double sp = paren->spatium();
        ldata->setMag(anchor.mag);
        ldata->intrinsicMag = anchor.intrinsicMag;
        ldata->startY = span.top;
        ldata->height = span.bottom - span.top;
        applyVerticalExtensions(paren, ldata);
        populateStyleLayoutValues(paren, ldata, anchor.mag, anchor.intrinsicMag);
        createPathAndShape(paren, ldata);

        const double pad = anchor.customPadding >= 0.0
                           ? anchor.customPadding * anchor.intrinsicMag
                           : ctx.conf().styleS(Sid::parenthesisInternalPadding).val() * sp * anchor.intrinsicMag;
        const RectF parenBbox = ldata->bbox();
        ldata->setPosX(side == DirectionH::LEFT
                       ? (anchor.rect.left() - pad - parenBbox.right())
                       : (anchor.rect.right() + pad - parenBbox.left()));
    };

    for (SpannerSegment* seg : spanner->spannerSegments()) {
        if (!seg) {
            continue;
        }
        const bool placed = seg->system() != nullptr;
        syncGeneratedBreakParen(seg, DirectionH::LEFT, leftCanon,
                                placed && repeatAtBreak && (seg->isMiddleType() || seg->isEndType()));
        syncGeneratedBreakParen(seg, DirectionH::RIGHT, rightCanon,
                                placed && repeatAtBreak && (seg->isBeginType() || seg->isMiddleType()));
        if (!placed) {
            continue;
        }

        Parenthesis* leftForSeg = (leftCanon && leftCanon->spannerSegment() == seg)
                                  ? leftCanon
                                  : ((seg->leftParen() && seg->leftParen()->generated()) ? seg->leftParen() : nullptr);
        Parenthesis* rightForSeg = (rightCanon && rightCanon->spannerSegment() == seg)
                                   ? rightCanon
                                   : ((seg->rightParen() && seg->rightParen()->generated()) ? seg->rightParen() : nullptr);

        const SpannerParenAnchor leftAnchor = leftForSeg ? computeSpannerParenAnchor(seg, DirectionH::LEFT) : SpannerParenAnchor {};
        const SpannerParenAnchor rightAnchor = rightForSeg ? computeSpannerParenAnchor(seg, DirectionH::RIGHT) : SpannerParenAnchor {};

        applyLayout(leftForSeg, leftAnchor, DirectionH::LEFT, resolveSpan(leftAnchor, leftForSeg));
        applyLayout(rightForSeg, rightAnchor, DirectionH::RIGHT, resolveSpan(rightAnchor, rightForSeg));

        if (seg->addToSkyline()) {
            const staff_idx_t stfIdx = seg->effectiveStaffIdx();
            if (stfIdx != muse::nidx && stfIdx < seg->system()->staves().size()) {
                Skyline& skyline = seg->system()->staff(stfIdx)->skyline();
                for (Parenthesis* p : { leftForSeg, rightForSeg }) {
                    if (p && p->addToSkyline() && !p->ldata()->isSkipDraw() && !p->shape().empty()) {
                        skyline.add(p->shape().translated(seg->pos() + p->pos()));
                    }
                }
            }
        }
    }
}

void ParenthesisLayout::layoutElementParenthesisGroups(const EngravingItem* owner, const LayoutContext& ctx)
{
    if (!owner) {
        return;
    }
    const ParenthesisGroupList* groups = owner->parenthesisGroups();
    if (!groups) {
        return;
    }

    for (const ParenthesisGroup* group : *groups) {
        layoutParenthesisGroup(owner, group, ctx);
    }
}

void ParenthesisLayout::layoutMeasureAccidentalParenthesisGroups(const Measure* measure, const LayoutContext& ctx)
{
    if (!measure) {
        return;
    }
    const ParenthesisGroupList* groups = measure->parenthesisGroups();
    if (!groups || groups->empty()) {
        return;
    }

    for (const ParenthesisGroup* group : *groups) {
        if (isAccidentalGroup(group)) {
            layoutParenthesisGroup(measure, group, ctx);
        }
    }
}

void ParenthesisLayout::expandAccidentalShapeForParentheses(Accidental* acc)
{
    if (!acc || acc->ldata()->isSkipDraw()) {
        return;
    }

    Shape shape = acc->ldata()->shape();

    if (const ParenthesisGroup* group = acc->elementParenthesisGroup()) {
        // Multi-accidental groups are cleared against the chord as a block after AccidentalsLayout places them,
        // so members keep their tight spacing without feeding group bounds back into column placement.
        if (group->size() > 1) {
            return;
        }
        const Measure* m = acc->findMeasure();
        if (!m) {
            return;
        }
        const PointF accOrigin = posRelativeToOwner(acc, m, groupMinVStaffIdx(group));
        for (const Parenthesis* p : { group->leftParen(), group->rightParen() }) {
            if (!p || !p->addToSkyline() || p->ldata()->isSkipDraw() || p->shape().empty()) {
                continue;
            }
            RectF pRect = p->ldata()->bbox().translated(p->pos() - accOrigin);
            // Tag with `acc` because AccidentalsLayout assumes every ShapeElement in accidental shapes points to an Accidental
            shape.add(pRect, acc);
        }
        acc->mutldata()->setShape(shape);
        return;
    }

    if (acc->leftParen() || acc->rightParen()) {
        for (const Parenthesis* p : { acc->leftParen(), acc->rightParen() }) {
            if (!p || !p->addToSkyline() || p->ldata()->isSkipDraw() || p->shape().empty()) {
                continue;
            }
            shape.add(p->ldata()->bbox().translated(p->pos()), acc);
        }
        acc->mutldata()->setShape(shape);
    }
}

void ParenthesisLayout::layoutPlacedAccidentalGroups(const std::vector<Chord*>& chords,
                                                     const std::vector<Accidental*>& allAccidentals,
                                                     const std::vector<std::pair<Measure*, const ParenthesisGroup*> >& accidentalGroups,
                                                     const LayoutContext& ctx)
{
    for (const auto& [m, group] : accidentalGroups) {
        layoutParenthesisGroup(m, group, ctx);
    }

    for (const auto& [m, group] : accidentalGroups) {
        if (!m || !group || group->size() <= 1) {
            continue;
        }

        std::vector<Accidental*> groupMembers;
        for (EngravingItem* el : group->elements()) {
            if (el && el->isAccidental() && muse::contains(allAccidentals, toAccidental(el))) {
                groupMembers.push_back(toAccidental(el));
            }
        }
        if (groupMembers.empty()) {
            continue;
        }

        const staff_idx_t anchorStaff = groupMinVStaffIdx(group);

        // 1) Shift the entire multi-accidental group left so rightParen clears noteheads, ledger lines, and stems
        if (const Parenthesis* rp = group->rightParen(); rp && !rp->ldata()->isSkipDraw() && !rp->shape().empty()) {
            Shape chordsShape(Shape::Type::Composite);
            for (const Chord* chord : chords) {
                if (!chord) {
                    continue;
                }
                for (const LedgerLine* ledger : chord->ledgerLines()) {
                    if (ledger && !ledger->ldata()->isSkipDraw()) {
                        chordsShape.add(ledger->shape().translated(posRelativeToOwner(ledger, m, anchorStaff)));
                    }
                }
                for (const Note* note : chord->notes()) {
                    if (!note || note->ldata()->isSkipDraw()) {
                        continue;
                    }
                    SymId noteSym = note->ldata()->cachedNoteheadSym;
                    if (noteSym == SymId::noSym) {
                        noteSym = note->noteHead();
                    }
                    chordsShape.add(note->symShapeWithCutouts(noteSym).translated(posRelativeToOwner(note, m, anchorStaff)));
                }
                if (const Stem* stem = chord->stem(); stem && stem->addToSkyline() && !stem->ldata()->isSkipDraw()) {
                    chordsShape.add(stem->shape().translated(posRelativeToOwner(stem, m, anchorStaff)));
                }
            }

            const Shape rpShape = rp->shape().translated(rp->pos());
            if (const std::optional<double> minDist = validMinHorizontalDistance(rpShape, chordsShape, rp->spatium());
                minDist.has_value() && *minDist > 0.0) {
                for (Accidental* acc : groupMembers) {
                    acc->mutldata()->moveX(-*minDist);
                }
                layoutParenthesisGroup(m, group, ctx);
            }
        }

        // 2) Push any separate accidentals placed further left clear of leftParen
        if (const Parenthesis* lp = group->leftParen(); lp && !lp->ldata()->isSkipDraw() && !lp->shape().empty()) {
            double bareGroupLeft = DBL_MAX;
            for (const Accidental* acc : groupMembers) {
                const RectF b = acc->ldata()->bbox().translated(posRelativeToOwner(acc, m, anchorStaff));
                if (b.isValid()) {
                    bareGroupLeft = std::min(bareGroupLeft, b.left());
                }
            }

            std::vector<Accidental*> leftOthers;
            for (Accidental* other : allAccidentals) {
                if (!other || muse::contains(groupMembers, other)) {
                    continue;
                }
                const RectF b = other->ldata()->bbox().translated(posRelativeToOwner(other, m, anchorStaff));
                if (b.isValid() && b.left() < bareGroupLeft) {
                    leftOthers.push_back(other);
                }
            }

            std::sort(leftOthers.begin(), leftOthers.end(), [&](const Accidental* a, const Accidental* b) {
                const double ra = a->ldata()->bbox().translated(posRelativeToOwner(a, m, anchorStaff)).right();
                const double rb = b->ldata()->bbox().translated(posRelativeToOwner(b, m, anchorStaff)).right();
                return ra > rb;
            });

            Shape blockingShape = lp->shape().translated(lp->pos());
            for (Accidental* other : leftOthers) {
                Shape otherShape = other->ldata()->shape().translated(posRelativeToOwner(other, m, anchorStaff));
                const ParenthesisGroup* otherGroup = other->elementParenthesisGroup();
                if (otherGroup && otherGroup->size() == 1) {
                    if (const Parenthesis* orp = otherGroup->rightParen(); orp && !orp->ldata()->isSkipDraw() && !orp->shape().empty()) {
                        otherShape.add(orp->shape().translated(orp->pos()));
                    }
                }
                if (const std::optional<double> minDist = validMinHorizontalDistance(otherShape, blockingShape, lp->spatium());
                    minDist.has_value() && *minDist > 0.0) {
                    other->mutldata()->moveX(-*minDist);
                    otherShape.translateX(-*minDist);
                    if (otherGroup && otherGroup->size() == 1) {
                        if (Measure* om = other->findMeasure()) {
                            layoutParenthesisGroup(om, otherGroup, ctx);
                        }
                    }
                }
                blockingShape.add(otherShape);
            }
        }
    }
}

void ParenthesisLayout::layoutMeasureParenthesisGroups(const Measure* measure, const LayoutContext& ctx)
{
    if (!measure) {
        return;
    }
    const ParenthesisGroupList* groups = measure->parenthesisGroups();
    if (!groups || groups->empty()) {
        return;
    }

    // Lay out Accidental groups first so enclosing Note/Rest groups see final accidental parenthesis shapes
    for (const ParenthesisGroup* group : *groups) {
        if (isAccidentalGroup(group)) {
            layoutParenthesisGroup(measure, group, ctx);
        }
    }
    for (const ParenthesisGroup* group : *groups) {
        if (!isAccidentalGroup(group)) {
            layoutParenthesisGroup(measure, group, ctx);
        }
    }
}

void ParenthesisLayout::layoutParenthesisGroup(const EngravingItem* owner, const ParenthesisGroup* group, const LayoutContext& ctx)
{
    if (!owner || !group) {
        return;
    }

    Parenthesis* leftParen = group->leftParen();
    Parenthesis* rightParen = group->rightParen();
    if (!leftParen && !rightParen) {
        return;
    }

    Shape collisionShape = getGroupCollisionShape(owner, group);
    if (collisionShape.empty()) {
        if (leftParen) {
            leftParen->mutldata()->reset();
            leftParen->mutldata()->setPos(PointF());
            leftParen->mutldata()->setShape(Shape());
            leftParen->mutldata()->setIsSkipDraw(true);
        }
        if (rightParen) {
            rightParen->mutldata()->reset();
            rightParen->mutldata()->setPos(PointF());
            rightParen->mutldata()->setShape(Shape());
            rightParen->mutldata()->setIsSkipDraw(true);
        }
        return;
    }

    if (leftParen) {
        layoutParenthesis(leftParen, leftParen->mutldata(), ctx);
    }
    if (rightParen) {
        layoutParenthesis(rightParen, rightParen->mutldata(), ctx);
    }

    if (isSignatureOrBarLineGroup(group)) {
        bool hasVisible = false;
        for (const EngravingItem* el : group->elements()) {
            if (el && el->visible() && !el->ldata()->isSkipDraw()
                && (!el->isTimeSig() || toTimeSig(el)->showOnThisStaff())) {
                hasVisible = true;
                break;
            }
        }
        const EngravingItem* firstActive = nullptr;
        const EngravingItem* lastActive = nullptr;
        for (const EngravingItem* el : group->elements()) {
            if (!el || el->ldata()->isSkipDraw() || (hasVisible && !el->visible())
                || (el->isTimeSig() && !toTimeSig(el)->showOnThisStaff())) {
                continue;
            }
            if (!firstActive) {
                firstActive = el;
            }
            lastActive = el;
        }

        // For multi-segment signature/barline groups, space leftParen against the first segment's element
        // and rightParen against the last segment's element so both pre-spacing and post-spacing X are exact.
        if (firstActive && lastActive && firstActive->ownershipParent() != lastActive->ownershipParent()) {
            const staff_idx_t anchorStaff = groupMinVStaffIdx(group);
            auto elementShapeInOwner = [owner, anchorStaff](const EngravingItem* el) {
                Shape sh = getParentShape(el);
                if (sh.empty() && el->ldata()->bbox().isValid()) {
                    sh.add(el->ldata()->bbox(), el);
                }
                return sh.translated(posRelativeToOwner(el, owner, anchorStaff));
            };

            if (leftParen && !leftParen->ldata()->isSkipDraw()) {
                Shape leftTarget = elementShapeInOwner(firstActive);
                leftParen->mutldata()->setPosX(leftTarget.bbox().left());
                layoutParentheses(leftParen, nullptr, leftTarget, true, ctx);
                if (owner->isMeasure()) {
                    leftParen->mutldata()->anchorOriginInMeasure = segmentOriginInMeasure(toMeasure(owner),
                                                                                          segmentForElement(firstActive),
                                                                                          firstActive->vStaffIdx());
                }
            }
            if (rightParen && !rightParen->ldata()->isSkipDraw()) {
                Shape rightTarget = elementShapeInOwner(lastActive);
                rightParen->mutldata()->setPosX(rightTarget.bbox().right());
                layoutParentheses(nullptr, rightParen, rightTarget, true, ctx);
                if (owner->isMeasure()) {
                    rightParen->mutldata()->anchorOriginInMeasure = segmentOriginInMeasure(toMeasure(owner),
                                                                                           segmentForElement(lastActive),
                                                                                           lastActive->vStaffIdx());
                }
            }
            return;
        }
    }

    bool itemAddToSkyline = false;
    for (const EngravingItem* el : group->elements()) {
        if (el && el->autoplace() && !el->ldata()->isSkipDraw()) {
            itemAddToSkyline = true;
            break;
        }
    }

    layoutParentheses(leftParen, rightParen, collisionShape, itemAddToSkyline, ctx);

    if (owner->isMeasure()) {
        const Measure* measure = toMeasure(owner);
        const EngravingItem* anchorEl = nullptr;
        for (const EngravingItem* el : group->elements()) {
            if (el && !el->ldata()->isSkipDraw()) {
                anchorEl = el;
                break;
            }
        }
        const Segment* anchorSeg = segmentForElement(anchorEl);
        const staff_idx_t anchorStaff = groupMinVStaffIdx(group);
        const PointF anchorOrigin = segmentOriginInMeasure(measure, anchorSeg, anchorStaff);
        if (leftParen) {
            leftParen->mutldata()->anchorOriginInMeasure = anchorOrigin;
        }
        if (rightParen) {
            rightParen->mutldata()->anchorOriginInMeasure = anchorOrigin;
        }
    }
}

void ParenthesisLayout::layoutChordParentheses(const Chord* chord, const LayoutContext& ctx)
{
    // Handle non-articulation parenthesis groups (articulation groups are laid out in ChordLayout::layoutArticulations)
    if (const ParenthesisGroupList* groups = chord->parenthesisGroups()) {
        for (const ParenthesisGroup* group : *groups) {
            if (!group || group->empty()) {
                continue;
            }
            const bool hasNonLvArticulation = std::any_of(group->elements().begin(), group->elements().end(), [](const EngravingItem* el) {
                return el && el->isArticulationFamily() && !toArticulation(el)->isLaissezVib();
            });
            if (!hasNonLvArticulation) {
                layoutParenthesisGroup(chord, group, ctx);
            }
        }
    }
}

void ParenthesisLayout::layoutParenthesis(Parenthesis* item, Parenthesis::LayoutData* ldata, const LayoutContext& ctx)
{
    if (isStandalonePalettePrototype(item)) {
        layoutPaletteParenthesis(item, ldata, ctx);
        return;
    }

    setLayoutValues(item, ldata, ctx);

    if (ldata->isSkipDraw()) {
        ldata->setShape(Shape());
        return;
    }

    if (ldata->symId == SymId::noSym) {
        createPathAndShape(item, ldata);
    } else {
        createSmuflShape(item, ldata);
    }
}

void ParenthesisLayout::layoutInternalParenthesis(Parenthesis* paren, double top, double bottom, double mag, double intrinsicMag,
                                                  const LayoutContext& ctx)
{
    UNUSED(ctx);
    if (!paren) {
        return;
    }

    Parenthesis::LayoutData* ldata = paren->mutldata();
    ldata->setIsSkipDraw(false);
    ldata->setPos(PointF());
    ldata->reset();
    ldata->setMag(mag);
    ldata->intrinsicMag = intrinsicMag;
    ldata->startY = top;
    ldata->height = bottom - top;
    applyVerticalExtensions(paren, ldata);

    if (paren->useSmuflSymbol()) {
        SymId symId = SymId::noSym;
        const EngravingItem* owner = paren->ownershipParentItem();
        const bool isLeft = paren->direction() == DirectionH::LEFT;
        const bool isBracket = paren->parenthesisStyle() == ParenthesisStyle::BRACKET;

        if (owner && owner->isHarmony()) {
            if (isBracket) {
                symId = isLeft ? SymId::csymBracketLeftTall : SymId::csymBracketRightTall;
            } else {
                symId = isLeft ? SymId::csymParensLeftTall : SymId::csymParensRightTall;
            }
        } else if (owner && owner->isTimeSig()) {
            const TimeSigStyle tsStyle = toTimeSig(owner)->timeSigStyle();
            if (isBracket) {
                if (tsStyle == TimeSigStyle::LARGE) {
                    symId = isLeft ? SymId::timeSigBracketLeftSmallLarge : SymId::timeSigBracketRightSmallLarge;
                } else if (tsStyle == TimeSigStyle::NARROW) {
                    symId = isLeft ? SymId::timeSigBracketLeftSmallNarrow : SymId::timeSigBracketRightSmallNarrow;
                } else {
                    symId = isLeft ? SymId::timeSigBracketLeftSmall : SymId::timeSigBracketRightSmall;
                }
            } else {
                if (tsStyle == TimeSigStyle::LARGE) {
                    symId = isLeft ? SymId::timeSigParensLeftSmallLarge : SymId::timeSigParensRightSmallLarge;
                } else if (tsStyle == TimeSigStyle::NARROW) {
                    symId = isLeft ? SymId::timeSigParensLeftSmallNarrow : SymId::timeSigParensRightSmallNarrow;
                } else {
                    symId = isLeft ? SymId::timeSigParensLeftSmall : SymId::timeSigParensRightSmall;
                }
            }
        }

        if (symId != SymId::noSym) {
            ldata->symId = symId;
            const double symHeight = paren->symHeight(symId);
            ldata->symScale = symHeight > 0.0 ? (ldata->height / symHeight) : 1.0;
            createSmuflShape(paren, ldata);
            return;
        }
    }

    populateStyleLayoutValues(paren, ldata, mag, intrinsicMag);
    createPathAndShape(paren, ldata);
}

double ParenthesisLayout::computeParenthesisPadding(const EngravingItem* item1, const EngravingItem* item2)
{
    if (isInternalParenPadding(item1, item2)) {
        return computeInternalParenthesisPadding(item1, item2);
    }

    return computeExternalParenthesisPadding(item1, item2);
}

double ParenthesisLayout::computeInternalParenthesisPadding(const EngravingItem* item1, const EngravingItem* item2)
{
    bool parenFirst = item1->isParenthesis();
    const Parenthesis* paren = parenFirst ? toParenthesis(item1) : toParenthesis(item2);
    const EngravingItem* owner = paren ? paren->ownershipParentItem() : nullptr;
    const ParenthesisGroup* group = paren ? paren->enclosingGroup() : nullptr;
    const EngravingItem* other = parenFirst ? item2 : item1;
    const double spatium = item1->style().spatium();
    const double scaling = (item1->mag() + item2->mag()) / 2;
    double padding = 0.0;

    switch (other->type()) {
    case ElementType::NOTE:
        if (item1->staffType() && item1->staffType()->isTabStaff()) {
            padding = item1->style().styleS(Sid::tabFretPadding).val() * spatium;
        } else {
            padding = 0.3 * spatium;
        }
        break;
    case ElementType::REST:
        padding = 0.3 * spatium;
        break;
    case ElementType::ARTICULATION:
    case ElementType::ORNAMENT:
    case ElementType::TAPPING:
        if ((group && group->contains(other)) || owner == other) {
            padding = item1->style().styleS(Sid::parenthesisInternalPadding).val() * spatium;
        } else {
            padding = 0.3 * spatium;
        }
        break;
    case ElementType::ACCIDENTAL:
        if (paren && ((group && group->contains(other)) || owner == other)) {
            if (paren->useSmuflSymbol()) {
                padding = item1->style().styleS(Sid::bracketedAccidentalPadding).val() * spatium;
            } else {
                padding = item1->style().styleS(Sid::parenthesisInternalPadding).val() * spatium;
            }
        } else {
            padding = 0.3 * spatium;
        }
        break;
    case ElementType::STEM:
        if (owner && owner->isStem()) {
            // Keep parentheses hugging thin stems closely while leaving flags at normal internal padding
            const double internalPadding = item1->style().styleS(Sid::parenthesisInternalPadding).val() * spatium;
            padding = std::min(0.1 * spatium, internalPadding);
        } else {
            padding = 0.3 * spatium;
        }
        break;
    case ElementType::HOOK:
        if (owner && owner->isStem()) {
            padding = item1->style().styleS(Sid::parenthesisInternalPadding).val() * spatium;
        } else {
            padding = 0.3 * spatium;
        }
        break;
    case ElementType::NOTEDOT:
        if (owner == other) {
            padding = item1->style().styleS(Sid::parenthesisInternalPadding).val() * spatium;
        } else {
            padding = 0.15 * spatium;
        }
        break;
    case ElementType::LEDGER_LINE:
        padding = 0.3 * spatium;
        break;
    case ElementType::KEYSIG:
        padding = (parenFirst ? 0.35 : 0.25) * spatium;
        break;
    case ElementType::TIMESIG:
        padding = (parenFirst ? 0.2 : 0.25) * spatium;
        break;
    case ElementType::CLEF:
    case ElementType::BAR_LINE:
        padding = (parenFirst ? 0.2 : 0.25) * spatium;
        break;
    case ElementType::HARMONY:
        padding = 0.2 * spatium;
        break;
    case ElementType::PARENTHESIS: {
        // Scale minimum pair distance with height so narrow symbols avoid a fixed 1sp gap
        const bool samePair = paren && (other == paren || other == paren->matchingParenthesis());
        const bool isNoteRestOwner = group != nullptr && isNoteRestGroup(group);
        const bool scaleWithHeight = (group != nullptr && !isNoteRestOwner)
                                     || (owner && !owner->isChord() && !owner->isMeasure()
                                         && !owner->isClef() && !owner->isKeySig() && !owner->isTimeSig());
        const Parenthesis* otherParen = toParenthesis(other);
        const bool hasBracket = (paren && paren->parenthesisStyle() == ParenthesisStyle::BRACKET)
                                || (otherParen && otherParen->parenthesisStyle() == ParenthesisStyle::BRACKET);
        if (samePair && owner && owner->isStem()) {
            // Tall, narrow stems should not inherit a height-scaled minimum pair gap
            const double internalPadding = item1->style().styleS(Sid::parenthesisInternalPadding).val() * spatium;
            padding = hasBracket ? std::max(0.2 * spatium, internalPadding) : 0.25 * spatium;
        } else if (samePair && hasBracket) {
            // Keep opposing square-bracket hooks visibly separated
            const double internalPadding = item1->style().styleS(Sid::parenthesisInternalPadding).val() * spatium;
            padding = std::max(0.2 * spatium, internalPadding);
        } else if (samePair && scaleWithHeight) {
            const double h = std::max(paren ? paren->ldata()->height.value() : item1->height(),
                                      otherParen->ldata()->height.value());
            const double unscaledH = !muse::RealIsNull(scaling) ? h / scaling : h;
            padding = std::clamp(0.5 * unscaledH, 0.35 * spatium, spatium);
        } else if (!samePair) {
            // Nested parentheses (e.g. outer chord paren enclosing an accidental or dot paren)
            padding = 0.2 * spatium;
        } else {
            padding = spatium;
        }
        break;
    }
    default:
        padding = item1->style().styleS(Sid::parenthesisInternalPadding).val() * spatium;
        break;
    }

    if (paren && paren->spanStaff()) {
        padding = std::max(padding, 0.50 * spatium);
    }
    padding *= scaling;
    return padding;
}

void ParenthesisLayout::createPathAndShape(Parenthesis* item, Parenthesis::LayoutData* ldata)
{
    if (item->parenthesisStyle() == ParenthesisStyle::BRACKET) {
        createBracketPathAndShape(item, ldata);
        return;
    }

    const double spatium = item->spatium();
    const bool leftBracket = item->direction() == DirectionH::LEFT;

    const double startY = ldata->startY;
    const double height = ldata->height;
    const double xPos = ldata->pos().x();
    const double mag = ldata->mag();
    const double midPointThickness = effectiveRoundMidPointThickness(item, ldata);

    const double heightInSpatium = height / spatium;
    const double shoulderYOffset = 0.2 * height;

    if (!std::isfinite(height) || height <= 0.0) {
        LOGE() << "Error: parenthesis height is invalid";
        return;
    }

    // Control width of parentheses. We don't want tall parens to be too wide, nor do we want parens at a small scale to lose their curve too much
    double shoulderX = 0.0;
    if (ldata->hasShoulderWidth) {
        shoulderX = ldata->shoulderWidth.value();
    } else {
        shoulderX = 0.2 * std::pow(height, 0.95) * std::pow(mag, 0.1);
        const double minShoulderX = 0.25 * spatium * ldata->intrinsicMag();
        shoulderX = std::max(shoulderX, minShoulderX);
        ldata->shoulderWidth = shoulderX;
    }

    const PointF start(xPos, startY);
    const PointF endNormalised(0.0, height);

    PainterPath path;
    appendRoundParenthesisPath(path, /*xTip*/ 0.0, height, shoulderX, midPointThickness, leftBracket);
    ldata->path = path;

    // Fill shape
    Shape shape(Shape::Type::Composite);

    const int direction = leftBracket ? -1 : 1;
    const double shoulderForX = direction * shoulderX + midPointThickness * direction;
    const PointF bezier1for(shoulderForX, shoulderYOffset);
    const PointF bezier2for(shoulderForX, endNormalised.y() - shoulderYOffset);

    PointF startPoint;
    const double strokeWidth = ldata->endPointThickness * spatium * ldata->intrinsicMag();
    const double midThickness = std::max(2.0 * midPointThickness, strokeWidth);
    int nbShapes = static_cast<int>(std::lround(2.0 * heightInSpatium));
    nbShapes = std::clamp(nbShapes, 3, 10);
    const PointF bezier1mid = bezier1for - PointF(midPointThickness * direction, 0.0);
    const PointF bezier2mid = bezier2for - PointF(midPointThickness * direction, 0.0);
    const CubicBezier b(startPoint, bezier1mid, bezier2mid, endNormalised);
    for (int i = 1; i <= nbShapes; i++) {
        double percent = std::pow(std::sin(0.5 * M_PI * (static_cast<double>(i) / static_cast<double>(nbShapes))), 2.0);
        const PointF point = b.pointAtPercent(percent);
        RectF re = RectF(startPoint, point).normalized();
        const double taper = 1.0 - 2.0 * std::abs(0.5 - percent);
        const double approxThicknessAtPercent = strokeWidth + taper * std::max(0.0, midThickness - strokeWidth);
        if (re.width() < approxThicknessAtPercent) {
            double adjust = (approxThicknessAtPercent - re.width()) * .5;
            re.adjust(-adjust, 0.0, adjust, 0.0);
        }
        shape.add(re, item);
        startPoint = point;
    }

    ldata->setShape(shape);

    item->setPos(start);
}

void ParenthesisLayout::createSmuflShape(Parenthesis* item, Parenthesis::LayoutData* ldata)
{
    Shape bbox = Shape(item->symBbox(ldata->symId), item);
    const double scale = ldata->symScale;
    bbox.scale(SizeF(scale, scale));
    ldata->setShape(bbox);
    // Align top of glyph bbox to startY regardless of whether the SMuFL glyph is centered or baseline-anchored
    ldata->setPosY(ldata->startY - bbox.bbox().top());
}

void ParenthesisLayout::layoutPaletteParenthesis(Parenthesis* item, Parenthesis::LayoutData* ldata, const LayoutContext& ctx)
{
    UNUSED(ctx);

    static constexpr double PALETTE_MAX_EXTENSION_SP = 1.5;
    static constexpr double PALETTE_ROUND_MIN_HALF_GAP_SP = 0.275;
    static constexpr double PALETTE_BRACKET_MIN_HALF_GAP_SP = 0.20;
    static constexpr double PALETTE_GHOST_CLEARANCE_SP = 0.18;

    ldata->setIsSkipDraw(false);
    ldata->setPos(PointF());
    ldata->reset();

    const double spatium = item->spatium();
    if (!std::isfinite(spatium) || spatium <= 0.0) {
        ldata->setShape(Shape());
        return;
    }

    ldata->setMag(1.0);
    ldata->intrinsicMag = 1.0;

    const PaletteParenthesisMetrics paletteMetrics = paletteMetricsForTarget(item->paletteTargetType());

    // Clamp extensions so extreme custom presets remain legible inside the palette tile
    const double baseHeight = paletteMetrics.baseHeightSp * spatium;
    const double topExt = std::clamp(item->topExtension().val(), -PALETTE_MAX_EXTENSION_SP, PALETTE_MAX_EXTENSION_SP) * spatium;
    const double bottomExt = std::clamp(item->bottomExtension().val(), -PALETTE_MAX_EXTENSION_SP, PALETTE_MAX_EXTENSION_SP) * spatium;
    const double minHeight = Parenthesis::MIN_CLAMPED_HEIGHT.val() * spatium;
    const double maxHeight = std::max(4.0, paletteMetrics.baseHeightSp + 2.0) * spatium;
    const double height = std::clamp(baseHeight + topExt + bottomExt, minHeight, maxHeight);

    ldata->baseHeight = baseHeight;
    ldata->startY = 0.0;
    ldata->height = height;

    populateStyleLayoutValues(item, ldata, /*mag*/ 1.0, /*intrinsicMag*/ 1.0);

    const ParenthesesMode mode = item->effectiveApplyMode();
    const bool drawPair = mode == ParenthesesMode::BOTH;
    const bool drawLeft = drawPair || mode == ParenthesesMode::LEFT;
    const bool drawRight = drawPair || mode == ParenthesesMode::RIGHT;

    const std::vector<Parenthesis::PaletteGhostSymbol> ghostSpecs = paletteGhostSymbolsForTarget(item, item->paletteTargetType());
    std::vector<Parenthesis::PaletteGhostSymbol> validGhosts;
    validGhosts.reserve(ghostSpecs.size());
    double ghostScale = 1.0;
    RectF ghostBbox;
    for (const Parenthesis::PaletteGhostSymbol& spec : ghostSpecs) {
        if (spec.symId == SymId::noSym) {
            continue;
        }
        const RectF symRect = item->symBbox(spec.symId);
        if (symRect.width() <= 0.0 || symRect.height() <= 0.0) {
            continue;
        }
        const RectF placed = symRect.translated(spec.pos);
        if (!ghostBbox.isValid()) {
            ghostBbox = placed;
        } else {
            ghostBbox.unite(placed);
        }
        validGhosts.push_back(spec);
    }

    const bool hasGhost = !validGhosts.empty() && ghostBbox.width() > 0.0 && ghostBbox.height() > 0.0;
    if (hasGhost) {
        // Keep ghost size anchored to the reference height
        const double ghostRefHeight = std::min(height, baseHeight);
        const double scaleByHeight = (paletteMetrics.ghostHeightRatio * ghostRefHeight) / ghostBbox.height();
        const double scaleByWidth = (paletteMetrics.ghostMaxWidthRatio * ghostRefHeight) / ghostBbox.width();
        ghostScale = std::clamp(std::min(scaleByHeight, scaleByWidth), 0.20, 1.80);
    }

    const bool needsHorizontalOffset = drawPair || hasGhost;
    const double ghostHalfWidth = hasGhost ? 0.5 * ghostBbox.width() * ghostScale : 0.0;
    const double ghostHalfHeight = hasGhost ? 0.5 * ghostBbox.height() * ghostScale : 0.0;
    const double ghostClearance = PALETTE_GHOST_CLEARANCE_SP * spatium;

    PainterPath path;
    RectF visualBbox;
    auto uniteBbox = [&visualBbox](const RectF& rect) {
        if (!visualBbox.isValid()) {
            visualBbox = rect;
        } else {
            visualBbox.unite(rect);
        }
    };

    if (item->parenthesisStyle() == ParenthesisStyle::BRACKET) {
        const BracketMetrics metrics = computeBracketMetrics(item, height, spatium);
        const double lineWidth = metrics.lineWidth;
        const double hookLen = metrics.hookLen;
        const DirectionV hookPos = item->bracketHookPos();
        ldata->midPointThickness.set_value(lineWidth);

        if (!muse::RealIsNull(lineWidth)) {
            double halfGap = 0.0;
            if (needsHorizontalOffset) {
                halfGap = PALETTE_BRACKET_MIN_HALF_GAP_SP * spatium;
                if (hasGhost) {
                    const double innerSpineReach = std::max(0.0, hookLen - lineWidth);
                    halfGap = std::max(halfGap, ghostHalfWidth + ghostClearance - innerSpineReach);
                    if (ghostHalfHeight > std::max(0.0, 0.5 * height - lineWidth)) {
                        halfGap = std::max(halfGap, ghostHalfWidth + 0.15 * spatium);
                    }
                }
            }

            if (drawLeft) {
                const double xTip = needsHorizontalOffset ? -halfGap : 0.0;
                appendBracketPath(path, xTip, height, lineWidth, hookLen, /*leftSide*/ true, hookPos);
                uniteBbox(RectF(PointF(xTip - hookLen, 0.0), PointF(xTip, height)).normalized());
            }
            if (drawRight) {
                const double xTip = needsHorizontalOffset ? halfGap : 0.0;
                appendBracketPath(path, xTip, height, lineWidth, hookLen, /*leftSide*/ false, hookPos);
                uniteBbox(RectF(PointF(xTip, 0.0), PointF(xTip + hookLen, height)).normalized());
            }
        }
    } else {
        const double midPointThickness = effectiveRoundMidPointThickness(item, ldata);
        const double shoulderX = ldata->hasShoulderWidth ? ldata->shoulderWidth.value() : 0.0;
        const double strokeWidth = ldata->endPointThickness * spatium;
        const double halfStroke = 0.5 * strokeWidth;

        // Exact horizontal bounds of the cubic Bezier curves (handles curvature == 0.0 cleanly)
        const double outerReach = 0.75 * (shoulderX + midPointThickness) + halfStroke;
        const double innerBulge = std::max(0.0, 0.75 * (midPointThickness - shoulderX)) + halfStroke;

        double halfGap = 0.0;
        if (needsHorizontalOffset) {
            halfGap = PALETTE_ROUND_MIN_HALF_GAP_SP * spatium;
            if (hasGhost) {
                const double innerBellyOffset = 0.75 * (shoulderX - midPointThickness) - halfStroke;
                halfGap = std::max(halfGap, ghostHalfWidth + ghostClearance - innerBellyOffset);
                if (ghostHalfHeight > 0.35 * height) {
                    halfGap = std::max(halfGap, ghostHalfWidth + 0.15 * spatium + halfStroke);
                }
            }
        }

        if (drawLeft) {
            const double xTip = needsHorizontalOffset ? -halfGap : 0.0;
            appendRoundParenthesisPath(path, xTip, height, shoulderX, midPointThickness, /*leftSide*/ true);
            uniteBbox(RectF(PointF(xTip - outerReach, -halfStroke), PointF(xTip + innerBulge, height + halfStroke)).normalized());
        }
        if (drawRight) {
            const double xTip = needsHorizontalOffset ? halfGap : 0.0;
            appendRoundParenthesisPath(path, xTip, height, shoulderX, midPointThickness, /*leftSide*/ false);
            uniteBbox(RectF(PointF(xTip - innerBulge, -halfStroke), PointF(xTip + outerReach, height + halfStroke)).normalized());
        }
    }

    if (hasGhost) {
        const double centerY = 0.5 * height;
        const PointF ghostOrigin(-ghostBbox.center().x() * ghostScale,
                                 centerY - ghostBbox.center().y() * ghostScale);
        std::vector<Parenthesis::PaletteGhostSymbol> placedGhosts;
        placedGhosts.reserve(validGhosts.size());
        for (const Parenthesis::PaletteGhostSymbol& spec : validGhosts) {
            placedGhosts.push_back({ spec.symId, ghostOrigin + spec.pos * ghostScale });
        }
        ldata->paletteGhostSymbols = std::move(placedGhosts);
        ldata->paletteGhostScale = ghostScale;

        const RectF drawnGhostRect(ghostOrigin.x() + ghostBbox.x() * ghostScale,
                                   ghostOrigin.y() + ghostBbox.y() * ghostScale,
                                   ghostBbox.width() * ghostScale,
                                   ghostBbox.height() * ghostScale);
        uniteBbox(drawnGhostRect);
    }

    ldata->path = path;
    ldata->setShape(visualBbox.isValid() ? Shape(visualBbox, item) : Shape());
    ldata->setPos(PointF());
}

void ParenthesisLayout::setLayoutValues(Parenthesis* item, Parenthesis::LayoutData* ldata, const LayoutContext& ctx)
{
    EngravingItem* owner = item->ownershipParentItem();
    if (!owner) {
        return;
    }

    ldata->setIsSkipDraw(false);
    ldata->setPos(PointF());
    ldata->reset();

    if (const ParenthesisGroup* group = item->enclosingGroup()) {
        setGroupValues(item, ldata, owner, group, ctx);
        return;
    }

    // Set ldata values based on parent
    switch (owner->type()) {
    case ElementType::ACCIDENTAL: {
        Shape accShape = getParentShape(owner);
        if (accShape.empty() && owner->ldata()->bbox().isValid()) {
            accShape.add(owner->ldata()->bbox(), owner);
        }
        setAccidentalValues(item, ldata, accShape, owner->mag(), computeIntrinsicMag(owner), /*isMultiGroup*/ false, ctx);
        break;
    }
    case ElementType::STEM:
        setStemValues(item, ldata, ctx);
        break;
    case ElementType::CLEF:
    case ElementType::TIMESIG:
    case ElementType::KEYSIG:
    case ElementType::BAR_LINE:
        setSignatureGroupValues(item, ldata, owner, { owner }, ctx);
        break;
    case ElementType::TUPLET:
        setTupletValues(item, ldata, ctx);
        break;
    case ElementType::HARMONY:
        setHarmonyValues(item, ldata, ctx);
        break;
    default:
        setDefaultValues(item, ldata, ctx);
        break;
    }
}

void ParenthesisLayout::setGroupValues(Parenthesis* item, Parenthesis::LayoutData* ldata, const EngravingItem* owner,
                                       const ParenthesisGroup* group, const LayoutContext& ctx)
{
    if (isNoteRestGroup(group)) {
        setNoteRestGroupValues(item, ldata, owner, group, ctx);
        return;
    }

    if (isSignatureOrBarLineGroup(group)) {
        setSignatureGroupValues(item, ldata, owner, group->elements(), ctx);
        return;
    }

    Shape groupShape = getGroupShape(owner, group);
    if (groupShape.empty()) {
        ldata->setIsSkipDraw(true);
        return;
    }

    double maxMag = owner->mag();
    double maxIntrinsicMag = computeIntrinsicMag(owner);
    bool foundActive = false;
    for (const EngravingItem* el : group->elements()) {
        if (!el || el->ldata()->isSkipDraw()) {
            continue;
        }
        if (!foundActive) {
            maxMag = el->mag();
            maxIntrinsicMag = computeIntrinsicMag(el);
            foundActive = true;
        } else {
            maxMag = std::max(maxMag, el->mag());
            maxIntrinsicMag = std::max(maxIntrinsicMag, computeIntrinsicMag(el));
        }
    }

    if (isAccidentalGroup(group)) {
        setAccidentalValues(item, ldata, groupShape, maxMag, maxIntrinsicMag, /*isMultiGroup*/ group->size() > 1, ctx);
        return;
    }

    applyShapeToLayoutValues(item, ldata, groupShape, maxMag, maxIntrinsicMag, ctx);
}

void ParenthesisLayout::setNoteRestGroupValues(Parenthesis* item, Parenthesis::LayoutData* ldata, const EngravingItem* owner,
                                               const ParenthesisGroup* group, const LayoutContext& ctx)
{
    bool hasVisibleNonSkipped = false;
    for (const EngravingItem* el : group->elements()) {
        if (el && el->visible() && !el->ldata()->isSkipDraw()) {
            hasVisibleNonSkipped = true;
            break;
        }
    }

    const staff_idx_t anchorStaff = groupMinVStaffIdx(group);
    const Measure* measure = owner->isMeasure() ? toMeasure(owner) : nullptr;
    const bool isSpanStaff = item->spanStaff() && measure != nullptr;
    Shape verticalShape(Shape::Type::Composite);
    std::set<const Chord*> anchoredChords;
    double maxMag = 1.0;
    double maxIntrinsicMag = 1.0;
    bool foundActive = false;
    double fallbackMag = 1.0;
    double fallbackIntrinsicMag = 1.0;
    bool foundFallback = false;
    double fallbackLeft = DBL_MAX;
    double fallbackRight = -DBL_MAX;
    bool allTab = true;
    bool hasRest = false;

    for (const EngravingItem* el : group->elements()) {
        if (!el || el->ldata()->isSkipDraw()) {
            continue;
        }
        if (hasVisibleNonSkipped && !el->visible()) {
            continue;
        }

        const PointF relPos = posRelativeToOwner(el, owner, anchorStaff);
        const bool onHiddenStaff = isSpanStaff && !isStaffVisibleInMeasure(measure, el->vStaffIdx());
        if (el->isNote()) {
            const Note* note = toNote(el);
            const Chord* chord = note->chord();
            const double elMag = chord ? chord->mag() : note->mag();
            const double elIntrinsicMag = chord ? chord->intrinsicMag() : computeIntrinsicMag(note);
            const Shape noteShape = getNoteShape(note, item).translated(relPos);
            if (onHiddenStaff) {
                if (!foundFallback) {
                    fallbackMag = elMag;
                    fallbackIntrinsicMag = elIntrinsicMag;
                    foundFallback = true;
                } else {
                    fallbackMag = std::max(fallbackMag, elMag);
                    fallbackIntrinsicMag = std::max(fallbackIntrinsicMag, elIntrinsicMag);
                }
                if (!noteShape.empty()) {
                    const RectF b = noteShape.bbox();
                    fallbackLeft = std::min(fallbackLeft, b.left());
                    fallbackRight = std::max(fallbackRight, b.right());
                }
                continue;
            }
            if (!foundActive) {
                maxMag = elMag;
                maxIntrinsicMag = elIntrinsicMag;
                foundActive = true;
            } else {
                maxMag = std::max(maxMag, elMag);
                maxIntrinsicMag = std::max(maxIntrinsicMag, elIntrinsicMag);
            }
            const StaffType* st = chord ? chord->staffType() : note->staffType();
            if (!st || !st->isTabStaff()) {
                allTab = false;
            }
            verticalShape.add(noteShape);
            if (isSpanStaff && chord) {
                anchoredChords.insert(chord);
            }
        } else if (el->isRest()) {
            const Rest* rest = toRest(el);
            const double elMag = rest->mag();
            const double elIntrinsicMag = rest->intrinsicMag();
            const RectF restRect = (rest->ldata()->sym != SymId::noSym) ? rest->symBbox(rest->ldata()->sym) : rest->ldata()->bbox();
            if (onHiddenStaff) {
                if (!foundFallback) {
                    fallbackMag = elMag;
                    fallbackIntrinsicMag = elIntrinsicMag;
                    foundFallback = true;
                } else {
                    fallbackMag = std::max(fallbackMag, elMag);
                    fallbackIntrinsicMag = std::max(fallbackIntrinsicMag, elIntrinsicMag);
                }
                if (restRect.isValid()) {
                    const RectF b = restRect.translated(relPos);
                    fallbackLeft = std::min(fallbackLeft, b.left());
                    fallbackRight = std::max(fallbackRight, b.right());
                }
                continue;
            }
            hasRest = true;
            allTab = false;
            if (!foundActive) {
                maxMag = elMag;
                maxIntrinsicMag = elIntrinsicMag;
                foundActive = true;
            } else {
                maxMag = std::max(maxMag, elMag);
                maxIntrinsicMag = std::max(maxIntrinsicMag, elIntrinsicMag);
            }
            if (restRect.isValid()) {
                verticalShape.add(restRect.translated(relPos), rest);
            }
        }
    }

    if (isSpanStaff) {
        const Score* score = measure->score();
        const System* system = measure->system();
        const size_t nstaves = score ? score->nstaves() : 0;
        if (!score || anchorStaff == muse::nidx || anchorStaff >= nstaves) {
            ldata->setIsSkipDraw(true);
            return;
        }

        const Staff* anchorStaffObj = score->staff(anchorStaff);
        const Part* anchorPart = anchorStaffObj ? anchorStaffObj->part() : nullptr;
        const staff_idx_t lo = (anchorStaff >= static_cast<staff_idx_t>(item->spanStavesAbove()))
                               ? (anchorStaff - static_cast<staff_idx_t>(item->spanStavesAbove()))
                               : 0;
        const staff_idx_t hi = std::min(anchorStaff + static_cast<staff_idx_t>(item->spanStavesBelow()),
                                        nstaves - 1);

        double spanTop = DBL_MAX;
        double spanBottom = -DBL_MAX;
        bool foundVisibleStaff = false;
        const Fraction refTick = measure->tick();
        for (staff_idx_t s = lo; s <= hi; ++s) {
            const Staff* st = score->staff(s);
            if (!st || (anchorPart && st->part() != anchorPart) || !isStaffVisibleInMeasure(measure, s)) {
                continue;
            }
            double staffY = (s < measure->mstaves().size()) ? measure->staffLines(s)->y() : 0.0;
            if (system && s < system->staves().size()) {
                staffY += system->staff(s)->y();
            } else if (s > anchorStaff) {
                staffY += static_cast<double>(s - anchorStaff) * 8.0 * measure->spatium();
            } else if (s < anchorStaff) {
                staffY -= static_cast<double>(anchorStaff - s) * 8.0 * measure->spatium();
            }
            const double staffH = st->staffHeight(refTick);
            spanTop = std::min(spanTop, staffY);
            spanBottom = std::max(spanBottom, staffY + staffH);
            foundVisibleStaff = true;
        }

        if (!foundVisibleStaff) {
            ldata->setIsSkipDraw(true);
            return;
        }

        if (!foundActive) {
            if (!foundFallback) {
                ldata->setIsSkipDraw(true);
                return;
            }
            maxMag = fallbackMag;
            maxIntrinsicMag = fallbackIntrinsicMag;
            allTab = false;
        }

        if (!verticalShape.empty()) {
            spanTop = std::min(spanTop, verticalShape.top());
            spanBottom = std::max(spanBottom, verticalShape.bottom());
        }
        for (const Chord* chord : anchoredChords) {
            for (const LedgerLine* ll : chord->ledgerLines()) {
                if (ll && !ll->ldata()->isSkipDraw() && ll->ldata()->bbox().isValid()) {
                    const RectF llRect = ll->ldata()->bbox().translated(posRelativeToOwner(ll, owner, anchorStaff));
                    spanTop = std::min(spanTop, llRect.top());
                    spanBottom = std::max(spanBottom, llRect.bottom());
                }
            }
        }

        const double sp = item->spatium();
        ldata->setMag(maxMag);
        ldata->intrinsicMag = maxIntrinsicMag;
        ldata->startY = spanTop - 0.25 * sp * maxIntrinsicMag;
        ldata->height = (spanBottom - spanTop) + 0.5 * sp * maxIntrinsicMag;

        applyVerticalExtensions(item, ldata);

        if (item->parenthesisStyle() == ParenthesisStyle::BRACKET || hasLocalGeometryOverride(item)) {
            populateStyleLayoutValues(item, ldata, ldata->mag(), ldata->intrinsicMag());
        } else {
            ldata->midPointThickness.set_value(computeMidPointThickness(item, ldata->height, ldata->intrinsicMag(), 0.33));
            ldata->endPointThickness.set_value(0.05);
        }

        if (!verticalShape.empty()) {
            const RectF vBbox = verticalShape.bbox();
            ldata->setPosX(item->direction() == DirectionH::RIGHT ? vBbox.right() : vBbox.left());
        } else if (fallbackLeft <= fallbackRight) {
            ldata->setPosX(item->direction() == DirectionH::RIGHT ? fallbackRight : fallbackLeft);
        }
        return;
    }

    if (!foundActive || verticalShape.empty()) {
        ldata->setIsSkipDraw(true);
        return;
    }

    const double sp = item->spatium();
    ldata->setMag(maxMag);
    ldata->intrinsicMag = maxIntrinsicMag;

    if (allTab) {
        ldata->startY = verticalShape.top();
        ldata->height = verticalShape.bbox().height();
    } else if (!hasRest) {
        ldata->startY = verticalShape.top() - 0.25 * sp * maxIntrinsicMag;
        ldata->height = verticalShape.bbox().height() + 0.5 * sp * maxIntrinsicMag;
    } else {
        const double ext = std::max(0.25, ctx.conf().styleS(Sid::parenthesisVerticalExtension).val()) * sp * maxIntrinsicMag;
        double top = verticalShape.top() - ext;
        double bottom = verticalShape.bottom() + ext;
        const double minH = std::max(ctx.conf().styleS(Sid::parenthesisMinHeight).val(),
                                     Parenthesis::MIN_CLAMPED_HEIGHT.val()) * sp * maxIntrinsicMag;
        if (bottom - top < minH) {
            const double centerY = 0.5 * (top + bottom);
            top = centerY - 0.5 * minH;
            bottom = centerY + 0.5 * minH;
        }
        ldata->startY = top;
        ldata->height = bottom - top;
    }

    applyVerticalExtensions(item, ldata);

    if (item->parenthesisStyle() == ParenthesisStyle::BRACKET || hasLocalGeometryOverride(item)) {
        populateStyleLayoutValues(item, ldata, ldata->mag(), ldata->intrinsicMag());
    } else {
        const double exponent = allTab ? 0.36 : 0.33;
        ldata->midPointThickness.set_value(computeMidPointThickness(item, ldata->height, ldata->intrinsicMag(), exponent));
        ldata->endPointThickness.set_value(0.05);
    }

    const RectF vBbox = verticalShape.bbox();
    ldata->setPosX(item->direction() == DirectionH::RIGHT ? vBbox.right() : vBbox.left());
}

void ParenthesisLayout::setAccidentalValues(Parenthesis* item, Parenthesis::LayoutData* ldata, const Shape& targetShape, double mag,
                                            double intrinsicMag, bool isMultiGroup, const LayoutContext& ctx)
{
    if (!item->useSmuflSymbol()) {
        applyShapeToLayoutValues(item, ldata, targetShape, mag, intrinsicMag, ctx);
        return;
    }

    const RectF bbox = targetShape.bbox();
    if (!bbox.isValid()) {
        ldata->setIsSkipDraw(true);
        return;
    }

    ldata->setMag(mag);
    ldata->intrinsicMag = intrinsicMag;

    if (item->parenthesisStyle() == ParenthesisStyle::BRACKET) {
        ldata->symId = (item->direction() == DirectionH::LEFT) ? SymId::accidentalBracketLeft : SymId::accidentalBracketRight;
    } else {
        ldata->symId = (item->direction() == DirectionH::LEFT) ? SymId::accidentalParensLeft : SymId::accidentalParensRight;
    }

    const double symHeight = item->symHeight(ldata->symId);
    const double baseHeight = isMultiGroup
                              ? std::max(symHeight, bbox.height())
                              : (symHeight > 0.0 ? symHeight : bbox.height());
    const double centerY = bbox.center().y();

    ldata->startY = centerY - 0.5 * baseHeight;
    ldata->height = baseHeight;
    applyVerticalExtensions(item, ldata);

    ldata->symScale = symHeight > 0.0 ? (ldata->height / symHeight) : 1.0;

    const double padding = ctx.conf().styleAbsolute(Sid::bracketedAccidentalPadding) * mag;
    ldata->setPosX(item->direction() == DirectionH::RIGHT ? bbox.right() + padding : bbox.left() - padding);
}

void ParenthesisLayout::setStemValues(Parenthesis* item, Parenthesis::LayoutData* ldata, const LayoutContext& ctx)
{
    const Stem* stem = toStem(item->ownershipParent());
    const Chord* chord = stem ? stem->chord() : nullptr;
    if (!stem || !chord || stem->ldata()->isSkipDraw()) {
        ldata->setIsSkipDraw(true);
        return;
    }

    const RectF stemBbox = stem->ldata()->bbox();
    if (!stemBbox.isValid() || muse::RealIsNull(stemBbox.height())) {
        ldata->setIsSkipDraw(true);
        return;
    }

    const bool stemUp = stem->up();
    const double sp = item->spatium();
    const double mag = chord->mag();
    const double intrinsicMag = chord->intrinsicMag();
    const double clearance = 0.15 * sp * intrinsicMag;

    // Protect all chord noteheads (including seconds/clusters) from stem parenthesis overlap
    bool hasVisibleNote = false;
    for (const Note* n : chord->notes()) {
        if (n && n->visible() && !n->ldata()->isSkipDraw()) {
            hasVisibleNote = true;
            break;
        }
    }

    double noteSideLimitY = stemUp ? stemBbox.bottom() : stemBbox.top();
    bool hasNoteLimit = false;
    for (const Note* note : chord->notes()) {
        if (!note || note->ldata()->isSkipDraw() || (hasVisibleNote && !note->visible())) {
            continue;
        }
        const RectF noteBbox = note->ldata()->bbox().translated(note->pos() - stem->pos());
        if (!noteBbox.isValid()) {
            continue;
        }
        if (stemUp) {
            noteSideLimitY = hasNoteLimit ? std::min(noteSideLimitY, noteBbox.top()) : noteBbox.top();
        } else {
            noteSideLimitY = hasNoteLimit ? std::max(noteSideLimitY, noteBbox.bottom()) : noteBbox.bottom();
        }
        hasNoteLimit = true;
    }
    if (hasNoteLimit) {
        noteSideLimitY += stemUp ? -clearance : clearance;
    }

    double topY = stemBbox.top();
    double bottomY = stemBbox.bottom();
    const std::optional<double> beamEdgeY = innerBeamEdgeYInStemCoords(stem, chord, ctx);

    if (beamEdgeY.has_value()) {
        // Case A: Beamed / two-chord tremolo stem — bracket only the free stem portion between notehead and innermost beam
        if (stemUp) {
            topY = *beamEdgeY + clearance;
            bottomY = noteSideLimitY;
        } else {
            topY = noteSideLimitY;
            bottomY = *beamEdgeY - clearance;
        }
    } else if (const Hook* hook = chord->hook(); hook&& !hook->ldata()->isSkipDraw() && hook->ldata()->bbox().isValid()) {
        // Case B: Unbeamed stem with flag — enclose stem + flag, still respecting notehead clearance
        const RectF hookBbox = hook->ldata()->bbox().translated(hook->pos() - stem->pos());
        const double ext = ctx.conf().styleS(Sid::parenthesisVerticalExtension).val() * sp * intrinsicMag;
        if (stemUp) {
            topY = std::min(stemBbox.top(), hookBbox.top()) - ext;
            bottomY = noteSideLimitY;
        } else {
            topY = noteSideLimitY;
            bottomY = std::max(stemBbox.bottom(), hookBbox.bottom()) + ext;
        }
    } else {
        // Case C: Plain unbeamed stem without flag
        const double ext = ctx.conf().styleS(Sid::parenthesisVerticalExtension).val() * sp * intrinsicMag;
        if (stemUp) {
            topY = stemBbox.top() - ext;
            bottomY = noteSideLimitY;
        } else {
            topY = noteSideLimitY;
            bottomY = stemBbox.bottom() + ext;
        }
    }

    const double minClamped = Parenthesis::MIN_CLAMPED_HEIGHT.val() * sp * intrinsicMag;
    if (bottomY - topY < minClamped) {
        const double centerY = 0.5 * (topY + bottomY);
        topY = centerY - 0.5 * minClamped;
        bottomY = centerY + 0.5 * minClamped;
    }

    ldata->setMag(mag);
    ldata->intrinsicMag = intrinsicMag;
    ldata->startY = topY;
    ldata->height = bottomY - topY;
    applyVerticalExtensions(item, ldata);
    populateStyleLayoutValues(item, ldata, mag, intrinsicMag);

    const double padding = std::min(0.1 * sp, ctx.conf().styleS(Sid::parenthesisInternalPadding).val() * sp) * intrinsicMag;
    ldata->setPosX(item->direction() == DirectionH::RIGHT ? stemBbox.right() + padding : stemBbox.left() - padding);
}

void ParenthesisLayout::setTupletValues(Parenthesis* item, Parenthesis::LayoutData* ldata, const LayoutContext& ctx)
{
    const Tuplet* tuplet = toTuplet(item->ownershipParent());
    if (!tuplet || tuplet->ldata()->isSkipDraw()) {
        ldata->setIsSkipDraw(true);
        return;
    }

    if (!tuplet->hasBracket()) {
        const Text* num = tuplet->number();
        if (!num || !num->ldata()->bbox().isValid()) {
            ldata->setIsSkipDraw(true);
            return;
        }
        const Shape numShape(num->ldata()->bbox().translated(num->pos()), tuplet);
        applyShapeToLayoutValues(item, ldata, numShape, tuplet->mag(), computeIntrinsicMag(tuplet), ctx);
        return;
    }

    const bool isLeft = item->direction() == DirectionH::LEFT;
    const PointF p0 = isLeft ? tuplet->bracketL[0]
                      : (tuplet->number() ? tuplet->bracketR[1] : tuplet->bracketL[2]);
    const PointF p1 = isLeft ? tuplet->bracketL[1]
                      : (tuplet->number() ? tuplet->bracketR[2] : tuplet->bracketL[3]);

    const double halfW = std::max(0.5 * ctx.conf().styleAbsolute(Sid::tupletBracketWidth) * tuplet->mag(), 1e-3);
    RectF endRect = RectF(p0, p1).normalized();
    endRect.adjust(-halfW, -halfW, halfW, halfW);

    applyShapeToLayoutValues(item, ldata, Shape(endRect, tuplet), tuplet->mag(), computeIntrinsicMag(tuplet), ctx);
}

void ParenthesisLayout::setDefaultValues(Parenthesis* item, Parenthesis::LayoutData* ldata, const LayoutContext& ctx)
{
    EngravingItem* parent = item->layoutParent();
    if (!parent) {
        return;
    }

    Shape targetShape = getParentShape(parent);
    if (targetShape.empty() && parent->ldata()->bbox().isValid()) {
        targetShape.add(parent->ldata()->bbox(), parent);
    }

    applyShapeToLayoutValues(item, ldata, targetShape, parent->mag(), computeIntrinsicMag(parent), ctx);
}

void ParenthesisLayout::setHarmonyValues(Parenthesis* item, Parenthesis::LayoutData* ldata, const LayoutContext& ctx)
{
    const double spatium = item->spatium();
    Harmony* parent = toHarmony(item->ownershipParent());
    RectF bbox = parent->ldata()->bbox();

    double endPointThickness = 0.03;
    double extension = 0.1 * spatium * (parent->size() / 10.0);
    double bottom = parent->baseLine() + extension;

    double defaultCapHeight = muse::draw::FontMetrics::capHeight(parent->font());

    double topCapHeight = DBL_MAX;
    const TextSegment* rootTextSeg = nullptr;
    if (!parent->ldata()->renderItemList.value().empty()) {
        for (const HarmonyRenderItem* renderItem : parent->ldata()->renderItemList.value()) {
            if (const TextSegment* ts = dynamic_cast<const TextSegment*>(renderItem)) {
                topCapHeight = std::min(topCapHeight, ts->pos().y() - ts->capHeight());

                rootTextSeg = !rootTextSeg ? ts : rootTextSeg;
            }
        }
    } else {
        topCapHeight = defaultCapHeight;
    }

    double top = topCapHeight - extension;
    double height = bottom - top;

    ldata->setMag(parent->mag());
    ldata->intrinsicMag = 1.0;
    ldata->startY = top;
    ldata->height = height;
    applyVerticalExtensions(item, ldata);

    UNUSED(ctx);
    // Outer Harmony parentheses always render as drawn vector paths; SMuFL applies only to internal modifier parens.
    const bool hasCustomGeometry = hasLocalGeometryOverride(item);

    if (item->parenthesisStyle() == ParenthesisStyle::BRACKET || hasCustomGeometry) {
        populateStyleLayoutValues(item, ldata, ldata->mag(), ldata->intrinsicMag());
    } else {
        double rootCapHeight = rootTextSeg ? rootTextSeg->capHeight() : defaultCapHeight;
        double scale = 1.0;
        if (rootCapHeight > 0.0) {
            const double innerHeight = std::max(ldata->height - 2 * extension, 0.01 * spatium);
            scale = std::max(innerHeight / rootCapHeight, 0.01);
        }

        static constexpr double HEIGHT_TO_WIDTH_RATIO = 20;
        ldata->midPointThickness.set_value(ldata->height / HEIGHT_TO_WIDTH_RATIO * ldata->mag() * 1 / std::sqrt(scale));
        ldata->endPointThickness.set_value(endPointThickness);

        double shoulder = 0.2 * ldata->height * std::pow(ldata->mag(), 0.1) * 1 / std::sqrt(scale);
        ldata->shoulderWidth = std::max(shoulder, 0.25 * spatium * ldata->intrinsicMag());
        ldata->hasShoulderWidth = true;
    }

    const double PADDING = spatium * 0.2;
    ldata->setPosX(item->direction() == DirectionH::RIGHT ? bbox.right() + PADDING : bbox.left() - PADDING);
}

void ParenthesisLayout::setSignatureGroupValues(Parenthesis* item, Parenthesis::LayoutData* ldata, const EngravingItem* owner,
                                                const std::vector<EngravingItem*>& elements, const LayoutContext& ctx)
{
    const SignatureGroupBounds bounds = computeSignatureGroupBounds(owner, elements, ctx);
    if (!bounds.valid) {
        ldata->setIsSkipDraw(true);
        return;
    }

    ldata->setMag(bounds.maxMag);
    ldata->intrinsicMag = 1.0;
    ldata->startY = bounds.top;
    ldata->height = bounds.bottom - bounds.top;
    applyVerticalExtensions(item, ldata);

    if (item->parenthesisStyle() == ParenthesisStyle::BRACKET || hasLocalGeometryOverride(item)) {
        populateStyleLayoutValues(item, ldata, ldata->mag(), ldata->intrinsicMag());
    } else {
        ldata->endPointThickness.set_value(Parenthesis::PARENTHESIS_END_WIDTH);
        ldata->midPointThickness.set_value(ldata->height / 60.0 * ldata->mag());
    }

    ldata->setPosX(item->direction() == DirectionH::RIGHT ? bounds.right : bounds.left);
}

void ParenthesisLayout::applyShapeToLayoutValues(Parenthesis* item, Parenthesis::LayoutData* ldata, const Shape& targetShape, double mag,
                                                 double intrinsicMag, const LayoutContext& ctx)
{
    const double spatium = item->spatium();
    RectF bbox = targetShape.bbox();
    if (!bbox.isValid()) {
        bbox = RectF(0.0, 0.0, 0.0, spatium);
    }

    ldata->setMag(mag);
    ldata->intrinsicMag = intrinsicMag;

    const double rawHeight = bbox.height();
    double extension = ctx.conf().styleS(Sid::parenthesisVerticalExtension).val() * spatium * intrinsicMag;
    if (rawHeight < 0.5 * spatium * intrinsicMag) {
        // Dampen overhang slightly for very flat symbols
        const double ratio = std::clamp(rawHeight / (0.5 * spatium * intrinsicMag), 0.5, 1.0);
        extension *= ratio;
    }

    double top = bbox.top() - extension;
    double bottom = bbox.bottom() + extension;

    const double minHeight = std::max(ctx.conf().styleS(Sid::parenthesisMinHeight).val(),
                                      Parenthesis::MIN_CLAMPED_HEIGHT.val()) * spatium * intrinsicMag;
    if (bottom - top < minHeight) {
        const double centerY = 0.5 * (top + bottom);
        top = centerY - 0.5 * minHeight;
        bottom = centerY + 0.5 * minHeight;
    }

    ldata->startY = top;
    ldata->height = bottom - top;
    applyVerticalExtensions(item, ldata);
    populateStyleLayoutValues(item, ldata, mag, intrinsicMag);

    const double padding = ctx.conf().styleS(Sid::parenthesisInternalPadding).val() * spatium * intrinsicMag;
    ldata->setPosX(item->direction() == DirectionH::RIGHT ? bbox.right() + padding : bbox.left() - padding);
}

void ParenthesisLayout::applyVerticalExtensions(const Parenthesis* item, Parenthesis::LayoutData* ldata)
{
    if (!item || !ldata) {
        return;
    }

    const double baseHeight = ldata->height;
    ldata->baseHeight = baseHeight;

    const double scale = item->spatium() * ldata->intrinsicMag();
    if (!std::isfinite(scale) || scale <= 0.0 || !std::isfinite(ldata->startY) || !std::isfinite(baseHeight) || baseHeight <= 0.0) {
        return;
    }

    const double topExt = item->topExtension().val() * scale;
    const double bottomExt = item->bottomExtension().val() * scale;
    const double minClampedHeight = Parenthesis::MIN_CLAMPED_HEIGHT.val() * scale;
    if (muse::RealIsNull(topExt) && muse::RealIsNull(bottomExt) && baseHeight >= minClampedHeight) {
        return;
    }

    double top = ldata->startY - topExt;
    double bottom = ldata->startY + baseHeight + bottomExt;

    if (bottom - top < minClampedHeight) {
        const double centerY = 0.5 * (top + bottom);
        top = centerY - 0.5 * minClampedHeight;
        bottom = centerY + 0.5 * minClampedHeight;
    }

    ldata->startY = top;
    ldata->height = bottom - top;
}

bool ParenthesisLayout::hasLocalGeometryOverride(const Parenthesis* item)
{
    if (!item || !item->score()) {
        return false;
    }

    const MStyle& style = item->style();
    auto isOverridden = [item, &style](Pid pid, Sid sid) -> bool {
        return item->propertyFlags(pid) == PropertyFlags::UNSTYLED
               || !style.isDefault(sid)
               || item->getProperty(pid) != style.styleV(sid);
    };

    if (item->parenthesisStyle() == ParenthesisStyle::BRACKET) {
        return isOverridden(Pid::PARENTHESIS_BRACKET_LINE_WIDTH, Sid::parenthesisBracketLineWidth)
               || isOverridden(Pid::PARENTHESIS_BRACKET_HOOK_LEN, Sid::parenthesisBracketHookLen)
               || item->bracketHookPos() != DirectionV::AUTO;
    }

    return isOverridden(Pid::PARENTHESIS_MID_WIDTH, Sid::parenthesisMidWidth)
           || isOverridden(Pid::PARENTHESIS_END_WIDTH, Sid::parenthesisEndWidth)
           || isOverridden(Pid::PARENTHESIS_CURVATURE, Sid::parenthesisCurvature);
}

void ParenthesisLayout::populateStyleLayoutValues(Parenthesis* item, Parenthesis::LayoutData* ldata, double mag, double intrinsicMag)
{
    const double spatium = item->spatium();
    if (item->parenthesisStyle() == ParenthesisStyle::BRACKET) {
        const BracketMetrics metrics = computeBracketMetrics(item, ldata->height, spatium * intrinsicMag);
        ldata->midPointThickness.set_value(metrics.lineWidth);
        ldata->endPointThickness.set_value(0.0);
        return;
    }

    const double normalizedHeight = spatium > 0.0 ? std::max(ldata->height / spatium, 0.0) : 0.0;
    const double heightScale = std::min(std::pow(normalizedHeight, 0.33), 2.0);
    const double endWidth = std::max(Parenthesis::MIN_LINE_WIDTH.val(), item->endWidth().val());
    const double midWidth = std::max(Parenthesis::MIN_LINE_WIDTH.val(), item->midWidth().val());
    const double endThickness = endWidth * spatium * intrinsicMag;
    const double midThickness = midWidth * spatium * intrinsicMag;
    // Subtract stroke contribution and divide by 1.5 (cubic Bezier midpoint factor)
    const double baseMidPointThickness = std::max(0.0, midThickness - endThickness) / 1.5;
    ldata->midPointThickness.set_value(baseMidPointThickness * heightScale);
    ldata->endPointThickness.set_value(endWidth);

    const double curvature = std::max(item->curvature(), 0.0);
    const double baseShoulder = curvature * std::pow(ldata->height, 0.95) * std::pow(mag, 0.1);
    const double minShoulder = (curvature / 0.20) * 0.25 * spatium * intrinsicMag;
    ldata->shoulderWidth = std::max(baseShoulder, minShoulder);
    ldata->hasShoulderWidth = true;
}

void ParenthesisLayout::createBracketPathAndShape(Parenthesis* item, Parenthesis::LayoutData* ldata)
{
    const double spatium = item->spatium();
    const bool leftBracket = item->direction() == DirectionH::LEFT;
    const double startY = ldata->startY;
    const double height = ldata->height;
    const double xPos = ldata->pos().x();
    const double intrinsicMag = ldata->intrinsicMag();
    const DirectionV hookPos = item->bracketHookPos();

    if (!std::isfinite(height) || height <= 0.0) {
        LOGE() << "Error: bracket height is invalid";
        return;
    }

    const BracketMetrics metrics = computeBracketMetrics(item, height, spatium * intrinsicMag);
    const double lineWidth = metrics.lineWidth;
    const double hookLen = metrics.hookLen;
    ldata->midPointThickness.set_value(lineWidth);

    if (muse::RealIsNull(lineWidth)) {
        ldata->path = PainterPath();
        ldata->setShape(Shape());
        item->setPos(PointF(xPos, startY));
        return;
    }

    // Place inner hook tips at x = 0 so local coordinates match round parentheses
    PainterPath path;
    appendBracketPath(path, /*xTip*/ 0.0, height, lineWidth, hookLen, leftBracket, hookPos);
    ldata->path = path;

    const double direction = leftBracket ? -1.0 : 1.0;
    const double outerX = direction * hookLen;
    const double innerX = direction * (hookLen - lineWidth);
    const double tipX = 0.0;

    // Use separate rectangles so enclosed symbols can extend into the bracket cutout
    Shape shape(Shape::Type::Composite);
    shape.add(RectF(PointF(outerX, 0.0), PointF(innerX, height)).normalized(), item);
    if (hookPos != DirectionV::DOWN) {
        shape.add(RectF(PointF(outerX, 0.0), PointF(tipX, lineWidth)).normalized(), item);
    }
    if (hookPos != DirectionV::UP) {
        shape.add(RectF(PointF(outerX, height - lineWidth), PointF(tipX, height)).normalized(), item);
    }
    ldata->setShape(shape);

    item->setPos(PointF(xPos, startY));
}

void ParenthesisLayout::layoutParentheses(Parenthesis* leftParen, Parenthesis* rightParen, Shape& dummyItemShape, bool itemAddToSkyline,
                                          const LayoutContext& ctx)
{
    UNUSED(ctx);
    if (!leftParen && !rightParen) {
        return;
    }

    if (!leftParen || !rightParen) {
        // 1 parenthesis
        Parenthesis* paren = leftParen ? leftParen : rightParen;
        Parenthesis::LayoutData* ldata = paren->mutldata();
        const bool leftBracket = paren->direction() == DirectionH::LEFT;
        if (itemAddToSkyline) {
            if (!leftBracket) {
                // Space against existing item shape
                if (const std::optional<double> minDist
                        = validMinHorizontalDistance(dummyItemShape, paren->shape().translated(ldata->pos()), paren->spatium())) {
                    ldata->moveX(*minDist);
                }
            } else {
                // Space following item shape against this
                if (const std::optional<double> minDist
                        = validMinHorizontalDistance(paren->shape().translated(ldata->pos()), dummyItemShape, paren->spatium())) {
                    ldata->moveX(-*minDist);
                }
            }
        }

        return;
    }

    // 2 parentheses
    assert(leftParen && rightParen);

    if (!itemAddToSkyline) {
        return;
    }

    Parenthesis::LayoutData* leftLdata = leftParen->mutldata();
    Parenthesis::LayoutData* rightLdata = rightParen->mutldata();

    const double itemLeftX = dummyItemShape.bbox().x();
    const double parentWidth = dummyItemShape.bbox().width();
    const double itemRightX = itemLeftX + parentWidth;

    if (const std::optional<double> leftParenPadding
            = validMinHorizontalDistance(leftParen->shape().translated(leftLdata->pos()), dummyItemShape, leftParen->spatium())) {
        leftLdata->moveX(-*leftParenPadding);
    }

    const Shape leftShape = leftParen->shape().translated(leftLdata->pos());
    const Shape rightShape = rightParen->shape().translated(rightLdata->pos());
    const std::optional<double> rightAgainstItem = validMinHorizontalDistance(dummyItemShape, rightShape, rightParen->spatium());
    const std::optional<double> rightAgainstLeft = validMinHorizontalDistance(leftShape, rightShape, rightParen->spatium());

    const double baseRight = rightAgainstItem.value_or(0.0);
    const double rightParenPadding = rightAgainstLeft.has_value()
                                     ? std::max(baseRight, *rightAgainstLeft)
                                     : baseRight;
    rightLdata->moveX(rightParenPadding);

    const bool hasBracket = leftParen->parenthesisStyle() == ParenthesisStyle::BRACKET
                            || rightParen->parenthesisStyle() == ParenthesisStyle::BRACKET;
    if (hasBracket) {
        // Split hook clearance evenly across both brackets to keep narrow symbol centered
        if (rightAgainstLeft.has_value() && *rightAgainstLeft > baseRight) {
            const double shift = 0.5 * (*rightAgainstLeft - baseRight);
            leftLdata->moveX(-shift);
            rightLdata->moveX(-shift);
        }
        return;
    }

    if (!rightAgainstLeft.has_value() || *rightAgainstLeft <= baseRight) {
        return;
    }

    // If the right parenthesis has been padded against the left parenthesis, this means the parenthesis -> parenthesis padding distance
    // is larger than the width of the item the parentheses surrounds. In this case, the result is visually unbalanced.  Move both parens
    // to the left (relative to the segment) in order to centre the item: (b  ) -> ( b )
    const double itemWidth = parentWidth;
    double parenPadding = computeInternalParenthesisPadding(leftParen, rightParen);

    if (itemWidth >= parenPadding) {
        return;
    }

    // Move parentheses to place item in the middle
    const double leftParenX = leftLdata->pos().x() + leftParen->ldata()->bbox().x() + leftParen->ldata()->midPointThickness;
    const double rightParenX = rightLdata->pos().x() + rightParen->ldata()->bbox().x() + rightParen->width()
                               - rightParen->ldata()->midPointThickness;

    const double leftParenToItem = itemLeftX - leftParenX;
    const double itemToRightParen = rightParenX - itemRightX;
    const double parenToItemDist = (leftParenToItem + itemToRightParen) / 2;

    leftLdata->moveX(-(parenToItemDist - leftParenToItem));
    rightLdata->moveX(-(itemToRightParen - parenToItemDist));
}

Shape ParenthesisLayout::getParentShape(const EngravingItem* parent)
{
    if (parent->isAccidental()) {
        // Always measure the bare accidental glyph so repeated layout passes remain idempotent
        // even after expandAccidentalShapeForParentheses() adds parenthesis bounds to acc->ldata()->shape.
        const Accidental* acc = toAccidental(parent);
        return acc->symShapeWithCutouts(acc->symId());
    }

    if (parent->isStem()) {
        const Stem* stem = toStem(parent);
        const Chord* chord = stem->chord();
        // Strip stem's own attached parentheses so layoutParentheses spaces against the bare stem (+ flag), not itself
        Shape stemShape = stem->shape();
        stemShape.remove_if([](ShapeElement& s) {
            return !s.item() || s.item()->isParenthesis();
        });
        if (chord && !chord->beam()) {
            if (const Hook* hook = chord->hook(); hook && !hook->ldata()->isSkipDraw()) {
                stemShape.add(hook->shape().translated(hook->pos() - stem->pos()));
            }
        }
        return stemShape;
    }

    if (parent->isTuplet()) {
        const Tuplet* tuplet = toTuplet(parent);
        if (!tuplet->hasBracket()) {
            if (const Text* num = tuplet->number(); num && num->ldata()->bbox().isValid()) {
                return Shape(num->ldata()->bbox().translated(num->pos()), tuplet);
            }
            return Shape();
        }
    }

    if (parent->isFretDiagram()) {
        const FretDiagram* fd = toFretDiagram(parent);
        const FretDiagram::LayoutData* fdLdata = fd->ldata();
        Shape fdShape = fd->shape();
        fdShape.remove_if([](ShapeElement& s) {
            return !s.item() || s.item()->isParenthesis();
        });

        bool hasMarkers = false;
        for (const auto& [str, marker] : fd->markers()) {
            UNUSED(str);
            if (marker.exists()) {
                hasMarkers = true;
                break;
            }
        }
        if (!hasMarkers && !fdShape.empty()) {
            // Tighten the unused 1.5*fretDist marker margin to the actual nut/grid top edge
            const double actualTop = std::min(fdLdata->nutY - 0.5 * fdLdata->nutLineWidth, fdLdata->stringExtendTop);
            const bool isVertical = fd->orientation() == Orientation::VERTICAL;
            Shape tightened(Shape::Type::Composite);
            for (ShapeElement se : fdShape.elements()) {
                if (isVertical && se.top() < actualTop) {
                    se.setTop(actualTop);
                } else if (!isVertical && se.left() < actualTop) {
                    se.setLeft(actualTop);
                }
                tightened.add(se);
            }
            return tightened;
        }
        return fdShape;
    }

    Shape parentShape = parent->shape();

    bool isChord = parent->isChord();

    parentShape.remove_if([isChord](ShapeElement& s) {
        return !s.item() || s.item()->isParenthesis()
               || (s.item()->isLaissezVibSegment() && isChord)
               || (s.item()->isHook() && isChord)
               || (s.item()->isStem() && isChord)
               || (s.item()->isArpeggio() && isChord)
               || (s.item()->isChordBracket() && isChord);
    });

    return parentShape;
}

Shape ParenthesisLayout::getGroupShape(const EngravingItem* owner, const ParenthesisGroup* group)
{
    if (!owner || !group || group->empty()) {
        return Shape();
    }

    bool hasVisibleNonSkipped = false;
    for (const EngravingItem* el : group->elements()) {
        if (el && el->visible() && !el->ldata()->isSkipDraw()) {
            hasVisibleNonSkipped = true;
            break;
        }
    }

    const staff_idx_t anchorStaff = groupMinVStaffIdx(group);
    Shape groupShape(Shape::Type::Composite);
    for (const EngravingItem* el : group->elements()) {
        if (!el || el->ldata()->isSkipDraw()) {
            continue;
        }
        // Exclude hidden elements when at least one sibling is visible; if all are hidden, still compute shape for invisible selection outline
        if (hasVisibleNonSkipped && !el->visible()) {
            continue;
        }
        Shape elShape = getParentShape(el);
        if (elShape.empty() && el->ldata()->bbox().isValid()) {
            elShape.add(el->ldata()->bbox(), el);
        }
        elShape.translate(posRelativeToOwner(el, owner, anchorStaff));
        groupShape.add(elShape);
    }

    return groupShape;
}

Shape ParenthesisLayout::getGroupCollisionShape(const EngravingItem* owner, const ParenthesisGroup* group)
{
    if (!owner || !group || group->empty()) {
        return Shape();
    }

    if (!isNoteRestGroup(group)) {
        return getGroupShape(owner, group);
    }

    bool hasVisibleNonSkipped = false;
    for (const EngravingItem* el : group->elements()) {
        if (el && el->visible() && !el->ldata()->isSkipDraw()) {
            hasVisibleNonSkipped = true;
            break;
        }
    }

    const staff_idx_t anchorStaff = groupMinVStaffIdx(group);
    const Measure* measure = owner->isMeasure() ? toMeasure(owner) : nullptr;
    const bool filterHiddenStaves = measure && group->anyParen() && group->anyParen()->spanStaff()
                                    && std::any_of(group->elements().begin(), group->elements().end(),
                                                   [measure, hasVisibleNonSkipped](const EngravingItem* el) {
        return el && !el->ldata()->isSkipDraw() && (!hasVisibleNonSkipped || el->visible())
               && isStaffVisibleInMeasure(measure, el->vStaffIdx());
    });
    Shape collisionShape(Shape::Type::Composite);
    std::set<const Chord*> processedChords;
    std::set<const ParenthesisGroup*> addedAccGroups;

    for (const EngravingItem* el : group->elements()) {
        if (!el || el->ldata()->isSkipDraw()) {
            continue;
        }
        if (hasVisibleNonSkipped && !el->visible()) {
            continue;
        }
        if (filterHiddenStaves && !isStaffVisibleInMeasure(measure, el->vStaffIdx())) {
            continue;
        }

        if (el->isNote()) {
            const Chord* chord = toNote(el)->chord();
            if (!chord || processedChords.count(chord) > 0) {
                continue;
            }
            processedChords.insert(chord);

            // Include noteheads, ledger lines, accidentals, dots, and independent dot parentheses; exclude stems/hooks/arpeggios/other parens
            Shape chordShape = chord->shape();
            const bool isSpanStaff = group->anyParen() && group->anyParen()->spanStaff();
            chordShape.remove_if([isSpanStaff, group](ShapeElement& s) {
                const EngravingItem* item = s.item();
                if (!item) {
                    return true;
                }
                if (item->isParenthesis()) {
                    if (item == group->leftParen() || item == group->rightParen()) {
                        return true;
                    }
                    if (isSpanStaff) {
                        return false;
                    }
                    const EngravingItem* target = toParenthesis(item)->targetItem();
                    return !target || (!target->isNoteDot() && !target->isAccidental());
                }
                if (isSpanStaff) {
                    return false;
                }
                return item->isLaissezVibSegment()
                       || item->isHook()
                       || item->isStem()
                       || item->isArpeggio()
                       || item->isChordBracket();
            });
            chordShape.translate(posRelativeToOwner(chord, owner, anchorStaff));
            collisionShape.add(chordShape);

            // Include Measure-owned accidental parenthesis groups belonging to any note in this chord
            for (const Note* note : chord->notes()) {
                const Accidental* acc = note ? note->accidental() : nullptr;
                if (!acc || acc->ldata()->isSkipDraw()) {
                    continue;
                }
                const ParenthesisGroup* accGroup = acc->elementParenthesisGroup();
                if (!accGroup || accGroup == group || addedAccGroups.count(accGroup) > 0) {
                    continue;
                }
                addedAccGroups.insert(accGroup);
                if (const Parenthesis* lp = accGroup->leftParen(); lp && !lp->ldata()->isSkipDraw() && !lp->shape().empty()) {
                    collisionShape.add(lp->shape().translated(lp->pos()));
                }
                if (const Parenthesis* rp = accGroup->rightParen(); rp && !rp->ldata()->isSkipDraw() && !rp->shape().empty()) {
                    collisionShape.add(rp->shape().translated(rp->pos()));
                }
            }
        } else if (el->isRest()) {
            Shape restShape = el->shape();
            restShape.remove_if([](ShapeElement& s) {
                const EngravingItem* item = s.item();
                if (!item || item->isLyrics()) {
                    return true;
                }
                if (item->isParenthesis()) {
                    const EngravingItem* target = toParenthesis(item)->targetItem();
                    return !target || !target->isNoteDot();
                }
                return false;
            });
            if (restShape.empty() && el->ldata()->bbox().isValid()) {
                restShape.add(el->ldata()->bbox(), el);
            }
            restShape.translate(posRelativeToOwner(el, owner, anchorStaff));
            collisionShape.add(restShape);
        }
    }

    return collisionShape;
}

Shape ParenthesisLayout::getNoteShape(const Note* note, Parenthesis* paren)
{
    IF_ASSERT_FAILED(note && paren) {
        return Shape();
    }
    Shape noteShape = note->shape();
    noteShape.remove_if([paren](ShapeElement& s) {
        return !s.item() || s.item() == paren || s.item()->isBend() || s.item()->isParenthesis() || s.item()->isAccidental()
               || s.item()->isNoteDot() || s.item()->isLaissezVibSegment();
    });

    return noteShape;
}

bool ParenthesisLayout::isInternalParenPadding(const EngravingItem* item1, const EngravingItem* item2)
{
    const Chord* chord1 = toChord(item1->findAncestor(ElementType::CHORD));
    const Chord* chord2 = toChord(item2->findAncestor(ElementType::CHORD));
    const EngravingObject* parent1 = item1->ownershipParent();
    const EngravingObject* parent2 = item2->ownershipParent();

    if ((item1->isParenthesis() && parent1 == item2)
        || (item2->isParenthesis() && parent2 == item1)
        || (parent1 && parent1 == parent2 && !parent1->isMeasure())
        || (chord1 && chord2 && chord1 == chord2)) {
        return true;
    }

    // Check Stem parenthesis against Hook on the same chord
    auto stemParenMatchesHook = [](const EngravingItem* maybeParen, const EngravingItem* maybeHook) {
        if (!maybeParen->isParenthesis() || !maybeHook->isHook()) {
            return false;
        }
        const EngravingItem* owner = toParenthesis(maybeParen)->ownershipParentItem();
        return owner && owner->isStem() && toStem(owner)->chord() == toHook(maybeHook)->chord();
    };
    if (stemParenMatchesHook(item1, item2) || stemParenMatchesHook(item2, item1)) {
        return true;
    }

    // Check Measure-owned ParenthesisGroup relationships (same pair, enclosed elements, enclosed chords, or nested inner parens)
    auto groupParenMatchesOther = [](const EngravingItem* maybeParen, const EngravingItem* other) {
        if (!maybeParen->isParenthesis() || !other) {
            return false;
        }
        const Parenthesis* paren = toParenthesis(maybeParen);
        if (other == paren || other == paren->matchingParenthesis()) {
            return true;
        }
        const ParenthesisGroup* group = paren->enclosingGroup();
        if (!group) {
            return false;
        }
        if (group->contains(other)) {
            return true;
        }
        // Check if `other` (or its target if `other` is an inner paren) lives on a Chord or Rest contained in `group`
        const EngravingItem* resolvedOther = other->isParenthesis() ? toParenthesis(other)->targetItem() : other;
        if (!resolvedOther) {
            return false;
        }
        if (group->contains(resolvedOther)) {
            return true;
        }
        const Chord* otherChord = toChord(resolvedOther->findAncestor(ElementType::CHORD));
        const Rest* otherRest = resolvedOther->isRest() ? toRest(resolvedOther)
                                : toRest(resolvedOther->findAncestor(ElementType::REST));
        for (const EngravingItem* groupEl : group->elements()) {
            if (!groupEl) {
                continue;
            }
            if (otherChord && groupEl->isNote() && toNote(groupEl)->chord() == otherChord) {
                return true;
            }
            if (otherRest && groupEl == otherRest) {
                return true;
            }
        }
        return false;
    };

    return groupParenMatchesOther(item1, item2) || groupParenMatchesOther(item2, item1);
}

double ParenthesisLayout::computeExternalParenthesisPadding(const EngravingItem* item1, const EngravingItem* item2)
{
    auto resolveTarget = [](const Parenthesis* p) -> const EngravingItem* {
        if (!p) {
            return nullptr;
        }
        if (const ParenthesisGroup* group = p->enclosingGroup(); group && !group->empty()) {
            // Use the edge member facing the neighbor so mixed groups (e.g. Clef + BarLine) pad appropriately on each side
            return p->direction() == DirectionH::RIGHT ? group->elements().back() : group->elements().front();
        }
        return p->targetItem();
    };

    const Parenthesis* paren1 = item1->isParenthesis() ? toParenthesis(item1) : nullptr;
    const Parenthesis* paren2 = item2->isParenthesis() ? toParenthesis(item2) : nullptr;
    const EngravingItem* target1 = resolveTarget(paren1);
    const EngravingItem* target2 = resolveTarget(paren2);
    const EngravingItem* scoreRef = target1 ? target1 : target2;
    if (!scoreRef || !scoreRef->score()) {
        return 0.0;
    }

    const PaddingTables& tables = scoreRef->score()->paddingTables();
    double padding = 0.0;

    if (paren1 && paren2) {
        if (target1) {
            const ElementType rhsType = target2 ? target2->type() : ElementType::PARENTHESIS;
            padding = std::max(padding, tables.parenthesisPaddingTableFor(target1).padding(ElementType::PARENTHESIS, rhsType));
        }
        if (target2) {
            const ElementType lhsType = target1 ? target1->type() : ElementType::PARENTHESIS;
            padding = std::max(padding, tables.parenthesisPaddingTableFor(target2).padding(lhsType, ElementType::PARENTHESIS));
        }
        if (paren1->spanStaff() || paren2->spanStaff()) {
            padding = std::max(padding, 0.5 * scoreRef->spatium());
        }
    } else {
        const Parenthesis* paren = paren1 ? paren1 : paren2;
        const EngravingItem* paddingTarget = paren1 ? target1 : target2;
        if (!paddingTarget) {
            return 0.0;
        }
        padding = tables.parenthesisPaddingTableFor(paddingTarget).padding(item1->type(), item2->type());

        if (paren && paren->spanStaff()) {
            const EngravingItem* other = paren1 ? item2 : item1;
            if (other && other->isBarLine()) {
                const MStyle& st = paddingTarget->style();
                const double minBarPad = item1->isBarLine()
                                         ? st.styleAbsolute(Sid::barNoteDistance)
                                         : st.styleAbsolute(Sid::noteBarDistance);
                padding = std::max(padding, minBarPad);
            }
        }
    }

    const double scaling = (item1->mag() + item2->mag()) / 2;
    padding *= scaling;
    return padding;
}

double ParenthesisLayout::computeMidPointThickness(const Parenthesis* item, double height, double intrinsicMag, double exponent)
{
    const double sp = item->spatium();
    const double sp0 = item->defaultSpatium();

    IF_ASSERT_FAILED(sp > 0.0 && sp0 > 0.0) {
        LOGE() << "spatium or default spatium is 0";
        return 0.0;
    }

    if (height <= 0.0) {
        return 0.0;
    }

    const double exponentComplement = 1.0 - exponent;
    const double normalizedHeight = height / sp;

    // Scale factor that keeps the normalized formula compatible with the
    // original formula at the default spatium.
    const double scaleNormalization = sp / std::pow(sp0, exponentComplement);
    return std::pow(normalizedHeight, exponent) * scaleNormalization * intrinsicMag;
}

double ParenthesisLayout::computeIntrinsicMag(const EngravingItem* parent)
{
    if (!parent) {
        return 1.0;
    }
    if (parent->isChordRest()) {
        return toChordRest(parent)->intrinsicMag();
    }

    const double sp = parent->spatium();
    const double sp0 = parent->defaultSpatium();
    if (muse::RealIsNull(sp) || muse::RealIsNull(sp0)) {
        return 1.0;
    }
    return parent->magS() * (sp0 / sp);
}
