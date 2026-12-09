add_executable(BluetoothDeviceListTest
  BluetoothDeviceListTest.cpp
  ${REPO_ROOT}/src/BluetoothDeviceList.cpp
)

target_include_directories(BluetoothDeviceListTest PRIVATE
  ${REPO_ROOT}/src
)

target_link_libraries(BluetoothDeviceListTest PRIVATE
  crosspoint_test_common
  bleturner_arduinojson
  GTest::gtest_main
)

gtest_discover_tests(BluetoothDeviceListTest)
