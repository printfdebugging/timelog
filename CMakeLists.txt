cmake_minimum_required(VERSION 3.24)
project(timelog VERSION 0.1.0 LANGUAGES CXX)

include(GNUInstallDirs)
set(BUILD_SHARED_LIBS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_COLOR_DIAGNOSTICS ON)
set(CMAKE_BUILD_WITH_INSTALL_RPATH OFF)
set(CMAKE_INSTALL_RPATH_USE_LINK_PATH ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_program(CCACHE_PROGRAM ccache)
if(CCACHE_PROGRAM)
   set(CMAKE_C_COMPILER_LAUNCHER "ccache")
   set(CMAKE_CXX_COMPILER_LAUNCHER "ccache")
endif()

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Network Qml Quick QuickControls2 QuickTest Test)
qt_standard_project_setup(REQUIRES 6.5)

# The TOML reader is one header, kept in vendor/. It is included as a system header, so the
# warnings of the code written here are not raised in it.
add_library(tomlplusplus INTERFACE)
target_include_directories(tomlplusplus SYSTEM INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/vendor)

# The sanitizers go on everything, so a bad read anywhere is caught wherever it happens. The
# warnings go on the code written here and not on the C++ that Qt generates from the QML.
add_library(timelog-sanitizers INTERFACE)
target_compile_options(timelog-sanitizers INTERFACE
   $<$<CONFIG:Debug>:-fno-omit-frame-pointer -O0>
   $<$<AND:$<CONFIG:Debug>,$<NOT:$<PLATFORM_ID:Windows>>>:-fsanitize=undefined,address>
)
target_link_options(timelog-sanitizers INTERFACE
   $<$<AND:$<CONFIG:Debug>,$<NOT:$<PLATFORM_ID:Windows>>>:-fsanitize=undefined,address>
)

add_library(timelog-flags INTERFACE)
target_link_libraries(timelog-flags INTERFACE timelog-sanitizers)
target_compile_options(timelog-flags INTERFACE
   $<$<CONFIG:Debug>:-Wall -Wextra -Wundef -Wshadow -Wpointer-arith -Wcast-align
      -Wwrite-strings -Wswitch-enum -Wconversion -Wunreachable-code -Wpedantic
      -Werror=return-type -Wno-double-promotion>
)

