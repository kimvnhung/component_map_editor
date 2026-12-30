import QtQuick
import QtQuick.Layouts
import QtQuick.Controls

ColumnLayout {
    id: root
    property var manager
    property var entries: manager ? manager.logRecords : []
    property var selectedLevels: []
    property string keyword: ""
    Layout.fillWidth: true
    Layout.fillHeight: true
    spacing: 6

    function refresh() {
        if (manager)
            entries = manager.filteredLogRecords(root.selectedLevels, root.keyword)
    }

    onSelectedLevelsChanged: refresh()
    onKeywordChanged: refresh()

    Connections {
        target: root.manager
        function onLogRecordsChanged() { root.refresh() }
    }

    Label { text: "Logs"; font.bold: true }
    RowLayout {
        Layout.fillWidth: true
        Repeater {
            model: ["trace", "debug", "info", "warning", "error", "critical", "unknown"]
            CheckBox {
                text: modelData
                checked: root.selectedLevels.indexOf(modelData) >= 0
                onClicked: {
                    var values = root.selectedLevels.slice()
                    var index = values.indexOf(modelData)
                    if (checked && index < 0) values.push(modelData)
                    if (!checked && index >= 0) values.splice(index, 1)
                    root.selectedLevels = values
                }
            }
        }
    }
    RowLayout {
        Layout.fillWidth: true
        TextField {
            Layout.fillWidth: true
            placeholderText: "Filter logs..."
            text: root.keyword
            onTextChanged: root.keyword = text
        }
        Button { text: "Clear"; onClicked: { root.keyword = ""; root.selectedLevels = [] } }
    }
    Label {
        Layout.fillWidth: true
        visible: root.entries.length === 0
        text: "No logs match the current filters."
        color: "#777777"
    }
    ListView {
        Layout.fillWidth: true
        Layout.fillHeight: true
        clip: true
        model: root.entries
        delegate: Rectangle {
            required property var modelData
            required property int index
            width: ListView.view.width
            height: logText.implicitHeight + 8
            color: index % 2 === 0 ? "#fafafa" : "#ffffff"
            Column {
                id: logText
                anchors.fill: parent
                anchors.margins: 4
                spacing: 2
                TextEdit {
                    width: parent.width
                    readOnly: true
                    selectByMouse: true
                    selectByKeyboard: true
                    text: Qt.formatDateTime(new Date(modelData.timestamp), "yyyy-MM-dd HH:mm:ss.zzz") + "  "
                        + modelData.level.toUpperCase() + "  " + modelData.source + "  " + modelData.context
                    font.bold: true
                    color: "#222222"
                    wrapMode: TextEdit.NoWrap
                }
                RowLayout {
                    width: parent.width
                    TextEdit {
                        Layout.fillWidth: true
                        readOnly: true
                        selectByMouse: true
                        selectByKeyboard: true
                        text: modelData.message
                        wrapMode: TextEdit.Wrap
                        color: "#333333"
                        }
                }
            }
        }
    }
}
