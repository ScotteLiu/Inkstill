qt_add_executable(inkstill_native_core_tests
  tst_DocumentFile.cpp
)

target_link_libraries(inkstill_native_core_tests
  PRIVATE
    inkstill_core
    Qt6::Core
    Qt6::Test
)

add_test(
  NAME inkstill_native_core_tests
  COMMAND inkstill_native_core_tests
)

qt_add_executable(inkstill_native_recovery_tests
  tst_RecoveryStore.cpp
)

target_link_libraries(inkstill_native_recovery_tests
  PRIVATE
    inkstill_core
    Qt6::Core
    Qt6::Test
)

add_test(
  NAME inkstill_native_recovery_tests
  COMMAND inkstill_native_recovery_tests
)

qt_add_executable(inkstill_native_workspace_tests
  tst_WorkspaceScanner.cpp
)

target_link_libraries(inkstill_native_workspace_tests
  PRIVATE
    inkstill_core
    Qt6::Core
    Qt6::Test
)

add_test(
  NAME inkstill_native_workspace_tests
  COMMAND inkstill_native_workspace_tests
)

qt_add_executable(inkstill_native_markdown_tests
  tst_MarkdownRenderer.cpp
)

target_link_libraries(inkstill_native_markdown_tests
  PRIVATE
    inkstill_markdown
    Qt6::Core
    Qt6::Gui
    Qt6::Test
)

add_test(
  NAME inkstill_native_markdown_tests
  COMMAND inkstill_native_markdown_tests
)
