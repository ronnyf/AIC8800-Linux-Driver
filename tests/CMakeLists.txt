cmake_minimum_required(VERSION 3.16)
project(aic8800-unit-tests C CXX)

# Userspace unit tests for pure-logic driver code. The real .c files are
# compiled unmodified against tests/shims/ (stub <linux/*.h> and
# rwnx_defs.h). Kernel-coupled code (skb, cfg80211, USB) is out of scope.
enable_testing()
find_package(GTest REQUIRED)

set(DRIVER_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../drivers/aic8800/aic8800_fdrv)

add_library(fake_firmware STATIC fake_firmware.c)
target_include_directories(fake_firmware PUBLIC
	${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/shims)

add_executable(md5_test md5_test.cc ${DRIVER_DIR}/md5.c)
target_include_directories(md5_test PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/shims ${DRIVER_DIR})
target_link_libraries(md5_test PRIVATE GTest::gmock_main)
add_test(NAME md5_test COMMAND md5_test)

# rwnx_cfgfile.c uses #include "rwnx_defs.h", which resolves next to the
# source file before any -I dir, so the shim would never be picked up.
# Compile a byte-identical copy from the build dir instead; its quoted
# includes then fall through to the shim -I path.
configure_file(${DRIVER_DIR}/rwnx_cfgfile.c
	${CMAKE_CURRENT_BINARY_DIR}/src/rwnx_cfgfile.c COPYONLY)

add_executable(cfgfile_test cfgfile_test.cc
	${CMAKE_CURRENT_BINARY_DIR}/src/rwnx_cfgfile.c)
target_include_directories(cfgfile_test PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/shims ${DRIVER_DIR})
target_link_libraries(cfgfile_test PRIVATE fake_firmware GTest::gmock_main)
add_test(NAME cfgfile_test COMMAND cfgfile_test)
