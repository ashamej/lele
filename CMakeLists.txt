cmake_minimum_required(VERSION 3.21)

project(LelePulse VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.2 REQUIRED COMPONENTS Core Gui Widgets Network Multimedia)
find_package(Qt6 6.2 QUIET OPTIONAL_COMPONENTS WebSockets)

set(CORE_SOURCES
    src/services/online/onlinesong.h
    src/services/online/onlineprovider.h
    src/services/online/onlineprovider.cpp
    src/services/online/neteaseprovider.h
    src/services/online/neteaseprovider.cpp
    src/services/online/qqprovider.h
    src/services/online/qqprovider.cpp
    src/services/online/kuwoprovider.h
    src/services/online/kuwoprovider.cpp
    src/core/lyrics/lyricparser.h
    src/core/lyrics/lyricparser.cpp
    src/utils/formatutils.h
    src/data/metadata/track.h
    src/data/metadata/track.cpp
    src/data/metadata/localmetadatareader.h
    src/data/metadata/localmetadatareader.cpp
    src/data/metadata/locallibrarymanager.h
    src/data/metadata/locallibrarymanager.cpp
    src/core/playlist/playlistmanager.h
    src/core/playlist/playlistmanager.cpp
)

set(APP_SOURCES
    src/core/playback/playbackcontroller.h
    src/core/playback/playbackcontroller.cpp
    src/ui/dialogs/webloginwindow.h
    src/ui/dialogs/webloginwindow.cpp
    src/ui/theme/wallpaper.h
    src/ui/theme/wallpaper.cpp
    src/ui/theme/thememanager.h
    src/ui/theme/thememanager.cpp
    src/ui/widgets/icons.h
    src/ui/widgets/icons.cpp
    src/ui/widgets/covercache.h
    src/ui/widgets/covercache.cpp
    src/ui/widgets/rippleoverlay.h
    src/ui/widgets/rippleoverlay.cpp
    src/ui/widgets/searchdrawer.h
    src/ui/widgets/searchdrawer.cpp
    src/ui/widgets/sidebar.h
    src/ui/widgets/sidebar.cpp
    src/ui/widgets/topbar.h
    src/ui/widgets/topbar.cpp
    src/ui/widgets/playerdock.h
    src/ui/widgets/playerdock.cpp
    src/ui/widgets/trackviews.h
    src/ui/widgets/trackviews.cpp
    src/ui/pages/librarypage.h
    src/ui/pages/librarypage.cpp
    src/ui/pages/discoverpage.h
    src/ui/pages/discoverpage.cpp
    src/ui/pages/playlistpage.h
    src/ui/pages/playlistpage.cpp
    src/ui/pages/nowplayingoverlay.h
    src/ui/pages/nowplayingoverlay.cpp
    src/ui/mainwindow/mainwindow.h
    src/ui/mainwindow/mainwindow.cpp
)

qt_add_executable(LelePulse
    src/main.cpp
    ${CORE_SOURCES}
    ${APP_SOURCES}
)

target_include_directories(LelePulse PRIVATE src)

target_link_libraries(LelePulse PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Network
    Qt6::Multimedia
)

if(TARGET Qt6::WebSockets)
    target_link_libraries(LelePulse PRIVATE Qt6::WebSockets)
    target_compile_definitions(LelePulse PRIVATE HAVE_QT_WEBSOCKETS=1)
endif()

set_target_properties(LelePulse PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
)

option(BUILD_UNIT_TESTS "Build core unit tests" ON)
if(BUILD_UNIT_TESTS)
    add_executable(test_core
        tests/unit/test_core.cpp
        ${CORE_SOURCES}
    )
    target_include_directories(test_core PRIVATE src)
    target_link_libraries(test_core PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::Network
    )
endif()
