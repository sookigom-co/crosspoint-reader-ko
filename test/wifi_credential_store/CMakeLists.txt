add_executable(WifiCredentialStoreTest
  WifiCredentialStoreTest.cpp
  ${REPO_ROOT}/src/WifiCredentialStore.cpp
)

# stubs must precede lib/Serialization so the host PersistableStore.h and ObfuscationUtils.h win.
target_include_directories(WifiCredentialStoreTest PRIVATE
  stubs
  ../library_builder/stubs
  ${REPO_ROOT}/src
  ${REPO_ROOT}/lib/Serialization
)

target_link_libraries(WifiCredentialStoreTest PRIVATE
  crosspoint_test_common
  bleturner_arduinojson
  GTest::gtest_main
)

gtest_discover_tests(WifiCredentialStoreTest)
