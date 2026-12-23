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
#pragma once

#include "abstractstyledialogmodel.h"

#include "engraving/types/types.h"

namespace mu::notation {
class ParenthesesPageModel : public AbstractStyleDialogModel
{
    Q_OBJECT

    Q_PROPERTY(mu::notation::StyleItem * styleArticulations READ styleArticulations CONSTANT)

    Q_PROPERTY(mu::notation::StyleItem * internalPadding READ internalPadding CONSTANT)
    Q_PROPERTY(mu::notation::StyleItem * externalPadding READ externalPadding CONSTANT)
    Q_PROPERTY(mu::notation::StyleItem * verticalExtension READ verticalExtension CONSTANT)
    Q_PROPERTY(mu::notation::StyleItem * minHeight READ minHeight CONSTANT)

    Q_PROPERTY(mu::notation::StyleItem * midWidth READ midWidth CONSTANT)
    Q_PROPERTY(mu::notation::StyleItem * endWidth READ endWidth CONSTANT)
    Q_PROPERTY(mu::notation::StyleItem * curvature READ curvature CONSTANT)
    Q_PROPERTY(mu::notation::StyleItem * bracketLineWidth READ bracketLineWidth CONSTANT)
    Q_PROPERTY(mu::notation::StyleItem * bracketHookLen READ bracketHookLen CONSTANT)

    QML_ELEMENT

public:
    enum class Style {
        STYLE_PARENTHESIS = int(engraving::ParenthesisStyle::PARENTHESIS),
        STYLE_BRACKET = int(engraving::ParenthesisStyle::BRACKET),
    };
    Q_ENUM(Style)

    explicit ParenthesesPageModel(QObject* parent = nullptr);

    StyleItem* styleArticulations() const;

    StyleItem* internalPadding() const;
    StyleItem* externalPadding() const;
    StyleItem* verticalExtension() const;
    StyleItem* minHeight() const;

    StyleItem* midWidth() const;
    StyleItem* endWidth() const;
    StyleItem* curvature() const;
    StyleItem* bracketLineWidth() const;
    StyleItem* bracketHookLen() const;
};
}
