cmake_minimum_required(VERSION 3.16)
project(BIBBackendTests LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(Qt6 REQUIRED COMPONENTS Core)

qt_add_executable(preset_smoke_test
    preset_smoke_test.cpp
    ../backend/PresetManager.cpp
    ../backend/PresetManager.h
    ../backend/ChannelConfig.h
)
target_include_directories(preset_smoke_test PRIVATE ../backend)
target_link_libraries(preset_smoke_test PRIVATE Qt6::Core)

qt_add_executable(config_smoke_test
    config_smoke_test.cpp
    ../backend/ConfigManager.cpp
    ../backend/ConfigManager.h
    ../backend/ChannelConfig.h
)
target_include_directories(config_smoke_test PRIVATE ../backend)
target_link_libraries(config_smoke_test PRIVATE Qt6::Core)

qt_add_executable(preset_edit_test
    preset_edit_test.cpp
    ../backend/PresetManager.cpp
    ../backend/PresetManager.h
    ../backend/ChannelConfig.h
)
target_include_directories(preset_edit_test PRIVATE ../backend)
target_link_libraries(preset_edit_test PRIVATE Qt6::Core)
