/* Copyright (c) Kuba Szczodrzyński 2022-06-26. */

#include "WiFiPrivate.h"

#if CFG_LOW_VOLTAGE_PS
extern "C" {
#include <power_save_pub.h>
}
#endif

bool WiFiClass::modePriv(WiFiMode mode, WiFiModeAction sta, WiFiModeAction ap) {
	__wrap_bk_printf_disable();
	startWifiTask();

	if (!__bk_rf_is_init) {
		LT_DM(WIFI, "Initializing func&app");
		func_init_extended();
		app_pre_start();
		// wait for the init_thread to finish its job
		while (xTaskGetHandle("init_thread")) {
			LT_VM(WIFI, "Waiting for init_thread");
			delay(10);
		}
		LT_DM(WIFI, "Init OK");
		__bk_rf_is_init = true;
	}

	LT_HEAP_I();

	if (mode) {
		LT_DM(WIFI, "Wakeup RF");
		uint32_t reg = 1; // this is only checked for being true-ish
		sddev_control(SCTRL_DEV_NAME, CMD_RF_HOLD_BIT_SET, &reg);
	}

	if (sta == WLMODE_ENABLE) {
		LT_DM(WIFI, "Enabling STA");
		bk_wlan_sta_init(NULL);
#if CFG_WPA_CTRL_IFACE
		wlan_sta_enable();
#endif
		if (getSleep()) {
			// bk_wlan_stop(BK_STATION) turns the DTIM sleep off, nothing turns it back on
			bk_wlan_dtim_rf_ps_mode_enable();
		}
		wifiEventSendArduino(ARDUINO_EVENT_WIFI_STA_START);
	} else if (sta == WLMODE_DISABLE) {
		LT_DM(WIFI, "Disabling STA");
		bk_wlan_stop(BK_STATION);
		wifiEventSendArduino(ARDUINO_EVENT_WIFI_STA_STOP);
	}

	LT_HEAP_I();

	if (ap == WLMODE_ENABLE) {
		LT_DM(WIFI, "Enabling AP");
		// fake it - on BK7231, enabling the AP without starting it breaks all connection attempts
		DATA->apEnabled = true;
		wifiEventSendArduino(ARDUINO_EVENT_WIFI_AP_START);
	} else if (ap == WLMODE_DISABLE) {
		LT_DM(WIFI, "Disabling AP");
		bk_wlan_stop(BK_SOFT_AP);
		DATA->apEnabled = false;
		wifiEventSendArduino(ARDUINO_EVENT_WIFI_AP_STOP);
	}

	// force checking actual mode again
	mode = getMode();

	LT_HEAP_I();

	__wrap_bk_printf_enable();
	return true;
}

WiFiMode WiFiClass::getMode() {
	uint8_t sta = !!bk_wlan_has_role(VIF_STA) * WIFI_MODE_STA;
	uint8_t ap	= DATA->apEnabled * WIFI_MODE_AP; // report the faked value
	return (WiFiMode)(sta | ap);
}

WiFiStatus WiFiClass::status() {
	rw_evt_type status = DATA->lastStaEvent;
	if (status == RW_EVT_STA_CONNECTED && STA_ADV_CFG.dhcp_mode == DHCP_DISABLE)
		status = RW_EVT_STA_GOT_IP;
	return eventTypeToStatus(status);
}

IPAddress WiFiClass::hostByName(const char *hostname) {
	ip_addr_t ip;
	int ret = netconn_gethostbyname(hostname, &ip);
	if (ret == ERR_OK) {
#ifdef CONFIG_IPV6
		if (IP_IS_V6(&ip)) {
			ip6_addr_t *ip6 = ip_2_ip6(&ip);
			return IPAddress(
				IP6_ADDR_BLOCK1(ip6) >> 8,
				IP6_ADDR_BLOCK1(ip6) & 0xff,
				IP6_ADDR_BLOCK2(ip6) >> 8,
				IP6_ADDR_BLOCK2(ip6) & 0xff,
				IP6_ADDR_BLOCK3(ip6) >> 8,
				IP6_ADDR_BLOCK3(ip6) & 0xff,
				IP6_ADDR_BLOCK4(ip6) >> 8,
				IP6_ADDR_BLOCK4(ip6) & 0xff,
				IP6_ADDR_BLOCK5(ip6) >> 8,
				IP6_ADDR_BLOCK5(ip6) & 0xff,
				IP6_ADDR_BLOCK6(ip6) >> 8,
				IP6_ADDR_BLOCK6(ip6) & 0xff,
				IP6_ADDR_BLOCK7(ip6) >> 8,
				IP6_ADDR_BLOCK7(ip6) & 0xff,
				IP6_ADDR_BLOCK8(ip6) >> 8,
				IP6_ADDR_BLOCK8(ip6) & 0xff
			);
		}
#endif
		return IPAddress(ip_addr_get_ip4_u32(&ip));
	}
	return IPAddress();
}

bool WiFiClass::setSleep(bool enable) {
	LT_DM(WIFI, "WiFi sleep mode %u", enable);
	if (enable) {
#if CFG_LOW_VOLTAGE_PS
		// low voltage builds default to a 30 beacon listen interval (~3 s), which skips DTIM broadcasts
		power_save_set_listen_int(1);
#endif
		// DTIM sleep only: MCU sleep stops the main loop (WDT reset), and with BLE
		// running it halts the chip for good once the station is stopped
		bk_wlan_dtim_rf_ps_mode_enable();
	} else {
		bk_wlan_dtim_rf_ps_mode_disable();
		bk_wlan_mcu_ps_mode_disable();
	}
	DATA->sleep = enable;
	return true;
}

bool WiFiClass::getSleep() {
	return DATA->sleep;
}
