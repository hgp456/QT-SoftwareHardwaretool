cmake_minimum_required(VERSION 3.21)

project(EmbeddedDesignTool VERSION 0.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(EMBEDDED_TOOL_BUILD_GUI "Build the Qt desktop application" ON)
option(EMBEDDED_CORE_NO_FILE_IO "Disable std::ifstream input parsing in the portable core" OFF)

set(EMBEDDED_CORE_SOURCES
    core/src/algorithm_runner.cpp
    core/src/eshc.cpp
    core/src/gchs_hspa.cpp
    core/src/haspa.cpp
    core/src/haspa_ahg.cpp
    core/src/haspa_criticalpath.cpp
    core/src/haspa_hg.cpp
    core/src/haspa_hga.cpp
    core/src/hspa_ga.cpp
    core/src/kl.cpp
    core/src/mmm.cpp
    core/src/muppa.cpp
    core/src/taspa.cpp
    core/src/taskset.cpp
)

# Portable algorithm library: no Qt, no Boost, no Python.
add_library(embedded_core STATIC ${EMBEDDED_CORE_SOURCES})
target_include_directories(embedded_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/core/include)
target_compile_features(embedded_core PUBLIC cxx_std_17)

if(EMBEDDED_CORE_NO_FILE_IO)
    target_compile_definitions(embedded_core PUBLIC EMBEDDED_CORE_NO_FILE_IO)
endif()

if(MSVC)
    target_compile_options(embedded_core PRIVATE /W3 /permissive-)
else()
    target_compile_options(embedded_core PRIVATE -Wall -Wextra)
endif()

# Headless executable for embedded / CI use.
add_executable(core_cli core/src/cli_main.cpp)
target_link_libraries(core_cli PRIVATE embedded_core)

if(EMBEDDED_TOOL_BUILD_GUI)
    find_package(Qt6 6.4 REQUIRED COMPONENTS Widgets Svg SvgWidgets Help)
    set(CMAKE_AUTOMOC ON)
    set(CMAKE_AUTORCC ON)
    qt_standard_project_setup()

    set(EMBEDDED_GUI_SOURCES
        ui/main.cpp
        ui/mainwindow.cpp
        ui/mainwindow.h
        ui/algorithmpage.cpp
        ui/algorithmpage.h
        ui/circuitbackdrop.cpp
        ui/circuitbackdrop.h
        ui/theme.h
        ui/taskinputpanel.cpp
        ui/taskinputpanel.h
        ui/resultview.cpp
        ui/resultview.h
        ui/resultdata.cpp
        ui/resultdata.h
        ui/resultsummary.cpp
        ui/resultsummary.h
        ui/svggraphview.cpp
        ui/svggraphview.h
        ui/ganttchartwidget.cpp
        ui/ganttchartwidget.h
        ui/graphvizhelper.cpp
        ui/graphvizhelper.h
        ui/helpdialog.cpp
        ui/helpdialog.h
        ui/smoketest.cpp
        ui/smoketest.h
        resources/resources.qrc
    )

    qt_add_executable(embedded_design_tool ${EMBEDDED_GUI_SOURCES})
    target_link_libraries(embedded_design_tool PRIVATE
        embedded_core
        Qt6::Widgets
        Qt6::Svg
        Qt6::SvgWidgets
        Qt6::Help
    )

    if(WIN32)
        target_sources(embedded_design_tool PRIVATE logo.rc)
    endif()

    set_target_properties(embedded_design_tool PROPERTIES
        WIN32_EXECUTABLE TRUE
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_GUI_IDENTIFIER "edu.ecnu.embedded.design.tool"
        MACOSX_BUNDLE_BUNDLE_NAME "智能嵌入式系统课程工具"
        MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
        MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    )

    install(TARGETS embedded_design_tool
        BUNDLE DESTINATION .
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )
endif()

install(TARGETS embedded_core core_cli
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

include(CTest)
if(BUILD_TESTING)
    add_test(NAME core_smoke
        COMMAND core_cli --smoke-test --samples ${CMAKE_CURRENT_SOURCE_DIR}/resources/samples)

    if(EMBEDDED_TOOL_BUILD_GUI)
        add_test(NAME gui_smoke COMMAND embedded_design_tool --smoke-test)
        set_tests_properties(gui_smoke PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
        )

        add_test(NAME help_smoke COMMAND embedded_design_tool --help-smoke)
        set_tests_properties(help_smoke PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
        )

        add_test(NAME ui_smoke COMMAND embedded_design_tool --ui-smoke)
        set_tests_properties(ui_smoke PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
        )
    endif()
endif()
