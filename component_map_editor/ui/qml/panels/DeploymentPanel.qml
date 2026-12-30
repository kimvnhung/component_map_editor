import QtQuick
import QtQuick.Layouts
import QtQuick.Controls

ColumnLayout {
    id: root
    property var manager
    property var graph
    property string graphVersion: "v1"
    Layout.fillWidth: true
    spacing: 4

    Label { text: "Deployment"; font.bold: true }
    RowLayout {
        Layout.fillWidth: true
        TextField { id: version; text: root.graphVersion; Layout.fillWidth: true; placeholderText: "Graph version" }
        Button {
            text: manager && manager.deploymentInProgress ? "Deploying…" : "Deploy"
            enabled: manager && !manager.deploymentInProgress
            onClicked: manager && manager.deployAndActivate(root.graph, version.text)
        }
    }
    Label {
        Layout.fillWidth: true
        visible: manager && manager.runtimeLastError.length > 0
        color: "#c62828"
        wrapMode: Text.WordWrap
        text: manager ? manager.runtimeLastError : ""
    }
    RowLayout {
        Button { text: "Start"; onClicked: manager && manager.startRuntime() }
        Button { text: "Stop"; onClicked: manager && manager.stopRuntime() }
    }
}
