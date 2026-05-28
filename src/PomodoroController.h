#pragma once

#include <QObject>
#include <QTimer>

class PomodoroController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int remainingSeconds READ remainingSeconds NOTIFY remainingSecondsChanged)
    Q_PROPERTY(bool running READ running NOTIFY runningChanged)
    Q_PROPERTY(bool workMode READ workMode NOTIFY modeChanged)
    Q_PROPERTY(int workMinutes READ workMinutes WRITE setWorkMinutes NOTIFY durationsChanged)
    Q_PROPERTY(int restMinutes READ restMinutes WRITE setRestMinutes NOTIFY durationsChanged)

public:
    explicit PomodoroController(QObject *parent = nullptr);

    int remainingSeconds() const;
    bool running() const;
    bool workMode() const;
    int workMinutes() const;
    int restMinutes() const;

    Q_INVOKABLE void start();
    Q_INVOKABLE void pause();
    Q_INVOKABLE void reset();
    Q_INVOKABLE void setWorkMinutes(int minutes);
    Q_INVOKABLE void setRestMinutes(int minutes);

signals:
    void remainingSecondsChanged();
    void runningChanged();
    void modeChanged();
    void durationsChanged();
    void switchedToWork();
    void switchedToRest();

private:
    void tick();
    void switchMode();
    void setRunning(bool running);
    void updateSecondsRemainingForIdleMode(bool workDurationChanged);

    QTimer timer;
    bool isRunning = false;
    bool isWorkMode = true;
    int workSeconds = 25 * 60;
    int restSeconds = 5 * 60;
    int secondsRemaining = 25 * 60;
};
