cmake_minimum_required(VERSION 3.16)
project(aic8800-unit-tests C CXX)

# Userspace unit tests for pure-logic driver code. The real .c files are
# compiled unmodified against tests/shims/ (stub <linux/*.h> headers).
# Kernel-coupled code (skb, cfg80211, USB) is out of scope.
enable_testing()
find_package(GTest REQUIRED)

set(DRIVER_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../drivers/aic8800/aic8800_fdrv)

add_executable(md5_test md5_test.cc ${DRIVER_DIR}/md5.c)
target_include_directories(md5_test PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/shims ${DRIVER_DIR})
target_link_libraries(md5_test PRIVATE GTest::gtest_main)
add_test(NAME md5_test COMMAND md5_test)
