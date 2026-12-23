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

#include <algorithm>
#include <cmath>
#include <set>
#include <utility>

#include "engraving/dom/parenthesis.h"
#include "engraving/dom/score.h"
#include "engraving/editing/editparentheses.h"

#include "notation/inotation.h"
#include "notation/inotationinteraction.h"
#include "notation/inotationselection.h"

#include "translation.h"

using namespace mu::propertiespanel;
using namespace mu::engraving;

namespace {
double effectiveMinExtension(const Parenthesis* paren, bool isTop)
{
    auto rawMinFor = [isTop](const Parenthesis* p) {
        return isTop ? p->minTopExtension().val() : p->minBottomExtension().val();
    };

    double minVal = rawMinFor(paren);
    if (paren->syncPair() && !paren->isIsolatedInSelection()) {
        if (const Parenthesis* partner = paren->matchingParenthesis()) {
            minVal = std::max(minVal, rawMinFor(partner));
        }
    }

    // Round up to spinbox precision (2 decimals) so stepping down stops cleanly on a displayed value
    // without triggering layout clamping, while never exceeding the current value (e.g. after a canvas grip drag)
    const double roundedMin = std::ceil(minVal * 100.0 - 1e-6) / 100.0;
    const double currentVal = isTop ? paren->topExtension().val() : paren->bottomExtension().val();
    return std::min(roundedMin, currentVal);
}
}

ParenthesisSettingsModel::ParenthesisSettingsModel(QObject* parent, const muse::modularity::ContextPtr& iocCtx,
                                                   IElementRepositoryService* repository)
    : PropertiesPanelAbstractModel(parent, iocCtx, repository, ElementType::PARENTHESIS)
{
    setModelType(PropertiesPanelModelType::TYPE_PARENTHESIS);
    setTitle(muse::qtrc("propertiespanel", "Parentheses"));
    setIcon(muse::ui::IconCode::Code::BRACKET_PARENTHESES);
    createProperties();

    subscribeToSelectionChanged();
    context()->currentNotationChanged().onNotify(this, [this]() {
        subscribeToSelectionChanged();
    });
}

void ParenthesisSettingsModel::createProperties()
{
    m_syncPair = buildPropertyItem(Pid::PARENTHESIS_SYNC_PAIR, [this](const Pid, const QVariant& newValue) {
        onSyncPairChanged(newValue);
    });
    m_style = buildPropertyItem(Pid::PARENTHESIS_STYLE);
    m_useSmuflSymbol = buildPropertyItem(Pid::PARENTHESIS_USE_SMUFL_SYMBOL);
    m_topExtension = buildPropertyItem(Pid::PARENTHESIS_TOP_EXTENSION, [this](const Pid pid, const QVariant& newValue) {
        onExtensionChanged(pid, newValue);
    });
    m_bottomExtension = buildPropertyItem(Pid::PARENTHESIS_BOTTOM_EXTENSION, [this](const Pid pid, const QVariant& newValue) {
        onExtensionChanged(pid, newValue);
    });
    // Aggregate PropertyItem driving only the header visibility, modified indicator, and reset button of the vertical extension row
    m_verticalExtension = buildPropertyItem(Pid::PARENTHESIS_TOP_EXTENSION);

    auto buildRoundPropertyItem = [this](Pid pid) {
        return buildPropertyItem(pid,
                                 [this](const Pid propId, const QVariant& newValue) {
            setPropertyValue(m_roundParentheses, propId, newValue);
        },
                                 nullptr,
                                 [this](const Pid propId) {
            resetPropertyValue(m_roundParentheses, propId);
        });
    };

    auto buildBracketPropertyItem = [this](Pid pid) {
        return buildPropertyItem(pid,
                                 [this](const Pid propId, const QVariant& newValue) {
            setPropertyValue(m_bracketParentheses, propId, newValue);
        },
                                 nullptr,
                                 [this](const Pid propId) {
            resetPropertyValue(m_bracketParentheses, propId);
        });
    };

    m_midWidth = buildRoundPropertyItem(Pid::PARENTHESIS_MID_WIDTH);
    m_endWidth = buildRoundPropertyItem(Pid::PARENTHESIS_END_WIDTH);
    m_curvature = buildRoundPropertyItem(Pid::PARENTHESIS_CURVATURE);
    m_bracketLineWidth = buildBracketPropertyItem(Pid::PARENTHESIS_BRACKET_LINE_WIDTH);
    m_bracketHookLen = buildBracketPropertyItem(Pid::PARENTHESIS_BRACKET_HOOK_LEN);
    m_bracketHookPos = buildBracketPropertyItem(Pid::BRACKET_HOOK_POS);
}