# Everything that can be measured without a display: the parser, the box state machine, the
# timeline layout, the month and year grids, the report and the task list.
set(CORE_SOURCES civil.cpp config.cpp files.cpp log.cpp sheet.cpp report.cpp source.cpp store.cpp tasks.cpp)
list(TRANSFORM CORE_SOURCES PREPEND source/core/)
add_library(timelog-core STATIC "${CORE_SOURCES}")
target_include_directories(timelog-core PUBLIC
   $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
   $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
target_link_libraries(timelog-core PRIVATE timelog-flags tomlplusplus)
set_property(TARGET timelog-core PROPERTY POSITION_INDEPENDENT_CODE ON)

# The one piece that reaches outside the machine. It is a library of its own so that a test can
# link it against a listener on the loopback without dragging the interface in with it.
qt_add_library(timelog-net STATIC source/net/submitter.cpp include/timelog/submitter.hpp source/net/mirror.cpp include/timelog/mirror.hpp source/net/repository.cpp include/timelog/repository.hpp)
target_include_directories(timelog-net PUBLIC
   $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
target_link_libraries(timelog-net PUBLIC Qt6::Core Qt6::Network timelog-core)
target_link_libraries(timelog-net PRIVATE timelog-flags)

# The models the interface reads. They hold no arithmetic of their own; every number in them comes
# out of timelog-core.
set(MODEL_SOURCES controller.cpp planner.cpp sheetmodel.cpp submission.cpp)
list(TRANSFORM MODEL_SOURCES PREPEND source/qml/)
set(MODEL_HEADERS controller.hpp planner.hpp sheetmodel.hpp submission.hpp)
list(TRANSFORM MODEL_HEADERS PREPEND include/timelog/)
qt_add_library(timelog-models STATIC "${MODEL_SOURCES}" "${MODEL_HEADERS}")
target_include_directories(timelog-models PUBLIC
   $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
# The registration code Qt generates for the QML types includes each header by its bare name, so
# the directory holding them has to be reachable on its own as well.
target_include_directories(timelog-models PRIVATE
   ${CMAKE_CURRENT_SOURCE_DIR}/include/timelog
)
target_link_libraries(timelog-models PUBLIC Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick)
target_link_libraries(timelog-models PRIVATE timelog-sanitizers timelog-core timelog-net)

set_source_files_properties(qml/Ink.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

# The module is written to a directory named after its URI, which is where tools that read the
# build, such as qmllint, look for it.
set(QT_QML_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/qml")
# The QML files sit in qml/, which gets a qmldir of its own. Qt before 6.8 has no such policy.
if(QT_KNOWN_POLICY_QTP0004)
   qt_policy(SET QTP0004 NEW)
endif()

qt_add_qml_module(timelog-models
   URI Timelog
   VERSION 1.0
   QML_FILES
      qml/Main.qml
      qml/Chevron.qml
      qml/ClipboardList.qml
      qml/CloudUpload.qml
      qml/Info.qml
      qml/SheetView.qml
      qml/StatsView.qml
      qml/ConfigPanel.qml
      qml/EntryBar.qml
      qml/TagField.qml
      qml/Ink.qml
      qml/ChoiceList.qml
      qml/TaskPane.qml
      qml/TaskList.qml
      qml/SourcePanel.qml
      qml/SourceMark.qml
      qml/Underline.qml
      qml/Ring.qml
)

qt_add_executable(timelog source/app/main.cpp)
target_link_libraries(timelog PRIVATE
   timelog-flags timelog-core timelog-models timelog-modelsplugin
   Qt6::Core Qt6::Gui Qt6::Quick Qt6::QuickControls2
)
# A window of its own on Windows rather than one under a console, and an application bundle on
# macOS.
set_target_properties(timelog PROPERTIES
   WIN32_EXECUTABLE TRUE
   MACOSX_BUNDLE TRUE
   MACOSX_BUNDLE_GUI_IDENTIFIER org.timelog.timelog
   MACOSX_BUNDLE_BUNDLE_NAME timelog
   MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
   MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION}
   # Qt's own template with a reason for the Local Network permission, which macOS needs before
   # it lets the ssh the window starts reach the server.
   MACOSX_BUNDLE_INFO_PLIST ${CMAKE_CURRENT_SOURCE_DIR}/tooling/Info.plist.in
)
qt_add_resources(timelog "icon" PREFIX "/" FILES timelog.png)
# The one face the window is set in travels inside it, so the page looks the same wherever it runs
# and the start never waits on a walk through every font the system has. The weights are the ones
# the page asks for, or the nearest Lilex has to them.
qt_add_resources(timelog "fonts" PREFIX "/" FILES
   fonts/LilexNerdFont-Regular.ttf
   fonts/LilexNerdFont-Bold.ttf
)

# The clock the window shows is also what the platform shows for the program before it runs.
# macOS takes it from the bundle as an .icns, made here from the PNG; Windows from the .exe, into
# which timelog.rc compiles it. Linux takes the PNG itself, beside the desktop entry.
if(APPLE)
   add_custom_command(
      OUTPUT timelog.icns
      COMMAND sips -s format icns ${CMAKE_CURRENT_SOURCE_DIR}/timelog.png --out timelog.icns
      DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/timelog.png
   )
   set_source_files_properties(${CMAKE_CURRENT_BINARY_DIR}/timelog.icns PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
   target_sources(timelog PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/timelog.icns)
   set_target_properties(timelog PROPERTIES MACOSX_BUNDLE_ICON_FILE timelog.icns)
elseif(WIN32)
   target_sources(timelog PRIVATE timelog.rc)
   target_link_libraries(timelog PRIVATE dwmapi)
endif()

enable_testing()
add_executable(timelog-tests tests/main.cpp)
target_link_libraries(timelog-tests PRIVATE timelog-flags timelog-core timelog-net Qt6::Test Qt6::Network)
target_compile_definitions(timelog-tests PRIVATE
   TIMELOG_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
)
add_test(NAME timelog-tests COMMAND timelog-tests)

# The pages of the window, each case run against a log of its own. They draw off screen, so they
# need no display either.
qt_add_executable(timelog-qmltests tests/qml/main.cpp)
target_link_libraries(timelog-qmltests PRIVATE
   timelog-flags timelog-core timelog-models timelog-modelsplugin
   Qt6::Quick Qt6::QuickControls2 Qt6::QuickTest
)
target_compile_definitions(timelog-qmltests PRIVATE
   QUICK_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/qml"
)
add_test(NAME timelog-qmltests COMMAND timelog-qmltests)
set_tests_properties(timelog-qmltests PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)

# How long the steps from a log to the stats take on ten years of it. They are not run as tests,
# since they only mean something in a release build.
add_executable(timelog-bench tests/bench/main.cpp)
target_link_libraries(timelog-bench PRIVATE timelog-flags timelog-core timelog-models Qt6::Test)

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
   set(CLANGD_COMPLETION_HEADER_INSERTION Never)
   set(CLANGD_DIAGNOSTICS_UNUSED_INCLUDES None)
   set(CLANGD_COMPILE_COMMANDS_FILE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")

   configure_file(
      ${CMAKE_CURRENT_SOURCE_DIR}/clangd.in
      ${CMAKE_CURRENT_SOURCE_DIR}/.clangd @ONLY
   )
endif()

# The window and whatever makes the platform's launcher list it are a component of their own, so
# that they can be installed somewhere other than the rest: on macOS the bundle goes where
# Spotlight looks, which is not a hidden directory such as ~/.local.
install(
   TARGETS timelog
   RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR} COMPONENT app
   BUNDLE DESTINATION . COMPONENT app
)

# Windows has no Qt of the system's to load, so the libraries and QML modules the window needs
# are copied in beside it. macOS loads Qt from Homebrew, where the build found it. Linux takes the
# Qt the distribution installs.
if(WIN32)
   qt_generate_deploy_qml_app_script(TARGET timelog OUTPUT_SCRIPT deploy)
   install(SCRIPT ${deploy} COMPONENT app)
   # Start lists what has a shortcut in the Programs folder of the user's Start Menu.
   install(CODE "
      file(TO_NATIVE_PATH \"\${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_BINDIR}/timelog.exe\" target)
      execute_process(
         COMMAND powershell.exe -NoProfile -ExecutionPolicy Bypass
            -File \"${CMAKE_CURRENT_SOURCE_DIR}/tooling/shortcut.ps1\" \"\${target}\"
         COMMAND_ERROR_IS_FATAL ANY
      )" COMPONENT app)
else()
   # The launcher finds the window through its desktop entry and runs it without the PATH of a
   # shell, which need not hold ~/.local/bin, so the entry names the binary where it is installed.
   configure_file(tooling/timelog.desktop.in timelog.desktop @ONLY)
   install(FILES ${CMAKE_CURRENT_BINARY_DIR}/timelog.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications COMPONENT app)
   install(FILES timelog.png DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/48x48/apps COMPONENT app)
endif()

install(
   FILES docs/example-config/config.toml
   DESTINATION ${CMAKE_INSTALL_DATADIR}/timelog
   COMPONENT dist
)

install(
   TARGETS timelog-core timelog-net timelog-models timelog-flags timelog-sanitizers
   EXPORT timelog-targets
   ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR} COMPONENT dev
   LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR} COMPONENT dev
   RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR} COMPONENT dev
)

install(
   DIRECTORY include/timelog
   DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
   COMPONENT dev
)
