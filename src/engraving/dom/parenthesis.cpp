/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2024 MuseScore Limited and others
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

#include "parenthesis.h"

#include <algorithm>

#include "containers.h"

#include "articulation.h"
#include "chord.h"
#include "note.h"
#include "segment.h"
#include "types/typesconv.h"
#include "utils.h"

using namespace mu::engraving;

Parenthesis::Parenthesis(DummyParentOr<EngravingItem> parent)
    : EngravingItem(ElementType::PARENTHESIS, parent, ElementFlag::MOVABLE)
{
}

Parenthesis::Parenthesis(const Parenthesis& p)
    : EngravingItem(p)
{
    _direction = p._direction;
    m_followParentColor = p.m_followParentColor;
}

PropertyValue Parenthesis::getProperty(Pid pid) const
{
    switch (pid) {
    case Pid::HORIZONTAL_DIRECTION:
        return direction();
    case Pid::PLAY:
    case Pid::SMALL:
        return PropertyValue();
    default:
        return EngravingItem::getProperty(pid);
    }
}

bool Parenthesis::setProperty(Pid pid, const PropertyValue& v)
{
    switch (pid) {
    case Pid::HORIZONTAL_DIRECTION:
        setDirection(v.value<DirectionH>());
        break;
    case Pid::PLAY:
    case Pid::SMALL:
        return false;
    default:
        return EngravingItem::setProperty(pid, v);
    }

    return true;
}

PropertyValue Parenthesis::propertyDefault(Pid pid) const
{
    switch (pid) {
    case Pid::HORIZONTAL_DIRECTION:
        return DirectionH::LEFT;
    case Pid::PLAY:
    case Pid::SMALL:
        return PropertyValue();
    default:
        return EngravingItem::propertyDefault(pid);
    }
}

String Parenthesis::accessibleInfo() const
{
    return String(u"%1: %2").arg(EngravingItem::accessibleInfo(), TConv::translatedUserName(direction()));
}

bool Parenthesis::followParentCurColor() const
{
    return m_followParentColor;
}

void Parenthesis::setFollowParentColor(bool val)
{
    m_followParentColor = val;
}

Color Parenthesis::curColor(const rendering::PaintOptions& opt) const
{
    if (m_followParentColor) {
        return layoutParent()->curColor(opt);
    }

    return EngravingItem::curColor(getProperty(Pid::VISIBLE).toBool(),
                                   getProperty(Pid::COLOR).value<Color>(),
                                   opt);
}

ParenthesisGroup::ParenthesisGroup(Parenthesis* leftParen, Parenthesis* rightParen, std::vector<EngravingItem*> elements)
    : m_leftParen(leftParen), m_rightParen(rightParen), m_elements(std::move(elements))
{
    std::sort(m_elements.begin(), m_elements.end(), elementIsBefore);
    m_elements.erase(std::unique(m_elements.begin(), m_elements.end()), m_elements.end());
}

ParenthesisGroup::~ParenthesisGroup()
{
    delete m_leftParen;
    delete m_rightParen;
}

ParenthesesMode ParenthesisGroup::parenthesesMode() const
{
    ParenthesesMode mode = ParenthesesMode::NONE;
    if (m_leftParen) {
        mode |= ParenthesesMode::LEFT;
    }
    if (m_rightParen) {
        mode |= ParenthesesMode::RIGHT;
    }
    return mode;
}

bool ParenthesisGroup::contains(const EngravingItem* item) const
{
    return std::find(m_elements.begin(), m_elements.end(), item) != m_elements.end();
}

bool ParenthesisGroup::hasVisibleElements(const EngravingItem* ignoreItem) const
{
    for (const EngravingItem* el : m_elements) {
        if (el && el != ignoreItem && el->visible()) {
            return true;
        }
    }
    return false;
}

void ParenthesisGroup::insertElement(EngravingItem* item)
{
    if (!item || contains(item)) {
        return;
    }
    m_elements.insert(std::upper_bound(m_elements.begin(), m_elements.end(), item, elementIsBefore), item);
}

void ParenthesisGroup::removeElement(EngravingItem* item)
{
    muse::remove(m_elements, item);
}

bool ParenthesisGroup::elementIsBefore(const EngravingItem* a, const EngravingItem* b)
{
    if (a == b) {
        return false;
    }
    if (!a || !b) {
        return a < b;
    }

    if (a->isNote() && b->isNote()) {
        const Note* n1 = toNote(a);
        const Note* n2 = toNote(b);
        if (noteIsBefore(n1, n2)) {
            return true;
        }
        if (noteIsBefore(n2, n1)) {
            return false;
        }
        return a < b;
    }

    // Keep chord articulations ordered consistently with their stacking order in Chord::articulations()
    if (a->isArticulationFamily() && b->isArticulationFamily()
        && a->ownershipParent() && a->ownershipParent() == b->ownershipParent()
        && a->ownershipParent()->isChord()) {
        const std::vector<Articulation*>& artics = toChord(a->ownershipParent())->articulations();
        auto itA = std::find(artics.begin(), artics.end(), a);
        auto itB = std::find(artics.begin(), artics.end(), b);
        if (itA != artics.end() && itB != artics.end()) {
            return itA < itB;
        }
        if (itA != artics.end() || itB != artics.end()) {
            return itA != artics.end();
        }
    }

    if (a->tick() != b->tick()) {
        return a->tick() < b->tick();
    }
    if (a->track() != b->track()) {
        return a->track() < b->track();
    }
    return a < b;
}