void ParenthesisSettingsModel::requestElements()
{
    PropertiesPanelAbstractModel::requestElements();
    updateFilteredParentheses();
}

void ParenthesisSettingsModel::loadProperties()
{
    updateFilteredParentheses();

    loadPropertyItem(m_style);
    if (m_style) {
        // Show the direct reset button instead of the style-override menu ("Save as default style for score")
        m_style->setStyleId(Sid::NOSTYLE);
    }
    loadPropertyItem(m_topExtension);
    loadPropertyItem(m_bottomExtension);
    loadSyncPair();
    loadUseSmuflSymbol();
    updateVerticalExtension();
    updateMinExtensions();

    // Clear Sid on Show-more geometry items so PropertyView renders revert-only arrows instead of the 3-dot style menu
    auto loadRevertOnly = [this](PropertyItem* item, const QList<EngravingItem*>& elements) {
        loadPropertyItem(item, elements);
        if (item) {
            item->setStyleId(Sid::NOSTYLE);
        }
    };

    loadRevertOnly(m_midWidth, m_roundParentheses);
    loadRevertOnly(m_endWidth, m_roundParentheses);
    loadRevertOnly(m_curvature, m_roundParentheses);
    loadRevertOnly(m_bracketLineWidth, m_bracketParentheses);
    loadRevertOnly(m_bracketHookLen, m_bracketParentheses);
    loadRevertOnly(m_bracketHookPos, m_bracketParentheses);
}

void ParenthesisSettingsModel::onNotationChanged(const PropertyIdSet& changedPropertyIdSet, const StyleIdSet& changedStyleIdSet)
{
    if (muse::contains(changedStyleIdSet, Sid::parenthesisVerticalExtension)
        || muse::contains(changedStyleIdSet, Sid::parenthesisMinHeight)) {
        loadProperties();
        return;
    }

    PropertyIdSet effectiveChangedProperties = changedPropertyIdSet;
    if (!changedStyleIdSet.empty()) {
        const PropertyIdSet styleProperties = propertyIdSetFromStyleIdSet(changedStyleIdSet);
        effectiveChangedProperties.insert(styleProperties.cbegin(), styleProperties.cend());
    }

    static const PropertyIdSet MONITORED_PROPERTIES {
        Pid::HAS_PARENTHESES,
        Pid::PARENTHESIS_STYLE,
        Pid::PARENTHESIS_USE_SMUFL_SYMBOL,
        Pid::PARENTHESIS_SYNC_PAIR,
        Pid::PARENTHESIS_TOP_EXTENSION,
        Pid::PARENTHESIS_BOTTOM_EXTENSION,
        Pid::PARENTHESIS_MID_WIDTH,
        Pid::PARENTHESIS_END_WIDTH,
        Pid::PARENTHESIS_CURVATURE,
        Pid::PARENTHESIS_BRACKET_LINE_WIDTH,
        Pid::PARENTHESIS_BRACKET_HOOK_LEN,
        Pid::BRACKET_HOOK_POS
    };

    for (Pid pid : MONITORED_PROPERTIES) {
        if (muse::contains(effectiveChangedProperties, pid)) {
            loadProperties();
            return;
        }
    }
}

