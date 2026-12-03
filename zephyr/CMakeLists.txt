# Copyright 2026 Theta Machines
# SPDX-License-Identifier: Apache-2.0

zephyr_include_directories(${ZEPHYR_CURRENT_MODULE_DIR}/include)

add_subdirectory_ifdef(CONFIG_MISC_RTMC_G2
  ${ZEPHYR_CURRENT_MODULE_DIR}/drivers/misc/rtmc_g2
  ${CMAKE_CURRENT_BINARY_DIR}/drivers/misc/rtmc_g2
)
