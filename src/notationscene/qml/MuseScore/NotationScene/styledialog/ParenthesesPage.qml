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
import Muse.Ui
import Muse.UiComponents

StyledFlickable {
    id: root

    contentWidth: Math.max(contentLayout.implicitWidth, root.width)
    contentHeight: contentLayout.implicitHeight

    readonly property int styleButtonWidth: 106
    readonly property int styleButtonHeight: 70
    readonly property int styleColumnSpacing: 12

    ParenthesesPageModel {
        id: pageModel
    }

    ColumnLayout {
        id: contentLayout
        width: parent.width
        spacing: 12

        StyledGroupBox {
            Layout.fillWidth: true
            title: qsTrc("notation/editstyle/parentheses", "Style")

            RowLayout {
                spacing: root.styleColumnSpacing

                FlatRadioButton {
                    id: roundStyleButton
                    Layout.preferredWidth: root.styleButtonWidth
                    Layout.preferredHeight: root.styleButtonHeight
                    autoExclusive: false

                    navigation.accessible.name: qsTrc("notation/editstyle/parentheses", "Parentheses")

                    Binding {
                        target: roundStyleButton
                        property: "checked"
                        value: pageModel.styleArticulations.value === ParenthesesPageModel.STYLE_PARENTHESIS
                    }

                    onClicked: {
                        pageModel.styleArticulations.value = ParenthesesPageModel.STYLE_PARENTHESIS
                    }

                    Column {
                        anchors.centerIn: parent
                        spacing: 8

                        StyledIconLabel {
                            anchors.horizontalCenter: parent.horizontalCenter
                            iconCode: IconCode.BRACKET_PARENTHESES
                            font.pixelSize: 32
                        }

                        StyledTextLabel {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: qsTrc("notation/editstyle/parentheses", "Parentheses")
                        }
                    }
                }

                FlatRadioButton {
                    id: bracketStyleButton
                    Layout.preferredWidth: root.styleButtonWidth
                    Layout.preferredHeight: root.styleButtonHeight
                    autoExclusive: false

                    navigation.accessible.name: qsTrc("notation/editstyle/parentheses", "Brackets")

                    Binding {
                        target: bracketStyleButton
                        property: "checked"
                        value: pageModel.styleArticulations.value === ParenthesesPageModel.STYLE_BRACKET
                    }

                    onClicked: {
                        pageModel.styleArticulations.value = ParenthesesPageModel.STYLE_BRACKET
                    }

                    Column {
                        anchors.centerIn: parent
                        spacing: 8

                        StyledIconLabel {
                            anchors.horizontalCenter: parent.horizontalCenter
                            iconCode: IconCode.BRACKET_PARENTHESES_SQUARE
                            font.pixelSize: 32
                        }

                        StyledTextLabel {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: qsTrc("notation/editstyle/parentheses", "Brackets")
                        }
                    }
                }

                StyleResetButton {
                    Layout.alignment: Qt.AlignVCenter
                    styleItem: pageModel.styleArticulations
                }
            }
        }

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
                    minValue: 0.25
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

        StyledGroupBox {
            Layout.fillWidth: true
            title: qsTrc("notation/editstyle/parentheses", "Shape")

            RowLayout {
                width: parent.width
                spacing: 12

                StyledGroupBox {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    Layout.alignment: Qt.AlignTop
                    title: qsTrc("notation/editstyle/parentheses", "Parentheses")

                    GridLayout {
                        width: parent.width
                        columns: 3
                        columnSpacing: 8
                        rowSpacing: 8

                        StyledTextLabel {
                            Layout.fillWidth: true
                            text: qsTrc("notation/editstyle/parentheses", "Middle line thickness:")
                            horizontalAlignment: Text.AlignLeft
                            wrapMode: Text.WordWrap
                        }

                        IncrementalPropertyControl {
                            Layout.preferredWidth: 80
                            currentValue: pageModel.midWidth.value
                            minValue: 0.01
                            maxValue: 99.99
                            step: 0.01
                            decimals: 2
                            measureUnitsSymbol: qsTrc("global", "sp")
                            onValueEdited: newValue => pageModel.midWidth.value = newValue
                        }

                        StyleResetButton {
                            styleItem: pageModel.midWidth
                        }

                        StyledTextLabel {
                            Layout.fillWidth: true
                            text: qsTrc("notation/editstyle/parentheses", "End line thickness:")
                            horizontalAlignment: Text.AlignLeft
                            wrapMode: Text.WordWrap
                        }

                        IncrementalPropertyControl {
                            Layout.preferredWidth: 80
                            currentValue: pageModel.endWidth.value
                            minValue: 0.01
                            maxValue: 99.99
                            step: 0.01
                            decimals: 2
                            measureUnitsSymbol: qsTrc("global", "sp")
                            onValueEdited: newValue => pageModel.endWidth.value = newValue
                        }

                        StyleResetButton {
                            styleItem: pageModel.endWidth
                        }

                        StyledTextLabel {
                            Layout.fillWidth: true
                            text: qsTrc("notation/editstyle/parentheses", "Curvature:")
                            horizontalAlignment: Text.AlignLeft
                            wrapMode: Text.WordWrap
                        }

                        IncrementalPropertyControl {
                            Layout.preferredWidth: 80
                            currentValue: pageModel.curvature.value
                            minValue: 0.0
                            maxValue: 10.0
                            step: 0.01
                            decimals: 2
                            onValueEdited: newValue => pageModel.curvature.value = newValue
                        }

                        StyleResetButton {
                            styleItem: pageModel.curvature
                        }
                    }
                }

                StyledGroupBox {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    Layout.alignment: Qt.AlignTop
                    title: qsTrc("notation/editstyle/parentheses", "Brackets")

                    GridLayout {
                        width: parent.width
                        columns: 3
                        columnSpacing: 8
                        rowSpacing: 8

                        StyledTextLabel {
                            Layout.fillWidth: true
                            text: qsTrc("notation/editstyle/parentheses", "Line thickness:")
                            horizontalAlignment: Text.AlignLeft
                            wrapMode: Text.WordWrap
                        }

                        IncrementalPropertyControl {
                            Layout.preferredWidth: 80
                            currentValue: pageModel.bracketLineWidth.value
                            minValue: 0.01
                            maxValue: 99.99
                            step: 0.01
                            decimals: 2
                            measureUnitsSymbol: qsTrc("global", "sp")
                            onValueEdited: newValue => pageModel.bracketLineWidth.value = newValue
                        }

                        StyleResetButton {
                            styleItem: pageModel.bracketLineWidth
                        }

                        StyledTextLabel {
                            Layout.fillWidth: true
                            text: qsTrc("notation/editstyle/parentheses", "Hook length:")
                            horizontalAlignment: Text.AlignLeft
                            wrapMode: Text.WordWrap
                        }

                        IncrementalPropertyControl {
                            Layout.preferredWidth: 80
                            currentValue: pageModel.bracketHookLen.value
                            minValue: 0.0
                            maxValue: 99.99
                            step: 0.05
                            decimals: 2
                            measureUnitsSymbol: qsTrc("global", "sp")
                            onValueEdited: newValue => pageModel.bracketHookLen.value = newValue
                        }

                        StyleResetButton {
                            styleItem: pageModel.bracketHookLen
                        }
                    }
                }
            }
        }
    }
}
