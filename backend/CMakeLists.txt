cmake_minimum_required(VERSION 3.21)

project(lele_music_server VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.2 REQUIRED COMPONENTS Core Gui Widgets Network)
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

set(SERVER_SOURCES
    src/ui/dialogs/webloginwindow.h
    src/ui/dialogs/webloginwindow.cpp
    src/server/apiserver.h
    src/server/apiserver.cpp
)

add_executable(lele_music_server
    src/main.cpp
    ${CORE_SOURCES}
    ${SERVER_SOURCES}
)

target_include_directories(lele_music_server PRIVATE src)

target_link_libraries(lele_music_server PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Network
)

if(TARGET Qt6::WebSockets)
    target_link_libraries(lele_music_server PRIVATE Qt6::WebSockets)
    target_compile_definitions(lele_music_server PRIVATE HAVE_QT_WEBSOCKETS=1)
endif()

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