void ParenthesisSettingsModel::subscribeToSelectionChanged()
{
    if (const notation::INotationPtr notation = context()->currentNotation()) {
        notation->interaction()->selectionChanged().onNotify(this, [this]() {
            if (!isEmpty()) {
                loadSyncPair();
                updateMinExtensions();
            }
        }, muse::async::Asyncable::Mode::SetReplace);
    }
}

void ParenthesisSettingsModel::updateFilteredParentheses()
{
    m_roundParentheses.clear();
    m_bracketParentheses.clear();

    for (EngravingItem* item : m_elementList) {
        if (!item || !item->isParenthesis()) {
            continue;
        }
        if (toParenthesis(item)->parenthesisStyle() == ParenthesisStyle::BRACKET) {
            m_bracketParentheses.push_back(item);
        } else {
            m_roundParentheses.push_back(item);
        }
    }

    const bool hasRound = !m_roundParentheses.isEmpty();
    const bool hasBracket = !m_bracketParentheses.isEmpty();
    if (hasRound != m_hasRoundParentheses || hasBracket != m_hasBracketParentheses) {
        m_hasRoundParentheses = hasRound;
        m_hasBracketParentheses = hasBracket;
        emit filteredParenthesesChanged();
    }
}

std::vector<Parenthesis*> ParenthesisSettingsModel::pairedParentheses() const
{
    std::vector<Parenthesis*> result;
    const notation::INotationPtr notation = context()->currentNotation();
    const notation::INotationSelectionPtr selection = notation ? notation->interaction()->selection() : nullptr;
    const std::vector<EngravingItem*>* selectedElements = selection ? &selection->elements() : nullptr;

    for (EngravingItem* item : m_elementList) {
        if (!item || !item->isParenthesis()) {
            continue;
        }
        if (selectedElements && !muse::contains(*selectedElements, item)) {
            continue;
        }
        Parenthesis* paren = toParenthesis(item);
        if (paren->matchingParenthesis()) {
            result.push_back(paren);
        }
    }

    return result;
}

void ParenthesisSettingsModel::loadSyncPair()
{
    if (!m_syncPair) {
        return;
    }

    const std::vector<Parenthesis*> pairedParens = pairedParentheses();
    if (pairedParens.empty()) {
        m_syncPair->setIsVisible(false);
        m_syncPair->setIsEnabled(false);
        return;
    }

    m_syncPair->setIsVisible(true);
    m_syncPair->setIsEnabled(true);
    m_syncPair->setStyleId(Sid::NOSTYLE);

    bool anyIsolated = false;
    bool hasTrue = false;
    bool hasFalse = false;

    for (const Parenthesis* paren : pairedParens) {
        if (paren->isIsolatedInSelection()) {
            anyIsolated = true;
        }
        if (paren->syncPair()) {
            hasTrue = true;
        } else {
            hasFalse = true;
        }
    }

    QVariant value;
    if (!anyIsolated && !(hasTrue && hasFalse)) {
        value = hasTrue;
    }

    m_syncPair->updateCurrentValue(value);
    m_syncPair->setIsModified(hasFalse);
}

void ParenthesisSettingsModel::loadUseSmuflSymbol()
{
    if (!m_useSmuflSymbol) {
        return;
    }

    // Only expose "Use SMuFL symbol" when every selected parenthesis supports SMuFL glyphs
    const bool allSupportSmufl = !m_elementList.isEmpty()
                                 && std::all_of(m_elementList.cbegin(), m_elementList.cend(), [](const EngravingItem* item) {
        return item && item->isParenthesis() && toParenthesis(item)->supportsSmuflSymbol();
    });

    if (!allSupportSmufl) {
        m_useSmuflSymbol->setIsVisible(false);
        m_useSmuflSymbol->setIsEnabled(false);
        return;
    }

    loadPropertyItem(m_useSmuflSymbol);
    m_useSmuflSymbol->setIsVisible(true);
    m_useSmuflSymbol->setStyleId(Sid::NOSTYLE);
}

