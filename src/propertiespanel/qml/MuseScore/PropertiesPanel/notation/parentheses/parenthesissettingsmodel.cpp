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
#include "parenthesissettingsmodel.h"

#include "translation.h"

using namespace mu::propertiespanel;
using namespace mu::engraving;

ParenthesisSettingsModel::ParenthesisSettingsModel(QObject* parent, const muse::modularity::ContextPtr& iocCtx,
                                                   IElementRepositoryService* repository)
    : PropertiesPanelAbstractModel(parent, iocCtx, repository, ElementType::PARENTHESIS)
{
    setModelType(PropertiesPanelModelType::TYPE_PARENTHESIS);
    setTitle(muse::qtrc("propertiespanel", "Parentheses"));
    createProperties();
}

void ParenthesisSettingsModel::createProperties()
{
    m_style = buildPropertyItem(Pid::PARENTHESIS_STYLE);
}

void ParenthesisSettingsModel::loadProperties()
{
    loadPropertyItem(m_style);
}

void ParenthesisSettingsModel::onNotationChanged(const PropertyIdSet& changedPropertyIdSet, const StyleIdSet&)
{
    if (muse::contains(changedPropertyIdSet, Pid::PARENTHESIS_STYLE)) {
        loadProperties();
    }
}

PropertyItem* ParenthesisSettingsModel::style() const
{
    return m_style;
}
