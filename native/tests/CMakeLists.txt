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
