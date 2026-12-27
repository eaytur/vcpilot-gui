find_package(Qt6 6.8 REQUIRED COMPONENTS Test)

foreach(name IN ITEMS placement_test widget_config_test config_file_test monitor_test)
    qt_add_executable(${name} ${name}.cpp)
    target_link_libraries(${name} PRIVATE vcpilot_gui_logic Qt6::Qml Qt6::Test)
    add_test(NAME ${name} COMMAND ${name})
    if(WIN32)
        # The tests need the Qt libraries.
        set_property(TEST ${name} PROPERTY ENVIRONMENT_MODIFICATION
            "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
    endif()
endforeach()
target_sources(monitor_test PRIVATE
    ${PROJECT_SOURCE_DIR}/src/monitors/monitor.cpp
    ${PROJECT_SOURCE_DIR}/src/monitors/monitor.hpp
)
