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

#pragma once
#include "engravingitem.h"

namespace mu::engraving {
class Parenthesis : public EngravingItem
{
    OBJECT_ALLOCATOR(engraving, Parenthesis)
    M_PROPERTY2(DirectionH, direction, setDirection, DirectionH::LEFT)

public:
    static constexpr double PARENTHESIS_END_WIDTH = 0.1;

    Parenthesis(DummyParentOr<EngravingItem> parent);
    Parenthesis(const Parenthesis& p);

    Parenthesis* clone() const override { return new Parenthesis(*this); }
    Segment* segment() const { return ownershipParent() && ownershipParent()->isSegment() ? toSegment(ownershipParent()) : nullptr; }

    ParenthesisStyle parenthesisStyle() const { return m_parenthesisStyle; }
    void setParenthesisStyle(ParenthesisStyle style) { m_parenthesisStyle = style; }

    PropertyValue getProperty(Pid) const override;
    bool setProperty(Pid, const PropertyValue&) override;
    PropertyValue propertyDefault(Pid) const override;
    Sid getPropertyStyle(Pid) const override;
    void triggerLayout() const override;

    String accessibleInfo() const override;

    bool followParentCurColor() const;
    void setFollowParentColor(bool val);

    Color curColor(const rendering::PaintOptions& opt) const override;

    struct LayoutData : public EngravingItem::LayoutData
    {
        ld_field<muse::draw::PainterPath> path = "[Parenthesis] path";
        ld_field<double> startY = { "[Parenthesis] startY", 0.0 };
        ld_field<double> height = { "[Parenthesis] height", 0.0 };
        ld_field<double> midPointThickness = { "[Parenthesis] midPointThickness", 0.0 };
        ld_field<double> endPointThickness = { "[Parenthesis] endPointThickness", PARENTHESIS_END_WIDTH };
        ld_field<double> shoulderWidth = { "[Parenthesis] shoulderWidth", 0.0 };
        ld_field<double> intrinsicMag = { "[Parenthesis] intrinsicMag", 1.0 };      // Mag separate from staff scale
        ld_field<SymId> symId = { "[Parenthesis] symId", SymId::noSym };
        ld_field<double> symScale = { "[Parenthesis] symScale", 1.0 };
    };
    DECLARE_LAYOUTDATA_METHODS(Parenthesis);

private:
    ParenthesisStyle m_parenthesisStyle = ParenthesisStyle::PARENTHESIS;
    bool m_followParentColor = false;
};

class ParenthesisGroup
{
    OBJECT_ALLOCATOR(engraving, ParenthesisGroup)

public:
    ParenthesisGroup(Parenthesis* leftParen, Parenthesis* rightParen, std::vector<EngravingItem*> elements);
    ~ParenthesisGroup();

    Parenthesis* leftParen() const { return m_leftParen; }
    Parenthesis* rightParen() const { return m_rightParen; }
    Parenthesis* anyParen() const { return m_leftParen ? m_leftParen : m_rightParen; }
    bool hasParen(const Parenthesis* paren) const { return paren && (paren == m_leftParen || paren == m_rightParen); }
    void setLeftParen(Parenthesis* paren);
    void setRightParen(Parenthesis* paren);

    ParenthesesMode parenthesesMode() const;
    ParenthesisStyle parenthesisStyle() const { return anyParen() ? anyParen()->parenthesisStyle() : ParenthesisStyle::PARENTHESIS; }

    const std::vector<EngravingItem*>& elements() const { return m_elements; }
    bool contains(const EngravingItem* item) const;
    bool hasVisibleElements(const EngravingItem* ignoreItem = nullptr) const;
    bool empty() const { return m_elements.empty(); }
    size_t size() const { return m_elements.size(); }

    void insertElement(EngravingItem* item);
    void removeElement(EngravingItem* item);

    static bool elementIsBefore(const EngravingItem* a, const EngravingItem* b);

private:
    Parenthesis* m_leftParen = nullptr;
    Parenthesis* m_rightParen = nullptr;
    std::vector<EngravingItem*> m_elements;
};

using ParenthesisGroupList = std::vector<ParenthesisGroup*>;
} // namespace engraving