void ParenthesisSettingsModel::onSyncPairChanged(const QVariant& newValue)
{
    const std::vector<Parenthesis*> pairedParens = pairedParentheses();
    if (pairedParens.empty()) {
        return;
    }

    const bool anyIsolated = std::any_of(pairedParens.begin(), pairedParens.end(), [](const Parenthesis* paren) {
        return paren && paren->isIsolatedInSelection();
    });

    if (anyIsolated) {
        if (const notation::INotationPtr notation = context()->currentNotation()) {
            notation->interaction()->selection()->clearParenthesisIsolation();
        } else if (Score* score = pairedParens.front()->score()) {
            score->selection().clearParenthesisIsolation();
        }
        updateNotation();
        loadSyncPair();
        updateMinExtensions();
        return;
    }

    if (!newValue.isValid()) {
        return;
    }

    const bool sync = newValue.toBool();
    beginCommand(sync
                 ? muse::TranslatableString("undoableAction", "Synchronize parenthesis pair")
                 : muse::TranslatableString("undoableAction", "Unsynchronize parenthesis pair"));

    EditParentheses::setParenthesisSyncPair(pairedParens, sync);

    updateNotation();
    endCommand();
    loadProperties();
}

void ParenthesisSettingsModel::onExtensionChanged(Pid pid, const QVariant& newValue)
{
    if (!newValue.isValid()) {
        return;
    }

    const bool isTop = pid == Pid::PARENTHESIS_TOP_EXTENSION;
    const double requested = newValue.toDouble();

    std::vector<std::pair<Parenthesis*, double> > updates;
    std::set<const Parenthesis*> handled;

    for (EngravingItem* item : m_elementList) {
        if (!item || !item->isParenthesis()) {
            continue;
        }
        Parenthesis* paren = toParenthesis(item);
        if (handled.count(paren) > 0) {
            continue;
        }
        handled.insert(paren);

        if (paren->syncPair() && !paren->isIsolatedInSelection()) {
            if (const Parenthesis* partner = paren->matchingParenthesis()) {
                handled.insert(partner);
            }
        }

        const double minVal = effectiveMinExtension(paren, isTop);
        const double clamped = std::max(requested, minVal);
        const double current = isTop ? paren->topExtension().val() : paren->bottomExtension().val();
        if (!muse::RealIsEqual(clamped, current)) {
            updates.emplace_back(paren, clamped);
        }
    }

    if (updates.empty()) {
        loadProperties();
        return;
    }

    beginCommand(muse::TranslatableString("undoableAction", "Edit %1").arg(propertyUserName(pid)));

    for (const auto& [paren, clamped] : updates) {
        paren->undoChangeProperty(pid, Spatium(clamped));
    }

    updateNotation();
    endCommand();
    loadProperties();
}

void ParenthesisSettingsModel::updateVerticalExtension()
{
    if (!m_verticalExtension) {
        return;
    }

    const bool hasElements = !m_elementList.isEmpty();
    m_verticalExtension->setIsVisible(hasElements);
    m_verticalExtension->setIsEnabled(hasElements);
    m_verticalExtension->setStyleId(Sid::NOSTYLE);
    m_verticalExtension->setIsModified((m_topExtension && m_topExtension->isModified())
                                       || (m_bottomExtension && m_bottomExtension->isModified()));
}

