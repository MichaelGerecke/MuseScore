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

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import MuseScore.NotationScene
import Muse.UiComponents

StyledFlickable {
    id: root

    contentWidth: Math.max(contentLayout.implicitWidth, root.width)
    contentHeight: contentLayout.implicitHeight

    ParenthesesPageModel {
        id: pageModel
    }

    ColumnLayout {
        id: contentLayout
        width: parent.width
        spacing: 12

        StyledGroupBox {
            Layout.fillWidth: true
            title: qsTrc("notation/editstyle/parentheses", "Spacing")

            GridLayout {
                columns: 3
                columnSpacing: 8
                rowSpacing: 8

                StyledTextLabel {
                    text: qsTrc("notation/editstyle/parentheses", "Inner padding:")
                    horizontalAlignment: Text.AlignLeft
                }

                IncrementalPropertyControl {
                    Layout.preferredWidth: 80
                    currentValue: pageModel.internalPadding.value
                    minValue: 0.0
                    maxValue: 99.99
                    step: 0.05
                    decimals: 2
                    measureUnitsSymbol: qsTrc("global", "sp")
                    onValueEdited: newValue => pageModel.internalPadding.value = newValue
                }

                StyleResetButton {
                    styleItem: pageModel.internalPadding
                }

                StyledTextLabel {
                    text: qsTrc("notation/editstyle/parentheses", "Outer padding:")
                    horizontalAlignment: Text.AlignLeft
                }

                IncrementalPropertyControl {
                    Layout.preferredWidth: 80
                    currentValue: pageModel.externalPadding.value
                    minValue: 0.0
                    maxValue: 99.99
                    step: 0.05
                    decimals: 2
                    measureUnitsSymbol: qsTrc("global", "sp")
                    onValueEdited: newValue => pageModel.externalPadding.value = newValue
                }

                StyleResetButton {
                    styleItem: pageModel.externalPadding
                }

                StyledTextLabel {
                    text: qsTrc("notation/editstyle/parentheses", "Vertical overhang:")
                    horizontalAlignment: Text.AlignLeft
                }

                IncrementalPropertyControl {
                    Layout.preferredWidth: 80
                    currentValue: pageModel.verticalExtension.value
                    minValue: 0.0
                    maxValue: 99.99
                    step: 0.05
                    decimals: 2
                    measureUnitsSymbol: qsTrc("global", "sp")
                    onValueEdited: newValue => pageModel.verticalExtension.value = newValue
                }

                StyleResetButton {
                    styleItem: pageModel.verticalExtension
                }

                StyledTextLabel {
                    text: qsTrc("notation/editstyle/parentheses", "Minimum height:")
                    horizontalAlignment: Text.AlignLeft
                }

                IncrementalPropertyControl {
                    Layout.preferredWidth: 80
                    currentValue: pageModel.minHeight.value
                    minValue: 0.0
                    maxValue: 99.99
                    step: 0.05
                    decimals: 2
                    measureUnitsSymbol: qsTrc("global", "sp")
                    onValueEdited: newValue => pageModel.minHeight.value = newValue
                }

                StyleResetButton {
                    styleItem: pageModel.minHeight
                }
            }
        }
    }
}
