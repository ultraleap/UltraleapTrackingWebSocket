cmake_minimum_required(VERSION 3.16.3)
project("LeapWS" VERSION 0.1.0 DESCRIPTION "Transmit hand data through a WebSocket" LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Enforce out-of-source build
if (CMAKE_BINARY_DIR STREQUAL CMAKE_SOURCE_DIR)
    message(FATAL_ERROR "Build in a separate directory.")
endif ()

# --- 1. Local libwebsockets (Submodule) ---

include(ExternalProject)

set(LWS_CUSTOM_ROOT "${CMAKE_CURRENT_BINARY_DIR}/libwebsockets/install")
include_directories("${LWS_CUSTOM_ROOT}/include")

ExternalProject_Add(
    ext_libwebsockets
    SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/libwebsockets
    PREFIX ${CMAKE_CURRENT_BINARY_DIR}/libwebsockets
    CMAKE_ARGS
        -DCMAKE_INSTALL_PREFIX=${LWS_CUSTOM_ROOT}
        -DLWS_WITH_SSL=OFF
        -DCMAKE_OSX_ARCHITECTURES=${CMAKE_OSX_ARCHITECTURES}
        # By default libwebsockets builds both static and shared libraries
    BUILD_COMMAND ${CMAKE_COMMAND} --build <BINARY_DIR> --config Release
    INSTALL_COMMAND ${CMAKE_COMMAND} --install <BINARY_DIR> --config Release
)

# Since the library doesn't exist during CMake configuration, we set the path manually
# We expect libwebsockets to output a dynamic library (.dylib) to match previous behavior
set(LIBWEBSOCKETS_LIB "${LWS_CUSTOM_ROOT}/lib/libwebsockets.dylib")

# --- 2. Find Leap SDK (macOS only) ---
set(ULTRALEAP_ROOT "/Applications/Ultraleap Hand Tracking.app/Contents/LeapSDK")
include_directories("${ULTRALEAP_ROOT}/include")
find_library(LEAPC_LIB NAMES libLeapC.dylib LeapC PATHS "${ULTRALEAP_ROOT}/lib" NO_DEFAULT_PATH)
if (NOT LEAPC_LIB)
    message(FATAL_ERROR "libLeapC.dylib not found.")
endif ()

# --- 3. Threads ---
find_package(Threads REQUIRED)

# --- 4. Build libUtils ---
add_library(libUtils OBJECT utils.cpp)
target_link_libraries(libUtils PUBLIC "${LEAPC_LIB}")
target_include_directories(libUtils PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# --- 5. Build Executable ---
add_executable(Ultraleap-Tracking-Websocket MACOSX_BUNDLE main.mm server.cpp assets/icon.icns)
add_dependencies(Ultraleap-Tracking-Websocket ext_libwebsockets)
target_link_libraries(Ultraleap-Tracking-Websocket PUBLIC libUtils Threads::Threads "${LIBWEBSOCKETS_LIB}" "${LEAPC_LIB}")

set_source_files_properties(assets/icon.icns PROPERTIES MACOSX_PACKAGE_LOCATION "Resources")

if(APPLE)
    # main.mm is automatically compiled as Objective-C++
    target_link_libraries(Ultraleap-Tracking-Websocket PUBLIC "-framework AppKit" "-framework CoreFoundation")
endif()

# Configure App Bundle properties
set_target_properties(Ultraleap-Tracking-Websocket PROPERTIES
    MACOSX_BUNDLE_BUNDLE_NAME "Ultraleap Tracking Websocket"
    MACOSX_BUNDLE_GUI_IDENTIFIER "com.janetingley.ultraleaptrackingwebsocket"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
    MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
    MACOSX_BUNDLE_ICON_FILE "icon.icns"
)

# --- 6. Bundle Libraries ---
set_target_properties(Ultraleap-Tracking-Websocket PROPERTIES
    INSTALL_RPATH "@loader_path"
    BUILD_RPATH "@loader_path"
    SKIP_BUILD_RPATH FALSE
    BUILD_WITH_INSTALL_RPATH TRUE
)

option(BUILD_DMG "Build macOS DMG package" ON)

# 6a: Bundle libLeapC
add_custom_command(TARGET Ultraleap-Tracking-Websocket POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy "${LEAPC_LIB}" $<TARGET_FILE_DIR:Ultraleap-Tracking-Websocket>
    COMMAND install_name_tool -change "@rpath/libLeapC.6.dylib" "@loader_path/libLeapC.dylib" $<TARGET_FILE:Ultraleap-Tracking-Websocket>
    COMMENT "Bundling libLeapC.dylib"
)

# 6b: Bundle libwebsockets
add_custom_command(TARGET Ultraleap-Tracking-Websocket POST_BUILD
    COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/bundling_helper.sh
        $<TARGET_FILE:Ultraleap-Tracking-Websocket>
        "${LIBWEBSOCKETS_LIB}"
    COMMENT "Bundling libwebsockets"
)

# 7: Build DMG
if(BUILD_DMG AND APPLE)
    add_custom_command(TARGET Ultraleap-Tracking-Websocket POST_BUILD
        COMMAND hdiutil create -volname "Ultraleap Tracking WebSocket" -srcfolder "$<TARGET_FILE_DIR:Ultraleap-Tracking-Websocket>/../.." -ov -format UDZO "${CMAKE_CURRENT_BINARY_DIR}/UltraleapTrackingWebSocket.dmg"
        COMMENT "Building DMG package"
    )
endif()
