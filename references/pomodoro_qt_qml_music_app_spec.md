# Codex Spec: Qt/QML Pomodoro Music Player

## Goal

Build a small C++ Qt 6 + QML desktop app for Arch Linux that works as a Pomodoro timer and plays shuffled music from one folder during work sessions and another folder during rest sessions.

This is not an Electron app. Use native Qt/QML with C++ backend logic.

## Scope

Implement the first working prototype only:

- C++ backend using Qt 6.
- QML frontend using Qt Quick Controls.
- User can select two folders:
  - work music folder
  - rest music folder
- App scans each folder recursively for supported audio files.
- App shuffles the files in each mode.
- During work sessions, play music from the work folder.
- During rest sessions, play music from the rest folder.
- When the current track ends, automatically play the next shuffled track.
- When a shuffled list is exhausted, reshuffle and continue.
- Basic Pomodoro controls:
  - start
  - pause/resume
  - reset
  - skip track
- Basic configurable durations can be hardcoded initially:
  - work: 25 minutes
  - rest: 5 minutes

## Non-goals for this prototype

Do not implement packaging, installers, Flatpak, AppImage, or distribution.

Do not implement account sync, cloud playlists, streaming services, lyrics, waveform display, audio effects, crossfade, or global media-key integration.

Do not over-engineer the architecture. Keep it readable and minimal.

## Technology choices

Use:

- Qt 6
- C++20
- QML / Qt Quick Controls
- Qt Multimedia
- CMake

Qt Multimedia is sufficient for this app because the app only needs local file playback through `QMediaPlayer` and `QAudioOutput`. Playlist behavior should be implemented in the app rather than relying on a built-in playlist abstraction.

Useful Qt docs:

- Qt Multimedia overview: https://doc.qt.io/qt-6/qtmultimedia-index.html
- QMediaPlayer: https://doc.qt.io/qt-6/qmediaplayer.html
- QAudioOutput: https://doc.qt.io/qt-6/qaudiooutput.html
- QML FolderDialog: https://doc.qt.io/qt-6/qml-qtquick-dialogs-folderdialog.html

## Expected project layout

```text
pomodoro-music/
  CMakeLists.txt
  src/
    main.cpp
    MusicDeck.h
    MusicDeck.cpp
    PomodoroController.h
    PomodoroController.cpp
  qml/
    Main.qml
```

This layout is a suggestion. Use standard Qt/CMake conventions if a generated Qt Creator layout differs slightly.

## Dependencies on Arch Linux

The expected development dependencies are roughly:

```bash
sudo pacman -S cmake ninja qt6-base qt6-declarative qt6-multimedia qt6-multimedia-ffmpeg
```

Use the FFmpeg backend unless there is a concrete reason to use GStreamer.

## CMake skeleton

```cmake
cmake_minimum_required(VERSION 3.24)

project(PomodoroMusic LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Quick Multimedia)

qt_standard_project_setup()

qt_add_executable(pomodoro-music
    src/main.cpp
    src/MusicDeck.h
    src/MusicDeck.cpp
    src/PomodoroController.h
    src/PomodoroController.cpp
)

qt_add_qml_module(pomodoro-music
    URI PomodoroMusic
    VERSION 1.0
    QML_FILES
        qml/Main.qml
)

target_link_libraries(pomodoro-music
    PRIVATE
        Qt6::Quick
        Qt6::Multimedia
)
```

## Backend: MusicDeck

Create a C++ class responsible only for music selection and playback.

Responsibilities:

- Hold one `QMediaPlayer`.
- Hold one `QAudioOutput`.
- Store the work music file list.
- Store the rest music file list.
- Scan folders recursively.
- Shuffle files.
- Switch between work/rest mode.
- Play next track automatically on `QMediaPlayer::EndOfMedia`.
- Expose simple `Q_INVOKABLE` methods to QML.

Suggested API:

```cpp
#pragma once

#include <QObject>
#include <QMediaPlayer>
#include <QAudioOutput>
#include <QUrl>
#include <QStringList>

class MusicDeck : public QObject {
    Q_OBJECT

public:
    enum class Mode { Work, Rest };
    Q_ENUM(Mode)

    explicit MusicDeck(QObject *parent = nullptr);

    Q_INVOKABLE void setWorkFolder(const QUrl &folderUrl);
    Q_INVOKABLE void setRestFolder(const QUrl &folderUrl);

    Q_INVOKABLE void startWorkMusic();
    Q_INVOKABLE void startRestMusic();

    Q_INVOKABLE void pause();
    Q_INVOKABLE void resume();
    Q_INVOKABLE void stop();
    Q_INVOKABLE void skip();
    Q_INVOKABLE void setVolume(float volume);

signals:
    void currentTrackChanged(QString path);
    void statusMessageChanged(QString message);

private:
    QStringList scanAudioFiles(const QString &folder) const;
    void shuffle(QStringList &files);
    void playNext();
    QStringList &activeFiles();

    QAudioOutput *audioOutput = nullptr;
    QMediaPlayer *player = nullptr;

    QStringList workFiles;
    QStringList restFiles;

    Mode mode = Mode::Work;
    int index = 0;
};
```

