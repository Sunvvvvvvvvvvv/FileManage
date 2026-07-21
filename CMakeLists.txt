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
    src/SplitViewContainer.cpp
    src/NoteEditorWidget.cpp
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
    src/SplitViewContainer.h
    src/NoteEditorWidget.h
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

# 构建时自动复制资源文件，确保 QSS 等修改能及时生效
set(RESOURCE_FILES style.qss dark.qss light.qss gear.svg folder.svg help.html)
foreach(RES ${RESOURCE_FILES})
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_SOURCE_DIR}/resources/${RES}"
            "${CMAKE_BINARY_DIR}/${RES}"
        COMMENT "Copying ${RES}"
    )
endforeach()
