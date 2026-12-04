/*
 * Copyright 2026 Theta Machines
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr/kernel.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/net/net_if.h>
#include <zephyr/net/wifi_mgmt.h>

static atomic_t adv_count;
static struct net_mgmt_event_callback wifi_cb;

static void bt_scan_cb(
	const bt_addr_le_t *addr,
	int8_t rssi,
	uint8_t type,
	struct net_buf_simple *ad
) {
	atomic_inc(&adv_count);
}

static void wifi_scan_cb(
	struct net_mgmt_event_callback *cb,
	uint64_t event,
	struct net_if *iface
) {
	const struct wifi_scan_result *ap = cb->info;
	printk("Wi-Fi: %-32s %d dBm\n", ap->ssid, ap->rssi);
}

int main() {
	bt_enable(NULL);
	bt_le_scan_start(BT_LE_SCAN_PASSIVE, bt_scan_cb);

	net_mgmt_init_event_callback(&wifi_cb, wifi_scan_cb,
		NET_EVENT_WIFI_SCAN_RESULT);

	net_mgmt_add_event_callback(&wifi_cb);

	while(1) {
		net_mgmt(NET_REQUEST_WIFI_SCAN, net_if_get_default(), NULL, 0);
		k_sleep(K_SECONDS(10));

		printk("BLE: %ld advertisements in the last 10 s\n\n",
			atomic_clear(&adv_count));
	}

	return 0;
}
