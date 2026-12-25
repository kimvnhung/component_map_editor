import QtQuick
import QtCore
import QtQuick.Window
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs

import ComponentMapEditor           // ← the library's QML module

ApplicationWindow {
    id: window
    width: 1280
    height: 720
    visible: true
    // Always maximize
    visibility: Window.Maximized
    title: "My Graph Editor"

    property int inspectorTabIndex: 0

    property GraphModel graph: editorFacade.graph
    property UndoStack undoStack: editorFacade.undoStack
    property ValidationService validator: editorFacade.validationService
    property ExportService exporter: editorFacade.exportService
    property TypeRegistry componentTypeRegistry: editorFacade.typeRegistry
    property PropertySchemaRegistry propertySchemaRegistry: editorFacade.propertySchemaRegistry
    property DynamicOptionsRegistry dynamicOptionsRegistry: editorFacade.dynamicOptionsRegistry
    property bool coreConnected: editorManager ? editorManager.runtimeConnected : false

    Connections {
        target: editorManager
        function onRuntimeStatusChanged() {
            window.coreConnected = editorManager.runtimeConnected;
            if (!window.coreConnected && editorManager.runtimeLastError.length > 0) {
                statusLabel.text = "Core disconnected: " + editorManager.runtimeLastError;
                statusLabel.color = "#c62828";
            }
        }
    }

    Connections {
        target: editorFacade.controller
        function onConnectionRejected(sourceId, targetId, reason) {
            statusLabel.text = "Connection rejected: " + reason;
            statusLabel.color = "#c62828";
        }
        function onMutationBlocked(operationType, reason) {
            statusLabel.text = "Edit blocked (" + operationType + "): " + reason;
            statusLabel.color = "#c62828";
        }
        function onInvariantViolationRolledBack(operationType, violation) {
            statusLabel.text = "Edit rolled back (" + operationType + "): " + violation;
            statusLabel.color = "#c62828";
        }
    }

    // ExportService is owned by the public editor facade.

    // -----------------------------------------------------------------------
    // Toolbar
    // -----------------------------------------------------------------------
    header: ToolBar {
        id: toolBar
        property UndoStack undoStack: canvas ? canvas.undoStack : {}

        RowLayout {
            anchors {
                fill: parent
                leftMargin: 6
                rightMargin: 6
            }
            spacing: 4

            ToolButton {
                text: "⟵ Undo"
                enabled: toolBar.undoStack.canUndo
                ToolTip.visible: hovered
                ToolTip.text: toolBar.undoStack.undoText
                onClicked: toolBar.undoStack.undo()
            }
            ToolButton {
                text: "Redo ⟶"
                enabled: toolBar.undoStack.canRedo
                ToolTip.visible: hovered
                ToolTip.text: toolBar.undoStack.redoText
                onClicked: toolBar.undoStack.redo()
            }

            ToolSeparator {}

            ToolButton {
                text: "Validate"
                onClicked: {
                    var errs = validator.validationErrors(graph);
                    if (errs.length === 0) {
                        statusLabel.text = "✓ Editor validation passed (Core acceptance still required)";
                        statusLabel.color = "#2e7d32";
                    } else {
                        statusLabel.text = "✗ Editor validation failed: " + errs.join("  |  ");
                        statusLabel.color = "#c62828";
                    }
                }
            }

            ToolButton {
                text: "Deploy Runtime"
                onClicked: {
                    if (!window.coreConnected) {
                        statusLabel.text = "✗ Core disconnected: runtime execution is unavailable";
                        statusLabel.color = "#c62828";
                    } else if (!editorManager.deployAndActivate(graph, graphVersionField.text)) {
                        statusLabel.text = "✗ Runtime deploy failed: " + editorManager.runtimeLastError;
                        statusLabel.color = "#c62828";
                    } else {
                        statusLabel.text = "✓ Graph deployed and activated";
                        statusLabel.color = "#2e7d32";
                    }
                }
            }

            TextField {
                id: graphVersionField
                Layout.preferredWidth: 120
                text: "v1"
                placeholderText: "Graph version"
            }

            ToolButton {
                text: "Export JSON"
                onClicked: {
                    var json = exporter.exportToJson(graph);
                    exportDialog.jsonText = json;
                    exportDialog.open();
                }
            }

            ToolButton {
                text: "Import JSON"
                onClicked: {
                    importDialog.errorText = "";
                    importDialog.jsonText = "";
                    importDialog.open();
                }
            }

            ToolButton {
                text: "Clear"
                onClicked: {
                    if (canvas)
                        canvas.resetAllState();
                    editorFacade.clearGraph();
                }
            }

            ToolButton {
                text: "Reload Component Types"
                onClicked: {
                    editorManager.reloadComponentTypes();
                }
            }

            ToolButton {
                text: "Refresh Catalog"
                onClicked: {
                    if (!window.coreConnected) {
                        statusLabel.text = "✗ Core disconnected: catalog refresh unavailable";
                        statusLabel.color = "#c62828";
                    } else if (!editorManager.refreshRuntimeCatalog()) {
                        statusLabel.text = "✗ Catalog refresh failed: " + editorManager.runtimeLastError;
                        statusLabel.color = "#c62828";
                    } else {
                        statusLabel.text = "✓ Runtime catalog refreshed";
                        statusLabel.color = "#2e7d32";
                    }
                }
            }

            ToolButton {
                text: "Save"
                onClicked: {
                    fileDialog.title = "Save Graph JSON";
                    fileDialog.fileMode = FileDialog.SaveFile;
                    fileDialog.open();
                }
            }

            ToolButton {
                text: "Open File"
                onClicked: {
                    fileDialog.title = "Open Graph JSON";
                    fileDialog.fileMode = FileDialog.OpenFile;
                    fileDialog.open();
                }
            }

            Item {
                Layout.fillWidth: true
            }

            Label {
                id: runtimeConnectionLabel
                text: window.coreConnected ? "Core connected" : "Core disconnected"
                color: window.coreConnected ? "#2e7d32" : "#c62828"
                rightPadding: 8
            }

            Label {
                id: statusLabel
                text: "Ready"
                color: "#555"
                rightPadding: 4
            }
        }
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        Palette {
            id: palettePanel
            Layout.preferredWidth: 250
            Layout.fillHeight: true
            graph: window.graph
            canvas: canvas
            componentTypeRegistry: editorManager.componentTypeRegistry
        }

        // Thin separator
        Rectangle {
            width: 1
            Layout.fillHeight: true
            color: "#e0e0e0"
        }

        GraphCanvas {
            id: canvas
            Layout.fillWidth: true
            Layout.fillHeight: true
            graph: window.graph
            componentTypeRegistry: editorManager.componentTypeRegistry
        }

        // Thin separator
        Rectangle {
            width: 1
            Layout.fillHeight: true
            color: "#e0e0e0"
        }

        Rectangle {
            Layout.preferredWidth: 360
            Layout.minimumWidth: 360
            Layout.fillHeight: true
            color: "#ffffff"

            ColumnLayout {
                anchors.fill: parent
                spacing: 0

                TabBar {
                    id: inspectorTabs
                    Layout.fillWidth: true
                    currentIndex: window.inspectorTabIndex
                    onCurrentIndexChanged: window.inspectorTabIndex = currentIndex

                    TabButton {
                        text: "Properties"
                    }
                    TabButton {
                        text: "Execution"
                    }
                }

                StackLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    currentIndex: window.inspectorTabIndex

                    PropertyPanel {
                        id: propertyPanel
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        graph: window.graph
                        item: canvas ? (canvas.selectedConnection !== null ? canvas.selectedConnection : canvas.selectedComponent) : null
                        undoStack: canvas ? canvas.undoStack : null
                        propertySchemaRegistry: editorManager.propertySchemaRegistry
                        dynamicOptionsRegistry: editorManager.dynamicOptionsRegistry
                    }

                    ExecutionPanel {
                        id: executionPanel
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        graph: window.graph
                        selectedComponentId: canvas ? (canvas.selectedComponent ? canvas.selectedComponent.id : "") : ""
                    }
                }
            }
        }
    }

    // -----------------------------------------------------------------------
    // Export JSON dialog
    // -----------------------------------------------------------------------
    Dialog {
        id: exportDialog
        title: "Exported JSON"
        width: 600
        height: 450
        anchors.centerIn: parent

        property string jsonText: ""
        property string copyStatusText: ""

        contentItem: ColumnLayout {
            spacing: 8

            ScrollView {
                Layout.fillWidth: true
                Layout.fillHeight: true
                TextArea {
                    id: exportJsonTextArea
                    text: exportDialog.jsonText
                    readOnly: true
                    font.family: "monospace"
                    font.pixelSize: 12
                    wrapMode: TextArea.Wrap
                }
            }

            RowLayout {
                Layout.fillWidth: true

                Label {
                    text: exportDialog.copyStatusText
                    color: "#2e7d32"
                    visible: text.length > 0
                }

                Item {
                    Layout.fillWidth: true
                }

                Button {
                    text: "Copy"
                    onClicked: {
                        exportJsonTextArea.selectAll();
                        exportJsonTextArea.copy();
                        exportJsonTextArea.deselect();
                        exportDialog.copyStatusText = "Copied to clipboard";
                        copyStatusResetTimer.restart();
                    }
                }

                Button {
                    text: "Close"
                    onClicked: exportDialog.close()
                }
            }
        }

        onOpened: exportDialog.copyStatusText = ""

        Timer {
            id: copyStatusResetTimer
            interval: 1500
            repeat: false
            onTriggered: exportDialog.copyStatusText = ""
        }
    }

    // Save/Open file dialog with json files filter
    FileDialog {
        id: fileDialog
        title: "Select JSON File"
        currentFolder: StandardPaths.writableLocation(StandardPaths.DocumentsLocation)
        nameFilters: ["JSON files (*.json)"]
        onAccepted: function () {
            var file = selectedFile.toString();
            if (fileDialog.fileMode == FileDialog.SaveFile) {
                if (!file.endsWith(".json", Qt.CaseInsensitive))
                    file += ".json";

                if (exporter.exportToJsonFile(graph, file)) {
                    statusLabel.text = "✓ Graph saved to " + file;
                    statusLabel.color = "#2e7d32";
                } else {
                    statusLabel.text = "✗ Failed to save graph to " + file;
                    statusLabel.color = "#c62828";
                }
            } else {
                if (exporter.importFromJsonFile(graph, file)) {
                    if (canvas)
                        canvas.resetAllState();
                    statusLabel.text = "✓ Graph imported from " + file;
                    statusLabel.color = "#2e7d32";
                    canvas.connectionRenderer.repaint();
                    canvas.componentRenderer.repaint();
                } else {
                    statusLabel.text = "✗ Failed to open file " + file;
                    statusLabel.color = "#c62828";
                }
            }
        }
    }

    Dialog {
        id: importDialog
        title: "Import Graph JSON"
        width: 600
        height: 500
        anchors.centerIn: parent

        property string jsonText: ""
        property string errorText: ""

        contentItem: ColumnLayout {
            spacing: 8

            Label {
                Layout.fillWidth: true
                text: "Paste exported graph JSON below and click Import."
                color: "#555"
                wrapMode: Text.WordWrap
            }

            ScrollView {
                Layout.fillWidth: true
                Layout.fillHeight: true

                TextArea {
                    id: importTextArea
                    text: importDialog.jsonText
                    placeholderText: "{\n  \"coordinateSystem\": \"world-center-y-down-v3\",\n  \"components\": [],\n  \"connections\": []\n}"
                    font.family: "monospace"
                    font.pixelSize: 12
                    wrapMode: TextArea.Wrap
                    onTextChanged: importDialog.jsonText = text
                }
            }

            Label {
                Layout.fillWidth: true
                visible: importDialog.errorText.length > 0
                text: importDialog.errorText
                color: "#c62828"
                wrapMode: Text.WordWrap
            }
        }

        standardButtons: Dialog.Ok | Dialog.Cancel
        onAccepted: {
            var ok = exporter.importFromJson(graph, importDialog.jsonText);
            if (!ok) {
                importDialog.errorText = "Invalid JSON or unsupported format.";
                importDialog.open();
                return;
            }

            if (canvas)
                canvas.resetAllState();
            statusLabel.text = "✓ Graph imported";
            statusLabel.color = "#2e7d32";
            canvas.connectionRenderer.repaint();
            canvas.componentRenderer.repaint();
        }
    }
}
