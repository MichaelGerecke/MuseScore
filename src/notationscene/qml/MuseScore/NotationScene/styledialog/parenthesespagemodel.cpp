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
#include "parenthesespagemodel.h"

using namespace mu::notation;

ParenthesesPageModel::ParenthesesPageModel(QObject* parent)
    : AbstractStyleDialogModel(parent, {
    StyleId::parenthesisStyleArticulations,
    StyleId::parenthesisInternalPadding,
    StyleId::parenthesisExternalPadding,
    StyleId::parenthesisVerticalExtension,
    StyleId::parenthesisMinHeight,
    StyleId::parenthesisMidWidth,
    StyleId::parenthesisEndWidth,
    StyleId::parenthesisCurvature,
    StyleId::parenthesisBracketLineWidth,
    StyleId::parenthesisBracketHookLen
})
{
}

StyleItem* ParenthesesPageModel::styleArticulations() const
{
    return styleItem(StyleId::parenthesisStyleArticulations);
}

StyleItem* ParenthesesPageModel::internalPadding() const
{
    return styleItem(StyleId::parenthesisInternalPadding);
}

StyleItem* ParenthesesPageModel::externalPadding() const
{
    return styleItem(StyleId::parenthesisExternalPadding);
}

StyleItem* ParenthesesPageModel::verticalExtension() const
{
    return styleItem(StyleId::parenthesisVerticalExtension);
}

StyleItem* ParenthesesPageModel::minHeight() const
{
    return styleItem(StyleId::parenthesisMinHeight);
}

StyleItem* ParenthesesPageModel::midWidth() const
{
    return styleItem(StyleId::parenthesisMidWidth);
}

StyleItem* ParenthesesPageModel::endWidth() const
{
    return styleItem(StyleId::parenthesisEndWidth);
}

StyleItem* ParenthesesPageModel::curvature() const
{
    return styleItem(StyleId::parenthesisCurvature);
}

StyleItem* ParenthesesPageModel::bracketLineWidth() const
{
    return styleItem(StyleId::parenthesisBracketLineWidth);
}

StyleItem* ParenthesesPageModel::bracketHookLen() const
{
    return styleItem(StyleId::parenthesisBracketHookLen);
}
