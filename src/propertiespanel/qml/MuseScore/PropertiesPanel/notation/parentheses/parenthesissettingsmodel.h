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

#include <vector>

#include <qqmlintegration.h>

#include "propertiespanelabstractmodel.h"

namespace mu::engraving {
class Parenthesis;
}

namespace mu::propertiespanel {
class ParenthesisSettingsModel : public PropertiesPanelAbstractModel
{
    Q_OBJECT
    QML_ELEMENT;
    QML_UNCREATABLE("Not creatable from QML")

    Q_PROPERTY(mu::propertiespanel::PropertyItem * syncPair READ syncPair CONSTANT)
    Q_PROPERTY(mu::propertiespanel::PropertyItem * style READ style CONSTANT)
    Q_PROPERTY(mu::propertiespanel::PropertyItem * topExtension READ topExtension CONSTANT)
    Q_PROPERTY(mu::propertiespanel::PropertyItem * bottomExtension READ bottomExtension CONSTANT)
    Q_PROPERTY(mu::propertiespanel::PropertyItem * verticalExtension READ verticalExtension CONSTANT)
    Q_PROPERTY(double minTopExtension READ minTopExtension NOTIFY minExtensionsChanged)
    Q_PROPERTY(double minBottomExtension READ minBottomExtension NOTIFY minExtensionsChanged)

public:
    explicit ParenthesisSettingsModel(QObject* parent, const muse::modularity::ContextPtr& iocCtx, IElementRepositoryService* repository);

    PropertyItem* syncPair() const;
    PropertyItem* style() const;
    PropertyItem* topExtension() const;
    PropertyItem* bottomExtension() const;
    PropertyItem* verticalExtension() const;
    double minTopExtension() const;
    double minBottomExtension() const;

    Q_INVOKABLE void resetVerticalExtension();

signals:
    void minExtensionsChanged();

private:
    void createProperties() override;
    void loadProperties() override;
    void onNotationChanged(const mu::engraving::PropertyIdSet& changedPropertyIdSet,
                           const mu::engraving::StyleIdSet& changedStyleIdSet) override;

    void subscribeToSelectionChanged();
    std::vector<mu::engraving::Parenthesis*> pairedParentheses() const;
    void loadSyncPair();
    void onSyncPairChanged(const QVariant& newValue);
    void onExtensionChanged(mu::engraving::Pid pid, const QVariant& newValue);
    void updateVerticalExtension();
    void updateMinExtensions();

    PropertyItem* m_syncPair = nullptr;
    PropertyItem* m_style = nullptr;
    PropertyItem* m_topExtension = nullptr;
    PropertyItem* m_bottomExtension = nullptr;
    PropertyItem* m_verticalExtension = nullptr;

    double m_minTopExtension = -99.99;
    double m_minBottomExtension = -99.99;
};
}
