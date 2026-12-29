cmake_minimum_required(VERSION 3.20)
project(jimdroid LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Rolling release version: yymmdd-<6commitcode>
string(TIMESTAMP JIMDROID_BUILD_DATE "%y%m%d" UTC)
execute_process(
    COMMAND git rev-parse --short=6 HEAD
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    OUTPUT_VARIABLE JIMDROID_GIT_HASH
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET
)
if(NOT JIMDROID_GIT_HASH)
    set(JIMDROID_GIT_HASH "nogit0")
endif()
set(JIMDROID_VERSION "${JIMDROID_BUILD_DATE}-${JIMDROID_GIT_HASH}")

option(JIMDROID_ENABLE_LXC "Enable LXC container backend" ON)
option(JIMDROID_ENABLE_NSPAWN "Enable systemd-nspawn backend (systemd hosts only)" ON)
option(JIMDROID_ENABLE_COMPAT "Enable ATL/Winedroid compatibility layer backend" ON)
option(JIMDROID_ENABLE_WEBUI "Enable embedded HTTP/WebSocket + WebRTC server" ON)
option(JIMDROID_ENABLE_GTK "Enable GTK4/libadwaita frontend" OFF)
option(JIMDROID_ENABLE_QT "Enable Qt6/QML frontend" OFF)
option(JIMDROID_BUILD_TESTS "Build unit tests" ON)
set(JIMDROID_MINDER_INCLUDE_DIR "/home/jimedrand/Git/minder/include" CACHE PATH "Path to Minder UAPI headers")

find_package(Threads REQUIRED)
find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(DBUS IMPORTED_TARGET dbus-1)
endif()

add_library(jimdroid_core STATIC
    src/binder/binder_detector.cpp
    src/binder/binder_allocator.cpp
    src/binder/binder_parcel.cpp
    src/binder/binder_client.cpp
    src/binder/service_manager.cpp
    src/binder/host_services.cpp
    src/binder/host_service_dispatcher.cpp
    src/binder/binder_server.cpp
    src/adb/adb_bridge.cpp
    src/adb/adb_registrar.cpp
    src/config/config.cpp
    src/config/props_gen.cpp
    src/images/image_provider.cpp
    src/images/image_store.cpp
    src/images/image_manifest.cpp
    src/images/snapshot_manager.cpp
    src/images/ota_downloader.cpp
    src/images/rootfs_mount.cpp
    src/images/extras_manager.cpp
    src/daemon/proc.cpp
    src/daemon/backend_registry.cpp
    src/daemon/doctor.cpp
    src/daemon/dbus_compat.cpp
    src/daemon/upgrader.cpp
    src/daemon/frame_timing.cpp
    src/daemon/hwc_layer.cpp
    src/daemon/audio_protocol.cpp
    src/daemon/gamepad_input.cpp
    src/daemon/session_manager.cpp
    src/daemon/sleep_inhibitor.cpp
    src/daemon/cpu_placement.cpp
    src/daemon/window_policy.cpp
    src/daemon/device_protocol.cpp
    src/daemon/net_manager.cpp
    src/daemon/net_proto.cpp
    src/daemon/dns_server.cpp
    src/daemon/dhcp_server.cpp
    src/daemon/wifi_bridge.cpp
    src/daemon/nested_container.cpp
    src/daemon/rate_limiter.cpp
    src/daemon/boot_coordinator.cpp
    src/daemon/notification_bridge.cpp
    src/daemon/clipboard_bridge.cpp
    src/daemon/hardware_bridges.cpp
    src/daemon/nvidia_support.cpp
    src/daemon/host_probe.cpp
    src/daemon/init_services.cpp
    src/daemon/seccomp_filter.cpp
    src/daemon/desktop_entry.cpp
    src/daemon/control_server.cpp
)
if(JIMDROID_ENABLE_LXC)
    target_sources(jimdroid_core PRIVATE
        src/backends/lxc/lxc_backend.cpp
        src/backends/lxc/docker_coexist.cpp
    )
endif()
if(JIMDROID_ENABLE_NSPAWN)
    target_sources(jimdroid_core PRIVATE src/backends/nspawn/nspawn_backend.cpp)
endif()
if(JIMDROID_ENABLE_COMPAT)
    target_sources(jimdroid_core PRIVATE
        src/backends/compat/compat_backend.cpp
        src/backends/compat/compat_prefix.cpp
        src/backends/compat/compat_runner.cpp
        src/backends/compat/bionic_shim.cpp
        src/backends/compat/bionic_runtime.cpp
        src/backends/compat/apk_inspector.cpp
        src/backends/compat/elf_scanner.cpp
    )
endif()
if(JIMDROID_ENABLE_WEBUI)
    target_sources(jimdroid_core PRIVATE src/web/web_server.cpp)
endif()

target_include_directories(jimdroid_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)
if(EXISTS "${JIMDROID_MINDER_INCLUDE_DIR}/minder_uapi.h")
    target_include_directories(jimdroid_core PUBLIC "${JIMDROID_MINDER_INCLUDE_DIR}")
    message(STATUS "  Minder UAPI  : FOUND (${JIMDROID_MINDER_INCLUDE_DIR})")
else()
    message(STATUS "  Minder UAPI  : not found (fallback mode)")
endif()
target_link_libraries(jimdroid_core PUBLIC Threads::Threads ${CMAKE_DL_LIBS})
if(DBUS_FOUND)
    target_link_libraries(jimdroid_core PUBLIC PkgConfig::DBUS)
    target_compile_definitions(jimdroid_core PRIVATE JIMDROID_HAS_DBUS=1)
    message(STATUS "  D-Bus (libdbus): FOUND (${DBUS_VERSION})")
else()
    target_compile_definitions(jimdroid_core PRIVATE JIMDROID_HAS_DBUS=0)
    message(STATUS "  D-Bus (libdbus): not found (socket probe fallback)")
endif()
target_compile_options(jimdroid_core PRIVATE -Wall -Wextra -Wpedantic)
target_compile_definitions(jimdroid_core PUBLIC JIMDROID_VERSION="${JIMDROID_VERSION}")

add_executable(jimdroidd src/daemon/main.cpp)
target_link_libraries(jimdroidd PRIVATE jimdroid_core)

add_executable(jimdroid src/cli/main.cpp)
target_link_libraries(jimdroid PRIVATE jimdroid_core)

add_executable(jimdroid-tui src/gui/tui/main.cpp)
target_link_libraries(jimdroid-tui PRIVATE jimdroid_core)

if(JIMDROID_ENABLE_GTK)
    if(PkgConfig_FOUND)
        pkg_check_modules(ADWAITA IMPORTED_TARGET libadwaita-1 gtk4)
        if(ADWAITA_FOUND)
            add_executable(jimdroid-gtk src/gui/gtk/main.cpp)
            target_link_libraries(jimdroid-gtk PRIVATE jimdroid_core PkgConfig::ADWAITA)
            message(STATUS "  GTK4/Adw GUI : ENABLED (libadwaita ${ADWAITA_libadwaita-1_VERSION})")
        else()
            message(WARNING "JIMDROID_ENABLE_GTK=ON but gtk4/libadwaita-1 was not found")
        endif()
    endif()
endif()

if(JIMDROID_ENABLE_QT)
    find_package(Qt6 COMPONENTS Widgets QUIET)
    if(Qt6Widgets_FOUND)
        add_executable(jimdroid-gui src/gui/qt/main.cpp)
        target_link_libraries(jimdroid-gui PRIVATE jimdroid_core Qt6::Widgets)
        message(STATUS "  Qt6 GUI      : ENABLED (Qt ${Qt6Widgets_VERSION})")
    else()
        message(WARNING "JIMDROID_ENABLE_QT=ON but Qt6Widgets was not found")
    endif()
endif()

if(JIMDROID_BUILD_TESTS)
    enable_testing()
    add_executable(test_jimdroid tests/test_jimdroid.cpp)
    target_link_libraries(test_jimdroid PRIVATE jimdroid_core)
    add_test(NAME jimdroid_unit_tests COMMAND test_jimdroid)
endif()

message(STATUS "Jimdroid configured:")
message(STATUS "  Version      : ${JIMDROID_VERSION}")
message(STATUS "  C++ Standard : C++${CMAKE_CXX_STANDARD}")
message(STATUS "  LXC backend  : ${JIMDROID_ENABLE_LXC}")
message(STATUS "  nspawn       : ${JIMDROID_ENABLE_NSPAWN}")
message(STATUS "  compat       : ${JIMDROID_ENABLE_COMPAT}")
message(STATUS "  WebUI        : ${JIMDROID_ENABLE_WEBUI}")
message(STATUS "  GTK4 / Qt6   : ${JIMDROID_ENABLE_GTK} / ${JIMDROID_ENABLE_QT}")
