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
    property var coreRecordSummary: ({ valid: [], rejected: [] })
    property string orderStatus: ""
    property string packageStatus: ""
    property string orderFixtureStatus: ""
    property var orderSummary: ({ delivered: 0, exceptions: 0, pending: 0, terminal: 0 })
    property string orderDiagnostics: ""

    function loadOrderWorkflow() {
        var snapshot = exporter.exportToJson(graph);
        var identity = graph.title;
        editorFacade.clearGraph();
        if (!editorFacade.setGraphIdentity("Closed-Loop Order Fulfillment"))
            return restoreSamplePipeline(snapshot, identity, "Could not set order workflow identity");
        var intake = editorFacade.controller.createComponentWithId("order-intake", "order/intake", 40, 80);
        var inventory = editorFacade.controller.createComponentWithId("order-inventory", "order/inventory-check", 250, 80);
        var packing = editorFacade.controller.createComponentWithId("order-packing", "order/packing", 460, 80);
        var shipment = editorFacade.controller.createComponentWithId("order-shipment", "order/shipment", 670, 80);
        var delivery = editorFacade.controller.createComponentWithId("order-delivery", "order/delivery", 880, 80);
        var output = editorFacade.controller.createComponentWithId("order-export", "order/export", 1090, 80);
        var inventoryException = editorFacade.controller.createComponentWithId("order-inventory-exception", "order/inventory-recovery", 460, 300);
        var deliveryRetry = editorFacade.controller.createComponentWithId("order-delivery-retry", "order/delivery-retry", 880, 300);
        if (!intake || !inventory || !packing || !shipment || !delivery || !output || !inventoryException || !deliveryRetry)
            return restoreSamplePipeline(snapshot, identity, "Could not create order workflow components");
        var connections = [
            [intake, inventory], [inventory, packing], [packing, shipment], [shipment, delivery], [delivery, output],
            [inventory, inventoryException], [inventoryException, inventory], [delivery, deliveryRetry], [deliveryRetry, shipment]
        ];
        for (var i = 0; i < connections.length; ++i) {
            var connectionId = editorFacade.connectPorts(connections[i][0], connections[i][1]);
            if (!connectionId)
                return restoreSamplePipeline(snapshot, identity, "Could not connect order workflow: " + editorFacade.controller.lastConnectionRejectionReason());
            var outputKey = "orders";
            if (connections[i][0] === inventory && connections[i][1] === inventoryException)
                outputKey = "exceptions";
            else if (connections[i][0] === delivery && connections[i][1] === deliveryRetry)
                outputKey = "exceptions";
            if (!editorFacade.setConnectionOutputKey(connectionId, outputKey))
                return restoreSamplePipeline(snapshot, identity, "Could not configure order output key: " + outputKey);
        }
        orderStatus = "Order workflow loaded; editor validation is advisory until Core accepts it";
        statusLabel.text = orderStatus;
        statusLabel.color = "#2e7d32";
    }

    function loadSamplePipeline() {
        var snapshot = exporter.exportToJson(graph);
        var identity = graph.title;
        editorFacade.clearGraph();
        if (!editorFacade.setGraphIdentity("Included Records — Sample Pipeline"))
            return restoreSamplePipeline(snapshot, identity, "Could not set sample graph identity");
        var ingest = editorFacade.controller.createComponentWithId("sample-ingest", "pipeline/ingest", 40, 120);
        var transform = editorFacade.controller.createComponentWithId("sample-transform", "pipeline/transform", 250, 120);
        var validate = editorFacade.controller.createComponentWithId("sample-validate", "pipeline/validate", 460, 120);
        var output = editorFacade.controller.createComponentWithId("sample-export", "pipeline/export", 670, 70);
        var rejectedOutput = editorFacade.controller.createComponentWithId("sample-reject-export", "pipeline/export", 670, 190);
        if (!ingest || !transform || !validate || !output || !rejectedOutput)
            return restoreSamplePipeline(snapshot, identity, "Could not create sample pipeline components");
        var c1 = editorFacade.connectPorts(ingest, transform);
        var c2 = editorFacade.connectPorts(transform, validate);
        var c3 = editorFacade.connectPorts(validate, output);
        var c4 = editorFacade.connectPorts(validate, rejectedOutput);
        if (!c1 || !c2 || !c3 || !c4)
            return restoreSamplePipeline(snapshot, identity,
                                         "Could not connect sample pipeline: " + editorFacade.controller.lastConnectionRejectionReason());
        if (!editorFacade.setConnectionOutputKey(c1, "records")
                || !editorFacade.setConnectionOutputKey(c2, "records")
                || !editorFacade.setConnectionOutputKey(c3, "records")
                || !editorFacade.setConnectionOutputKey(c4, "rejects"))
            return restoreSamplePipeline(snapshot, identity, "Could not configure sample output routing");
        statusLabel.text = "Sample pipeline loaded; editor validation is advisory until Core accepts it";
        statusLabel.color = "#2e7d32";
    }

    function restoreSamplePipeline(snapshot, identity, reason) {
        var restored = exporter.importFromJson(graph, snapshot) && editorFacade.setGraphIdentity(identity);
        statusLabel.text = restored
                ? "✗ " + reason + "; previous graph restored"
                : "✗ " + reason + "; rollback failed, current graph may be incomplete";
        statusLabel.color = "#c62828";
    }

    function updateOrderSummary(orders) {
        var summary = ({ delivered: 0, exceptions: 0, pending: 0, terminal: 0 });
        for (var i = 0; i < orders.length; ++i) {
            var status = orders[i].status || "";
            if (status === "delivered") summary.delivered++;
            else if (status === "delivery_failed_terminal") summary.terminal++;
            else if (status.indexOf("exception") >= 0) summary.exceptions++;
            else summary.pending++;
        }
        orderSummary = summary;
    }

    function setOrderDiagnostic(message) {
        orderDiagnostics = message;
        statusLabel.text = message;
        statusLabel.color = message.indexOf("ORDER_LOOP_INVALID") >= 0 ? "#c62828" : "#555";
    }

    function refreshCorePipelineSummary() {
        coreRecordSummary = ({ valid: [], rejected: [] });
        if (!window.coreConnected) {
            corePipelineSummary = "Core disconnected; no authoritative pipeline result";
            return;
        }
        var summary = workflowPipelineBridge.recordSummary("sample-export", "sample-reject-export");
        if (editorManager.runtimeLastError.length > 0) {
            corePipelineSummary = "Core observation failed: " + editorManager.runtimeLastError;
            return;
        }
        if (!summary || summary.valid === undefined || summary.rejected === undefined
                || summary.valid.length === undefined || summary.rejected.length === undefined) {
            corePipelineSummary = "Core observation failed: record summary is unavailable or malformed";
            return;
        }
        coreRecordSummary = summary;
        corePipelineSummary = "Core accepted " + summary.valid.length + " record(s) and rejected "
                + summary.rejected.length + " record(s). Editor validation is separate.";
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
        contentHeight: toolbarRows.implicitHeight + 8

        ColumnLayout {
            id: toolbarRows
            anchors.fill: parent
            spacing: 2

            RowLayout {
                Layout.fillWidth: true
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
                text: "Load Order Workflow"
                ToolTip.visible: hovered
                ToolTip.text: "Loads the closed-loop order fulfillment example"
                onClicked: window.loadOrderWorkflow()
            }

            ToolButton {
                text: "Validate"
                onClicked: {
                    if (graph.title === "Closed-Loop Order Fulfillment") {
                        var orderErrors = editorFacade.validationErrors();
                        if (orderErrors.length > 0) {
                            setOrderDiagnostic("ORDER_LOOP_INVALID: " + orderErrors.join(" | "));
                            return;
                        }
                    }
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
                    } else {
                        var fixture;
                        try {
                            fixture = JSON.parse(sampleRecordsJson);
                        } catch (error) {
                            statusLabel.text = "✗ Included sample records are invalid JSON: " + error;
                            statusLabel.color = "#c62828";
                            return;
                        }
                        if (!fixture || !Array.isArray(fixture.records)) {
                            statusLabel.text = "✗ Included sample records must contain a records array";
                            statusLabel.color = "#c62828";
                            return;
                        }
                        if (!editorManager.refreshRuntimeStatus()) {
                            statusLabel.text = "✗ Core status refresh failed: " + editorManager.runtimeLastError;
                            statusLabel.color = "#c62828";
                            return;
                        }
                        if (editorManager.runtimeStatus !== "stopped" && !editorManager.stopRuntime()) {
                            statusLabel.text = "✗ Core could not stop before deployment: " + editorManager.runtimeLastError;
                            statusLabel.color = "#c62828";
                            return;
                        }
                        if (!editorManager.deployAndActivate(graph, graphVersionField.text)) {
                            statusLabel.text = "✗ Runtime deploy failed: " + editorManager.runtimeLastError;
                            statusLabel.color = "#c62828";
                            return;
                        }
                        statusLabel.text = "✓ Graph deployed and activated by Core; publishing included sample records";
                        statusLabel.color = "#2e7d32";
                        if (!editorManager.startRuntime()) {
                            statusLabel.text = "✗ Core failed to start: " + editorManager.runtimeLastError;
                            statusLabel.color = "#c62828";
                        } else if (!workflowPipelineBridge.publishRecords("sample-ingest", JSON.stringify(fixture.records))) {
                            statusLabel.text = "✗ Sample records were not accepted by the running Core: "
                                    + editorManager.runtimeLastError + "; runtime may remain active";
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
                    window.componentTypeRegistry = editorManager.componentTypeRegistry;
                    window.propertySchemaRegistry = editorManager.propertySchemaRegistry;
                    window.dynamicOptionsRegistry = editorManager.dynamicOptionsRegistry;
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
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 4
                Label {
                    text: window.coreConnected ? "Core connected" : "Core disconnected"
                    color: window.coreConnected ? "#2e7d32" : "#c62828"
                }
                Label {
                    id: orderStatusLabel
                    visible: window.orderStatus.length > 0
                    text: window.orderStatus
                    color: "#555"
                    Layout.maximumWidth: 420
                    elide: Text.ElideRight
                }
                Label {
                    id: statusLabel
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                    text: "Ready"
                    color: "#555"
                    rightPadding: 4
                }
                ToolButton {
                    text: "Order Summary"
                    visible: graph.title === "Closed-Loop Order Fulfillment"
                    onClicked: window.setOrderDiagnostic("Core-owned order observations: delivered="
                                                        + orderSummary.delivered + ", exceptions=" + orderSummary.exceptions
                                                        + ", pending=" + orderSummary.pending + ", terminal=" + orderSummary.terminal)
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
                        packageStatus = changes.length > 0
                                ? "New package versions published: " + changes.join("; ")
                                : (editorManager.runtimeLastError.length > 0
                                   ? editorManager.runtimeLastError
                                   : "No package version changes pending");
                        statusLabel.text = packageStatus;
                        statusLabel.color = changes.length > 0 ? "#ef6c00" : "#555";
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 4
                TextField {
                    id: packageIdentityField
                    Layout.preferredWidth: 120
                    text: "sample.pipeline"
                    placeholderText: "Package identity"
                }
                TextField {
                    id: packageVersionField
                    Layout.preferredWidth: 72
                    text: "latest"
                    placeholderText: "Version/latest"
                }
                ToolButton {
                    text: "Resolve Package"
                    onClicked: {
                        var resolved = editorManager.resolveGraphComponentPackages(
                                    packageIdentityField.text, packageVersionField.text);
                        if (editorManager.runtimeLastError.length > 0 || resolved.length === 0) {
                            packageStatus = "✗ Package resolution failed: " + editorManager.runtimeLastError;
                            statusLabel.color = "#c62828";
                        } else {
                            packageStatus = "Resolved " + resolved.map(function(item) {
                                return item.identity + "@" + item.version;
                            }).join(", ");
                            statusLabel.color = "#2e7d32";
                        }
                        statusLabel.text = packageStatus;
                    }
                }
                ToolButton {
                    text: "Publish Sample Package"
                    onClicked: {
                        var mappings = [
                            { publicId: "records-in", internalInstanceId: "sample-ingest", internalObjectId: "records-out", messageType: "cme.pipeline.v1.RecordBatch", direction: 2 },
                            { publicId: "records-out", internalInstanceId: "sample-export", internalObjectId: "records-in", messageType: "cme.pipeline.v1.RecordBatch", direction: 1 }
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
                    text: "Reuse Published Package"
                    onClicked: {
                        var bytes = editorManager.exportGraphComponentPackageForVersion("sample.pipeline", "1.0.0");
                        if (!bytes) {
                            statusLabel.text = "✗ Package export failed: " + editorManager.runtimeLastError;
                            statusLabel.color = "#c62828";
                        } else if (!editorFacade.insertGraphComponentPackage(bytes, "reuse-")) {
                            statusLabel.text = "✗ Package insertion failed: graph conflict or invariant rejection";
                            statusLabel.color = "#c62828";
                        } else {
                            packageStatus = "Imported published sample.pipeline@1.0.0 into current graph";
                            statusLabel.text = packageStatus;
                            statusLabel.color = "#2e7d32";
                        }
                    }
                }
            }

            Label {
                id: packageStatusLabel
                Layout.fillWidth: true
                Layout.leftMargin: 6
                visible: window.packageStatus.length > 0
                text: window.packageStatus
                color: window.packageStatus.startsWith("✗") ? "#c62828" : "#555"
                elide: Text.ElideRight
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
            componentTypeRegistry: window.componentTypeRegistry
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
            componentTypeRegistry: window.componentTypeRegistry
        }

        // Thin separator
        Rectangle {
            width: 1
            Layout.fillHeight: true
            color: "#e0e0e0"
        }

        Rectangle {
            id: inspectorPanel
            Layout.preferredWidth: 360
            Layout.minimumWidth: 240
            Layout.maximumWidth: 640
            Layout.fillHeight: true
            color: "#ffffff"

            MouseArea {
                id: inspectorResizeHandle
                width: 8
                anchors.left: parent.left
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                cursorShape: Qt.SizeHorCursor
                hoverEnabled: true
                property real startX: 0
                property real startWidth: 0
                onPressed: {
                    startX = mouse.x
                    startWidth = inspectorPanel.width
                }
                onPositionChanged: {
                    if (pressed) {
                        var nextWidth = startWidth - (mouse.x - startX)
                        inspectorPanel.Layout.preferredWidth = Math.max(inspectorPanel.Layout.minimumWidth,
                                                                        Math.min(inspectorPanel.Layout.maximumWidth, nextWidth))
                    }
                }
            }

            ColumnLayout {
                anchors.fill: parent
                spacing: 0
                anchors.leftMargin: 8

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
                    TabButton {
                        text: "Log"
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
                        propertySchemaRegistry: window.propertySchemaRegistry
                        dynamicOptionsRegistry: window.dynamicOptionsRegistry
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
                        Label {
                            Layout.fillWidth: true
                            Layout.leftMargin: 8
                            visible: window.coreRecordSummary.valid.length > 0
                            text: "Core valid records: " + JSON.stringify(window.coreRecordSummary.valid)
                            wrapMode: Text.Wrap
                        }
                        Label {
                            Layout.fillWidth: true
                            Layout.leftMargin: 8
                            visible: window.coreRecordSummary.rejected.length > 0
                            text: "Core rejected records: " + JSON.stringify(window.coreRecordSummary.rejected)
                            wrapMode: Text.Wrap
                            color: "#c62828"
                        }
                        ExecutionPanel {
                            id: executionPanel
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            graph: window.graph
                            selectedComponentId: canvas ? (canvas.selectedComponent ? canvas.selectedComponent.id : "") : ""
                        }
                    }

                    LogPanel {
                        id: logPanel
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        manager: editorManager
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
