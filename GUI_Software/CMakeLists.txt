cmake_minimum_required(VERSION 3.16)

# Band in a Box - GUI Software
project(GUI_Software VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Qt Dependencies
find_package(Qt6 REQUIRED COMPONENTS Quick)

qt_standard_project_setup(REQUIRES 6.10)

include(GNUInstallDirs)

# Optional Imported Design Content
if(EXISTS "${CMAKE_CURRENT_LIST_DIR}/importedcontent/CMakeLists.txt")
    add_subdirectory(importedcontent)
endif()

# Create Application Target FIRST
qt_add_executable(appGUI_Software
    main.cpp
)

# QML and C++ Sources
qt_add_qml_module(appGUI_Software
    URI GUI_Software
    VERSION 1.0

    QML_FILES
        Main.qml
        HomePage.qml

    SOURCES
        channelcontroller.h
        channelcontroller.cpp
)

# Application Properties
set_target_properties(appGUI_Software PROPERTIES
    MACOSX_BUNDLE_GUI_IDENTIFIER "com.bandinabox.guisoftware"
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING
        ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

# Link Qt Libraries
target_link_libraries(appGUI_Software
    PRIVATE
        Qt6::Quick
)

# Installation
install(TARGETS appGUI_Software
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
