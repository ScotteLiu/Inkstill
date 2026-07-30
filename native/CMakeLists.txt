cmake_minimum_required(VERSION 3.28)

project(
  InkstillNative
  VERSION 0.1.0
  DESCRIPTION "A fast, calm, local-first Markdown workspace"
  LANGUAGES CXX
)

include(GNUInstallDirs)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 6.8.3 REQUIRED COMPONENTS Concurrent Core Gui Quick QuickControls2 Test)
qt_standard_project_setup(REQUIRES 6.8)

qt_add_library(inkstill_core STATIC
  src/core/DocumentFile.cpp
  src/core/DocumentFile.h
  src/core/PerformanceBudget.h
  src/core/RecoveryStore.cpp
  src/core/RecoveryStore.h
  src/workspace/WorkspaceScanner.cpp
  src/workspace/WorkspaceScanner.h
)

target_link_libraries(inkstill_core PUBLIC Qt6::Core)
target_include_directories(inkstill_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")

qt_add_library(inkstill_markdown STATIC
  src/markdown/CodeSyntax.cpp
  src/markdown/CodeSyntax.h
  src/markdown/MarkdownPreviewRenderer.cpp
  src/markdown/MarkdownPreviewRenderer.h
  src/markdown/MathRenderer.cpp
  src/markdown/MathRenderer.h
)

target_link_libraries(inkstill_markdown PUBLIC Qt6::Core Qt6::Gui)
target_include_directories(inkstill_markdown PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")

qt_add_executable(inkstill_native
  src/main.cpp
)

set_source_files_properties(
  src/ui/InkTheme.qml
  PROPERTIES QT_QML_SINGLETON_TYPE TRUE
)

qt_add_qml_module(inkstill_native
  URI Inkstill
  VERSION 1.0
  SOURCES
    src/editor/DocumentController.cpp
    src/editor/DocumentController.h
    src/editor/MarkdownHighlighter.cpp
    src/editor/MarkdownHighlighter.h
    src/workspace/WorkspaceController.cpp
    src/workspace/WorkspaceController.h
    src/workspace/WorkspaceFileModel.cpp
    src/workspace/WorkspaceFileModel.h
  QML_FILES
    src/ui/Main.qml
    src/ui/InkTheme.qml
    src/ui/components/InkButton.qml
)

target_link_libraries(inkstill_native
  PRIVATE
    inkstill_core
    inkstill_markdown
    Qt6::Core
    Qt6::Concurrent
    Qt6::Gui
    Qt6::Quick
    Qt6::QuickControls2
)

target_include_directories(inkstill_native
  PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/editor"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/markdown"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/workspace"
)

set_target_properties(inkstill_native PROPERTIES
  OUTPUT_NAME "Inkstill"
  MACOSX_BUNDLE TRUE
  WIN32_EXECUTABLE TRUE
  MACOSX_BUNDLE_BUNDLE_NAME "Inkstill"
  MACOSX_BUNDLE_GUI_IDENTIFIER "io.github.scotteliu.inkstill"
  MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
  MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
)

install(
  TARGETS inkstill_native
  BUNDLE DESTINATION .
  RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
)

qt_generate_deploy_qml_app_script(
  TARGET inkstill_native
  OUTPUT_SCRIPT inkstill_native_deploy_script
  NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT "${inkstill_native_deploy_script}")

include(CTest)
if(BUILD_TESTING)
  add_subdirectory(tests)
endif()
