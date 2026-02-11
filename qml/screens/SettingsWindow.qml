import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../theme" as Theme

Item {
    id: root

    readonly property bool hasSettingsVm: typeof settingsController !== "undefined" && settingsController !== null

    QtObject {
        id: fallbackSettingsVm
        property string provider: "gemini"
        property string apiKeyOrUrl: ""
        property var availableModels: []
        property string selectedModel: ""
        property string statusMessage: ""
        property string uiLanguage: "en"
        property string uiTheme: "ember"
        property int totalInputTokens: 0
        property int totalOutputTokens: 0
        property real priceInputPer1M: 0
        property real priceOutputPer1M: 0
        property real totalCost: 0

        function load() {
        }

        function save() {
            return false;
        }

        function saveAndValidate() {
        }

        function refreshModels() {
        }

        function resetStats() {
        }
    }

    readonly property var settingsControllerProxy: hasSettingsVm ? settingsController : fallbackSettingsVm

    Theme.Colors {
        id: colors
        themeName: settingsControllerProxy.uiTheme
    }
    Theme.Typography {
        id: type
    }

    property bool isDe: settingsControllerProxy.uiLanguage === "de"

    property var providers: ["gemini", "openai", "openrouter", "ollama"]
    property var uiLanguages: ["en", "de"]
    property var uiLanguageLabels: isDe ? ["Englisch", "Deutsch"] : ["English", "German"]
    property var uiThemes: ["ember", "ocean", "forest", "sunset", "slate", "midnight", "sand", "orchard", "cobalt", "mono-dark", "mono-light"]
    property var uiThemeLabels: isDe ? ["Ember", "Ozean", "Wald", "Sonnenuntergang", "Schiefer", "Mitternacht", "Sand", "Obstgarten", "Kobalt", "Mono Dunkel", "Mono Hell"] : ["Ember", "Ocean", "Forest", "Sunset", "Slate", "Midnight", "Sand", "Orchard", "Cobalt", "Mono Dark", "Mono Light"]

    function syncFromVm() {
        var providerIdx = providers.indexOf(settingsControllerProxy.provider);
        if (providerIdx < 0)
            providerIdx = 0;
        providerBox.currentIndex = providerIdx;
        if (settingsControllerProxy.provider !== providers[providerIdx])
            settingsControllerProxy.provider = providers[providerIdx];

        apiKeyField.text = settingsControllerProxy.apiKeyOrUrl;

        var langIdx = uiLanguages.indexOf(settingsControllerProxy.uiLanguage);
        if (langIdx < 0)
            langIdx = 0;
        languageBox.currentIndex = langIdx;

        var themeIdx = uiThemes.indexOf(settingsControllerProxy.uiTheme);
        if (themeIdx < 0)
            themeIdx = 0;
        themeBox.currentIndex = themeIdx;

        syncModelSelection();
        priceInputField.text = Number(settingsControllerProxy.priceInputPer1M).toFixed(2);
        priceOutputField.text = Number(settingsControllerProxy.priceOutputPer1M).toFixed(2);
    }

    function syncModelSelection() {
        var modelIdx = settingsControllerProxy.availableModels.indexOf(settingsControllerProxy.selectedModel);
        if (modelIdx < 0)
            modelIdx = 0;
        modelBox.currentIndex = modelIdx;
    }

    Component.onCompleted: syncFromVm()

    onVisibleChanged: {
        if (visible) {
            syncFromVm();
            if (settingsControllerProxy.apiKeyOrUrl.length > 0)
                settingsControllerProxy.refreshModels();
        }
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
    }

    ScrollView {
        anchors.fill: parent
        anchors.margins: 18
        clip: true
        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
        ScrollBar.vertical.policy: ScrollBar.AsNeeded

        ColumnLayout {
            width: parent.width
            spacing: 12

            Rectangle {
                Layout.fillWidth: true
                radius: 16
                color: colors.panel
                border.color: colors.panelBorder
                implicitHeight: headerColumn.implicitHeight + 20

                ColumnLayout {
                    id: headerColumn
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: 2

                    Label {
                        text: isDe ? "Einstellungen" : "Settings"
                        color: colors.textPrimary
                        font.family: type.uiFont
                        font.pixelSize: type.h2
                        font.weight: Font.DemiBold
                    }

                    Label {
                        text: isDe ? "Provider, Modell, Sprache und Kosten zentral verwalten" : "Manage provider, model, language and cost tracking"
                        color: colors.textMuted
                        font.family: type.uiFont
                        font.pixelSize: type.small
                        wrapMode: Text.WordWrap
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                radius: 16
                color: colors.panel
                border.color: colors.panelBorder
                implicitHeight: providerSection.implicitHeight + 20

                ColumnLayout {
                    id: providerSection
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: 8

                    Label {
                        text: isDe ? "Provider & Modell" : "Provider & model"
                        color: colors.textSecondary
                        font.family: type.uiFont
                        font.pixelSize: type.h3
                        font.weight: Font.DemiBold
                    }

                    Label {
                        text: isDe ? "Anbieter" : "Provider"
                        color: colors.textMuted
                        font.family: type.uiFont
                        font.pixelSize: type.tiny
                    }

                    ComboBox {
                        id: providerBox
                        Layout.fillWidth: true
                        model: root.providers
                        font.family: type.uiFont

                        background: Rectangle {
                            radius: 10
                            color: colors.panelAlt
                            border.color: colors.panelBorder
                        }
                        contentItem: Text {
                            text: providerBox.displayText
                            color: colors.textPrimary
                            font.family: type.uiFont
                            font.pixelSize: type.body
                            verticalAlignment: Text.AlignVCenter
                            leftPadding: 10
                            rightPadding: 24
                            elide: Text.ElideRight
                        }
                        delegate: ItemDelegate {
                            width: providerBox.width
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
                            y: providerBox.height + 6
                            width: providerBox.width
                            padding: 6
                            background: Rectangle {
                                color: colors.panelAlt
                                radius: 10
                                border.color: colors.panelBorder
                            }
                            contentItem: ListView {
                                clip: true
                                implicitHeight: Math.min(contentHeight, 240)
                                model: providerBox.delegateModel
                                currentIndex: providerBox.highlightedIndex
                                delegate: providerBox.delegate
                                ScrollBar.vertical: ScrollBar {
                                    policy: ScrollBar.AsNeeded
                                }
                            }
                        }
                        onActivated: {
                            settingsControllerProxy.provider = currentText;
                            settingsControllerProxy.refreshModels();
                            syncFromVm();
                        }
                    }

                    Label {
                        text: settingsControllerProxy.provider === "ollama" ? (isDe ? "Ollama URL" : "Ollama URL") : "API Key"
                        color: colors.textMuted
                        font.family: type.uiFont
                        font.pixelSize: type.tiny
                    }

                    TextField {
                        id: apiKeyField
                        Layout.fillWidth: true
                        placeholderText: settingsControllerProxy.provider === "ollama" ? (isDe ? "z.B. http://127.0.0.1:11434" : "e.g. http://127.0.0.1:11434") : (isDe ? "API Key eingeben" : "Enter API key")
                        selectByMouse: true
                        font.family: type.uiFont
                        color: colors.textPrimary
                        placeholderTextColor: colors.textMuted
                        background: Rectangle {
                            radius: 10
                            color: colors.panelAlt
                            border.color: colors.panelBorder
                        }
                        onTextChanged: settingsControllerProxy.apiKeyOrUrl = text
                    }

                    Label {
                        visible: settingsControllerProxy.availableModels.length > 0
                        text: isDe ? "Modell" : "Model"
                        color: colors.textMuted
                        font.family: type.uiFont
                        font.pixelSize: type.tiny
                    }

                    ComboBox {
                        id: modelBox
                        visible: settingsControllerProxy.availableModels.length > 0
                        Layout.fillWidth: true
                        model: settingsControllerProxy.availableModels
                        font.family: type.uiFont

                        background: Rectangle {
                            radius: 10
                            color: colors.panelAlt
                            border.color: colors.panelBorder
                        }
                        contentItem: Text {
                            text: modelBox.displayText
                            color: colors.textPrimary
                            font.family: type.uiFont
                            font.pixelSize: type.body
                            verticalAlignment: Text.AlignVCenter
                            leftPadding: 10
                            rightPadding: 24
                            elide: Text.ElideRight
                        }
                        delegate: ItemDelegate {
                            width: modelBox.width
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
                            y: modelBox.height + 6
                            width: modelBox.width
                            padding: 6
                            background: Rectangle {
                                color: colors.panelAlt
                                radius: 10
                                border.color: colors.panelBorder
                            }
                            contentItem: ListView {
                                clip: true
                                implicitHeight: Math.min(contentHeight, 240)
                                model: modelBox.delegateModel
                                currentIndex: modelBox.highlightedIndex
                                delegate: modelBox.delegate
                                ScrollBar.vertical: ScrollBar {
                                    policy: ScrollBar.AsNeeded
                                }
                            }
                        }
                        onActivated: {
                            if (currentText !== settingsControllerProxy.selectedModel) {
                                settingsControllerProxy.selectedModel = currentText;
                                settingsControllerProxy.save();
                            }
                        }
                    }

                    Label {
                        visible: settingsControllerProxy.statusMessage.length > 0
                        text: settingsControllerProxy.statusMessage
                        color: colors.textMuted
                        font.family: type.uiFont
                        font.pixelSize: type.small
                        wrapMode: Text.WordWrap
                        Layout.fillWidth: true
                    }

                    Button {
                        text: isDe ? "Speichern & prüfen" : "Save & validate"
                        Layout.fillWidth: true
                        font.family: type.uiFont
                        background: Rectangle {
                            radius: 12
                            color: colors.accent
                            border.color: colors.accent
                        }
                        contentItem: Text {
                            text: parent.text
                            color: colors.textOnAccent
                            font.family: type.uiFont
                            font.pixelSize: type.body
                            font.weight: Font.DemiBold
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        onClicked: settingsControllerProxy.saveAndValidate()
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                radius: 16
                color: colors.panel
                border.color: colors.panelBorder
                implicitHeight: appearanceSection.implicitHeight + 20

                ColumnLayout {
                    id: appearanceSection
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: 8

                    Label {
                        text: isDe ? "Oberfläche" : "Interface"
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
                                model: root.uiLanguageLabels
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
                                }
                                delegate: ItemDelegate {
                                    width: languageBox.width
                                    contentItem: Text {
                                        text: modelData
                                        color: colors.textPrimary
                                        font.family: type.uiFont
                                        font.pixelSize: type.body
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
                                        implicitHeight: Math.min(contentHeight, 200)
                                        model: languageBox.delegateModel
                                        currentIndex: languageBox.highlightedIndex
                                        delegate: languageBox.delegate
                                    }
                                }
                                onActivated: settingsControllerProxy.uiLanguage = root.uiLanguages[currentIndex]
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 4

                            Label {
                                text: isDe ? "Theme" : "Theme"
                                color: colors.textMuted
                                font.family: type.uiFont
                                font.pixelSize: type.tiny
                            }

                            ComboBox {
                                id: themeBox
                                Layout.fillWidth: true
                                model: root.uiThemeLabels
                                font.family: type.uiFont
                                background: Rectangle {
                                    radius: 10
                                    color: colors.panelAlt
                                    border.color: colors.panelBorder
                                }
                                contentItem: Text {
                                    text: themeBox.displayText
                                    color: colors.textPrimary
                                    font.family: type.uiFont
                                    font.pixelSize: type.body
                                    verticalAlignment: Text.AlignVCenter
                                    leftPadding: 10
                                    rightPadding: 24
                                }
                                delegate: ItemDelegate {
                                    width: themeBox.width
                                    contentItem: Text {
                                        text: modelData
                                        color: colors.textPrimary
                                        font.family: type.uiFont
                                        font.pixelSize: type.body
                                    }
                                    background: Rectangle {
                                        color: highlighted ? colors.accentSoft : colors.panelAlt
                                        radius: 8
                                    }
                                }
                                popup: Popup {
                                    y: themeBox.height + 6
                                    width: themeBox.width
                                    padding: 6
                                    background: Rectangle {
                                        color: colors.panelAlt
                                        radius: 10
                                        border.color: colors.panelBorder
                                    }
                                    contentItem: ListView {
                                        clip: true
                                        implicitHeight: Math.min(contentHeight, 200)
                                        model: themeBox.delegateModel
                                        currentIndex: themeBox.highlightedIndex
                                        delegate: themeBox.delegate
                                    }
                                }
                                onActivated: settingsControllerProxy.uiTheme = root.uiThemes[currentIndex]
                            }
                        }
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                radius: 16
                color: colors.panel
                border.color: colors.panelBorder
                implicitHeight: statsSection.implicitHeight + 20

                ColumnLayout {
                    id: statsSection
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: 10

                    Label {
                        text: isDe ? "Token-Statistik" : "Token statistics"
                        color: colors.textSecondary
                        font.family: type.uiFont
                        font.pixelSize: type.h3
                        font.weight: Font.DemiBold
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        Rectangle {
                            Layout.fillWidth: true
                            radius: 12
                            color: colors.panelAlt
                            border.color: colors.panelBorder
                            implicitHeight: 64

                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: 10
                                spacing: 2
                                Label {
                                    text: isDe ? "Input Tokens" : "Input tokens"
                                    color: colors.textMuted
                                    font.family: type.uiFont
                                    font.pixelSize: type.tiny
                                }
                                Label {
                                    text: settingsControllerProxy.totalInputTokens
                                    color: colors.textPrimary
                                    font.family: type.monoFont
                                    font.pixelSize: type.h3
                                }
                            }
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            radius: 12
                            color: colors.panelAlt
                            border.color: colors.panelBorder
                            implicitHeight: 64

                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: 10
                                spacing: 2
                                Label {
                                    text: isDe ? "Output Tokens" : "Output tokens"
                                    color: colors.textMuted
                                    font.family: type.uiFont
                                    font.pixelSize: type.tiny
                                }
                                Label {
                                    text: settingsControllerProxy.totalOutputTokens
                                    color: colors.textPrimary
                                    font.family: type.monoFont
                                    font.pixelSize: type.h3
                                }
                            }
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 4

                            Label {
                                text: isDe ? "Input-Preis (pro 1M)" : "Input price (per 1M)"
                                color: colors.textMuted
                                font.family: type.uiFont
                                font.pixelSize: type.tiny
                            }

                            TextField {
                                id: priceInputField
                                Layout.fillWidth: true
                                placeholderText: isDe ? "z.B. 2.00" : "e.g. 2.00"
                                selectByMouse: true
                                inputMethodHints: Qt.ImhFormattedNumbersOnly
                                font.family: type.uiFont
                                color: colors.textPrimary
                                placeholderTextColor: colors.textMuted
                                background: Rectangle {
                                    radius: 10
                                    color: colors.panelAlt
                                    border.color: colors.panelBorder
                                }
                                onEditingFinished: {
                                    var value = parseFloat(text);
                                    if (isNaN(value))
                                        value = 0;
                                    settingsControllerProxy.priceInputPer1M = value;
                                    text = Number(settingsControllerProxy.priceInputPer1M).toFixed(2);
                                }
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 4

                            Label {
                                text: isDe ? "Output-Preis (pro 1M)" : "Output price (per 1M)"
                                color: colors.textMuted
                                font.family: type.uiFont
                                font.pixelSize: type.tiny
                            }

                            TextField {
                                id: priceOutputField
                                Layout.fillWidth: true
                                placeholderText: isDe ? "z.B. 6.00" : "e.g. 6.00"
                                selectByMouse: true
                                inputMethodHints: Qt.ImhFormattedNumbersOnly
                                font.family: type.uiFont
                                color: colors.textPrimary
                                placeholderTextColor: colors.textMuted
                                background: Rectangle {
                                    radius: 10
                                    color: colors.panelAlt
                                    border.color: colors.panelBorder
                                }
                                onEditingFinished: {
                                    var value = parseFloat(text);
                                    if (isNaN(value))
                                        value = 0;
                                    settingsControllerProxy.priceOutputPer1M = value;
                                    text = Number(settingsControllerProxy.priceOutputPer1M).toFixed(2);
                                }
                            }
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        radius: 12
                        color: colors.panelAlt
                        border.color: colors.panelBorder
                        implicitHeight: 54

                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: 10
                            spacing: 10

                            Label {
                                text: isDe ? "Gesamtkosten" : "Total cost"
                                color: colors.textMuted
                                font.family: type.uiFont
                                font.pixelSize: type.tiny
                            }

                            Label {
                                text: Number(settingsControllerProxy.totalCost).toFixed(2)
                                color: colors.textPrimary
                                font.family: type.monoFont
                                font.pixelSize: type.h3
                                font.weight: Font.DemiBold
                            }

                            Item {
                                Layout.fillWidth: true
                            }

                            Button {
                                text: isDe ? "Statistik reset" : "Reset stats"
                                font.family: type.uiFont
                                background: Rectangle {
                                    radius: 10
                                    color: colors.panel
                                    border.color: colors.panelBorder
                                }
                                contentItem: Text {
                                    text: parent.text
                                    color: colors.textPrimary
                                    font.family: type.uiFont
                                    font.pixelSize: type.small
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                }
                                onClicked: settingsControllerProxy.resetStats()
                            }
                        }
                    }
                }
            }
        }
    }

    Connections {
        target: hasSettingsVm ? settingsController : null

        function onAvailableModelsChanged() {
            syncModelSelection();
        }

        function onSelectedModelChanged() {
            syncModelSelection();
        }

        function onApiKeyOrUrlChanged() {
            if (!apiKeyField.activeFocus)
                apiKeyField.text = settingsControllerProxy.apiKeyOrUrl;
        }

        function onUiLanguageChanged() {
            var idx = uiLanguages.indexOf(settingsControllerProxy.uiLanguage);
            if (idx < 0)
                idx = 0;
            languageBox.currentIndex = idx;
        }

        function onUiThemeChanged() {
            var idx = uiThemes.indexOf(settingsControllerProxy.uiTheme);
            if (idx < 0)
                idx = 0;
            themeBox.currentIndex = idx;
        }

        function onStatsChanged() {
            if (!priceInputField.activeFocus)
                priceInputField.text = Number(settingsControllerProxy.priceInputPer1M).toFixed(2);
            if (!priceOutputField.activeFocus)
                priceOutputField.text = Number(settingsControllerProxy.priceOutputPer1M).toFixed(2);
        }
    }
}
