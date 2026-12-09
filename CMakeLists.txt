cmake_minimum_required(VERSION 3.10)
project(vlc-discordrpc-plugin C)
project(vlc-discordrpc-plugin VERSION 1.2.2)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

file(GLOB SOURCES "src/*.c")

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Release" CACHE STRING "Build type" FORCE)
endif()

message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")

configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/src/version.h.in"
    "${CMAKE_CURRENT_BINARY_DIR}/src/version.h"
    @ONLY
)

include_directories("${CMAKE_CURRENT_BINARY_DIR}/src")

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_compile_options(-Wall -Wextra -g -O0)
else()
    add_compile_options(-Wall -Wextra -O2 -DNDEBUG)
endif()

if(WIN32)
    message(STATUS "Configuring for Windows...")

    find_package(PkgConfig REQUIRED)

    pkg_check_modules(VLC vlc-plugin IMPORTED_TARGET)
    pkg_check_modules(CURL libcurl IMPORTED_TARGET)

    if(NOT VLC_FOUND)
        message(FATAL_ERROR 
            " ERROR: 'vlc-plugin' module not found.\n"
            " Please install: pacman -S mingw-w64-ucrt-x86_64-vlc\n"
        )
    endif()

    set(PKG_CONFIG_USE_STATIC_LIBS ON)
    pkg_check_modules(CURL REQUIRED libcurl)
    set(PKG_CONFIG_USE_STATIC_LIBS OFF)

    if(NOT CURL_FOUND)
        message(FATAL_ERROR 
            " ERROR: 'libcurl' module not found.\n"
            " Please install: pacman -S mingw-w64-ucrt-x86_64-curl\n"
        )
    endif()

    set(RESOURCE_FILE "src/resources.rc")

    add_library(discordrpc_plugin SHARED ${SOURCES} ${RESOURCE_FILE})

    target_compile_definitions(discordrpc_plugin PRIVATE 
        poll=WSAPoll 
        pollfd=WSAPOLLFD
        _WIN32_WINNT=0x0600
        CURL_STATICLIB
    )

    target_compile_options(discordrpc_plugin PRIVATE -include winsock2.h)

    set_target_properties(discordrpc_plugin PROPERTIES 
        PREFIX "lib"
        SUFFIX ".dll"
    )
    
    target_link_directories(discordrpc_plugin PRIVATE ${CURL_STATIC_LIBRARY_DIRS})
    target_link_libraries(discordrpc_plugin PRIVATE 
        PkgConfig::VLC 
        -Wl,-Bstatic ${CURL_STATIC_LIBRARIES} -Wl,-Bdynamic
    )

    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        target_link_options(discordrpc_plugin PRIVATE -Wl,-s)
    endif()

    get_filename_component(VLC_INSTALL_DIR 
        "[HKEY_LOCAL_MACHINE\\SOFTWARE\\VideoLAN\\VLC;InstallDir]" 
        ABSOLUTE
    )

    file(TO_CMAKE_PATH "${VLC_INSTALL_DIR}/plugins/misc" VLC_PLUGIN_DIR)

    if(NOT VLC_INSTALL_DIR STREQUAL "" AND EXISTS "${VLC_INSTALL_DIR}")
        install(TARGETS discordrpc_plugin 
            RUNTIME DESTINATION "${VLC_PLUGIN_DIR}"
        )

        message(STATUS "Plugin installed to ${VLC_PLUGIN_DIR}/libdiscordrpc_plugin.dll")
    else()
        message(WARNING "VLC installation directory not found. Please install the plugin manually.")
    endif()
elseif (APPLE)
    message(STATUS "Configuring for MacOS...")

    find_package(PkgConfig REQUIRED)

    pkg_check_modules(VLC REQUIRED libvlc IMPORTED_TARGET)
    pkg_check_modules(CURL REQUIRED libcurl IMPORTED_TARGET)

    add_library(discordrpc_plugin SHARED ${SOURCES})

    set_target_properties(discordrpc_plugin PROPERTIES 
        PREFIX "lib"
        SUFFIX ".dylib"
    )

    target_link_libraries(discordrpc_plugin PRIVATE 
        PkgConfig::VLC
        PkgConfig::CURL
    )

    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        set(CMAKE_SKIP_INSTALL_RPATH OFF)
        set(CMAKE_INSTALL_RPATH_USE_LINK_PATH ON)
    endif()

    pkg_get_variable(VLC_PLUGIN_DIR libvlc pluginsdir)

    if(VLC_PLUGIN_DIR)
        message(STATUS "VLC Plugins directory found at: ${VLC_PLUGIN_DIR}")
        install(TARGETS discordrpc_plugin 
            LIBRARY DESTINATION "${VLC_PLUGIN_DIR}/misc"
        )

        message(STATUS "Plugin installed to ${VLC_PLUGIN_DIR}/misc/libdiscordrpc_plugin.dylib")
    else()
        message(WARNING "VLC installation directory not found. Please install the plugin manually.")
    endif()
elseif (UNIX)
    message(STATUS "Configuring for Linux...")
    
    find_package(PkgConfig REQUIRED)

    pkg_check_modules(VLC vlc-plugin IMPORTED_TARGET)
    pkg_check_modules(CURL libcurl IMPORTED_TARGET)

    if(NOT VLC_FOUND)
        message(FATAL_ERROR 
            " ERROR: 'vlc-plugin' module not found.\n"
            " For Ubuntu/Debian, please install: sudo apt install libvlccore-dev\n"
            " For Fedora, please install: sudo dnf install vlc-devel"
        )
    endif()

    if(NOT CURL_FOUND)
        message(FATAL_ERROR 
            " ERROR: 'libcurl' module not found.\n"
            " For Ubuntu/Debian, please install: sudo apt install libcurl4-openssl-dev\n"
            " For Fedora, please install: sudo dnf install libcurl-devel"
        )
    endif()

    add_library(discordrpc_plugin SHARED ${SOURCES})

    set_target_properties(discordrpc_plugin PROPERTIES 
        PREFIX "lib"
        SUFFIX ".so"
    )
    
    target_link_libraries(discordrpc_plugin PRIVATE
        PkgConfig::VLC
        PkgConfig::CURL
    )

    set_target_properties(discordrpc_plugin PROPERTIES POSITION_INDEPENDENT_CODE ON)

    pkg_get_variable(VLC_PLUGIN_DIR vlc-plugin pluginsdir)

    if(VLC_PLUGIN_DIR AND EXISTS "${VLC_PLUGIN_DIR}")
        install(TARGETS discordrpc_plugin 
            LIBRARY DESTINATION "${VLC_PLUGIN_DIR}/misc"
        )

        message(STATUS "Plugin installed to ${VLC_PLUGIN_DIR}/misc/libdiscordrpc_plugin.so")
    else()
        message(WARNING "VLC installation directory not found. Please install the plugin manually.")
    endif()
else ()
    message(FATAL_ERROR "Unsupported platform ${CMAKE_SYSTEM_NAME}")
endif()