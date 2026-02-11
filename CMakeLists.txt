cmake_minimum_required(VERSION 3.26)
project(CodeLearnEngine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(APP_ENABLE_NETWORK_TIMEOUTS "Enable network transfer timeouts" OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2 Network)
find_package(Qt6Keychain CONFIG QUIET)
if (Qt6Keychain_FOUND AND TARGET Qt6Keychain::Qt6Keychain)
    set(KEYCHAIN_TARGET Qt6Keychain::Qt6Keychain)
else ()
    find_package(QtKeychain CONFIG QUIET)
    if (QtKeychain_FOUND) 
        if (TARGET QtKeychain::QtKeychain)
            set(KEYCHAIN_TARGET QtKeychain::QtKeychain)
        elseif (TARGET QtKeychain::qtkeychain)
            set(KEYCHAIN_TARGET QtKeychain::qtkeychain)
        endif ()
    endif ()
endif ()

if (NOT KEYCHAIN_TARGET)
    find_package(PkgConfig QUIET)
    if (PkgConfig_FOUND)
        pkg_check_modules(QTKEYCHAIN QUIET IMPORTED_TARGET qt6keychain)
        if (NOT QTKEYCHAIN_FOUND)
            pkg_check_modules(QTKEYCHAIN QUIET IMPORTED_TARGET qtkeychain)
        endif ()
        if (QTKEYCHAIN_FOUND AND TARGET PkgConfig::QTKEYCHAIN)
            set(KEYCHAIN_TARGET PkgConfig::QTKEYCHAIN)
        endif ()
    endif ()
endif ()

if (NOT KEYCHAIN_TARGET)
    message(FATAL_ERROR
            "QtKeychain was not found. Install it first (e.g. on macOS: 'brew install qtkeychain') "
            "and ensure CMake can find it via CMAKE_PREFIX_PATH or PKG_CONFIG_PATH.")
endif ()

if (POLICY QTP0001)
    qt_policy(SET QTP0001 NEW)
endif ()
if (POLICY QTP0004)
    qt_policy(SET QTP0004 NEW)
endif ()

qt_standard_project_setup()

set(CODELEARNENGINE_SOURCES
        src/app/main.cpp
        src/domain/Types.cpp
        src/domain/PromptBuilder.cpp
        src/domain/ReviewScoringPolicy.cpp
        src/infrastructure/ProviderParsers.cpp
        src/infrastructure/ProviderClient.cpp
        src/infrastructure/ModelDiscoveryService.cpp
        src/infrastructure/SettingsRepository.cpp
        src/presentation/SettingsController.cpp
        src/presentation/AppController.cpp
        src/presentation/ReviewController.cpp
        include/domain/Types.h
        include/domain/PromptBuilder.h
        include/domain/ReviewScoringPolicy.h
        include/infrastructure/ProviderParsers.h
        include/infrastructure/ProviderClient.h
        include/infrastructure/ModelDiscoveryService.h
        include/infrastructure/SettingsRepository.h
        include/presentation/SettingsController.h
        include/presentation/AppController.h
        include/presentation/ReviewController.h
)

if (WIN32 AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/resources/platform/windows/app_icon.rc")
    list(APPEND CODELEARNENGINE_SOURCES resources/platform/windows/app_icon.rc)
endif ()

qt_add_executable(CodeLearnEngine ${CODELEARNENGINE_SOURCES})

if (APP_ENABLE_NETWORK_TIMEOUTS)
    target_compile_definitions(CodeLearnEngine PRIVATE APP_ENABLE_NETWORK_TIMEOUTS)
endif ()

target_include_directories(CodeLearnEngine
        PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

set_target_properties(CodeLearnEngine PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
if (APPLE)
    set(APP_ICON_MAC "${CMAKE_CURRENT_SOURCE_DIR}/resources/platform/macos/app_icon.icns")
    set_target_properties(CodeLearnEngine PROPERTIES
            MACOSX_BUNDLE TRUE
    )
    if (EXISTS "${APP_ICON_MAC}")
        target_sources(CodeLearnEngine PRIVATE "${APP_ICON_MAC}")
        set_source_files_properties("${APP_ICON_MAC}" PROPERTIES
                MACOSX_PACKAGE_LOCATION "Resources")
        set_target_properties(CodeLearnEngine PROPERTIES
                MACOSX_BUNDLE_ICON_FILE "app_icon.icns")
    else ()
        message(WARNING "macOS icon not found at resources/platform/macos/app_icon.icns; bundle uses default icon.")
    endif ()
endif ()

qt_add_qml_module(CodeLearnEngine
        URI CodeLearnEngine
        VERSION 1.0
        RESOURCE_PREFIX /qt/qml
        QML_FILES
        qml/screens/MainWindow.qml
        qml/screens/SettingsWindow.qml
        qml/screens/CheckWindow.qml
        qml/theme/Colors.qml
        qml/theme/Typography.qml
        IMPORTS
        QtQuick.Controls
        RESOURCES
        assets/icons/zahnrad.svg
        assets/icons/close_panel.svg
)

target_link_libraries(CodeLearnEngine
        PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::Qml
        Qt6::Quick
        Qt6::QuickControls2
        Qt6::Network
        ${KEYCHAIN_TARGET}
)

include(CTest)
if (BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    add_subdirectory(tests)
endif ()
