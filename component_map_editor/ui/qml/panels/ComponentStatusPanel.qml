import QtQuick
import QtQuick.Layouts
import QtQuick.Controls

ColumnLayout {
    id: root
    property var manager
    property string componentId: ""
    property var status: ({})
    property var streamedStatus: manager && manager.runtimeComponentStatuses
                                  ? (manager.runtimeComponentStatuses[componentId] || ({})) : ({})
    Layout.fillWidth: true
    spacing: 4

    Label { text: "Component Status"; font.bold: true }
    Button { text: "Refresh Component"; enabled: root.componentId.length > 0; onClicked: root.status = manager.runtimeComponentStatus(root.componentId) }
    Label { text: ((root.streamedStatus && root.streamedStatus.found) || (root.status && root.status.found)) ? ((root.streamedStatus && root.streamedStatus.componentId) || (root.status && root.status.componentId)) : "Component not found"; Layout.fillWidth: true }
    Label { text: ((root.streamedStatus && root.streamedStatus.found) || (root.status && root.status.found)) ? "Status: " + ((root.streamedStatus && root.streamedStatus.status) || (root.status && root.status.status)) : "-"; Layout.fillWidth: true }
    Label { text: ((root.streamedStatus && root.streamedStatus.found) || (root.status && root.status.found)) ? "Mailbox: " + ((root.streamedStatus && root.streamedStatus.mailboxDepth) || (root.status && root.status.mailboxDepth)) : "-"; Layout.fillWidth: true }
}
