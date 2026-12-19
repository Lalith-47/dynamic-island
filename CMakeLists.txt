cmake_minimum_required(VERSION 3.20)

project(dynamic-island VERSION 0.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

option(BUILD_TESTING "Build unit and QML smoke tests" ON)

find_package(ECM REQUIRED NO_MODULE)
list(APPEND CMAKE_MODULE_PATH ${ECM_MODULE_PATH})

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Qml Quick DBus Network)
find_package(KF6Config REQUIRED)
find_package(KF6GlobalAccel REQUIRED)
find_package(KF6Holidays REQUIRED)
find_package(KF6WindowSystem REQUIRED)
find_package(LayerShellQt REQUIRED)

if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set(CMAKE_INSTALL_PREFIX "$ENV{HOME}/.local" CACHE PATH "Install prefix" FORCE)
endif()

add_executable(dynamic-island
    src/main.cpp
    src/audiocontroller.cpp
    src/audiomonitor.cpp
    src/bluetoothcontroller.cpp
    src/brightnessmonitor.cpp
    src/calendarcontroller.cpp
    src/clipboardcontroller.cpp
    src/compatcheck.h
    src/compatcheck.cpp
    src/filetraycontroller.cpp
    src/fullscreencontroller.cpp
    src/hardwaremonitor.cpp
    src/hotkeycontroller.cpp
    src/islandconfig.cpp
    src/islandscreen.cpp
    src/jobprogresscontroller.cpp
    src/kwinfocushelper.h
    src/kwinfocushelper.cpp
    src/liveactivitycontroller.cpp
    src/lyricscontroller.cpp
    src/mpriscontroller.cpp
    src/networkcontroller.cpp
    src/notificationcontroller.cpp
    src/powercontroller.cpp
    src/privacymonitor.cpp
    src/quicklookupcontroller.cpp
    src/serviceactivitymonitor.cpp
    src/sessioncontroller.cpp
    src/sourcespring.cpp
    src/springengine.cpp
    src/statusnotifiercontroller.cpp
    src/systemmonitor.cpp
    src/volumemonitor.cpp
    src/wallpapercolor.cpp
    src/weathercontroller.cpp
    src/wisprflowmonitor.cpp
)

target_include_directories(dynamic-island PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dynamic-island PRIVATE -Wall -Wextra -Wpedantic)
endif()

target_link_libraries(dynamic-island PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::DBus
    Qt6::Network
    KF6::ConfigCore
    KF6::GlobalAccel
    KF6::Holidays
    KF6::WindowSystem
    LayerShellQt::Interface
)

qt_add_resources(dynamic-island "qml"
    PREFIX "/"
    FILES
        qml/qmldir
        qml/Theme.qml
        qml/Island.qml
        qml/WaterdropShape.qml
        qml/CollapsedPill.qml
        qml/CopyProgress.qml
        qml/ExpandedView.qml
        qml/IconButton.qml
        qml/Waveform.qml
        qml/Slider.qml
        qml/ToggleSwitch.qml
        qml/TrayBar.qml
        qml/TrayPanel.qml
        qml/TraySideBar.qml
        qml/NotificationBell.qml
        qml/NotificationPanel.qml
        qml/TextButton.qml
        qml/CalendarView.qml
        qml/WeatherView.qml
        qml/HardwareView.qml
        qml/LyricsView.qml
        qml/FileTrayView.qml
        qml/QuickLookupView.qml
        qml/PrivacyDots.qml
        qml/LiveActivitiesView.qml
        qml/SettingsWindow.qml
        qml/IslandSurface.qml
        qml/IslandContextMenu.qml
        qml/ReferenceIdlePill.qml
        qml/ReferenceMediaCard.qml
        qml/ReferenceCalendarCard.qml
        qml/ReferenceWeatherCard.qml
        qml/ReferenceHardwareCard.qml
        qml/ReferenceGameBar.qml
        qml/ReferenceActivityCard.qml
        qml/AiStatusBubble.qml
        qml/WisprFlowCard.qml
        qml/DemoHarness.qml
        qml/AnimLabWindow.qml
)

add_executable(dynamic-island-cli
    src/cli/main.cpp
)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dynamic-island-cli PRIVATE -Wall -Wextra -Wpedantic)
endif()
target_link_libraries(dynamic-island-cli PRIVATE
    Qt6::Core
    Qt6::DBus
)

if(BUILD_TESTING)
    enable_testing()
    add_subdirectory(tests)
endif()

install(TARGETS dynamic-island dynamic-island-cli DESTINATION bin)

# The launchers are generated so they point at wherever the binary was
# actually installed instead of a hard-coded home directory.
set(ISLAND_EXEC "${CMAKE_INSTALL_PREFIX}/bin/dynamic-island")
configure_file(packaging/dynamic-island.desktop.in
        "${CMAKE_CURRENT_BINARY_DIR}/dynamic-island.desktop" @ONLY)
configure_file(packaging/dynamic-island.desktop.autostart.in
        "${CMAKE_CURRENT_BINARY_DIR}/dynamic-island.autostart.desktop" @ONLY)

install(FILES "${CMAKE_CURRENT_BINARY_DIR}/dynamic-island.desktop"
        DESTINATION share/applications)

# Single-instance startup uses systemd --user (dynamic-island.service).
# Do not install a duplicate XDG autostart entry.
if(CMAKE_INSTALL_PREFIX STREQUAL "$ENV{HOME}/.local")
    set(ISLAND_SYSTEMD_USER_DIR "share/systemd/user")
else()
    set(ISLAND_SYSTEMD_USER_DIR "lib/systemd/user")
endif()

install(FILES packaging/dynamic-island.service
        DESTINATION "${ISLAND_SYSTEMD_USER_DIR}")
