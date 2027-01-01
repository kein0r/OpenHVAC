# Thermostat delegates: concepts and code walkthrough

This guide explains the Matter thermostat example code copied into
[`src/thermostat-common`](../src/thermostat-common/). It starts with
how Matter represents a thermostat, then follows two representative paths through the code.

## The model: node, endpoint, cluster, attribute

Matter exposes a device as a **node** containing one or more **endpoints**. An endpoint represents
a functional part of the device and advertises **clusters**. A cluster defines a standard set of
attributes (state) and commands (requests that can change that state).

For example, a thermostat endpoint can expose the Thermostat cluster. Its `OccupiedHeatingSetpoint`
attribute is the target temperature while the space is occupied; a client can read it or request a
new value. Thermostat Mode is a separate cluster that describes the user-selectable modes.

The ZAP model describes which endpoints and clusters exist and their configuration. In this
project, CMake passes `src/thermostat-common/thermostat.zap` to CHIP's
`chip_configure_data_model()` function. The resulting generated data model handles protocol-level
work such as endpoint/cluster discovery, command dispatch, attribute access, and reporting.

The application-specific implementations in `thermostat-common` are **delegates**. A cluster
server asks its delegate for values or asks it to change values. The delegate is where the
application can keep state, apply device-specific rules, and persist values. A delegate is not, by
itself, a complete thermostat controller: it does not necessarily read sensors, switch heating or
cooling hardware, or run a control loop.

## How a write flows

A client write or command generally follows this path:

```text
Matter client
    -> endpoint and cluster server
    -> cluster validation and access checks
    -> application delegate Get/Set method
    -> in-memory state and, where implemented, persistent storage
    -> Matter attribute/reporting machinery
```

Setters commonly return both an Interaction Model status and a `changed` flag. The status says
whether the request succeeded; `changed` distinguishes a successful no-op (the value was already
the requested value) from a successful update.

Matter temperatures in these thermostat delegates use hundredths of a degree Celsius: `2100`
means 21.00 °C. Nullable values can represent “not available” in addition to a concrete value.

## What each implementation file does

| File | Responsibility |
| --- | --- |
| [`thermostat-delegate-impl.cpp`](../src/thermostat-common/thermostat-delegate-impl.cpp) and its [header](../include/thermostat-common/thermostat-delegate-impl.h) | Core Thermostat cluster state: system mode, running mode/state, local temperature, control sequence, calibration, and remote sensing. Some attributes are persisted; outdoor temperature is always reported as null in this sample. |
| [`thermostat-setpoints-delegate-impl.cpp`](../src/thermostat-common/thermostat-setpoints-delegate-impl.cpp) and its [header](../include/thermostat-common/thermostat-setpoints-delegate-impl.h) | Cooling, heating, and automatic setpoint delegate interfaces. Loads defaults and saved values, then stores changed setpoints and limits through the attribute persistence provider. One class implements several related interfaces. |
| [`thermostat-hold-delegate-impl.cpp`](../src/thermostat-common/thermostat-hold-delegate-impl.cpp) and its [header](../include/thermostat-common/thermostat-hold-delegate-impl.h) | The setpoint-hold state, duration, and expiry timestamp. These values are persisted, but this delegate does not itself implement an expiry/control policy. |
| [`thermostat-mode-delegate-impl.cpp`](../src/thermostat-common/thermostat-mode-delegate-impl.cpp) and its [header](../include/thermostat-common/thermostat-mode-delegate-impl.h) | Thermostat Mode options (Off, Cool, Heat, Emergency Heat, Auto), their standard tags, and the ModeBase instance's lifecycle callbacks. It rejects a change if the ModeBase instance says transitions should fail. |
| [`thermostat-occupancy-delegate-impl.cpp`](../src/thermostat-common/thermostat-occupancy-delegate-impl.cpp) and its [header](../include/thermostat-common/thermostat-occupancy-delegate-impl.h) | A small in-memory occupancy bitmask, initially occupied. It does not persist the value or connect it to a physical occupancy sensor. |
| [`thermostat-sensors-delegate-impl.cpp`](../src/thermostat-common/thermostat-sensors-delegate-impl.cpp) and its [header](../include/thermostat-common/thermostat-sensors-delegate-impl.h) | Example sensor descriptors and available/enabled sensor handles, plus pending/current sensor schedule transitions. The two descriptors name an internal temperature sensor and an occupancy sensor; they are sample metadata, not hardware drivers. |
| [`thermostat-presets-delegate-impl.cpp`](../src/thermostat-common/thermostat-presets-delegate-impl.cpp) and its [header](../include/thermostat-common/thermostat-presets-delegate-impl.h) | Sample occupied/unoccupied presets and active-preset-handle state, with pending-list methods for atomic updates. The arrays are in RAM, not persisted. |
| [`thermostat-schedules-delegate-impl.cpp`](../src/thermostat-common/thermostat-schedules-delegate-impl.cpp) and its [header](../include/thermostat-common/thermostat-schedules-delegate-impl.h) | Sample schedule types and one built-in heating schedule, plus active-handle and pending-list methods. These are in-memory examples, not a scheduler that applies setpoints to equipment. |
| [`thermostat-suggestions-delegate-impl.cpp`](../src/thermostat-common/thermostat-suggestions-delegate-impl.cpp) and its [header](../include/thermostat-common/thermostat-suggestions-delegate-impl.h) | Keeps up to five suggestions, selects the eligible suggestion with the earliest effective time, changes the active preset, and starts a timer until its expiration. A TODO notes that hold behavior is not yet considered. |

