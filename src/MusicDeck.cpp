#include "MusicDeck.h"

#include <algorithm>

#include <QDirIterator>
#include <QFileInfo>
#include <QRandomGenerator>

MusicDeck::MusicDeck(QObject *parent)
    : QObject(parent)
    , audioOutput(new QAudioOutput(this))
    , player(new QMediaPlayer(this))
{
    player->setAudioOutput(audioOutput);
    audioOutput->setVolume(0.7f);

    connect(player, &QMediaPlayer::mediaStatusChanged, this, [this](QMediaPlayer::MediaStatus status) {
        if (status == QMediaPlayer::EndOfMedia) {
            playNext();
        }
    });

    connect(player, &QMediaPlayer::playbackStateChanged, this, [this] {
        emit playingChanged();
    });

    connect(player, &QMediaPlayer::errorOccurred, this, [this](QMediaPlayer::Error, const QString &errorString) {
        if (errorString.isEmpty()) {
            emit statusMessageChanged(QStringLiteral("Unable to play this track; trying the next one"));
        } else {
            emit statusMessageChanged(errorString);
        }
        playNext();
    });
}

QString MusicDeck::workFolder() const
{
    return currentWorkFolder;
}

QString MusicDeck::restFolder() const
{
    return currentRestFolder;
}

int MusicDeck::workTrackCount() const
{
    return workFiles.size();
}

int MusicDeck::restTrackCount() const
{
    return restFiles.size();
}

bool MusicDeck::playing() const
{
    return player->playbackState() == QMediaPlayer::PlayingState;
}

void MusicDeck::setWorkFolder(const QUrl &folderUrl)
{
    currentWorkFolder = folderUrl.toLocalFile();
    workFiles = scanAudioFiles(currentWorkFolder);
    shuffle(workFiles);
    if (mode == Mode::Work) {
        index = 0;
    }

    emit foldersChanged();
    emit statusMessageChanged(QStringLiteral("Loaded %1 work tracks").arg(workFiles.size()));
}

void MusicDeck::setRestFolder(const QUrl &folderUrl)
{
    currentRestFolder = folderUrl.toLocalFile();
    restFiles = scanAudioFiles(currentRestFolder);
    shuffle(restFiles);
    if (mode == Mode::Rest) {
        index = 0;
    }

    emit foldersChanged();
    emit statusMessageChanged(QStringLiteral("Loaded %1 rest tracks").arg(restFiles.size()));
}

void MusicDeck::startWorkMusic()
{
    mode = Mode::Work;
    shuffle(workFiles);
    index = 0;
    playNext();
}

void MusicDeck::startRestMusic()
{
    mode = Mode::Rest;
    shuffle(restFiles);
    index = 0;
    playNext();
}

void MusicDeck::pause()
{
    player->pause();
}

void MusicDeck::resume()
{
    if (!player->source().isEmpty()) {
        player->play();
    } else {
        playNext();
    }
}

void MusicDeck::stop()
{
    player->stop();
    emit currentTrackChanged(QString());
}

void MusicDeck::skip()
{
    playNext();
}

void MusicDeck::setVolume(float volume)
{
    audioOutput->setVolume(std::clamp(volume, 0.0f, 1.0f));
}

QStringList MusicDeck::scanAudioFiles(const QString &folder) const
{
    QStringList files;
    const QStringList extensions = {
        QStringLiteral("mp3"),
        QStringLiteral("flac"),
        QStringLiteral("ogg"),
        QStringLiteral("opus"),
        QStringLiteral("wav"),
        QStringLiteral("m4a"),
        QStringLiteral("aac")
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

void MusicDeck::shuffle(QStringList &files)
{
    for (int i = files.size() - 1; i > 0; --i) {
        const int j = QRandomGenerator::global()->bounded(i + 1);
        files.swapItemsAt(i, j);
    }
}

void MusicDeck::playNext()
{
    QStringList &files = activeFiles();

    if (files.empty()) {
        player->stop();
        emit currentTrackChanged(QString());
        emit statusMessageChanged(QStringLiteral("No %1 music files loaded").arg(activeModeName()));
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
    emit statusMessageChanged(QStringLiteral("Playing %1 music").arg(activeModeName()));
}

QStringList &MusicDeck::activeFiles()
{
    return mode == Mode::Work ? workFiles : restFiles;
}

QString MusicDeck::activeModeName() const
{
    return mode == Mode::Work ? QStringLiteral("work") : QStringLiteral("rest");
}
