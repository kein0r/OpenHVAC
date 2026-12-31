# System Description

## A. Matter server/bootstrap: `src/main.cpp`

`main()` is not only the Zephyr entry point:

- Prints startup information.

The real bootstrap then initializes the Matter stack

1. Matter memory and platform management.
2. Wi-Fi or Thread networking.
3. Network commissioning cluster support.
4. GPIO infrastructure.
5. Test device-attestation credentials.
6. Persistent storage and device information.
7. The code-generated Matter data model.
8. `Server::GetInstance().Init(...)`.
9. Onboarding information, then the Matter event loop.

These pieces make the device a Matter server, but most are application-independent infrastructure.

Notable examples:

- `Memory and platform initialization`
- `Wi-Fi network commissioning setup`
- `Device attestation setup`
- `Server initialization`
- `Matter event loop startup`

After initialization, application logic is not run in a loop. The original thread is parked because the Matter event loop is now running on its own thread:

## B. Matter functionality/data model

The cluster layout comes primarily from ZAP rather than `AppTask.cpp`.

`CMakeLists.txt` tells the build:

- Include the common lighting application code.
- Compile `main.cpp`, `AppTask.cpp`, and `ZclCallbacks.cpp`.
- Generate code from `lighting-app.zap`.

The ZAP file defines two endpoints:

- Endpoint `0`: root device and commissioning/system clusters.
- Endpoint `1`: a dimmable lighting device.

That is visible in the generated endpoint declarations:

- `Root endpoint and clusters`
- `Dimmable-light endpoint clusters`
- `Level Control configuration`
- `On/Off configuration`

Endpoint `1` exposes:

- Identify
- Groups
- On/Off
- Level Control, for dimming
- Descriptor
- Color Control

The Matter SDK supplies the actual cluster implementations. For example, generated command dispatch converts incoming Matter commands into SDK callbacks:

- `On/Off command dispatch`
- `Level Control command dispatch`

Most cluster initialization and command behavior is therefore also application-independent SDK behavior. It creates the clusters, parses commands, validates them, updates attributes, and performs Matter protocol handling.

## C. The application integration layer

The application-specific pieces are small:

- `AppTask`: owns application startup and GPIO operations.
- `LIGHT_ENDPOINT_ID`: identifies endpoint `1` as the physical light.
- `SetOnOffLED()`: drives the GPIO.

The runtime path for `chip-tool onoff on <NODE_ID> 1` is:

```text
chip-tool
  -> Matter network/secure session
  -> generated On/Off command dispatcher
  -> Matter SDK OnOffServer
  -> OnOff attribute set to true
  -> MatterPostAttributeChangeCallback()
  -> ZclCallbacks.cpp
  -> AppTask::SetOnOffLED(true)
  -> Zephyr GPIO API
  -> LED pin
```

The callback is specifically `filtered for endpoint 1, cluster On/Off, attribute OnOff`.

## Important limitation

The generated data model advertises an entire dimmable-light endpoint, including Level Control and Color Control. However, this application only provides a GPIO bridge for the On/Off attribute.

Therefore:

- On/Off works from Matter to the physical output.
- A Level Control command may update Matter’s `CurrentLevel` attribute and/or SDK state.
- A Color Control command may update Matter attributes.
- No PWM, brightness conversion, or color hardware implementation is currently present.

So the pull-together mechanism is:

- ZAP defines **what Matter exposes**.
- Matter SDK code implements **how Matter handles the clusters**.
- `ZclCallbacks.cpp` is the **bridge from exposed Matter state to physical hardware**.
- `AppTask.cpp` contains the **application/hardware actions**.
- `main.cpp` only starts the application shell.

# Task analysis

`AppTask` is a naming convention inherited from the Matter example applications, not a description of its current implementation. It normally combines:

- Application startup.
- Matter stack initialization.
- A device-specific event queue.
- Button, timer, and UI handling.

This application currently only uses it for startup and GPIO, so the name is somewhat misleading. It could be renamed to `AppMain`, `AppBootstrap`, or `MatterApplication`, but `CMakeLists.txt` and the Matter SDK do not require that name.

It is currently a singleton-style convenience object, not a Zephyr task or thread: `AppTask.h`.

## Task overview

