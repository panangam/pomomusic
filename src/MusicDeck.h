#pragma once

#include <QAudioOutput>
#include <QMediaPlayer>
#include <QObject>
#include <QStringList>
#include <QUrl>

class MusicDeck : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString workFolder READ workFolder NOTIFY foldersChanged)
    Q_PROPERTY(QString restFolder READ restFolder NOTIFY foldersChanged)
    Q_PROPERTY(int workTrackCount READ workTrackCount NOTIFY foldersChanged)
    Q_PROPERTY(int restTrackCount READ restTrackCount NOTIFY foldersChanged)
    Q_PROPERTY(bool playing READ playing NOTIFY playingChanged)

public:
    enum class Mode {
        Work,
        Rest
    };
    Q_ENUM(Mode)

    explicit MusicDeck(QObject *parent = nullptr);

    QString workFolder() const;
    QString restFolder() const;
    int workTrackCount() const;
    int restTrackCount() const;
    bool playing() const;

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
    void foldersChanged();
    void playingChanged();

private:
    QStringList scanAudioFiles(const QString &folder) const;
    void shuffle(QStringList &files);
    void playNext();
    QStringList &activeFiles();
    QString activeModeName() const;

    QAudioOutput *audioOutput = nullptr;
    QMediaPlayer *player = nullptr;

    QString currentWorkFolder;
    QString currentRestFolder;
    QStringList workFiles;
    QStringList restFiles;

    Mode mode = Mode::Work;
    int index = 0;
};
