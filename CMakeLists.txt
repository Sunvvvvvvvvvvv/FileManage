cmake_minimum_required(VERSION 3.16)
project(FileManage VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

if(DEFINED ENV{QT6_DIR})
    set(CMAKE_PREFIX_PATH "$ENV{QT6_DIR}" ${CMAKE_PREFIX_PATH})
endif()

if(DEFINED ENV{QT_DIR})
    set(CMAKE_PREFIX_PATH "$ENV{QT_DIR}" ${CMAKE_PREFIX_PATH})
endif()

set(QT_PATHS
    "D:/Qt/6.7.3/msvc2022_64"
    "D:/Qt/6.6.3/msvc2022_64"
    "D:/Qt/6.5.3/msvc2022_64"
    "D:/Qt/6.4.3/msvc2022_64"
    "D:/Qt/6.3.2/msvc2022_64"
    "D:/Qt/6.2.4/msvc2022_64"
    "D:/Qt/6.7.3/msvc2019_64"
    "D:/Qt/6.6.3/msvc2019_64"
    "D:/Qt/6.5.3/msvc2019_64"
    "D:/Qt/6.4.3/msvc2019_64"
    "D:/Qt/6.3.2/msvc2019_64"
    "D:/Qt/6.2.4/msvc2019_64"
    "D:/Qt/6.7.3/mingw_64"
    "D:/Qt/6.6.3/mingw_64"
    "D:/Qt/6.5.3/mingw_64"
    "D:/Qt/6.4.3/mingw_64"
    "D:/Qt/6.3.2/mingw_64"
    "D:/Qt/6.2.4/mingw_64"
)

foreach(QT_PATH ${QT_PATHS})
    if(EXISTS "${QT_PATH}/lib/cmake/Qt6/Qt6Config.cmake")
        set(CMAKE_PREFIX_PATH "${QT_PATH}" ${CMAKE_PREFIX_PATH})
        break()
    endif()
endforeach()

find_package(Qt6 REQUIRED COMPONENTS Core Widgets Gui Svg)

set(SOURCES
    src/main.cpp
    src/MainWindow.cpp
    src/FileBrowserWidget.cpp
    src/FileListView.cpp
    src/FileBrowserModel.cpp
    src/TabWidget.cpp
    src/FileOperationManager.cpp
    src/PathEdit.cpp
    src/SettingsManager.cpp
    src/AppLauncherWidget.cpp
    src/SettingsDialog.cpp
    src/StyleManager.cpp
    src/IconItemDelegate.cpp
)

set(HEADERS
    src/MainWindow.h
    src/FileBrowserWidget.h
    src/FileListView.h
    src/FileBrowserModel.h
    src/TabWidget.h
    src/FileOperationManager.h
    src/PathEdit.h
    src/SettingsManager.h
    src/AppLauncherWidget.h
    src/AppShortcut.h
    src/SettingsDialog.h
    src/StyleManager.h
    src/IconItemDelegate.h
)

add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt6::Core
    Qt6::Widgets
    Qt6::Gui
    Qt6::Svg
)

set_target_properties(${PROJECT_NAME} PROPERTIES
    WIN32_EXECUTABLE TRUE
)

file(COPY ${CMAKE_SOURCE_DIR}/resources/style.qss
     DESTINATION ${CMAKE_BINARY_DIR})

file(COPY ${CMAKE_SOURCE_DIR}/resources/gear.svg
     DESTINATION ${CMAKE_BINARY_DIR})

file(COPY ${CMAKE_SOURCE_DIR}/resources/folder.svg
     DESTINATION ${CMAKE_BINARY_DIR})

file(COPY ${CMAKE_SOURCE_DIR}/resources/help.html
     DESTINATION ${CMAKE_BINARY_DIR})
