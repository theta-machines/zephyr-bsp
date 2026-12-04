# Copyright 2026 Theta Machines
# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(wifi_bt)

target_sources(app PRIVATE src/main.c)

# Load the combined Wi-Fi + Bluetooth firmware over SDIO
generate_inc_file_for_target(app
    ${ZEPHYR_HAL_NXP_MODULE_DIR}/zephyr/blobs/IW416/sduartIW416_wlan_bt.bin
    ${ZEPHYR_BINARY_DIR}/include/generated/iw416_wifi_fw.bin.inc
)
target_sources(app PRIVATE
    ${ZEPHYR_HAL_NXP_MODULE_DIR}/zephyr/src/wireless/IW416/IW416_cpu1.c
)
