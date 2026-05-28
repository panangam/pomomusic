#include "PomodoroController.h"

#include <algorithm>

PomodoroController::PomodoroController(QObject *parent)
    : QObject(parent)
{
    timer.setInterval(1000);
    connect(&timer, &QTimer::timeout, this, &PomodoroController::tick);
}

int PomodoroController::remainingSeconds() const
{
    return secondsRemaining;
}

bool PomodoroController::running() const
{
    return isRunning;
}

bool PomodoroController::workMode() const
{
    return isWorkMode;
}

int PomodoroController::workMinutes() const
{
    return workSeconds / 60;
}

int PomodoroController::restMinutes() const
{
    return restSeconds / 60;
}

void PomodoroController::start()
{
    if (isRunning) {
        return;
    }

    timer.start();
    setRunning(true);
}

void PomodoroController::pause()
{
    if (!isRunning) {
        return;
    }

    timer.stop();
    setRunning(false);
}

void PomodoroController::reset()
{
    timer.stop();
    setRunning(false);

    const bool didModeChange = !isWorkMode;
    isWorkMode = true;
    secondsRemaining = workSeconds;

    if (didModeChange) {
        emit modeChanged();
    }
    emit remainingSecondsChanged();
}

void PomodoroController::setWorkMinutes(int minutes)
{
    const int clampedMinutes = std::clamp(minutes, 1, 180);
    const int newSeconds = clampedMinutes * 60;
    if (workSeconds == newSeconds) {
        return;
    }

    workSeconds = newSeconds;
    updateSecondsRemainingForIdleMode(true);
    emit durationsChanged();
}

void PomodoroController::setRestMinutes(int minutes)
{
    const int clampedMinutes = std::clamp(minutes, 1, 180);
    const int newSeconds = clampedMinutes * 60;
    if (restSeconds == newSeconds) {
        return;
    }

    restSeconds = newSeconds;
    updateSecondsRemainingForIdleMode(false);
    emit durationsChanged();
}

void PomodoroController::tick()
{
    if (secondsRemaining > 0) {
        --secondsRemaining;
        emit remainingSecondsChanged();
    }

    if (secondsRemaining == 0) {
        switchMode();
    }
}

void PomodoroController::switchMode()
{
    isWorkMode = !isWorkMode;
    secondsRemaining = isWorkMode ? workSeconds : restSeconds;

    emit modeChanged();
    emit remainingSecondsChanged();

    if (isWorkMode) {
        emit switchedToWork();
    } else {
        emit switchedToRest();
    }
}

void PomodoroController::setRunning(bool running)
{
    if (isRunning == running) {
        return;
    }

    isRunning = running;
    emit runningChanged();
}

void PomodoroController::updateSecondsRemainingForIdleMode(bool workDurationChanged)
{
    if (isRunning || isWorkMode != workDurationChanged) {
        return;
    }

    secondsRemaining = isWorkMode ? workSeconds : restSeconds;
    emit remainingSecondsChanged();
}
