cmake_minimum_required(VERSION 3.16)
project(aic8800-unit-tests C CXX)

# Userspace unit tests for pure-logic driver code. The real .c files are
# compiled unmodified against tests/shims/ (stub <linux/*.h> headers).
# Kernel-coupled code: see AGENTS.md Testing.
enable_testing()
find_package(GTest REQUIRED)

set(DRIVER_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../drivers/aic8800/aic8800_fdrv)

add_executable(md5_test md5_test.cc ${DRIVER_DIR}/md5.c)
target_include_directories(md5_test PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/shims ${DRIVER_DIR})
target_link_libraries(md5_test PRIVATE GTest::gtest_main)
add_test(NAME md5_test COMMAND md5_test)

# rwnx_userconfig.c uses #include "aicwf_debug.h", which resolves next to
# the source file before any -I dir, so the shim would never be picked up.
# Compile a byte-identical copy from the build dir instead; its quoted
# includes then fall through to the shim -I path.
configure_file(${DRIVER_DIR}/rwnx_userconfig.c
	${CMAKE_CURRENT_BINARY_DIR}/src/rwnx_userconfig.c COPYONLY)

add_executable(userconfig_test userconfig_test.cc
	${CMAKE_CURRENT_BINARY_DIR}/src/rwnx_userconfig.c)
target_include_directories(userconfig_test PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/shims ${DRIVER_DIR})
target_link_libraries(userconfig_test PRIVATE GTest::gtest_main)
add_test(NAME userconfig_test COMMAND userconfig_test)

set(LOADFW_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../drivers/aic8800/aic_load_fw)

# Same configure_file trick as rwnx_userconfig.c above.
configure_file(${LOADFW_DIR}/aic_userconfig.c
	${CMAKE_CURRENT_BINARY_DIR}/src/aic_userconfig.c COPYONLY)

add_executable(aic_userconfig_test aic_userconfig_test.cc
	${CMAKE_CURRENT_BINARY_DIR}/src/aic_userconfig.c)
target_include_directories(aic_userconfig_test PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/shims ${LOADFW_DIR})
target_link_libraries(aic_userconfig_test PRIVATE GTest::gtest_main)
add_test(NAME aic_userconfig_test COMMAND aic_userconfig_test)

# Same configure_file trick as above (aicwf_debug.h shim).
configure_file(${DRIVER_DIR}/aic_priv_parse.c
	${CMAKE_CURRENT_BINARY_DIR}/src/aic_priv_parse.c COPYONLY)

add_executable(priv_parse_test priv_parse_test.cc
	${CMAKE_CURRENT_BINARY_DIR}/src/aic_priv_parse.c)
target_include_directories(priv_parse_test PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/shims ${DRIVER_DIR})
target_link_libraries(priv_parse_test PRIVATE GTest::gtest_main)
add_test(NAME priv_parse_test COMMAND priv_parse_test)

# Same configure_file trick as above (aicwf_debug.h shim).
configure_file(${LOADFW_DIR}/aic_patch_info.c
	${CMAKE_CURRENT_BINARY_DIR}/src/aic_patch_info.c COPYONLY)

add_executable(patch_info_test patch_info_test.cc
	${CMAKE_CURRENT_BINARY_DIR}/src/aic_patch_info.c)
target_include_directories(patch_info_test PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/shims ${LOADFW_DIR})
target_link_libraries(patch_info_test PRIVATE GTest::gtest_main)
add_test(NAME patch_info_test COMMAND patch_info_test)

add_executable(dc_patch_test dc_patch_test.cc)
target_include_directories(dc_patch_test PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/shims ${DRIVER_DIR})
target_link_libraries(dc_patch_test PRIVATE GTest::gtest_main)
add_test(NAME dc_patch_test COMMAND dc_patch_test)

add_test(NAME patch_table_structural_check
	COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/patch_table_structural_check.sh
		${DRIVER_DIR} ${LOADFW_DIR})

add_test(NAME d80x2_cleanup_check
	COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/d80x2_cleanup_check.sh
		${CMAKE_CURRENT_SOURCE_DIR}/../drivers/aic8800/aic_load_fw)