Suggested implementation behavior:

```cpp
#include "MusicDeck.h"

#include <QDirIterator>
#include <QFileInfo>
#include <QRandomGenerator>

MusicDeck::MusicDeck(QObject *parent)
    : QObject(parent),
      audioOutput(new QAudioOutput(this)),
      player(new QMediaPlayer(this)) {
    player->setAudioOutput(audioOutput);
    audioOutput->setVolume(0.7f);

    connect(player, &QMediaPlayer::mediaStatusChanged, this,
            [this](QMediaPlayer::MediaStatus status) {
                if (status == QMediaPlayer::EndOfMedia) {
                    playNext();
                }
            });

    connect(player, &QMediaPlayer::errorOccurred, this,
            [this](QMediaPlayer::Error, const QString &errorString) {
                emit statusMessageChanged(errorString);
                playNext();
            });
}

void MusicDeck::setWorkFolder(const QUrl &folderUrl) {
    workFiles = scanAudioFiles(folderUrl.toLocalFile());
    shuffle(workFiles);
    emit statusMessageChanged(QString("Loaded %1 work tracks").arg(workFiles.size()));
}

void MusicDeck::setRestFolder(const QUrl &folderUrl) {
    restFiles = scanAudioFiles(folderUrl.toLocalFile());
    shuffle(restFiles);
    emit statusMessageChanged(QString("Loaded %1 rest tracks").arg(restFiles.size()));
}

void MusicDeck::startWorkMusic() {
    mode = Mode::Work;
    index = 0;
    playNext();
}

void MusicDeck::startRestMusic() {
    mode = Mode::Rest;
    index = 0;
    playNext();
}

void MusicDeck::pause() {
    player->pause();
}

void MusicDeck::resume() {
    player->play();
}

void MusicDeck::stop() {
    player->stop();
}

void MusicDeck::skip() {
    playNext();
}

void MusicDeck::setVolume(float volume) {
    audioOutput->setVolume(std::clamp(volume, 0.0f, 1.0f));
}

QStringList MusicDeck::scanAudioFiles(const QString &folder) const {
    QStringList files;
    const QStringList extensions = {
        "mp3", "flac", "ogg", "opus", "wav", "m4a", "aac"
    };

    QDirIterator it(folder, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString path = it.next();
        const QString suffix = QFileInfo(path).suffix().toLower();
        if (extensions.contains(suffix)) {
            files.push_back(path);
        }
    }

    return files;
}

void MusicDeck::shuffle(QStringList &files) {
    for (int i = files.size() - 1; i > 0; --i) {
        const int j = QRandomGenerator::global()->bounded(i + 1);
        files.swapItemsAt(i, j);
    }
}

QStringList &MusicDeck::activeFiles() {
    return mode == Mode::Work ? workFiles : restFiles;
}

void MusicDeck::playNext() {
    QStringList &files = activeFiles();

    if (files.empty()) {
        emit statusMessageChanged("No music files loaded for this mode");
        return;
    }

    if (index >= files.size()) {
        shuffle(files);
        index = 0;
    }

    const QString path = files[index++];
    player->setSource(QUrl::fromLocalFile(path));
    player->play();

    emit currentTrackChanged(path);
}
```

Note: include `<algorithm>` if needed for `std::clamp`.

## Backend: PomodoroController

Create a separate C++ class for timer state. Keep it independent from audio playback, except that it emits mode changes. Main wiring can happen in `main.cpp` or by connecting signals in C++.

Responsibilities:

- Track whether the app is in work or rest mode.
- Track remaining seconds.
- Use `QTimer` with a 1-second interval.
- Expose readable properties to QML.
- Emit a signal when a session switches.

Suggested API:

```cpp
#pragma once

#include <QObject>
#include <QTimer>

class PomodoroController : public QObject {
    Q_OBJECT
    Q_PROPERTY(int remainingSeconds READ remainingSeconds NOTIFY remainingSecondsChanged)
    Q_PROPERTY(bool running READ running NOTIFY runningChanged)
    Q_PROPERTY(bool workMode READ workMode NOTIFY modeChanged)

public:
    explicit PomodoroController(QObject *parent = nullptr);

    int remainingSeconds() const;
    bool running() const;
    bool workMode() const;

    Q_INVOKABLE void start();
    Q_INVOKABLE void pause();
    Q_INVOKABLE void reset();

signals:
    void remainingSecondsChanged();
    void runningChanged();
    void modeChanged();
    void switchedToWork();
    void switchedToRest();

private:
    void tick();
    void switchMode();

    QTimer timer;
    bool isRunning = false;
    bool isWorkMode = true;
    int workSeconds = 25 * 60;
    int restSeconds = 5 * 60;
    int secondsRemaining = 25 * 60;
};
```

Behavior:

