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

#include "dom/articulation.h"
#include "dom/chord.h"
#include "dom/harmony.h"
#include "dom/ledgerline.h"
#include "dom/measure.h"
#include "dom/note.h"
#include "dom/parenthesis.h"
#include "dom/score.h"
#include "dom/segment.h"
#include "dom/slurtie.h"
#include "dom/staff.h"
#include "dom/timesig.h"
#include "horizontalspacing.h"

using namespace mu::engraving;
using namespace mu::engraving::rendering::score;

static constexpr Spatium MAX_MID_THICKNESS = 0.2_sp;

static PointF posRelativeToOwner(const EngravingItem* item, const EngravingItem* owner)
{
    PointF pos;
    for (const EngravingItem* cur = item; cur && cur != owner; cur = cur->layoutParent()) {
        pos += cur->pos();
    }
    return pos;
}

static std::optional<double> validMinHorizontalDistance(const Shape& f, const Shape& s, double spatium)
{
    const double dist = HorizontalSpacing::minHorizontalDistance(f, s, spatium);
    if (!std::isfinite(dist) || dist <= -0.5 * DBL_MAX) {
        return std::nullopt;
    }
    return dist;
}

static bool isStandalonePalettePrototype(const Parenthesis* item)
{
    if (!item || !item->score() || !item->score()->isPaletteScore()) {
        return false;
    }

    const EngravingItem* owner = item->ownershipParentItem();
    return !owner || owner->type() == ElementType::DUMMY;
}

static ParenthesesMode resolvedPaletteMode(const Parenthesis* item)
{
    const ParenthesesMode mode = item->paletteMode();
    if (mode != ParenthesesMode::NONE) {
        return mode;
    }

    return item->direction() == DirectionH::RIGHT ? ParenthesesMode::RIGHT : ParenthesesMode::LEFT;
}

static SymId paletteGhostSymbolForTarget(ElementType targetType)
{
    switch (targetType) {
    case ElementType::ARTICULATION:
        return SymId::articAccentAbove;
    default:
        return SymId::noSym;
    }
}

static double effectiveRoundMidPointThickness(const Parenthesis* item, const Parenthesis::LayoutData* ldata)
{
    const double spatium = item->spatium();
    const double intrinsicMag = ldata->intrinsicMag();
    const double endThickness = std::max(Parenthesis::MIN_LINE_WIDTH.val(), item->endWidth().val()) * spatium * intrinsicMag;
    const double localMidThickness = std::max(Parenthesis::MIN_LINE_WIDTH.val(), item->midWidth().val()) * spatium * intrinsicMag;
    const double localMidLimit = 2.0 * std::max(0.0, localMidThickness - endThickness) / 1.5;
    const double maxMidPointThickness = std::max(MAX_MID_THICKNESS.toAbsolute(spatium), localMidLimit);
    return std::min(ldata->midPointThickness.value(), maxMidPointThickness);
}