# Compile the real command manager against narrow host shims. The copy keeps
# quoted includes from resolving to the kernel-only headers beside the source.
configure_file(${LOADFW_DIR}/aicbluetooth_cmds.c
	${CMAKE_CURRENT_BINARY_DIR}/src/aicbluetooth_cmds.c COPYONLY)

add_executable(cmd_mgr_test cmd_mgr_test.cc
	${CMAKE_CURRENT_BINARY_DIR}/src/aicbluetooth_cmds.c)
target_include_directories(cmd_mgr_test PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/shims ${LOADFW_DIR})
target_compile_definitions(cmd_mgr_test PRIVATE AIC8800_TEST_ALLOC)
target_compile_options(cmd_mgr_test PRIVATE
	-fsanitize=address -fno-omit-frame-pointer)
target_link_options(cmd_mgr_test PRIVATE -fsanitize=address)
target_link_libraries(cmd_mgr_test PRIVATE GTest::gtest_main)
add_test(NAME cmd_mgr_test COMMAND cmd_mgr_test)
set_tests_properties(cmd_mgr_test PROPERTIES
	ENVIRONMENT "ASAN_OPTIONS=detect_leaks=1:halt_on_error=1")
add_executable(aicwf_probe_test aicwf_probe_test.cc
	${LOADFW_DIR}/aicwf_probe.c)
target_include_directories(aicwf_probe_test PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/shims ${LOADFW_DIR})
target_link_libraries(aicwf_probe_test PRIVATE GTest::gtest_main)
add_test(NAME aicwf_probe_test COMMAND aicwf_probe_test)

add_test(NAME aicwf_usb_structural_check
	COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/aicwf_usb_structural_check.sh
		${LOADFW_DIR}/aicwf_usb.c)

foreach(case_name order failures rx-deinit second-deinit)
	add_test(NAME aic_txrxif_${case_name}_check
		COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/aic_txrxif_structural_check.sh
			${LOADFW_DIR}/aic_txrxif.c ${case_name})
endforeach()

add_executable(rxbuff_pool_test rxbuff_pool_test.cc
	${LOADFW_DIR}/aic_rxbuff_pool.c)
target_include_directories(rxbuff_pool_test PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/shims ${LOADFW_DIR})
target_link_libraries(rxbuff_pool_test PRIVATE GTest::gtest_main)
add_test(NAME rxbuff_pool_test COMMAND rxbuff_pool_test)

add_executable(fw_idx_test fw_idx_test.cc)
target_include_directories(fw_idx_test PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/shims ${DRIVER_DIR})
target_compile_definitions(fw_idx_test PRIVATE
	NX_REMOTE_STA_MAX=32 NX_VIRT_DEV_MAX=4)
target_link_libraries(fw_idx_test PRIVATE GTest::gtest_main)
add_test(NAME fw_idx_test COMMAND fw_idx_test)

add_executable(probe_err_test probe_err_test.cc)
target_include_directories(probe_err_test PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/shims ${DRIVER_DIR})
target_compile_definitions(probe_err_test PRIVATE
	NX_REMOTE_STA_MAX=32 NX_VIRT_DEV_MAX=4)
target_link_libraries(probe_err_test PRIVATE GTest::gtest_main)
add_test(NAME probe_err_test COMMAND probe_err_test)

add_test(NAME probe_err_structural_check
	COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/probe_err_structural_check.sh
		${DRIVER_DIR}/rwnx_main.c
		${DRIVER_DIR}/aicwf_compat_8800d80.c
		${DRIVER_DIR}/aicwf_compat_8800d80x2.c
		${DRIVER_DIR}/aicwf_compat_8800dc.c)


add_test(NAME staloss_lock_check
	COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/staloss_lock_check.sh
		${DRIVER_DIR}/rwnx_main.c)

add_test(NAME release_checksum_check
	COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/release_checksum_check.sh
		${CMAKE_CURRENT_SOURCE_DIR}/..)


