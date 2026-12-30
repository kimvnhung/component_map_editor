import QtQuick
import QtQuick.Layouts
import QtQuick.Controls

ColumnLayout {
    id: root
    property var manager
    property var entries: manager ? manager.runtimeRejectionRecords : []
    Layout.fillWidth: true
    spacing: 4

    Label { text: "Rejections"; font.bold: true }
    Button { text: "Refresh Rejections"; onClicked: manager && manager.refreshRuntimeStatus() }
    ListView {
        Layout.fillWidth: true
        Layout.preferredHeight: 100
        model: root.entries
        delegate: Label { width: ListView.view.width; text: modelData.eventId + " " + modelData.reasonCode; elide: Text.ElideRight }
    }
}
