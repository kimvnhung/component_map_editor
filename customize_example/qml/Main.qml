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
    property string corePipelineSummary: ""
    property var coreRecordSummary: ({})
    property string packageStatus: ""

    function loadSamplePipeline() {
        var snapshot = exporter.exportToJson(graph);
        var identity = graph.title;
        editorFacade.clearGraph();
        if (!editorFacade.setGraphIdentity("Included Records — Sample Pipeline"))
            return restoreSamplePipeline(snapshot, identity, "Could not set sample graph identity");
        var ingest = editorFacade.controller.createComponentWithId("sample-ingest", "pipeline/ingest", 40, 120);
        var transform = editorFacade.controller.createComponentWithId("sample-transform", "pipeline/transform", 250, 120);
        var validate = editorFacade.controller.createComponentWithId("sample-validate", "pipeline/validate", 460, 120);
        var output = editorFacade.controller.createComponentWithId("sample-export", "pipeline/export", 670, 120);
        if (!ingest || !transform || !validate || !output)
            return restoreSamplePipeline(snapshot, identity, "Could not create sample pipeline components");
        var c1 = editorFacade.connectPorts(ingest, transform);
        var c2 = editorFacade.connectPorts(transform, validate);
        var c3 = editorFacade.connectPorts(validate, output);
        if (!c1 || !c2 || !c3)
            return restoreSamplePipeline(snapshot, identity,
                                         "Could not connect sample pipeline: " + editorFacade.controller.lastConnectionRejectionReason());
        statusLabel.text = "Sample pipeline loaded; editor validation is advisory until Core accepts it";
        statusLabel.color = "#2e7d32";
    }

    function restoreSamplePipeline(snapshot, identity, reason) {
        exporter.importFromJson(graph, snapshot);
        editorFacade.setGraphIdentity(identity);
        statusLabel.text = "✗ " + reason + "; previous graph restored";
        statusLabel.color = "#c62828";
    }

    function refreshCorePipelineSummary() {
        if (!window.coreConnected) {
            corePipelineSummary = "Core disconnected; no authoritative pipeline result";
            coreRecordSummary = ({});
            return;
        }
        coreRecordSummary = editorManager.runtimePipelineRecordSummary("sample-export", "sample-reject-export");
        if (editorManager.runtimeLastError.length > 0) {
            corePipelineSummary = "Core observation failed: " + editorManager.runtimeLastError;
            return;
        }
        corePipelineSummary = "Core produced " + coreRecordSummary.valid.length + " valid and "
                + coreRecordSummary.rejected.length + " rejected records: " + JSON.stringify(coreRecordSummary);
    }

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
                text: "Reload Sample Pipeline"
                ToolTip.visible: hovered
                ToolTip.text: "Replaces the current graph with the deterministic four-component pipeline"
                onClicked: window.loadSamplePipeline()
            }

            ToolButton {
                text: "Validate"
                onClicked: {
                    var errs = editorFacade.validationErrors();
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
                        statusLabel.text = "✓ Graph deployed and activated by Core; publishing included sample records";
                        statusLabel.color = "#2e7d32";
                        var fixture = JSON.parse(sampleRecordsJson);
                        if (!editorManager.startRuntime()) {
                            statusLabel.text = "✗ Core failed to start: " + editorManager.runtimeLastError;
                            statusLabel.color = "#c62828";
                        } else if (!editorManager.publishPipelineRecords("sample-ingest", JSON.stringify(fixture.records))) {
                            statusLabel.text = "✗ Sample records rejected: " + editorManager.runtimeLastError;
                            statusLabel.color = "#c62828";
                        } else {
                            window.refreshCorePipelineSummary();
                        }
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
            ComboBox {
                id: validateOutputKey
                visible: canvas && canvas.selectedConnection !== null
                         && canvas.selectedConnection.sourceId === "sample-validate"
                property var sourceComponent: canvas && canvas.selectedConnection
                                              ? editorFacade.graph.componentById(canvas.selectedConnection.sourceId) : null
                property var sourceOutputProperties: sourceComponent ? sourceComponent.outputProperties : []
                model: sourceOutputProperties.map(function(output) { return typeof output === "string" ? output : output.id })
                currentIndex: Math.max(0, model.indexOf(canvas && canvas.selectedConnection
                                                        ? canvas.selectedConnection.outputKey : ""))
                onActivated: function(index) {
                    if (!editorFacade.setConnectionOutputKey(canvas.selectedConnection.id, model[index])) {
                        statusLabel.text = "✗ Unsupported output key for selected source component";
                        statusLabel.color = "#c62828";
                    }
                }
            }
            ToolButton {
                text: "Core Summary"
                onClicked: window.refreshCorePipelineSummary()
            }
            ToolButton {
                text: "Stop Runtime"
                onClicked: {
                    if (!window.coreConnected || !editorManager.stopRuntime()) {
                        statusLabel.text = "✗ Runtime stop failed: " + editorManager.runtimeLastError;
                        statusLabel.color = "#c62828";
                    } else {
                        statusLabel.text = "✓ Core runtime stopped";
                        statusLabel.color = "#555";
                    }
                }
            }
            ToolButton {
                text: "Package Status"
                onClicked: {
                    var changes = editorManager.takePackageLatestChanges();
                    statusLabel.text = changes.length > 0
                            ? "New package versions published: " + changes.join("; ")
                            : (editorManager.runtimeLastError.length > 0
                               ? editorManager.runtimeLastError
                               : "No package version changes pending");
                    statusLabel.color = changes.length > 0 ? "#ef6c00" : "#555";
                }
            }
            ToolButton {
                text: "Publish Sample Package"
                onClicked: {
                    var mappings = [
                        { publicId: "records-in", internalInstanceId: "sample-ingest", internalObjectId: "input", messageType: "cme.pipeline.v1.RecordBatch", direction: 1 },
                        { publicId: "records-out", internalInstanceId: "sample-export", internalObjectId: "output", messageType: "cme.pipeline.v1.RecordBatch", direction: 2 }
                    ];
                    var bytes = editorFacade.exportGraphComponentPackage("sample.pipeline", "1.0.0", "Included Records Pipeline", mappings);
                    if (!bytes || !editorManager.publishGraphComponentPackage(bytes)) {
                        statusLabel.text = "✗ Package publish failed: " + editorManager.runtimeLastError;
                        statusLabel.color = "#c62828";
                        return;
                    }
                    packageStatus = "Published sample.pipeline@1.0.0";
                    statusLabel.text = packageStatus;
                    statusLabel.color = "#2e7d32";
                }
            }
            ToolButton {
                text: "Reuse Package"
                onClicked: {
                    var exported = editorFacade.exportGraphComponentPackage("sample.pipeline", "1.0.0", "Included Records Pipeline", []);
                    if (!exported || !editorManager.publishGraphComponentPackage(exported)) {
                        statusLabel.text = "✗ Package snapshot failed: " + editorManager.runtimeLastError;
                        statusLabel.color = "#c62828";
                        return;
                    }
                    var bytes = editorManager.exportGraphComponentPackageForVersion("sample.pipeline", "1.0.0");
                    if (!bytes || !editorFacade.insertGraphComponentPackage(bytes, "reuse-")) {
                        statusLabel.text = "✗ Package reuse failed: " + editorManager.runtimeLastError;
                        statusLabel.color = "#c62828";
                    } else {
                        packageStatus = "Inserted reusable subgraph with reuse- instance prefix";
                        statusLabel.text = packageStatus;
                        statusLabel.color = "#2e7d32";
                    }
                }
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

                    ColumnLayout {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Label {
                            Layout.fillWidth: true
                            Layout.margins: 8
                            visible: window.corePipelineSummary.length > 0
                            text: window.corePipelineSummary
                            wrapMode: Text.Wrap
                            color: window.coreConnected ? "#34495e" : "#c62828"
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