static void appendRoundParenthesisPath(PainterPath& path, double xTip, double height, double shoulderX, double midPointThickness,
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

static void appendBracketPath(PainterPath& path, double xTip, double height, double lineWidth, double hookLen, bool leftSide)
{
    const double direction = leftSide ? -1.0 : 1.0;
    const double outerX = xTip + direction * hookLen;
    const double innerX = xTip + direction * (hookLen - lineWidth);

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

    if (!parent->isChord() && parent->parenthesisGroups()) {
        layoutElementParenthesisGroups(parent, ctx);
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

    Shape groupShape = getGroupShape(owner, group);
    if (groupShape.empty()) {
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

    bool itemAddToSkyline = false;
    for (const EngravingItem* el : group->elements()) {
        if (el && el->autoplace() && !el->ldata()->isSkipDraw()) {
            itemAddToSkyline = true;
            break;
        }
    }

    layoutParentheses(leftParen, rightParen, groupShape, itemAddToSkyline, ctx);
}

void ParenthesisLayout::layoutChordParentheses(const Chord* chord, const LayoutContext& ctx)
{
    for (const NoteParenthesisInfo* parenNotesInfo : chord->noteParentheses()) {
        Parenthesis* leftParen = parenNotesInfo->leftParen();
        Parenthesis* rightParen = parenNotesInfo->rightParen();

        if (!(leftParen || rightParen)) {
            continue;
        }
        if (leftParen) {
            layoutParenthesis(leftParen, leftParen->mutldata(), ctx);
        }

        if (rightParen) {
            layoutParenthesis(rightParen, rightParen->mutldata(), ctx);
        }

        bool itemAddToSkyline = chord->autoplace() && !chord->ldata()->isSkipDraw();
        Shape dummyItemShape = getParentShape(chord);

        layoutParentheses(leftParen, rightParen, dummyItemShape, itemAddToSkyline, ctx);
    }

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

    const Shape leftShape = leftParen->shape().translated(leftLdata->pos() + leftParen->staffOffset());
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

    if (!rightAgainstLeft.has_value()) {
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

void ParenthesisLayout::layoutPaletteParenthesis(Parenthesis* item, Parenthesis::LayoutData* ldata, const LayoutContext& ctx)
{
    UNUSED(ctx);

    static constexpr double PALETTE_BASE_HEIGHT_SP = 2.0;
    static constexpr double PALETTE_MAX_EXTENSION_SP = 1.5;
    static constexpr double PALETTE_MAX_HEIGHT_SP = 4.0;
    static constexpr double PALETTE_ROUND_MIN_HALF_GAP_SP = 0.275;
    static constexpr double PALETTE_BRACKET_MIN_HALF_GAP_SP = 0.20;
    static constexpr double PALETTE_GHOST_TARGET_HEIGHT_RATIO = 0.55;
    static constexpr double PALETTE_GHOST_MAX_WIDTH_RATIO = 0.85;
    static constexpr double PALETTE_GHOST_CLEARANCE_SP = 0.18;

    ldata->setIsSkipDraw(false);
    ldata->setPos(PointF());
    ldata->reset();
    ldata->path.reset();
    ldata->shoulderWidth.reset();
    ldata->hasShoulderWidth = false;
    ldata->symId.reset();
    ldata->paletteGhostSymId.reset();
    ldata->paletteGhostPos.reset();
    ldata->paletteGhostScale.reset();

    const double spatium = item->spatium();
    if (!std::isfinite(spatium) || spatium <= 0.0) {
        ldata->setShape(Shape());
        return;
    }

    ldata->setMag(1.0);
    ldata->intrinsicMag = 1.0;

    // Clamp extensions so extreme custom presets remain legible inside the palette tile
    const double baseHeight = PALETTE_BASE_HEIGHT_SP * spatium;
    const double topExt = std::clamp(item->topExtension().val(), -PALETTE_MAX_EXTENSION_SP, PALETTE_MAX_EXTENSION_SP) * spatium;
    const double bottomExt = std::clamp(item->bottomExtension().val(), -PALETTE_MAX_EXTENSION_SP, PALETTE_MAX_EXTENSION_SP) * spatium;
    const double minHeight = Parenthesis::MIN_CLAMPED_HEIGHT.val() * spatium;
    const double maxHeight = PALETTE_MAX_HEIGHT_SP * spatium;
    const double height = std::clamp(baseHeight + topExt + bottomExt, minHeight, maxHeight);

    ldata->baseHeight = baseHeight;
    ldata->startY = 0.0;
    ldata->height = height;

    populateStyleLayoutValues(item, ldata, /*mag*/ 1.0, /*intrinsicMag*/ 1.0);

    const ParenthesesMode mode = resolvedPaletteMode(item);
    const bool drawPair = mode == ParenthesesMode::BOTH;
    const bool drawLeft = drawPair || mode == ParenthesesMode::LEFT;
    const bool drawRight = drawPair || mode == ParenthesesMode::RIGHT;

    SymId ghostSym = paletteGhostSymbolForTarget(item->paletteTargetType());
    double ghostScale = 1.0;
    RectF ghostBbox;
    if (ghostSym != SymId::noSym) {
        ghostBbox = item->symBbox(ghostSym);
        if (ghostBbox.width() > 0.0 && ghostBbox.height() > 0.0) {
            // Keep ghost size anchored to the reference height
            const double ghostRefHeight = std::min(height, baseHeight);
            const double scaleByHeight = (PALETTE_GHOST_TARGET_HEIGHT_RATIO * ghostRefHeight) / ghostBbox.height();
            const double scaleByWidth = (PALETTE_GHOST_MAX_WIDTH_RATIO * ghostRefHeight) / ghostBbox.width();
            ghostScale = std::clamp(std::min(scaleByHeight, scaleByWidth), 0.20, 1.80);
        } else {
            ghostSym = SymId::noSym;
        }
    }

    const bool hasGhost = ghostSym != SymId::noSym;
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
        const double lineWidth = std::clamp(std::max(Parenthesis::MIN_LINE_WIDTH.val(), item->bracketLineWidth().val()) * spatium,
                                            0.0, 0.5 * height);
        const double hookLen = std::max(item->bracketHookLen().val() * spatium, lineWidth);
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
                appendBracketPath(path, xTip, height, lineWidth, hookLen, /*leftSide*/ true);
                uniteBbox(RectF(PointF(xTip - hookLen, 0.0), PointF(xTip, height)).normalized());
            }
            if (drawRight) {
                const double xTip = needsHorizontalOffset ? halfGap : 0.0;
                appendBracketPath(path, xTip, height, lineWidth, hookLen, /*leftSide*/ false);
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

    if (ghostSym != SymId::noSym) {
        const double centerY = 0.5 * height;
        const PointF ghostPos(-ghostBbox.center().x() * ghostScale,
                              centerY - ghostBbox.center().y() * ghostScale);
        ldata->paletteGhostSymId = ghostSym;
        ldata->paletteGhostPos = ghostPos;
        ldata->paletteGhostScale = ghostScale;

        const RectF drawnGhostRect(ghostPos.x() + ghostBbox.x() * ghostScale,
                                   ghostPos.y() + ghostBbox.y() * ghostScale,
                                   ghostBbox.width() * ghostScale,
                                   ghostBbox.height() * ghostScale);
        uniteBbox(drawnGhostRect);
    }

    ldata->path = path;
    ldata->setShape(visualBbox.isValid() ? Shape(visualBbox, item) : Shape());
    ldata->setPos(PointF());
}

bool ParenthesisLayout::isInternalParenPadding(const EngravingItem* item1, const EngravingItem* item2)
{
    const Chord* chord1 = toChord(item1->findAncestor(ElementType::CHORD));
    const Chord* chord2 = toChord(item2->findAncestor(ElementType::CHORD));
    const EngravingObject* parent1 = item1->ownershipParent();
    const EngravingObject* parent2 = item2->ownershipParent();

    bool internalPadding = (item1->isParenthesis() && parent1 == item2)
                           || (item2->isParenthesis() && parent2 == item1)
                           || parent1 == parent2
                           || (chord1 && chord2 && chord1 == chord2);

    return internalPadding;
}

double ParenthesisLayout::computeExternalParenthesisPadding(const EngravingItem* item1, const EngravingItem* item2)
{
    const Parenthesis* paren = item1->isParenthesis() ? toParenthesis(item1) : toParenthesis(item2);
    const EngravingItem* parent = paren ? paren->ownershipParentItem() : nullptr;
    if (!parent) {
        return 0.0;
    }

    const EngravingItem* paddingTarget = parent;
    if (const ParenthesisGroup* group = parent->findParenthesisGroup(paren); group && !group->empty()) {
        paddingTarget = group->elements().front();
    }

    ElementType type1 = item1->type();
    ElementType type2 = item2->type();

    const ParenPaddingTable& paddingTable = parent->score()->paddingTables().parenthesisPaddingTableFor(paddingTarget);

    double padding = paddingTable.padding(type1, type2);

    double scaling = (item1->mag() + item2->mag()) / 2;
    padding *= scaling;
    return padding;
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
    const ParenthesisGroup* group = owner ? owner->findParenthesisGroup(paren) : nullptr;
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
    case ElementType::ARTICULATION:
        if ((group && group->contains(other)) || owner == other) {
            padding = item1->style().styleS(Sid::parenthesisInternalPadding).val() * spatium;
        } else {
            padding = 0.3 * spatium;
        }
        break;
    case ElementType::ACCIDENTAL:
    case ElementType::STEM:
        padding = 0.3 * spatium;
        break;
    case ElementType::NOTEDOT:
        padding = 0.15 * spatium;
        break;
    case ElementType::LEDGER_LINE:
        padding = 0.3 * spatium;
        break;
    case ElementType::HOOK:
        padding = 0.3 * spatium;
        break;
    case ElementType::KEYSIG:
        padding = (parenFirst ? 0.35 : 0.25) * spatium;
        break;
    case ElementType::TIMESIG:
        padding = (parenFirst ? 0.2 : 0.25) * spatium;
        break;
    case ElementType::CLEF:
        padding = (parenFirst ? 0.2 : 0.25) * spatium;
        break;
    case ElementType::HARMONY:
        padding = 0.2 * spatium;
        break;
    case ElementType::PARENTHESIS: {
        // Scale minimum pair distance with height so narrow symbols avoid a fixed 1sp gap
        const bool samePair = paren && (other == paren || other == paren->matchingParenthesis());
        const bool scaleWithHeight = group != nullptr
                                     || (owner && !owner->isChord() && !owner->isClef() && !owner->isKeySig() && !owner->isTimeSig());
        const Parenthesis* otherParen = toParenthesis(other);
        const bool hasBracket = (paren && paren->parenthesisStyle() == ParenthesisStyle::BRACKET)
                                || (otherParen && otherParen->parenthesisStyle() == ParenthesisStyle::BRACKET);
        if (samePair && hasBracket) {
            // Keep opposing square-bracket hooks visibly separated
            const double internalPadding = item1->style().styleS(Sid::parenthesisInternalPadding).val() * spatium;
            padding = std::max(0.2 * spatium, internalPadding);
        } else if (samePair && scaleWithHeight) {
            const double h = std::max(paren ? paren->ldata()->height.value() : item1->height(),
                                      otherParen->ldata()->height.value());
            const double unscaledH = !muse::RealIsNull(scaling) ? h / scaling : h;
            padding = std::clamp(0.5 * unscaledH, 0.35 * spatium, spatium);
        } else if (group != nullptr && !samePair) {
            padding = 0.25 * spatium;
        } else {
            padding = spatium;
        }
        break;
    }
    default:
        padding = item1->style().styleS(Sid::parenthesisInternalPadding).val() * spatium;
        break;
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
    int nbShapes = round(2.0 * heightInSpatium);
    nbShapes = std::clamp(nbShapes, 3, 10);
    const PointF bezier1mid = bezier1for - PointF(midPointThickness * direction, 0.0);
    const PointF bezier2mid = bezier2for - PointF(midPointThickness * direction, 0.0);
    const CubicBezier b(startPoint, bezier1mid, bezier2mid, endNormalised);
    for (int i = 1; i <= nbShapes; i++) {
        double percent = pow(sin(0.5 * M_PI * (double(i) / double(nbShapes))), 2);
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

void ParenthesisLayout::createBracketPathAndShape(Parenthesis* item, Parenthesis::LayoutData* ldata)
{
    const double spatium = item->spatium();
    const bool leftBracket = item->direction() == DirectionH::LEFT;
    const double startY = ldata->startY;
    const double height = ldata->height;
    const double xPos = ldata->pos().x();
    const double intrinsicMag = ldata->intrinsicMag();

    if (!std::isfinite(height) || height <= 0.0) {
        LOGE() << "Error: bracket height is invalid";
        return;
    }

    const double lineWidth = std::clamp(std::max(Parenthesis::MIN_LINE_WIDTH.val(), item->bracketLineWidth().val())
                                        * spatium * intrinsicMag,
                                        0.0, 0.5 * height);
    const double hookLen = std::max(item->bracketHookLen().val() * spatium * intrinsicMag, lineWidth);
    ldata->midPointThickness.set_value(lineWidth);

    if (muse::RealIsNull(lineWidth)) {
        ldata->path = PainterPath();
        ldata->setShape(Shape());
        item->setPos(PointF(xPos, startY));
        return;
    }

    // Place inner hook tips at x = 0 so local coordinates match round parentheses
    PainterPath path;
    appendBracketPath(path, /*xTip*/ 0.0, height, lineWidth, hookLen, leftBracket);
    ldata->path = path;

    const double direction = leftBracket ? -1.0 : 1.0;
    const double outerX = direction * hookLen;
    const double innerX = direction * (hookLen - lineWidth);
    const double tipX = 0.0;

    // Use three rectangles so enclosed symbols can extend into the bracket cutout
    Shape shape(Shape::Type::Composite);
    shape.add(RectF(PointF(outerX, 0.0), PointF(innerX, height)).normalized(), item);
    shape.add(RectF(PointF(outerX, 0.0), PointF(tipX, lineWidth)).normalized(), item);
    shape.add(RectF(PointF(outerX, height - lineWidth), PointF(tipX, height)).normalized(), item);
    ldata->setShape(shape);

    item->setPos(PointF(xPos, startY));
}

void ParenthesisLayout::createSmuflShape(Parenthesis* item, Parenthesis::LayoutData* ldata)
{
    Shape bbox = Shape(item->symBbox(ldata->symId), item);
    double scale = item->ldata()->symScale;
    bbox.scale(SizeF(scale, scale));
    ldata->setShape(bbox);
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
    ldata->path.reset();
    ldata->shoulderWidth.reset();
    ldata->hasShoulderWidth = false;
    ldata->symId.reset();
    ldata->paletteGhostSymId.reset();
    ldata->paletteGhostPos.reset();
    ldata->paletteGhostScale.reset();

    if (const ParenthesisGroup* group = owner->findParenthesisGroup(item)) {
        setGroupValues(item, ldata, owner, group, ctx);
        return;
    }

    // Set ldata values based on parent
    switch (owner->type()) {
    case ElementType::CHORD:
        setChordValues(item, ldata);
        break;
    // height & startY are set in MeasureLayout for clef, timesig and keysig
    // TODO: create generic way of matching height & startY between parentheses on different items
    case ElementType::CLEF:
        setClefValues(item, ldata);
        finalizeMeasureParenthesisValues(item, ldata);
        break;
    case ElementType::TIMESIG:
        setTimeSigValues(item, ldata, ctx);
        finalizeMeasureParenthesisValues(item, ldata);
        break;
    case ElementType::KEYSIG:
        finalizeMeasureParenthesisValues(item, ldata);
        break;
    case ElementType::HARMONY:
        setHarmonyValues(item, ldata, ctx);
        break;
    default:
        setDefaultValues(item, ldata, ctx);
        break;
    }
}

void ParenthesisLayout::setClefValues(Parenthesis* item, Parenthesis::LayoutData* ldata)
{
    const EngravingItem* parent = item->ownershipParentItem();
    const Fraction tick = parent->tick();
    const Measure* measure = item->findMeasure();

    double offset = -parent->pos().y();

    if (!measure || tick != measure->endTick()) {
        ldata->startY.mut_value() += offset;
        return;
    }

    const double spatium = item->spatium();
    const Staff* staff = parent->staff();
    const Fraction tickPrev = tick - Fraction::eps();
    const StaffType* st = staff->staffType(tick);
    const StaffType* stPrev = !tickPrev.negative() ? item->staff()->staffType(tickPrev) : nullptr;

    offset += (st->yoffset().val() - (stPrev ? stPrev->yoffset().val() : 0)) * spatium;
    ldata->startY.mut_value() += offset;
}

void ParenthesisLayout::setTimeSigValues(Parenthesis* item, Parenthesis::LayoutData* ldata, const LayoutContext& ctx)
{
    const TimeSig* parentTs = toTimeSig(item->ownershipParent());
    if (ctx.conf().styleV(Sid::timeSigPlacement).value<TimeSigPlacement>() == TimeSigPlacement::NORMAL) {
        return;
    }

    double yOffset = -parentTs->pos().y();
    ldata->startY.mut_value() += yOffset;
}

void ParenthesisLayout::setChordValues(Parenthesis* item, Parenthesis::LayoutData* ldata)
{
    Chord* chord = toChord(item->ownershipParent());

    ldata->setMag(chord->mag());
    ldata->intrinsicMag = chord->intrinsicMag();    // Scaling information not linked to staff size. item->spatium is NOT scaled by this

    Shape notesShape;

    const NoteParenthesisInfo* parenInfo = chord->findNoteParenthesisInfo(item);
    IF_ASSERT_FAILED(parenInfo) {
        LOGD() << "No parenthesis info found for this chord";
        return;
    }

    const std::vector<Note*>& notes = parenInfo->notes();

    assert(!notes.empty());

    for (const Note* note : notes) {
        notesShape.add(getNoteShape(note, item).translated(note->pos()));
    }

    const StaffType* st = chord->staffType();
    const bool isTab = st->isTabStaff();

    if (isTab) {
        ldata->startY = notesShape.top();
        ldata->height = notesShape.bbox().height();
    } else {
        ldata->startY = notesShape.top() - 0.25 * item->spatium() * ldata->intrinsicMag();
        ldata->height = notesShape.bbox().height() + 0.5 * item->spatium() * ldata->intrinsicMag();
    }

    applyVerticalExtensions(item, ldata);

    if (item->parenthesisStyle() == ParenthesisStyle::BRACKET || hasLocalGeometryOverride(item)) {
        populateStyleLayoutValues(item, ldata, ldata->mag(), ldata->intrinsicMag());
    } else {
        const double exponent = isTab ? 0.36 : 0.33;
        ldata->midPointThickness.set_value(computeMidPointThickness(item, ldata->height, ldata->intrinsicMag(), exponent));
        ldata->endPointThickness.set_value(0.05);
    }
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

    const bool hasVerticalExtension = !muse::RealIsNull(item->topExtension().val())
                                      || !muse::RealIsNull(item->bottomExtension().val());
    const bool hasCustomGeometry = hasLocalGeometryOverride(item);
    const bool useSmuflStyle = ctx.conf().styleB(Sid::harmonyParenUseSmuflSym);

    if (item->parenthesisStyle() == ParenthesisStyle::PARENTHESIS && useSmuflStyle
        && !hasVerticalExtension && !hasCustomGeometry) {
        ldata->symId = item->direction() == DirectionH::LEFT ? SymId::csymParensLeftTall : SymId::csymParensRightTall;
        double symHeight = item->symHeight(ldata->symId);
        ldata->symScale = ldata->height / symHeight;

        return;
    }

    if (item->parenthesisStyle() == ParenthesisStyle::BRACKET || hasCustomGeometry || useSmuflStyle) {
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

void ParenthesisLayout::setGroupValues(Parenthesis* item, Parenthesis::LayoutData* ldata, const EngravingItem* owner,
                                       const ParenthesisGroup* group, const LayoutContext& ctx)
{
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

    applyShapeToLayoutValues(item, ldata, groupShape, maxMag, maxIntrinsicMag, ctx);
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
               || isOverridden(Pid::PARENTHESIS_BRACKET_HOOK_LEN, Sid::parenthesisBracketHookLen);
    }

    return isOverridden(Pid::PARENTHESIS_MID_WIDTH, Sid::parenthesisMidWidth)
           || isOverridden(Pid::PARENTHESIS_END_WIDTH, Sid::parenthesisEndWidth)
           || isOverridden(Pid::PARENTHESIS_CURVATURE, Sid::parenthesisCurvature);
}

void ParenthesisLayout::finalizeMeasureParenthesisValues(Parenthesis* item, Parenthesis::LayoutData* ldata)
{
    ldata->intrinsicMag = 1.0;
    applyVerticalExtensions(item, ldata);

    if (item->parenthesisStyle() == ParenthesisStyle::BRACKET || hasLocalGeometryOverride(item)) {
        populateStyleLayoutValues(item, ldata, ldata->mag(), ldata->intrinsicMag());
    } else {
        ldata->endPointThickness.set_value(Parenthesis::PARENTHESIS_END_WIDTH);
        if (!muse::RealIsEqual(ldata->height, ldata->baseHeight)) {
            ldata->midPointThickness.set_value(ldata->height / 60.0 * ldata->mag());
        }
    }
}

void ParenthesisLayout::populateStyleLayoutValues(Parenthesis* item, Parenthesis::LayoutData* ldata, double mag, double intrinsicMag)
{
    const double spatium = item->spatium();
    if (item->parenthesisStyle() == ParenthesisStyle::BRACKET) {
        const double lineWidth = std::max(Parenthesis::MIN_LINE_WIDTH.val(), item->bracketLineWidth().val());
        ldata->midPointThickness.set_value(lineWidth * spatium * intrinsicMag);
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

    const Staff* staff = parent->staff();
    const double staffMag = staff ? staff->staffMag(parent) : 1.0;
    if (muse::RealIsNull(staffMag)) {
        return 1.0;
    }
    return parent->mag() / staffMag;
}

Shape ParenthesisLayout::getParentShape(const EngravingItem* parent)
{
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
        elShape.translate(posRelativeToOwner(el, owner));
        groupShape.add(elShape);
    }

    return groupShape;
}

Shape ParenthesisLayout::getNoteShape(const Note* note, Parenthesis* paren)
{
    IF_ASSERT_FAILED(note && paren) {
        return Shape();
    }
    Shape noteShape = note->shape();
    noteShape.remove_if([paren](ShapeElement& s) {
        return s.item() == paren || s.item()->isBend() || s.item()->isParenthesis() || s.item()->isAccidental() || s.item()->isNoteDot()
               || s.item()->isLaissezVibSegment();
    });

    return noteShape;
}
