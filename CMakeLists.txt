cmake_minimum_required(VERSION 3.21)

# Visual Studio generators: use the newest installed Windows SDK unless one is chosen
# with -A "x64,version=<sdk>" (CMake 3.27+).
if(POLICY CMP0149)
    cmake_policy(SET CMP0149 NEW)
endif()

project(MultiMonitorTools LANGUAGES CXX)

# MSVC 19.30 = Visual Studio 2022 (v143)
set(MMT_MIN_MSVC_VERSION 1930)
set(MMT_MIN_WINDOWS_SDK "10.0.22621.0")

if(NOT WIN32)
    message(FATAL_ERROR "This project only builds on Windows.")
endif()

if(NOT MSVC OR MSVC_VERSION LESS MMT_MIN_MSVC_VERSION)
    message(FATAL_ERROR "This project requires MSVC ${MMT_MIN_MSVC_VERSION} (Visual Studio 2022, toolset v143) or newer. Found: ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
endif()

# The SDK in use: chosen by Visual Studio generators, otherwise taken from the
# developer environment (vcvars sets WindowsSDKVersion, with a trailing backslash).
if(CMAKE_VS_WINDOWS_TARGET_PLATFORM_VERSION)
    set(MMT_WINDOWS_SDK "${CMAKE_VS_WINDOWS_TARGET_PLATFORM_VERSION}")
elseif(DEFINED ENV{WindowsSDKVersion})
    string(REGEX REPLACE "[\\/]+$" "" MMT_WINDOWS_SDK "$ENV{WindowsSDKVersion}")
endif()

if(MMT_WINDOWS_SDK)
    if(MMT_WINDOWS_SDK VERSION_LESS MMT_MIN_WINDOWS_SDK)
        message(FATAL_ERROR "Windows SDK too old: ${MMT_WINDOWS_SDK}. Need at least ${MMT_MIN_WINDOWS_SDK}")
    endif()
else()
    message(WARNING "Could not tell which Windows SDK is used. It must be ${MMT_MIN_WINDOWS_SDK} or newer.")
endif()

message(STATUS "Compiler: ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}, generator: ${CMAKE_GENERATOR} ${CMAKE_VS_PLATFORM_TOOLSET}, Windows SDK: ${MMT_WINDOWS_SDK}")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake")
include(downloadQt)

set(QT_VERSION "6.9.1")

if(Qt6_DIR)
    message(STATUS "Qt6_DIR is set to: ${Qt6_DIR}")
else()
    message(STATUS "Qt6_DIR is NOT set → downloading with aqt...")

    # Download Qt. The msvc2022_64 build works with MSVC 2022 and every newer toolset.
    download_qt(
    ${QT_VERSION}
    ""
    "windows"
    "win64_msvc2022_64"
    "${CMAKE_BINARY_DIR}/Qt"
	)

    # Append the downloaded Qt to CMAKE_PREFIX_PATH
    list(APPEND CMAKE_PREFIX_PATH "${CMAKE_BINARY_DIR}/Qt/${QT_VERSION}/msvc2022_64")
    set(CMAKE_PREFIX_PATH "${CMAKE_PREFIX_PATH}" CACHE PATH "Prefix path for CMake packages" FORCE)
endif()

# Find Qt
find_package(Qt6 6.8.0 REQUIRED COMPONENTS Widgets Core Gui Concurrent)

# Enable automatic handling of Qt stuff
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

set(CMAKE_AUTOGEN_BUILD_DIR "${CMAKE_BINARY_DIR}/_autogen")
set(CMAKE_AUTOGEN_TARGETS_DIR "${CMAKE_BINARY_DIR}/_autogen")
set_property(GLOBAL PROPERTY AUTOGEN_SOURCE_GROUP "Generated Files")
set_property(GLOBAL PROPERTY AUTOMOC_SOURCE_GROUP "Generated Files")
set_property(GLOBAL PROPERTY AUTORCC_SOURCE_GROUP "Generated Files")
set_property(GLOBAL PROPERTY AUTOUIC_SOURCE_GROUP "Generated Files")
set_property(GLOBAL PROPERTY AUTOGEN_TARGETS_FOLDER "Generated Files")

# use tag as version
execute_process(
    COMMAND git describe --tags --always
    OUTPUT_VARIABLE GIT_TAG
    OUTPUT_STRIP_TRAILING_WHITESPACE
)

add_definitions(-DAPP_VERSION="${GIT_TAG}")

# --- Sources ---
set(SOURCES
    src/main.cpp
    src/MMT.cpp
    src/MMTCursorAdjust.cpp
    src/MMTKeyboardHook.cpp
    src/MMTMainWindow.cpp
    src/MMTMonitorLayoutEditor.cpp
    src/MMTScreenOverlay.cpp
    src/MMTVirtualDesktop.cpp
    src/MMTMonitorManager.cpp
    src/MMTMonitorConfigWidget.cpp
    src/MMTSettings.cpp
	src/MMTHotkeys.cpp
	src/MMTHotkeyEditor.cpp
	src/MMTTrayIconManager.cpp
)

# --- Headers ---
set(HEADERS
    src/MMT.hpp
    src/MMTVirtualDesktop.hpp
    src/MMTSettings.hpp
	src/MMTCursorAdjust.hpp
    src/MMTKeyboardHook.hpp
    src/MMTMainWindow.hpp
    src/MMTScreenOverlay.hpp
    src/MMTMonitorLayoutEditor.hpp
    src/MMTMonitorManager.hpp
    src/MMTMonitorConfigWidget.hpp
    src/MMTHotkeys.hpp
	src/MMTHotkeyEditor.hpp
	src/MMTTrayIconManager.hpp
)

# --- VirtualDesktopAPI ---
set(VIRTUALDESKTOPAPI
	src/VirtualDesktopInterface.hpp
    src/VirtualDesktopGlobals.hpp
    src/VirtualDesktop_Win11_23.hpp
    src/VirtualDesktop_Win11_23H2.hpp
	src/VirtualDesktopInterface.cpp
)

# --- Resources ---
set(RESOURCES
    src/MMT.rc
)
qt_add_resources(RESOURCES src/MultiMonitorTools.qrc)

# Define executable
add_executable(${PROJECT_NAME}
    ${SOURCES}
    ${HEADERS}
    ${VIRTUALDESKTOPAPI}
    ${RESOURCES}
)
add_compile_definitions(UNICODE _UNICODE)

# Link Qt
target_link_libraries(${PROJECT_NAME} PRIVATE Qt6::Widgets Qt6::Core Qt6::Gui Qt6::Concurrent)

# Link extra Windows system libraries
target_link_libraries(${PROJECT_NAME} PRIVATE SetupAPI WindowsApp)

# Mark it as a GUI app (Windows subsystem, no console)
set_target_properties(${PROJECT_NAME} PROPERTIES
    WIN32_EXECUTABLE ON
)

# --- Organize files in Visual Studio Solution Explorer ---
source_group("Source Files" FILES ${SOURCES})
source_group("Header Files" FILES ${HEADERS})
source_group("VirtualDesktopWinApi" FILES ${VIRTUALDESKTOPAPI})
source_group("Resources" FILES ${RESOURCES})

# Put the target into a solution folder
set_target_properties(${PROJECT_NAME} PROPERTIES FOLDER "Apps")

#--- Qt deployment (windeployqt) ---
# --no-compiler-runtime: windeployqt would only copy the vc_redist.x64.exe installer, and
# only when VCINSTALLDIR is set. The runtime DLLs are copied by the step below instead.
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND "${Qt6_DIR}/../../../bin/windeployqt.exe"
            --no-translations
            --no-compiler-runtime
			--no-opengl-sw
			--no-system-dxc-compiler
			--no-system-d3d-compiler
			--no-network
            "$<TARGET_FILE:${PROJECT_NAME}>"
    COMMENT "Deploying Qt runtime..."
)

#--- Visual C++ runtime DLLs (msvcp140.dll, vcruntime140.dll, ...) ---
# Copied next to the exe so it starts without the VC++ redistributable installed.
# The module finds the DLLs of the toolset in use; the SKIP flag stops it from adding install() rules.
set(CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS_SKIP ON)
include(InstallRequiredSystemLibraries)

if(CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS)
    message(STATUS "VC runtime DLLs: ${CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS}")
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS} "$<TARGET_FILE_DIR:${PROJECT_NAME}>"
        COMMENT "Copying Visual C++ runtime..."
    )
else()
    message(WARNING "Visual C++ runtime DLLs not found: users will need the VC++ redistributable installed. A newer CMake may know this toolset.")
endif()
