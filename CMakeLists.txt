cmake_minimum_required(VERSION 3.24)

project(pomomusic LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 REQUIRED COMPONENTS Quick QuickControls2 Multimedia)

qt_standard_project_setup(REQUIRES 6.5)
qt_policy(SET QTP0004 NEW)

qt_add_executable(pomomusic
    src/main.cpp
    src/MusicDeck.h
    src/MusicDeck.cpp
    src/PomodoroController.h
    src/PomodoroController.cpp
)

qt_add_qml_module(pomomusic
    URI Pomomusic
    VERSION 1.0
    QML_FILES
        qml/Main.qml
)

target_link_libraries(pomomusic
    PRIVATE
        Qt6::Quick
        Qt6::QuickControls2
        Qt6::Multimedia
)
