cmake_minimum_required(VERSION 3.25)
project(vcpilot-gui VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(VCPILOT_GUI_BUILD_TESTS "Build the unit tests" OFF)

find_package(Qt6 6.8 REQUIRED COMPONENTS Core Gui Widgets Network Qml Quick QuickControls2)
qt_standard_project_setup(REQUIRES 6.8)

if(MSVC)
    add_compile_options(/W4 /utf-8 /permissive-)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Everything that does not need a window, shared with the tests.
add_library(vcpilot_gui_logic STATIC
    src/app/config_file.cpp
    src/app/config_file.hpp
    src/monitors/demo_backend.cpp
    src/monitors/device.hpp
    src/monitors/worker.hpp
    src/widgets/placement.cpp
    src/widgets/placement.hpp
    src/widgets/widget_config.cpp
    src/widgets/widget_config.hpp
)
target_include_directories(vcpilot_gui_logic PUBLIC src)
target_link_libraries(vcpilot_gui_logic PUBLIC Qt6::Core Qt6::Gui)

qt_add_executable(vcpilot-gui WIN32 src/main.cpp)
qt_add_resources(vcpilot-gui assets PREFIX "/" FILES assets/vcpilot.png)

set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
set(qml_files
    BlockEditor ButtonsBlock Card ChoiceBox Hint Icon IconButton IconPicker InputEditor InputStatus
    ItemEditor LookEditor Main MonitorCard MonitorPicker MonitorsPage PresetEditor ScrollPage SettingRow
    SettingsPage Sidebar SliderBlock TemplateButton Theme WidgetCard WidgetEditor WidgetSlider
    WidgetView WidgetWindow WidgetsPage
)
list(TRANSFORM qml_files PREPEND qml/)
list(TRANSFORM qml_files APPEND .qml)
foreach(file IN LISTS qml_files)
    get_filename_component(name ${file} NAME)
    set_source_files_properties(${file} PROPERTIES QT_RESOURCE_ALIAS ${name})
endforeach()

qt_add_qml_module(vcpilot-gui
    URI VcpilotGui
    QML_FILES ${qml_files}
    SOURCES
        src/app/app.cpp
        src/app/app.hpp
        src/app/autostart.cpp
        src/app/autostart.hpp
        src/monitors/monitor.cpp
        src/monitors/monitor.hpp
        src/monitors/monitor_service.cpp
        src/monitors/monitor_service.hpp
        src/widgets/desktop_layer.hpp
        src/widgets/widget_manager.cpp
        src/widgets/widget_manager.hpp
)
target_include_directories(vcpilot-gui PRIVATE src src/app src/monitors src/widgets)
target_compile_definitions(vcpilot-gui PRIVATE VCPILOT_GUI_VERSION="${PROJECT_VERSION}")
target_link_libraries(vcpilot-gui PRIVATE
    vcpilot_gui_logic
    Qt6::Network
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Widgets
)

if(WIN32)
    find_package(vcpilot CONFIG REQUIRED)
    target_sources(vcpilot-gui PRIVATE
        assets/vcpilot.rc
        src/monitors/libvcpilot_backend.cpp
        src/widgets/desktop_layer_windows.cpp
    )
    target_compile_definitions(vcpilot-gui PRIVATE VCPILOT_GUI_HAS_LIBVCPILOT NOMINMAX)
    target_link_libraries(vcpilot-gui PRIVATE vcpilot::vcpilot)
else()
    # libvcpilot only supports Windows. Elsewhere the app runs with simulated
    # monitors, which is enough to work on the user interface.
    target_sources(vcpilot-gui PRIVATE src/widgets/desktop_layer_other.cpp)
endif()

# Puts the program and the parts of Qt that it needs into one folder.
install(TARGETS vcpilot-gui RUNTIME DESTINATION .)
if(WIN32)
    set(QT_DEPLOY_BIN_DIR .)
    set(QT_DEPLOY_QML_DIR qml)
    set(QT_DEPLOY_PLUGINS_DIR plugins)
    qt_generate_deploy_qml_app_script(TARGET vcpilot-gui OUTPUT_SCRIPT deploy_script)
    install(SCRIPT ${deploy_script})
endif()

if(VCPILOT_GUI_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
