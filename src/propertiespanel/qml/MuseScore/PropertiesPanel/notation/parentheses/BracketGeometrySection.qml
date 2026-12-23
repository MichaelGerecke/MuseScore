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

import Muse.Ui
import Muse.UiComponents
import MuseScore.PropertiesPanel

import "../../common"

Column {
    id: root

    width: parent ? parent.width : 0
    spacing: 12

    required property ParenthesisSettingsModel model

    property NavigationPanel navigationPanel: null
    property int navigationRowStart: 1
    readonly property int navigationRowEnd: hookPosSection.navigationRowEnd

    function focusOnFirst() {
        lineWidthSection.focusOnFirst()
    }

    function forceFocusIn() {
        focusOnFirst()
    }

    Item {
        width: parent.width
        height: Math.max(lineWidthSection.implicitHeight, hookLenSection.implicitHeight)

        SpinBoxPropertyView {
            id: lineWidthSection

            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.horizontalCenter
            anchors.rightMargin: 4

            titleText: qsTrc("propertiespanel", "Line thickness")
            propertyItem: root.model ? root.model.bracketLineWidth : null
            minValue: 0.01
            maxValue: 99.99
            step: 0.01
            decimals: 2
            measureUnitsSymbol: qsTrc("global", "sp")

            navigationName: "BracketLineWidth"
            navigationPanel: root.navigationPanel
            navigationRowStart: root.navigationRowStart
        }

        SpinBoxPropertyView {
            id: hookLenSection

            anchors.top: parent.top
            anchors.left: parent.horizontalCenter
            anchors.leftMargin: 4
            anchors.right: parent.right

            titleText: qsTrc("propertiespanel", "Hook length")
            propertyItem: root.model ? root.model.bracketHookLen : null
            minValue: 0.0
            maxValue: 99.99
            step: 0.05
            decimals: 2
            measureUnitsSymbol: qsTrc("global", "sp")

            navigationName: "BracketHookLen"
            navigationPanel: root.navigationPanel
            navigationRowStart: lineWidthSection.navigationRowEnd + 1
        }
    }

    FlatRadioButtonGroupPropertyView {
        id: hookPosSection

        titleText: qsTrc("propertiespanel", "Hooks")
        propertyItem: root.model ? root.model.bracketHookPos : null

        navigationName: "BracketHookPos"
        navigationPanel: root.navigationPanel
        navigationRowStart: hookLenSection.navigationRowEnd + 1

        model: [
            { text: qsTrc("propertiespanel", "Both"), value: 0 },
            { text: qsTrc("propertiespanel", "Above"), value: 1 },
            { text: qsTrc("propertiespanel", "Below"), value: 2 }
        ]
    }
}
