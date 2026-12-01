/* Copyright (c) Etienne Le Cousin 2024-03-10. */

#include "WiFiPrivate.h"

static uint8_t psk_value[40] = {0x0};

// Tx power. The SDK has no API for it. Its Wi-Fi library keeps the transmit gain of 802.11b (PHY register 0x20) and
// 802.11g/n (0x1F) in two globals (60 and 76 by default, plus the eFuse trim). update_phy_tx_power() shifts both by
// a step count and writes them to the PHY; the temperature compensation uses the same call, and a PHY restart
// (initialize_phy) writes the globals back, so a shift stays in place. The library clamps the gain at 127 but not
// at 0: a shift below 0 would wrap to full power, so the gain is kept TX_GAIN_FLOOR steps above it.
// The SDK documents neither the step size nor the absolute power: one step is taken as 0.25 dB and the default gain
// as 20 dBm, so the dBm values are nominal. Only lowering is allowed.
extern "C" {
void update_phy_tx_power(int8_t all, int8_t b, int8_t gn);
uint8_t get_phy_b1_20(void);
uint8_t get_phy_b1_1f(void);
}

#define TX_POWER_MAX_QDBM 80 // 20 dBm in 0.25 dBm units: the SDK's default gain
#define TX_GAIN_FLOOR	  4	 // steps kept above gain 0 (room for the temperature compensation)

static int txPowerTarget = 0; // wanted shift in gain steps (<= 0)
static int txPowerShift	 = 0; // shift applied to the PHY

static void txPowerApply() {
	int delta = txPowerTarget - txPowerShift;
	if (delta == 0)
		return;
	uint8_t b = get_phy_b1_20(), gn = get_phy_b1_1f();
	int room = (b < gn ? b : gn) - TX_GAIN_FLOOR; // how far the gain may still go down
	if (room < 0)
		room = 0;
	if (delta < -room)
		delta = -room;
	if (delta == 0)
		return;
	update_phy_tx_power((int8_t)delta, 0, 0);
	txPowerShift += delta;
	LT_DM(
		WIFI,
		"Tx power shift %d steps, gain b %u -> %u, gn %u -> %u",
		txPowerShift,
		b,
		get_phy_b1_20(),
		gn,
		get_phy_b1_1f()
	);
}

bool WiFiClass::modePriv(WiFiMode mode, WiFiModeAction sta, WiFiModeAction ap) {
	__wrap_ln_printf_disable();

	if (!DATA->initialized) {
		// rf preprocess,img cal
		wifi_rf_calibration();
		// Init wifi stack.
		wifi_init();
		// Init lwip stack.
		LT_IM(WIFI, "Initializing LwIP");
		lwip_tcpip_init();
		// Init wifi manager
		wifi_manager_init();
		// Register event handlers
		registerWifiHandlers();
		DATA->mode		  = WIFI_MODE_NULL;
		DATA->initialized = true;
		// a setTxPower() before the PHY existed
		txPowerApply();
	}

	LT_HEAP_I();
	WiFiMode currentMode	 = DATA->mode;
	WiFiNetworkInfo &staInfo = DATA->sta;
	WiFiNetworkInfo &apInfo	 = DATA->ap;

	if (mode == WIFI_MODE_APSTA) {
		LT_EM(WIFI, "AP+STA mode not supported!");
		goto error;
	}

	if (sta == WLMODE_ENABLE) {
		LT_DM(WIFI, "Enabling STA");

		// 1. sta mac get
		uint8_t mac_addr[6];
		setMacAddress(macAddress(mac_addr));

		// 2. net device(lwip)
		netdev_set_active(NETIF_IDX_STA);

		// 3. wifi start
		wifi_sta_start(mac_addr, WIFI_NO_POWERSAVE);

		wifiEventSendArduino(ARDUINO_EVENT_WIFI_STA_START);
	} else if (sta == WLMODE_DISABLE) {
		LT_DM(WIFI, "Disabling STA");
		wifi_sta_disconnect();
		netdev_set_state(NETIF_IDX_STA, NETDEV_DOWN);
		wifiEventSendArduino(ARDUINO_EVENT_WIFI_STA_STOP);
	}

	LT_HEAP_I();

	if (ap == WLMODE_ENABLE) {
		LT_DM(WIFI, "Enabling AP");

		// 1. ap mac get
		uint8_t mac_addr[6];
		sysparam_softap_mac_get(mac_addr);
		netdev_set_mac_addr(NETIF_IDX_AP, mac_addr);

		// 2. net device(lwip)
		netdev_set_active(NETIF_IDX_AP);

		wifiEventSendArduino(ARDUINO_EVENT_WIFI_AP_START);
	} else if (ap == WLMODE_DISABLE) {
		LT_DM(WIFI, "Disabling AP");
		wifi_softap_deauth_all();
		netdev_set_state(NETIF_IDX_AP, NETDEV_DOWN);

		wifiEventSendArduino(ARDUINO_EVENT_WIFI_AP_STOP);
	}

	DATA->mode = mode;

	LT_HEAP_I();

	__wrap_ln_printf_enable();
	return true;

error:
	__wrap_ln_printf_enable();
	return false;
}

WiFiMode WiFiClass::getMode() {
	if (!DATA->initialized)
		return WIFI_MODE_NULL;

	// return fake value because the chip doesn't report the mode before it is started
	return DATA->mode;

	/*switch (wifi_current_mode_get()) {
		case LN_WIFI_MODE_STATION:
			return WIFI_MODE_STA;
		case LN_WIFI_MODE_AP:
			return WIFI_MODE_AP;
		case LN_WIFI_MODE_AP_STATION:
			return WIFI_MODE_APSTA;
	}
	return WIFI_MODE_NULL;*/
}

WiFiStatus WiFiClass::status() {
	wifi_sta_status_t status = WIFI_STA_STATUS_STARTUP;
	wifi_get_sta_status(&status);
	if (status == WIFI_STA_STATUS_CONNECTED) {
		return WL_CONNECTED;
	} else {
		return WL_DISCONNECTED;
	}
}

bool WiFiClass::setSleep(bool enable) {
	LT_DM(WIFI, "WiFi sleep mode %u", enable);

	if (enable) {
		if (wifi_sta_set_powersave(WIFI_MAX_POWERSAVE))
			return false;
	} else {
		if (wifi_sta_set_powersave(WIFI_NO_POWERSAVE))
			return false;
	}
	DATA->sleep = enable;
	return true;
}

bool WiFiClass::getSleep() {
	return DATA->sleep;
}

// power in 0.25 dBm units (as wifi_power_t on the ESP32 and ESPHome's output_power), nominal: see txPowerApply()
bool WiFiClass::setTxPower(int power) {
	int target = power - TX_POWER_MAX_QDBM;
	if (target > 0)
		target = 0;
	if (target < -127)
		target = -127;
	txPowerTarget = target;
	if (DATA->initialized)
		txPowerApply();
	return true;
}

int WiFiClass::getTxPower() {
	return TX_POWER_MAX_QDBM + txPowerShift;
}

IPAddress WiFiClass::hostByName(const char *hostname) {
	ip_addr_t ip;
	int ret = netconn_gethostbyname(hostname, &ip);
	if (ret == ERR_OK) {
		return ip.addr;
	}
	return IPAddress();
}
