import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../theme" as Theme

Item {
    id: root

        signal
    closeRequested

    readonly property bool hasSettingsVm: typeof settingsController !== "undefined" && settingsController !== null
    readonly property bool hasReviewVm: typeof reviewController !== "undefined" && reviewController !== null

    QtObject {
        id: fallbackSettingsVm
        property string uiTheme: "ember"
        property string uiLanguage: "en"
        property string provider: "gemini"
        property string apiKeyOrUrl: ""
        property string selectedModel: ""
    }

    QtObject {
        id: fallbackReviewController
        property string feedbackText: ""
        property int score: 0
        property bool reviewInProgress: false

        function reviewSolution() {
        }
    }

    readonly property var settingsControllerProxy: hasSettingsVm ? settingsController : fallbackSettingsVm
    readonly property var reviewControllerProxy: hasReviewVm ? reviewController : fallbackReviewController

    Theme.Colors {
        id: colors
        themeName: settingsControllerProxy.uiTheme
    }
    Theme.Typography {
        id: type
    }

    property bool isDe: settingsControllerProxy.uiLanguage === "de"
    property string taskText: ""
    property string language: ""
    property string difficulty: ""
    readonly property int safeScore: Math.max(0, Math.min(100, reviewControllerProxy.score))

    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop {
                position: 0.0
                color: colors.bgStart
            }
            GradientStop {
                position: 1.0
                color: colors.bgEnd
            }
        }

        Rectangle {
            width: root.width * 0.35
            height: width
            radius: width / 2
            color: colors.accentSoft
            opacity: 0.18
            anchors.top: parent.top
            anchors.right: parent.right
            anchors.margins: -width * 0.3
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 12

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 84
            radius: 18
            color: colors.panel
            border.color: colors.panelBorder

            Item {
                id: headerRow
                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.topMargin: 16
                anchors.bottomMargin: 16
                anchors.rightMargin: 70

                Rectangle {
                    id: reviewLogoBadge
                    width: 44
                    height: 44
                    radius: 12
                    color: colors.accentSoft
                    border.color: colors.panelBorder
                    anchors.left: parent.left
                    anchors.verticalCenter: parent.verticalCenter

                    Text {
                        anchors.centerIn: parent
                        text: "</>"
                        color: colors.accent
                        font.family: type.monoFont
                        font.pixelSize: type.h3
                    }
                }

                Column {
                    anchors.left: reviewLogoBadge.right
                    anchors.leftMargin: 10
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 2

                    Label {
                        text: isDe ? "Lösung prüfen" : "Review solution"
                        color: colors.textPrimary
                        font.family: type.uiFont
                        font.pixelSize: type.h1
                        font.weight: Font.DemiBold
                    }

                    Label {
                        text: isDe ? "Vergleiche deine Lösung mit der Aufgabe und erhalte strukturiertes Feedback" : "Compare your solution with the task and get structured feedback"
                        color: colors.textMuted
                        font.family: type.uiFont
                        font.pixelSize: type.small
                    }
                }
            }

            Button {
                anchors.right: parent.right
                anchors.rightMargin: 16
                anchors.verticalCenter: parent.verticalCenter
                width: 44
                height: 44
                display: AbstractButton.IconOnly
                icon.source: "qrc:/qt/qml/CodeLearnEngine/assets/icons/close_panel.svg"
                icon.width: 22
                icon.height: 22
                icon.color: colors.accent
                padding: 0
                background: Rectangle {
                    radius: 12
                    color: colors.accentSoft
                    border.color: colors.panelBorder
                }
                onClicked: root.closeRequested()
            }
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: previewColumn.implicitHeight + 24
            radius: 18
            color: colors.panel
            border.color: colors.panelBorder

            ColumnLayout {
                id: previewColumn
                anchors.fill: parent
                anchors.margins: 12
                spacing: 8

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10

                    Label {
                        text: isDe ? "Aufgabenbasis" : "Task context"
                        color: colors.textSecondary
                        font.family: type.uiFont
                        font.pixelSize: type.h3
                        font.weight: Font.DemiBold
                    }

                    Item {
                        Layout.fillWidth: true
                    }

                    Rectangle {
                        radius: 10
                        color: colors.panelAlt
                        border.color: colors.panelBorder
                        implicitWidth: contextLabel.implicitWidth + 14
                        implicitHeight: contextLabel.implicitHeight + 8

                        Label {
                            id: contextLabel
                            anchors.centerIn: parent
                            text: language + " | " + difficulty
                            color: colors.textMuted
                            font.family: type.uiFont
                            font.pixelSize: type.tiny
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 128
                    radius: 12
                    color: colors.panelAlt
                    border.color: colors.panelBorder

                    ScrollView {
                        id: taskScroll
                        anchors.fill: parent
                        anchors.margins: 10
                        clip: true

                        TextEdit {
                            width: taskScroll.availableWidth
                            readOnly: true
                            selectByMouse: true
                            wrapMode: TextEdit.Wrap
                            textFormat: TextEdit.MarkdownText
                            text: root.taskText.trim().length > 0 ? root.taskText : (isDe ? "Noch keine Aufgabe vorhanden." : "No task available yet.")
                            color: root.taskText.trim().length > 0 ? colors.textPrimary : colors.textMuted
                            font.family: type.uiFont
                            font.pixelSize: type.body
                        }
                    }
                }
            }
        }

        GridLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            columns: width >= 980 ? 2 : 1
            rowSpacing: 12
            columnSpacing: 12

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: 18
                color: colors.panel
                border.color: colors.panelBorder

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: 8

                    RowLayout {
                        Layout.fillWidth: true

                        Label {
                            text: isDe ? "Deine Lösung" : "Your solution"
                            color: colors.textSecondary
                            font.family: type.uiFont
                            font.pixelSize: type.h3
                            font.weight: Font.DemiBold
                        }

                        Item {
                            Layout.fillWidth: true
                        }

                        Label {
                            text: solutionArea.length + (isDe ? " Zeichen" : " chars")
                            color: colors.textMuted
                            font.family: type.uiFont
                            font.pixelSize: type.tiny
                        }
                    }

                    TextArea {
                        id: solutionArea
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        wrapMode: TextEdit.Wrap
                        placeholderText: isDe ? "Füge hier deine Lösung ein und starte danach das Review" : "Paste your solution here and then run review"
                        font.family: type.monoFont
                        font.pixelSize: type.small
                        color: colors.textPrimary
                        placeholderTextColor: colors.textMuted
                        background: Rectangle {
                            radius: 12
                            color: colors.panelAlt
                            border.color: colors.panelBorder
                        }
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: 18
                color: colors.panel
                border.color: colors.panelBorder

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: 8

                    Label {
                        text: isDe ? "Feedback" : "Feedback"
                        color: colors.textSecondary
                        font.family: type.uiFont
                        font.pixelSize: type.h3
                        font.weight: Font.DemiBold
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 70
                        radius: 12
                        color: colors.panelAlt
                        border.color: colors.panelBorder

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 10
                            spacing: 4

                            RowLayout {
                                Layout.fillWidth: true

                                Label {
                                    text: isDe ? "Score" : "Score"
                                    color: colors.textMuted
                                    font.family: type.uiFont
                                    font.pixelSize: type.tiny
                                }

                                Item {
                                    Layout.fillWidth: true
                                }

                                Label {
                                    text: safeScore + " / 100"
                                    color: colors.textPrimary
                                    font.family: type.monoFont
                                    font.pixelSize: type.small
                                }
                            }

                            Rectangle {
                                Layout.fillWidth: true
                                height: 8
                                radius: 4
                                color: colors.overlaySoft

                                Rectangle {
                                    width: parent.width * (safeScore / 100.0)
                                    height: parent.height
                                    radius: 4
                                    color: safeScore >= 70 ? colors.success : (safeScore >= 40 ? colors.warning : colors.danger)

                                    Behavior on width {
                                        NumberAnimation {
                                            duration: 280
                                            easing.type: Easing.OutCubic
                                        }
                                    }
                                }
                            }
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        radius: 12
                        color: colors.panelAlt
                        border.color: colors.panelBorder

                        ScrollView {
                            id: feedbackScroll
                            anchors.fill: parent
                            anchors.margins: 10
                            clip: true

                            Text {
                                width: feedbackScroll.availableWidth
                                text: reviewControllerProxy.feedbackText.trim().length > 0 ? reviewControllerProxy.feedbackText : (isDe ? "Nach der Bewertung erscheint hier dein strukturiertes Feedback." : "Your structured feedback appears here after review.")
                                wrapMode: Text.WordWrap
                                textFormat: Text.MarkdownText
                                color: reviewControllerProxy.feedbackText.trim().length > 0 ? colors.textPrimary : colors.textMuted
                                font.family: type.uiFont
                                font.pixelSize: type.body
                            }
                        }
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Button {
                text: reviewControllerProxy.reviewInProgress ? (isDe ? "Wird analysiert..." : "Analyzing...") : (isDe ? "Lösung bewerten" : "Run review")
                enabled: !reviewControllerProxy.reviewInProgress && root.taskText.trim().length > 0 && solutionArea.text.trim().length > 0
                Layout.preferredWidth: 190
                font.family: type.uiFont
                background: Rectangle {
                    radius: 12
                    color: parent.enabled ? colors.accent : colors.panelAlt
                    border.color: parent.enabled ? colors.accent : colors.panelBorder
                }
                contentItem: Text {
                    text: parent.text
                    color: parent.enabled ? colors.textOnAccent : colors.textMuted
                    font.family: type.uiFont
                    font.pixelSize: type.body
                    font.weight: Font.DemiBold
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                onClicked: reviewControllerProxy.reviewSolution(root.taskText, solutionArea.text, root.language, root.difficulty)
            }

            Button {
                text: isDe ? "Zurück" : "Back"
                Layout.preferredWidth: 130
                font.family: type.uiFont
                background: Rectangle {
                    radius: 12
                    color: colors.panelAlt
                    border.color: colors.panelBorder
                }
                contentItem: Text {
                    text: parent.text
                    color: colors.textPrimary
                    font.family: type.uiFont
                    font.pixelSize: type.body
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                onClicked: root.closeRequested()
            }
        }
    }
}
