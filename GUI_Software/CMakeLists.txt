cmake_minimum_required(VERSION 3.16)

# Band in a Box - GUI Software
project(GUI_Software VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Core Quick)
qt_standard_project_setup(REQUIRES 6.10)
include(GNUInstallDirs)

# Keep this existing optional import unchanged.
if(EXISTS "${CMAKE_CURRENT_LIST_DIR}/importedcontent/CMakeLists.txt")
    add_subdirectory(importedcontent)
endif()

qt_add_executable(appGUI_Software
    main.cpp
)

qt_add_qml_module(appGUI_Software
    URI GUI_Software
    VERSION 1.0

    QML_FILES
        Main.qml
        HomePage.qml
        ChannelsPage.qml
        ChannelDetail.qml
        PresetsPage.qml
        BandPresetDetail.qml
        MixerPage.qml

    SOURCES
        channelcontroller.h
        channelcontroller.cpp
        backend/ChannelConfig.h
        backend/PresetManager.h
        backend/PresetManager.cpp
        backend/ConfigManager.h
        backend/ConfigManager.cpp
        backend/AppController.h
        backend/AppController.cpp
)

set_target_properties(appGUI_Software PROPERTIES
    MACOSX_BUNDLE_GUI_IDENTIFIER "com.bandinabox.guisoftware"
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING
        ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

target_link_libraries(appGUI_Software
    PRIVATE
        Qt6::Core
        Qt6::Quick
)

install(TARGETS appGUI_Software
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
