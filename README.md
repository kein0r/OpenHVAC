# OpenThermoMatter

[![Build Zephyr binary](https://github.com/kein0r/OpenThermoMatter/actions/workflows/main.yml/badge.svg)](https://github.com/kein0r/OpenThermoMatter/actions/workflows/main.yml)

## Setup workspace

### Clone Matter
Below is the essential part of [Prepare for building](https://project-chip.github.io/connectedhomeip-doc/guides/BUILDING.html#prepare-for-building)

:warning: **Note:** python-dev (aka python313-dev) needs to be installed.
- `git clone --depth=1 https://github.com/project-chip/connectedhomeip.git`
- `./connectedhomeip/scripts/checkout_submodules.py --shallow --platform linux`
- `source ./connectedhomeip/scripts/activate.sh`

### Clone Zephyr
- `python3 -m venv .venv`
- `source .venv/bin/activate`
- `pip install jsonschema patool requests semver tqdm pyelftools`
- `pip install west`
- `git clone https://github.com/kein0r/OpenThermoMatter.git`
- `west init -l OpenThermoMatter/`
- `west update`
- `west blobs fetch hal_infineon` to get [Wi-Fi Firmware Setup](https://docs.zephyrproject.org/latest/boards/raspberrypi/rpi_pico2/doc/index.html#wi-fi-firmware-setup)

:warning: **Note:** There is a mismatched in PSA configuration. Zephyr’s app uses 112-byte PSA hash context, while the Matter GN library falls back to a configuration that produces 232 bytes. Patch (doc/MatterPSA.patch) needs to be applied to fix that
- `cd connectedhomeip`
- `git apply OpenThermoMatter/doc/MatterPSA.patch --directory=connectedhomeip`

Install Matter dependencies in Zephyr venv (yes, again)
- `pip install -r ./connectedhomeip/scripts/setup/requirements.build.txt`
- `pip install -r ./connectedhomeip/scripts/setup/requirements.zephyr.txt`

### Install tools
- `west sdk install -t arm-zephyr-eabi`

## Setup build environment
**Note:** Always activate Matter environment first, then the Zephyr .venv [Building](https://github.com/SiliconLabsSoftware/matter_sdk/blob/main/docs/platforms/nxp/nxp_zephyr_guide.md#building)
- `source ./connectedhomeip/scripts/activate.sh`
- `source .venv/bin/activate`

### Build, flash, and debug
:warning: **Note:** Install libncurses6-compat and `export LD_LIBRARY_PATH=/usr/lib64/ncurses6nt` to avoid `NCURSESW6_5.6.20061217' not found problem.
- `cd OpenThermoMatter`
- Raspberry pi pico2 `west build -b rpi_pico2/rp2350a/m33_0/w .`
- Raspberry pi pico `west build -b rpi_pico/rp2040/w .`
- `west flash`
- `west debug`

## Test tools
### uart:~$ terminal 
Useful comands
- `wifi connect -s SSID -p password -k 1`
- `wifi status`
- `net ipv4` or `net ipv6`

### ZAP
All zap related files are stored in [thermostat-common](src/thermostat-common) and are based on `connectedhomeip/examples/thermostat/thermostat-common/thermostat.zap`. To view, change, or generate 
- `cd OpenThermoMatter`
- View, change model `../connectedhomeip/scripts/tools/zap/run_zaptool.sh src/thermostat-common/thermostat.zap`
- Generate .matter file `../connectedhomeip/scripts/tools/zap/generate.py src/thermostat-common/thermostat.zap`

All other files are generated automatically when binary is build.

### Build chip-tool
Dependencies: libopenssl-3-devel, libevent-devel, gcc-c++
- `cd connectedhomeip`
- `./scripts/examples/gn_build_example.sh examples/chip-tool chip-tool`