add_executable(rx_bounds_test rx_bounds_test.cc)
target_include_directories(rx_bounds_test PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/shims ${DRIVER_DIR})
target_link_libraries(rx_bounds_test PRIVATE GTest::gtest_main)
add_test(NAME rx_bounds_test COMMAND rx_bounds_test)

add_executable(tx_guard_test tx_guard_test.cc)
target_include_directories(tx_guard_test PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/shims ${DRIVER_DIR})
target_link_libraries(tx_guard_test PRIVATE GTest::gtest_main)
add_test(NAME tx_guard_test COMMAND tx_guard_test)

add_test(NAME tx_guard_structural_check
	COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/tx_guard_structural_check.sh
		${DRIVER_DIR}/rwnx_tx.c
		${DRIVER_DIR}/usb_host.c
		${DRIVER_DIR}/rwnx_msg_tx.c
		${DRIVER_DIR}/rwnx_main.c)

add_executable(wext_helper_test wext_helper_test.cc)
target_include_directories(wext_helper_test PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/shims ${DRIVER_DIR})
target_link_libraries(wext_helper_test PRIVATE GTest::gtest_main)
add_test(NAME wext_helper_test COMMAND wext_helper_test)

add_test(NAME wext_tcp_ack_structural_check
	COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/wext_tcp_ack_structural_check.sh
		${DRIVER_DIR}/aicwf_wext_linux.c
		${DRIVER_DIR}/rwnx_msg_rx.c
		${DRIVER_DIR}/aicwf_tcp_ack.c
		${DRIVER_DIR}/rwnx_tx.c
		${DRIVER_DIR}/rwnx_main.c)

add_test(NAME get_cs_info_structural_check
	COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/get_cs_info_structural_check.sh
		${DRIVER_DIR}/aic_priv_cmd.c)


add_test(NAME reorder_structural_check
	COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/reorder_structural_check.sh
		${DRIVER_DIR}/rwnx_rx.c)

add_test(NAME fw_open_structural_check
	COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/fw_open_structural_check.sh
		${CMAKE_CURRENT_SOURCE_DIR}/../drivers
		${DRIVER_DIR}/aicwf_fw_open.h)

add_executable(fw_open_test fw_open_test.cc)
target_include_directories(fw_open_test PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/shims ${DRIVER_DIR} ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(fw_open_test PRIVATE GTest::gtest_main)
add_test(NAME fw_open_test COMMAND fw_open_test)

add_executable(fw_open_fallback_test fw_open_fallback_test.cc)
target_include_directories(fw_open_fallback_test PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/shims ${DRIVER_DIR} ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(fw_open_fallback_test PRIVATE GTest::gtest_main)
add_test(NAME fw_open_fallback_test COMMAND fw_open_fallback_test)

add_test(NAME bus_thread_sleep_check
	COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/bus_thread_sleep_check.sh
		${CMAKE_CURRENT_SOURCE_DIR}/../drivers/aic8800/aic8800_fdrv/aicwf_usb.c)

add_executable(cs_info_test cs_info_test.cc)
target_include_directories(cs_info_test PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/shims ${DRIVER_DIR})
target_link_libraries(cs_info_test PRIVATE GTest::gtest_main)
add_test(NAME cs_info_test COMMAND cs_info_test)

add_test(NAME install_order_check
	COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/install_order_check.sh
		${CMAKE_CURRENT_SOURCE_DIR}/../drivers/aic8800)

add_test(NAME usb_teardown_check
	COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/usb_teardown_check.sh
		${CMAKE_CURRENT_SOURCE_DIR}/../drivers/aic8800/aic8800_fdrv)

add_executable(rwnx_lifecycle_helper_test rwnx_lifecycle_helper_test.cc)
target_include_directories(rwnx_lifecycle_helper_test PRIVATE ${DRIVER_DIR})
target_link_libraries(rwnx_lifecycle_helper_test PRIVATE GTest::gtest_main)
add_test(NAME rwnx_lifecycle_helper_test COMMAND rwnx_lifecycle_helper_test)

add_test(NAME pr160_structural_check
	COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/pr160_structural_check.sh
		${DRIVER_DIR})
