import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import QtQuick.Controls.Material

ApplicationWindow {
    id: window

    width: 560
    height: 480
    minimumWidth: 420
    minimumHeight: 360
    visible: true
    title: "pomomusic"
    Material.theme: Material.Dark

    readonly property var deck: musicDeck
    readonly property var timer: pomodoro
    property string currentTrack: ""
    property string statusMessage: "Choose music folders to begin"

    function formatTime(totalSeconds) {
        const minutes = Math.floor(totalSeconds / 60)
        const seconds = totalSeconds % 60
        return minutes.toString().padStart(2, "0") + ":" + seconds.toString().padStart(2, "0")
    }

    function fileName(path) {
        if (path === "") {
            return "No track playing"
        }

        const normalized = path.replace(/\\/g, "/")
        const slash = normalized.lastIndexOf("/")
        return slash >= 0 ? normalized.slice(slash + 1) : normalized
    }

    Connections {
        target: window.deck

        function onCurrentTrackChanged(path) {
            window.currentTrack = path
        }

        function onStatusMessageChanged(message) {
            window.statusMessage = message
        }
    }

    FolderDialog {
        id: workFolderDialog
        title: "Choose work music folder"
        onAccepted: window.deck.setWorkFolder(selectedFolder)
    }

    FolderDialog {
        id: restFolderDialog
        title: "Choose rest music folder"
        onAccepted: window.deck.setRestFolder(selectedFolder)
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 16

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            Label {
                text: window.timer.workMode ? "Work" : "Rest"
                font.pixelSize: 28
                font.weight: Font.DemiBold
                Layout.fillWidth: true
            }

            Label {
                text: window.timer.running ? "Running" : "Paused"
                font.pixelSize: 14
                horizontalAlignment: Text.AlignRight
            }
        }

        Label {
            text: window.formatTime(window.timer.remainingSeconds)
            font.pixelSize: 64
            font.weight: Font.Light
            horizontalAlignment: Text.AlignHCenter
            Layout.alignment: Qt.AlignHCenter
        }

        GridLayout {
            Layout.fillWidth: true
            columns: window.width < 500 ? 1 : 2
            columnSpacing: 12
            rowSpacing: 10

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                Label {
                    text: "Work minutes"
                    Layout.fillWidth: true
                }

                SpinBox {
                    from: 1
                    to: 180
                    editable: true
                    value: window.timer.workMinutes
                    onValueModified: window.timer.setWorkMinutes(value)
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                Label {
                    text: "Rest minutes"
                    Layout.fillWidth: true
                }

                SpinBox {
                    from: 1
                    to: 180
                    editable: true
                    value: window.timer.restMinutes
                    onValueModified: window.timer.setRestMinutes(value)
                }
            }
        }

        GridLayout {
            Layout.fillWidth: true
            columns: window.width < 500 ? 1 : 2
            columnSpacing: 12
            rowSpacing: 10

            Button {
                text: "Work folder (" + window.deck.workTrackCount + ")"
                Layout.fillWidth: true
                onClicked: workFolderDialog.open()
            }

            Button {
                text: "Rest folder (" + window.deck.restTrackCount + ")"
                Layout.fillWidth: true
                onClicked: restFolderDialog.open()
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Button {
                text: "Start"
                Layout.fillWidth: true
                onClicked: {
                    window.timer.start()
                    if (window.timer.workMode) {
                        window.deck.startWorkMusic()
                    } else {
                        window.deck.startRestMusic()
                    }
                }
            }

            Button {
                text: window.timer.running ? "Pause" : "Resume"
                Layout.fillWidth: true
                onClicked: {
                    if (window.timer.running) {
                        window.timer.pause()
                        window.deck.pause()
                    } else {
                        window.timer.start()
                        window.deck.resume()
                    }
                }
            }

            Button {
                text: "Reset"
                Layout.fillWidth: true
                onClicked: {
                    window.timer.reset()
                    window.deck.stop()
                }
            }

            Button {
                text: "Skip"
                Layout.fillWidth: true
                onClicked: window.deck.skip()
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Label {
                text: "Volume"
            }

            Slider {
                from: 0.0
                to: 1.0
                value: 0.7
                Layout.fillWidth: true
                onMoved: window.deck.setVolume(value)
            }
        }

        Frame {
            Layout.fillWidth: true
            Layout.fillHeight: true

            ColumnLayout {
                anchors.fill: parent
                spacing: 8

                Label {
                    text: window.fileName(window.currentTrack)
                    font.pixelSize: 16
                    elide: Text.ElideMiddle
                    Layout.fillWidth: true
                }

                Label {
                    text: window.currentTrack
                    visible: window.currentTrack !== ""
                    font.pixelSize: 12
                    elide: Text.ElideMiddle
                    Layout.fillWidth: true
                }

                Label {
                    text: window.statusMessage
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }

                Item {
                    Layout.fillHeight: true
                }
            }
        }
    }
}
