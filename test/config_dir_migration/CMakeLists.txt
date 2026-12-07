add_executable(ConfigDirMigrationTest
  ConfigDirMigrationTest.cpp
  ${REPO_ROOT}/src/util/ConfigDirMigration.cpp
)

target_include_directories(ConfigDirMigrationTest PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/stubs
  ${REPO_ROOT}/src
  ${REPO_ROOT}/lib/FsHelpers
)

target_link_libraries(ConfigDirMigrationTest PRIVATE
  crosspoint_test_common
  GTest::gtest_main
)

gtest_discover_tests(ConfigDirMigrationTest)
