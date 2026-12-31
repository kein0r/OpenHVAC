#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/net/wifi_mgmt.h>
#include <zephyr/net/net_mgmt.h>

#include <DeviceInfoProviderImpl.h>
#include <app/server/Server.h>
#include <credentials/DeviceAttestationCredsProvider.h>
#include <credentials/examples/DeviceAttestationCredsExample.h>
#include <data-model-providers/codegen/Instance.h>
#include <setup_payload/OnboardingCodesUtil.h>

#include <app/clusters/network-commissioning/network-commissioning.h>
#include <platform/Zephyr/wifi/ZephyrWifiDriver.h>

#define LED_NODE DT_ALIAS(led0)
static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(LED_NODE, gpios);

using namespace ::chip;
/* Need DeviceLayer namespace for DeviceInfoProviderImpl */
using namespace ::chip::DeviceLayer;

namespace {
DeviceInfoProviderImpl sExampleDeviceInfoProvider;

app::Clusters::NetworkCommissioning::Instance sWiFiCommissioningInstance(0 /* endpoint */,
                                                                         &(DeviceLayer::NetworkCommissioning::ZephyrWifiDriver::Instance()));
} // namespace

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

	if (Platform::MemoryInit() != CHIP_NO_ERROR) {
		ChipLogError(AppServer, "Platform::MemoryInit() failed");
		return 1;
	}

	if (DeviceLayer::PlatformMgr().InitChipStack() != CHIP_NO_ERROR) {
		ChipLogError(AppServer, "PlatformMgr().InitChipStack() failed");
		return 1;
	}

	/* Only Wifi support, no Thread support */
	if (sWiFiCommissioningInstance.Init() != CHIP_NO_ERROR) {
		ChipLogError(AppServer, "Wi-Fi commissioning initialization failed");
		return 1;
	}

	// Example (test) DAC/PAI/CD. No factory-data partition. Not for production.
	Credentials::SetDeviceAttestationCredentialsProvider(Credentials::Examples::GetExampleDACProvider());

	static chip::CommonCaseDeviceServerInitParams initParams;
	if (initParams.InitializeStaticResourcesBeforeServerInit() != CHIP_NO_ERROR) {
		ChipLogError(AppServer, "Matter server resource initialization failed");
		return 1;
	}
	initParams.dataModelProvider = app::CodegenDataModelProviderInstance(initParams.persistentStorageDelegate);

    sExampleDeviceInfoProvider.SetStorageDelegate(initParams.persistentStorageDelegate);
    SetDeviceInfoProvider(&sExampleDeviceInfoProvider);

    if (Server::GetInstance().Init(initParams) != CHIP_NO_ERROR) {
		ChipLogError(AppServer, "Matter server initialization failed");
		return 1;
	}

	    // The rendezvous flag must match the radios actually compiled in.
    // TODO: advertise Wi-Fi PAF and commissioning over Thread once those transports
    // are supported by this example.
    ConfigurationMgr().LogDeviceConfig();
#if CHIP_DEVICE_CONFIG_ENABLE_CHIPOBLE
    PrintOnboardingCodes(RendezvousInformationFlags(RendezvousInformationFlag::kBLE));
#else
    PrintOnboardingCodes(RendezvousInformationFlags(RendezvousInformationFlag::kOnNetwork));
#endif

    // Everything above must be done before the CHIP thread starts.
    if(PlatformMgr().StartEventLoopTask() != CHIP_NO_ERROR)
	{
		ChipLogError(AppServer, "PlatformMgr().StartEventLoopTask() failed");
		return 1;
	}

    ChipLogProgress(AppServer, "Matter stack initialized");
	
	// The CHIP event loop runs on its own thread; park the main thread.
	while (true)
    {
        k_sleep(K_FOREVER);
    }

	return 0;
}
