import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import ComponentMapEditor

ScrollView {
    id: root
    property string selectedComponentId: ""
    property var graph
    property var selectedStatus: ({})
    property var history: editorManager ? editorManager.runtimeEventHistoryRecords : []
    property var rejections: editorManager ? editorManager.runtimeRejectionRecords : []
    clip: true

    ColumnLayout {
        width: root.availableWidth
        spacing: 12
        anchors.margins: 10
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom

        RuntimeOverviewPanel { manager: editorManager }
        DeploymentPanel { manager: editorManager; graph: root.graph; graphVersion: "v1" }
        ComponentStatusPanel {
            manager: editorManager
            componentId: root.selectedComponentId
            status: root.selectedStatus
        }
        EventHistoryPanel { manager: editorManager; entries: root.history }
        RejectionPanel { manager: editorManager; entries: root.rejections }

        Label {
            Layout.fillWidth: true
            visible: editorManager && editorManager.runtimeLastError.length > 0
            color: editorManager && editorManager.runtimeStreamState === "degraded" ? "#c62828" : "#ef6c00"
            wrapMode: Text.WordWrap
            text: editorManager ? editorManager.runtimeLastError : ""
        }
    }

}