The attributes marked persistent use CHIP's `AttributePersistence` helper with a key made from
endpoint ID, cluster ID, and attribute ID. The provider is passed to the delegate or obtained from
the CHIP application singleton. In contrast, the sample presets, schedules, sensors, suggestions,
and occupancy state are ordinary in-memory arrays/fields.

## Walkthrough 1: writing an occupied heating setpoint

The relevant setter in `ThermostatSetpointsDelegate` is intentionally small:

```cpp
Status ThermostatSetpointsDelegate::SetOccupiedHeatingSetpoint(
    temperature value, bool & changed)
{
    changed = false;
    if (mOccupiedHeatingSetpoint == value)
    {
        return Status::Success;
    }
    if (auto status = SaveSetpoint(OccupiedHeatingSetpoint::Id, value);
        status != Status::Success)
    {
        return status;
    }
    mOccupiedHeatingSetpoint = value;
    changed = true;
    return Status::Success;
}
```

The actual file uses the longer parameter name `occupiedHeatingSetpoint`; `value` above is just
shortened for readability. The steps are:

1. Start with `changed = false`, so every early return has a defined result.
2. If the value is already current, return success without writing storage.
3. Persist the value using `SaveSetpoint()`. That helper builds the storage key from the endpoint,
   Thermostat cluster ID, and `OccupiedHeatingSetpoint` attribute ID.
4. If persistence fails, return an error and leave the in-memory value unchanged.
5. Once persistence succeeds, update the cached member and set `changed = true`.

During startup, `Startup()` obtains the attribute's ZAP default (or a fallback) and then loads any
persisted value over it. The `.matter` model gives `occupiedHeatingSetpoint` the default `0x07D0`,
which is 2000 hundredths of a degree, or 20.00 °C. This is a state-storage example; it does not
turn on a heater when the target changes.

## Walkthrough 2: the sample built-in heating schedule

`ThermostatSchedulesDelegate::InitializeSchedules()` creates one built-in heating schedule. Its
two transitions are:

```cpp
transitions[0].dayOfWeek       = everyDay; // 0x7F: Sunday through Saturday
transitions[0].transitionTime  = 360;      // minutes after midnight: 06:00
transitions[0].heatingSetpoint = MakeOptional(static_cast<int16_t>(2100)); // 21.00 °C

transitions[1].dayOfWeek       = everyDay;
transitions[1].transitionTime  = 1320;    // 22:00
transitions[1].heatingSetpoint = MakeOptional(static_cast<int16_t>(1800)); // 18.00 °C
```

The method puts those transitions in a `ScheduleStructWithOwnedMembers`, marks it built-in, and
sets the current schedule count to one. Later, `GetScheduleAtIndex()` returns that structure to
the cluster server. In other words, this delegate supplies schedule data through the cluster
interface; there is no clock-driven code here that wakes at 06:00 or 22:00 and changes the
thermostat's setpoint.

## Integration and limitations in this project

- The project CMake file compiles these `.cpp` files and generates the data model from the
  thermostat ZAP file. `main.cpp` creates the code-generated data model provider and initializes
  the Matter server.
- Compiling a delegate implementation does not automatically attach it to a cluster. In the
  current project source, the Thermostat, setpoints, hold, presets, schedules, sensors, suggestions,
  and occupancy delegate classes are not explicitly constructed or connected to cluster instances.
  `main.cpp` does not do that wiring. The Matter SDK's `MatterThermostatClusterInitCallback` has a
  weak empty default, and this project does not provide a strong replacement for it.
- The Thermostat Mode implementation is different: it defines
  `MatterThermostatModeClusterInitCallback` and creates a ModeBase instance for endpoint 1.
- The sample code does not implement temperature acquisition, HVAC control, or a hardware relay
  bridge. Reported/stored Matter state should not be mistaken for a physical thermostat action.
- Preset, schedule, and sensor transition writes use a pending-list/commit pattern so a cluster
  can stage an atomic update before making it current. There is a likely defect to address before
  relying on those writes: both `ThermostatPresetsDelegate::CommitPendingPresets()` and
  `ThermostatSchedulesDelegate::CommitPendingSchedules()` clear the current-list count before
  using it as the copy-loop bound. As written, the loop copies no pending entries. The sensor
  transition commit routine does not have that same ordering issue.

For the thermostat to control real hardware, the application still needs to instantiate and wire
the delegates to the generated/SDK cluster instances, provide real sensor values, define how mode
and setpoint changes affect the HVAC outputs, and decide which attributes need durable storage.