- `start()` starts the timer and emits `runningChanged()`.
- `pause()` stops the timer and emits `runningChanged()`.
- `reset()` stops the timer, returns to work mode, and resets remaining time.
- Every tick decrements `remainingSeconds`.
- When it reaches zero, switch mode and reset remaining seconds for the new mode.
- On switch to work, emit `switchedToWork()`.
- On switch to rest, emit `switchedToRest()`.

## main.cpp wiring

Expose both controllers to QML and connect Pomodoro mode switches to music playback.

```cpp
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>

#include "MusicDeck.h"
#include "PomodoroController.h"

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);

    MusicDeck musicDeck;
    PomodoroController pomodoro;

    QObject::connect(&pomodoro, &PomodoroController::switchedToWork,
                     &musicDeck, &MusicDeck::startWorkMusic);
    QObject::connect(&pomodoro, &PomodoroController::switchedToRest,
                     &musicDeck, &MusicDeck::startRestMusic);

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("musicDeck", &musicDeck);
    engine.rootContext()->setContextProperty("pomodoro", &pomodoro);
    engine.loadFromModule("PomodoroMusic", "Main");

    if (engine.rootObjects().isEmpty()) {
        return -1;
    }

    return app.exec();
}
```

## QML UI

The first UI should be simple and functional.

Required controls:

- Choose work folder
- Choose rest folder
- Start
- Pause
- Reset
- Skip track
- Volume slider
- Show current mode
- Show remaining time
- Show current track path or filename
- Show status/error message

Use `FolderDialog` from `QtQuick.Dialogs`.

Sketch:

```qml
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts

ApplicationWindow {
    width: 520
    height: 360
    visible: true
    title: "Pomodoro Music"

    property string currentTrack: ""
    property string statusMessage: ""

    Connections {
        target: musicDeck
        function onCurrentTrackChanged(path) {
            currentTrack = path
        }
        function onStatusMessageChanged(message) {
            statusMessage = message
        }
    }

    FolderDialog {
        id: workFolderDialog
        title: "Choose work music folder"
        onAccepted: musicDeck.setWorkFolder(selectedFolder)
    }

    FolderDialog {
        id: restFolderDialog
        title: "Choose rest music folder"
        onAccepted: musicDeck.setRestFolder(selectedFolder)
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: 12

        Label {
            text: pomodoro.workMode ? "Work" : "Rest"
            font.pixelSize: 28
            Layout.alignment: Qt.AlignHCenter
        }

        Label {
            text: {
                const minutes = Math.floor(pomodoro.remainingSeconds / 60)
                const seconds = pomodoro.remainingSeconds % 60
                return minutes.toString().padStart(2, "0") + ":" + seconds.toString().padStart(2, "0")
            }
            font.pixelSize: 48
            Layout.alignment: Qt.AlignHCenter
        }

        RowLayout {
            Layout.alignment: Qt.AlignHCenter

            Button { text: "Work folder"; onClicked: workFolderDialog.open() }
            Button { text: "Rest folder"; onClicked: restFolderDialog.open() }
        }

        RowLayout {
            Layout.alignment: Qt.AlignHCenter

            Button { text: "Start"; onClicked: pomodoro.start() }
            Button { text: "Pause"; onClicked: pomodoro.pause() }
            Button { text: "Reset"; onClicked: pomodoro.reset() }
            Button { text: "Skip"; onClicked: musicDeck.skip() }
        }

        RowLayout {
            Label { text: "Volume" }
            Slider {
                from: 0.0
                to: 1.0
                value: 0.7
                Layout.fillWidth: true
                onMoved: musicDeck.setVolume(value)
            }
        }

        Label {
            text: currentTrack === "" ? "No track playing" : currentTrack
            elide: Text.ElideMiddle
            Layout.fillWidth: true
        }

        Label {
            text: statusMessage
            elide: Text.ElideRight
            Layout.fillWidth: true
        }
    }
}
```

## Validation checklist

After implementing, verify:

1. App builds with CMake + Ninja.
2. App launches on Arch Linux.
3. Work folder button opens a native folder picker.
4. Rest folder button opens a native folder picker.
5. Selecting a folder recursively loads supported audio files.
6. Starting work mode plays a work track.
7. Switching to rest mode plays a rest track.
8. When a track ends, the next shuffled track starts automatically.
9. Skip track works.
10. Pause/resume works.
11. Volume slider changes playback volume.
12. Empty folder gives a visible status message and does not crash.
13. Unsupported files are ignored.
14. Broken/unplayable files do not crash the app; they show an error and try the next file.

## Implementation style notes

Keep helper functions only when they are reused or represent a clear semantic chunk of the algorithm. Good helper functions here include `scanAudioFiles`, `shuffle`, `activeFiles`, `playNext`, and timer-mode switching.

Avoid adding many defensive checks or broad abstractions in the first prototype. Assume normal local folders and valid Qt runtime setup.

Prefer a small working vertical slice over a complex framework.

