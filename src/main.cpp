#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/net/wifi_mgmt.h>
#include <zephyr/net/net_mgmt.h>

#include <lib/support/logging/CHIPLogging.h>

#define LED_NODE DT_ALIAS(led0)
static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(LED_NODE, gpios);

static struct net_mgmt_event_callback wifi_cb;
static K_SEM_DEFINE(scan_done, 0, 1);

static void wifi_scan_result(struct net_mgmt_event_callback *cb, uint64_t mgmt_event,
			     struct net_if *iface)
{
	if (mgmt_event == NET_EVENT_WIFI_SCAN_DONE) {
		printk("WiFi scan complete\n");
		k_sem_give(&scan_done);
	} else if (mgmt_event == NET_EVENT_WIFI_SCAN_RESULT) {
		const struct wifi_scan_result *entry =
			(const struct wifi_scan_result *)cb->info;
		printk("  SSID: %-32s CH: %2d RSSI: %d\n",
		       entry->ssid, entry->channel, entry->rssi);
	}
}

int main(void)
{
	int ret;

	ChipLogProgress(AppServer, "Bringing up Matter stack for %s (Zephyr)", CONFIG_BOARD_TARGET);

	return 0;
}
