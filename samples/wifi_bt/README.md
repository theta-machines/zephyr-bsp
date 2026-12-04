# Wi-Fi + Bluetooth
Runs Wi-Fi and Bluetooth at the same time on the G2 Nano.

Every 10 seconds, it scans for Wi-Fi networks and reports how many BLE advertisements were received while scanning.

## Why this sample exists
By default, Wi-Fi firmware is loaded over SDIO at boot and Bluetooth firmware is loaded over UART during `bt_enable()`. To load the Bluetooth firmware, the Bluetooth driver pulses the module's power-down pin (PDn). This power-cycles the whole module and erases the Wi-Fi firmware.

To use both, this sample loads the combined Wi-Fi + Bluetooth image over SDIO instead. Bluetooth then needs no firmware download and no reset.

### `prj.conf`
```
CONFIG_NXP_MONOLITHIC_WIFI=n
CONFIG_BT_H4_NXP_CTLR=n
```

* `CONFIG_NXP_MONOLITHIC_WIFI=n` stops the NXP HAL from linking its Wi-Fi-only image. The app supplies the combined image instead (see `CMakeLists.txt`).

* `CONFIG_BT_H4_NXP_CTLR=n` replaces NXP's Bluetooth setup driver (PDn pulse + UART firmware download) with Zephyr's generic H4 UART driver.

### `CMakeLists.txt`
```cmake
generate_inc_file_for_target(app
    ${ZEPHYR_HAL_NXP_MODULE_DIR}/zephyr/blobs/IW416/sduartIW416_wlan_bt.bin
    ${ZEPHYR_BINARY_DIR}/include/generated/iw416_wifi_fw.bin.inc
)
target_sources(app PRIVATE
    ${ZEPHYR_HAL_NXP_MODULE_DIR}/zephyr/src/wireless/IW416/IW416_cpu1.c
)
```

These lines compile the HAL's own Wi-Fi firmware wrapper (`IW416_cpu1.c`), but feed it the combined image (`sduartIW416_wlan_bt.bin`) instead of the Wi-Fi-only one.



## Building and running
```
west build -p always -b g2_nano thetamachines/samples/wifi_bt
west flash
```

Expected output on the console (115200 baud):

```
Wi-Fi: MyNetwork                        -52 dBm
Wi-Fi: Neighbor                         -67 dBm
...
BLE: 85 advertisements in the last 10 s
```

Networks with a blank name are hidden networks.