void ParenthesisSettingsModel::updateMinExtensions()
{
    bool hasAny = false;
    double minTop = -99.99;
    double minBottom = -99.99;

    for (const EngravingItem* item : m_elementList) {
        if (!item || !item->isParenthesis()) {
            continue;
        }
        const Parenthesis* paren = toParenthesis(item);
        const double parenMinTop = effectiveMinExtension(paren, /*isTop*/ true);
        const double parenMinBottom = effectiveMinExtension(paren, /*isTop*/ false);
        if (!hasAny) {
            minTop = parenMinTop;
            minBottom = parenMinBottom;
            hasAny = true;
        } else {
            minTop = std::min(minTop, parenMinTop);
            minBottom = std::min(minBottom, parenMinBottom);
        }
    }

    if (!muse::RealIsEqual(m_minTopExtension, minTop) || !muse::RealIsEqual(m_minBottomExtension, minBottom)) {
        m_minTopExtension = minTop;
        m_minBottomExtension = minBottom;
        emit minExtensionsChanged();
    }
}

void ParenthesisSettingsModel::resetVerticalExtension()
{
    bool needsReset = false;
    for (const EngravingItem* item : m_elementList) {
        if (!item || !item->isParenthesis()) {
            continue;
        }
        const Parenthesis* paren = toParenthesis(item);
        if (paren->topExtension() != 0.0_sp || paren->bottomExtension() != 0.0_sp) {
            needsReset = true;
            break;
        }
    }

    if (!needsReset) {
        return;
    }

    beginCommand(muse::TranslatableString("undoableAction", "Reset vertical extension"));

    std::set<const Parenthesis*> handled;
    for (EngravingItem* item : m_elementList) {
        if (!item || !item->isParenthesis()) {
            continue;
        }
        Parenthesis* paren = toParenthesis(item);
        if (handled.count(paren) > 0) {
            continue;
        }
        handled.insert(paren);

        if (paren->syncPair() && !paren->isIsolatedInSelection()) {
            if (const Parenthesis* partner = paren->matchingParenthesis()) {
                handled.insert(partner);
            }
        }

        if (paren->topExtension() != 0.0_sp) {
            paren->undoResetProperty(Pid::PARENTHESIS_TOP_EXTENSION);
        }
        if (paren->bottomExtension() != 0.0_sp) {
            paren->undoResetProperty(Pid::PARENTHESIS_BOTTOM_EXTENSION);
        }
    }

    updateNotation();
    endCommand();
    loadProperties();
}

PropertyItem* ParenthesisSettingsModel::syncPair() const
{
    return m_syncPair;
}

PropertyItem* ParenthesisSettingsModel::style() const
{
    return m_style;
}

PropertyItem* ParenthesisSettingsModel::useSmuflSymbol() const
{
    return m_useSmuflSymbol;
}

PropertyItem* ParenthesisSettingsModel::topExtension() const
{
    return m_topExtension;
}

PropertyItem* ParenthesisSettingsModel::bottomExtension() const
{
    return m_bottomExtension;
}

PropertyItem* ParenthesisSettingsModel::verticalExtension() const
{
    return m_verticalExtension;
}

double ParenthesisSettingsModel::minTopExtension() const
{
    return m_minTopExtension;
}

double ParenthesisSettingsModel::minBottomExtension() const
{
    return m_minBottomExtension;
}

bool ParenthesisSettingsModel::hasRoundParentheses() const
{
    return m_hasRoundParentheses;
}

bool ParenthesisSettingsModel::hasBracketParentheses() const
{
    return m_hasBracketParentheses;
}

PropertyItem* ParenthesisSettingsModel::midWidth() const
{
    return m_midWidth;
}

PropertyItem* ParenthesisSettingsModel::endWidth() const
{
    return m_endWidth;
}

PropertyItem* ParenthesisSettingsModel::curvature() const
{
    return m_curvature;
}

PropertyItem* ParenthesisSettingsModel::bracketLineWidth() const
{
    return m_bracketLineWidth;
}

PropertyItem* ParenthesisSettingsModel::bracketHookLen() const
{
    return m_bracketHookLen;
}

PropertyItem* ParenthesisSettingsModel::bracketHookPos() const
{
    return m_bracketHookPos;
}