| Execution context | Activation | Purpose |
|---|---|---|
| Zephyr main thread | One-shot during boot | Calls `AppTask::StartApp()`, initializes the platform and Matter server, then parks itself forever |
| CHIP/Matter thread | Starts once after initialization | Runs the Matter event loop, data-model callbacks, cluster handlers, Matter timers, commissioning, sessions, and networking callbacks |
| Zephyr system workqueue | Work submitted by timers, interrupts, or drivers | Executes deferred Zephyr work; used for callbacks that must leave an interrupt context |
| Zephyr network management thread | Wi-Fi or network state events | Processes connectivity, address, association, and network-interface changes, then posts them to Matter |
| Zephyr Wi-Fi/network-stack threads | Incoming/outgoing packets and networking events | Handle Ethernet/IP packets, Wi-Fi driver operation, mDNS, DHCP, sockets, and TCP/UDP |
| Shell thread | User-entered shell commands | Runs `wifi connect`, network diagnostics, and Zephyr shell commands |
| Zephyr timers | Configured expiry, one-shot or cyclic | Wake callbacks; some timers execute directly while some post work to another thread |
| Matter system timers | Started by cluster or SDK code | Level changes, timed On/Off behavior, retransmissions, sessions, and operational maintenance; dispatched on the CHIP thread |

### Zephyr main thread

The entry point is `main()`.

It calls `Init()`, then parks the main thread:

```cpp
while (true)
{
    k_sleep(K_FOREVER);
}
```

The main thread is therefore not the running application loop. There are no periodic application actions running from this loop.

### CHIP/Matter thread

`PlatformMgr().StartEventLoopTask()` creates the dedicated CHIP thread.

This build configures:

- Priority `1`
- Stack size `8192`
- Name support enabled

The configuration comes from `autoconf.h`.

The implementation is a Zephyr thread created with `k_thread_create()` and an event queue:

- Thread setup: `PlatformManagerImpl.h`
- Thread creation: `GenericPlatformManagerImpl_ZephyrNoSelect.ipp`

The loop waits on a Matter event queue and wakes for:

- Posted `ChipDeviceEvent` values.
- Posted `ScheduleWork()` callbacks.
- Expired Matter timers.
- Wi-Fi/network events converted into Matter events.
- Matter session, exchange, and protocol activity.

Conceptually:

```text
k_msgq or socket state
        |
        v
CHIP event loop
        |
        +--> Dispatch Matter platform event
        +--> Run scheduled work
        +--> Dispatch expired Matter timers
        +--> Handle cluster/attribute callbacks
```

The On/Off callback runs on this thread, so `MatterPostAttributeChangeCallback()` and `gpio_pin_set_dt()` execute there.

### System workqueue

Zephyr has a shared system workqueue for deferred kernel work. This build reserves a 4096-byte workqueue stack in `esp32c6_devkitc_esp32c6_hpcore.conf`.

It is activated by:

- Kernel work submissions.
- Interrupt or ISR-level callbacks that cannot safely process an event immediately.
- Wi-Fi, timer, or networking callbacks that need to schedule Matter processing.

The workqueue is not application-specific. It commonly executes a short callback that posts or schedules the real work on the CHIP thread.

### Network management thread

This build enables `CONFIG_NET_MGMT_EVENT_THREAD`, visible in `autoconf.h`.

It processes Wi-Fi and network-interface events such as:

- Interface connected or disconnected.
- IPv4 or IPv6 address acquired.
- Wi-Fi association changed.
- Link or route status changed.

The Wi-Fi implementation converts these events into Matter device events and may call `ScheduleWork()` or `PostEvent()` to process them on the CHIP thread.

### Matter timers

Timers do not create a thread for every timer.

Instead, cluster and platform code register callbacks with Matter’s `System::Layer`. The CHIP thread waits until the next timer expires and invokes the callback.

Examples include:

- On/Off timed behavior.
- Level Control transitions and ticks.
- Commissioning retries.
- Secure-session retransmissions.
- Periodic operational-hours persistence.

Zephyr’s operational-hours timer is a periodic `k_timer`. When it expires, its handler schedules a CHIP-thread callback using `ScheduleWork()` before updating the persistent diagnostic value.

### Shell thread

The shell is enabled for Wi-Fi and network diagnostics.

It creates command handlers for commands such as:

```text
wifi connect
net ...
kernel ...
```

These are event/command driven. They do not run continuously. The shell is optional and can be replaced or disabled in a production build.

### No application event loop

This build has no application-level queue and no application-created cyclic task.

It does not have:

- A sensor polling loop.
- A button event thread.
- A separate HVAC/switch/dimmer application thread.
- Periodic work in `main()`.

The application is therefore reactive:

```text
External Matter command
    -> CHIP thread
    -> cluster attribute update
    -> MatterPostAttributeChangeCallback
    -> GPIO or future application action
```