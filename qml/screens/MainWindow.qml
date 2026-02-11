import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../theme" as Theme

ApplicationWindow {
    id: root
    width: 1280
    height: 720
    visible: true
    title: "Code Learn Engine"

    property bool settingsOpen: false
    property int settingsWidth: 420
    property bool checkOpen: false

    readonly property bool hasSettingsVm: typeof settingsController !== "undefined" && settingsController !== null
    readonly property bool hasAppController: typeof appController !== "undefined" && appController !== null
    readonly property bool hasReviewController: typeof reviewController !== "undefined" && reviewController !== null

    QtObject {
        id: fallbackSettingsVm
        property string uiTheme: "ember"
        property string uiLanguage: "en"
        property string provider: "gemini"
        property string apiKeyOrUrl: ""
        property string selectedModel: ""
    }

    QtObject {
        id: fallbackAppController
        property string generatedTaskText: ""
        property int inputTokens: 0
        property int outputTokens: 0

        function generateTask() {
        }

        function cancelRequest() {
        }
    }

    QtObject {
        id: fallbackReviewController

        function clearReview() {
        }
    }

    readonly property var settingsControllerProxy: hasSettingsVm ? settingsController : fallbackSettingsVm
    readonly property var appControllerProxy: hasAppController ? appController : fallbackAppController
    readonly property var reviewControllerProxy: hasReviewController ? reviewController : fallbackReviewController

    Theme.Colors {
        id: colors
        themeName: settingsControllerProxy.uiTheme
    }
    Theme.Typography {
        id: type
    }

    property bool isDe: settingsControllerProxy.uiLanguage === "de"
    property bool hasTask: appControllerProxy.generatedTaskText.trim().length > 0
    property bool isWorking: false

    function triggerGeneration() {
        isWorking = true;
        appControllerProxy.generateTask(languageBox.currentText, levelBox.currentText, topicField.text);
    }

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
            width: root.width * 0.45
            height: width
            radius: width / 2
            color: colors.accentSoft
            opacity: 0.17
            anchors.top: parent.top
            anchors.topMargin: -width * 0.45
            anchors.left: parent.left
            anchors.leftMargin: -width * 0.2
        }

        Rectangle {
            width: root.width * 0.28
            height: width
            radius: width / 2
            color: colors.accent
            opacity: 0.09
            anchors.bottom: parent.bottom
            anchors.bottomMargin: -width * 0.45
            anchors.right: parent.right
            anchors.rightMargin: -width * 0.15
        }
    }

    Connections {
        target: hasAppController ? appController : null

        function onUsageReported(inputTokens, outputTokens) {
            settingsControllerProxy.addUsage(inputTokens, outputTokens);
        }

        function onGeneratedTaskTextChanged() {
            isWorking = false;
        }
    }

    Connections {
        target: hasReviewController ? reviewController : null

        function onUsageReported(inputTokens, outputTokens) {
            settingsControllerProxy.addUsage(inputTokens, outputTokens);
        }
    }

    ColumnLayout {
        id: content
        anchors.fill: parent
        anchors.margins: 24
        anchors.rightMargin: settingsPanel.width + 24
        spacing: 14
        opacity: checkOpen ? 0 : 1
        visible: opacity > 0

        Rectangle {
            Layout.fillWidth: true
            radius: 18
            clip: true
            border.color: colors.panelBorder
            color: colors.panel
            implicitHeight: 84

            Item {
                id: headerLayout
                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.topMargin: 16
                anchors.bottomMargin: 16
                anchors.rightMargin: 70

                Rectangle {
                    id: logoBadge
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
                    anchors.left: logoBadge.right
                    anchors.leftMargin: 10
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 2

                    Label {
                        text: "Code Learn Engine"
                        color: colors.textPrimary
                        font.family: type.uiFont
                        font.pixelSize: type.h1
                        font.weight: Font.DemiBold
                    }

                    Label {
                        text: isDe ? "KI-gestütztes Coding-Training" : "AI-powered coding training"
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
                icon.source: settingsOpen ? "qrc:/qt/qml/CodeLearnEngine/assets/icons/close_panel.svg" : "qrc:/qt/qml/CodeLearnEngine/assets/icons/zahnrad.svg"
                icon.width: 22
                icon.height: 22
                icon.color: colors.accent
                padding: 0
                background: Rectangle {
                    radius: 12
                    color: colors.accentSoft
                    border.color: colors.panelBorder
                }
                onClicked: settingsOpen = !settingsOpen
            }
        }

        GridLayout {
            id: topCardsGrid
            Layout.fillWidth: true
            columns: width >= 980 ? 2 : 1
            rowSpacing: 12
            columnSpacing: 12
            property int topRowCardHeight: 250

            Rectangle {
                id: configureCard
                Layout.fillWidth: true
                Layout.preferredHeight: topCardsGrid.topRowCardHeight
                radius: 18
                clip: true
                color: colors.panel
                border.color: colors.panelBorder

                ColumnLayout {
                    id: controlForm
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 10

                    Label {
                        text: isDe ? "Aufgabe konfigurieren" : "Configure task"
                        color: colors.textSecondary
                        font.family: type.uiFont
                        font.pixelSize: type.h3
                        font.weight: Font.DemiBold
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        ColumnLayout {
                            Layout.fillWidth: true
                            Layout.preferredWidth: 1
                            Layout.minimumWidth: 0
                            spacing: 4

                            Label {
                                text: isDe ? "Sprache" : "Language"
                                color: colors.textMuted
                                font.family: type.uiFont
                                font.pixelSize: type.tiny
                            }

                            ComboBox {
                                id: languageBox
                                Layout.fillWidth: true
                                Layout.minimumWidth: 0
                                model: ["Python", "JavaScript", "Java", "C", "C++", "C#", "Swift", "Kotlin", "Rust"]
                                currentIndex: 0
                                font.family: type.uiFont

                                background: Rectangle {
                                    radius: 10
                                    color: colors.panelAlt
                                    border.color: colors.panelBorder
                                }
                                contentItem: Text {
                                    text: languageBox.displayText
                                    color: colors.textPrimary
                                    font.family: type.uiFont
                                    font.pixelSize: type.body
                                    verticalAlignment: Text.AlignVCenter
                                    leftPadding: 10
                                    rightPadding: 24
                                    elide: Text.ElideRight
                                }
                                delegate: ItemDelegate {
                                    width: languageBox.width
                                    contentItem: Text {
                                        text: modelData
                                        color: colors.textPrimary
                                        font.family: type.uiFont
                                        font.pixelSize: type.body
                                        elide: Text.ElideRight
                                    }
                                    background: Rectangle {
                                        color: highlighted ? colors.accentSoft : colors.panelAlt
                                        radius: 8
                                    }
                                }
                                popup: Popup {
                                    y: languageBox.height + 6
                                    width: languageBox.width
                                    padding: 6
                                    background: Rectangle {
                                        color: colors.panelAlt
                                        radius: 10
                                        border.color: colors.panelBorder
                                    }
                                    contentItem: ListView {
                                        clip: true
                                        implicitHeight: Math.min(contentHeight, 220)
                                        model: languageBox.delegateModel
                                        currentIndex: languageBox.highlightedIndex
                                        delegate: languageBox.delegate
                                        ScrollBar.vertical: ScrollBar {
                                            policy: ScrollBar.AsNeeded
                                        }
                                    }
                                }
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            Layout.preferredWidth: 1
                            Layout.minimumWidth: 0
                            spacing: 4

                            Label {
                                text: isDe ? "Level" : "Level"
                                color: colors.textMuted
                                font.family: type.uiFont
                                font.pixelSize: type.tiny
                            }

                            ComboBox {
                                id: levelBox
                                Layout.fillWidth: true
                                Layout.minimumWidth: 0
                                model: ["Junior", "Junior +", "Mid", "Mid +", "Senior", "Senior +"]
                                currentIndex: 0
                                font.family: type.uiFont

                                background: Rectangle {
                                    radius: 10
                                    color: colors.panelAlt
                                    border.color: colors.panelBorder
                                }
                                contentItem: Text {
                                    text: levelBox.displayText
                                    color: colors.textPrimary
                                    font.family: type.uiFont
                                    font.pixelSize: type.body
                                    verticalAlignment: Text.AlignVCenter
                                    leftPadding: 10
                                    rightPadding: 24
                                    elide: Text.ElideRight
                                }
                                delegate: ItemDelegate {
                                    width: levelBox.width
                                    contentItem: Text {
                                        text: modelData
                                        color: colors.textPrimary
                                        font.family: type.uiFont
                                        font.pixelSize: type.body
                                        elide: Text.ElideRight
                                    }
                                    background: Rectangle {
                                        color: highlighted ? colors.accentSoft : colors.panelAlt
                                        radius: 8
                                    }
                                }
                                popup: Popup {
                                    y: levelBox.height + 6
                                    width: levelBox.width
                                    padding: 6
                                    background: Rectangle {
                                        color: colors.panelAlt
                                        radius: 10
                                        border.color: colors.panelBorder
                                    }
                                    contentItem: ListView {
                                        clip: true
                                        implicitHeight: Math.min(contentHeight, 220)
                                        model: levelBox.delegateModel
                                        currentIndex: levelBox.highlightedIndex
                                        delegate: levelBox.delegate
                                    }
                                }
                            }
                        }
                    }

                    Label {
                        text: isDe ? "Thema" : "Topic"
                        color: colors.textMuted
                        font.family: type.uiFont
                        font.pixelSize: type.tiny
                    }

                    TextField {
                        id: topicField
                        Layout.fillWidth: true
                        Layout.minimumWidth: 0
                        placeholderText: isDe ? "Beispiel: rekursive Funktionen, SQL Joins oder OOP" : "Example: recursion, SQL joins, or OOP"
                        selectByMouse: true
                        font.family: type.uiFont
                        font.pixelSize: type.body
                        color: colors.textPrimary
                        placeholderTextColor: colors.textMuted
                        background: Rectangle {
                            radius: 10
                            color: colors.panelAlt
                            border.color: colors.panelBorder
                        }
                        onAccepted: generateBtn.clicked()
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        Button {
                            id: generateBtn
                            text: isWorking ? (isDe ? "Generiere..." : "Generating...") : (isDe ? "Aufgabe erstellen" : "Generate task")
                            Layout.preferredWidth: 190
                            Layout.minimumWidth: 0
                            enabled: !isWorking
                            font.family: type.uiFont
                            font.pixelSize: type.body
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
                            onClicked: root.triggerGeneration()
                        }

                        Button {
                            text: isDe ? "Anfrage abbrechen" : "Cancel"
                            Layout.preferredWidth: 150
                            Layout.minimumWidth: 0
                            enabled: isWorking
                            font.family: type.uiFont
                            background: Rectangle {
                                radius: 12
                                color: colors.panelAlt
                                border.color: colors.panelBorder
                            }
                            contentItem: Text {
                                text: parent.text
                                color: parent.enabled ? colors.textSecondary : colors.textMuted
                                font.family: type.uiFont
                                font.pixelSize: type.body
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                            onClicked: {
                                appControllerProxy.cancelRequest();
                                isWorking = false;
                            }
                        }

                        Item {
                            Layout.fillWidth: true
                        }

                        Label {
                            Layout.fillWidth: true
                            Layout.minimumWidth: 0
                            text: topicField.text.trim().length === 0 ? (isDe ? "Ohne Thema wird eine allgemeine Aufgabe erstellt" : "Without a topic, a general task is generated") : (isDe ? "Thema gesetzt" : "Topic set")
                            color: topicField.text.trim().length === 0 ? colors.textMuted : colors.success
                            font.family: type.uiFont
                            font.pixelSize: type.tiny
                            wrapMode: Text.WordWrap
                            maximumLineCount: 2
                            horizontalAlignment: Text.AlignRight
                        }
                    }
                }
            }

            Rectangle {
                id: statusCard
                Layout.fillWidth: true
                Layout.preferredHeight: topCardsGrid.topRowCardHeight
                radius: 18
                clip: true
                color: colors.panel
                border.color: colors.panelBorder

                ColumnLayout {
                    id: statsColumn
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 10

                    Label {
                        text: isDe ? "Session-Status" : "Session status"
                        color: colors.textSecondary
                        font.family: type.uiFont
                        font.pixelSize: type.h3
                        font.weight: Font.DemiBold
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        radius: 12
                        color: colors.panelAlt
                        border.color: colors.panelBorder
                        implicitHeight: 66

                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 12

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 2
                                Label {
                                    text: isDe ? "Input Tokens" : "Input tokens"
                                    color: colors.textMuted
                                    font.family: type.uiFont
                                    font.pixelSize: type.tiny
                                }
                                Label {
                                    text: appControllerProxy.inputTokens
                                    color: colors.textPrimary
                                    font.family: type.monoFont
                                    font.pixelSize: type.h3
                                }
                            }

                            Rectangle {
                                width: 1
                                Layout.fillHeight: true
                                color: colors.divider
                                opacity: 0.8
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 2
                                Label {
                                    text: isDe ? "Output Tokens" : "Output tokens"
                                    color: colors.textMuted
                                    font.family: type.uiFont
                                    font.pixelSize: type.tiny
                                }
                                Label {
                                    text: appControllerProxy.outputTokens
                                    color: colors.textPrimary
                                    font.family: type.monoFont
                                    font.pixelSize: type.h3
                                }
                            }
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        radius: 12
                        color: colors.panelAlt
                        border.color: colors.panelBorder
                        implicitHeight: 78

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 4

                            Label {
                                text: isDe ? "Nächster Schritt" : "Next step"
                                color: colors.textMuted
                                font.family: type.uiFont
                                font.pixelSize: type.tiny
                            }

                            Label {
                                text: hasTask ? (isDe ? "Aufgabe ist bereit. Starte jetzt das Review." : "Task is ready. Start the review now.") : (isDe ? "Generiere eine Aufgabe, um den Review-Modus zu aktivieren." : "Generate a task to unlock review mode.")
                                color: hasTask ? colors.success : colors.textSecondary
                                font.family: type.uiFont
                                font.pixelSize: type.small
                                wrapMode: Text.WordWrap
                            }
                        }
                    }

                    Button {
                        text: isDe ? "Zur Prüfung wechseln" : "Open review"
                        Layout.fillWidth: true
                        enabled: hasTask
                        font.family: type.uiFont
                        background: Rectangle {
                            radius: 12
                            color: parent.enabled ? colors.accentSoft : colors.panelAlt
                            border.color: colors.panelBorder
                        }
                        contentItem: Text {
                            text: parent.text
                            color: parent.enabled ? colors.textPrimary : colors.textMuted
                            font.family: type.uiFont
                            font.pixelSize: type.body
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        onClicked: checkOpen = true
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: 18
            clip: true
            color: colors.panel
            border.color: colors.panelBorder

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 14
                spacing: 10

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10

                    Label {
                        text: isDe ? "Generierte Aufgabe" : "Generated task"
                        color: colors.textSecondary
                        font.family: type.uiFont
                        font.pixelSize: type.h3
                        font.weight: Font.DemiBold
                    }

                    Item {
                        Layout.fillWidth: true
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: 14
                    color: colors.panelAlt
                    border.color: colors.panelBorder

                    ScrollView {
                        id: taskScroll
                        anchors.fill: parent
                        anchors.margins: 12
                        clip: true
                        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
                        ScrollBar.vertical.policy: ScrollBar.AsNeeded

                        TextEdit {
                            width: taskScroll.availableWidth
                            text: hasTask ? appControllerProxy.generatedTaskText : (isDe ? "Hier erscheint deine generierte Aufgabe.\n\nTipp: Nutze ein konkretes Thema für zielgerichtete Übungen." : "Your generated task appears here.\n\nTip: use a concrete topic for focused practice.")
                            readOnly: true
                            selectByMouse: true
                            wrapMode: TextEdit.Wrap
                            textFormat: TextEdit.MarkdownText
                            font.family: type.uiFont
                            font.pixelSize: type.body
                            color: hasTask ? colors.textPrimary : colors.textMuted
                        }
                    }
                }
            }
        }

        Behavior on opacity {
            NumberAnimation {
                duration: 180
                easing.type: Easing.OutCubic
            }
        }
    }

    Rectangle {
        id: settingsPanel
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        width: settingsOpen ? settingsWidth : 0
        clip: true
        color: colors.overlaySoft

        SettingsWindow {
            anchors.fill: parent
            visible: settingsPanel.width > 0
        }

        Behavior on width {
            NumberAnimation {
                duration: 220
                easing.type: Easing.OutCubic
            }
        }
    }

    Rectangle {
        id: checkPanel
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: checkOpen ? parent.height : 0
        clip: true

        CheckWindow {
            anchors.fill: parent
            visible: checkPanel.height > 0
            taskText: (appControllerProxy.generatedTaskText || "")
            language: (languageBox.currentText || "")
            difficulty: (levelBox.currentText || "")
            onCloseRequested: checkOpen = false
            onVisibleChanged: {
                if (visible)
                    reviewControllerProxy.clearReview();
            }
        }

        Behavior on height {
            NumberAnimation {
                duration: 220
                easing.type: Easing.OutCubic
            }
        }
    }
}
