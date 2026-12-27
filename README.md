# OpenHVAC

[![Build Zephyr binary](https://github.com/kein0r/OpenHVAC/actions/workflows/main.yml/badge.svg)](https://github.com/kein0r/OpenHVAC/actions/workflows/main.yml)

## Setup workspace

### Clone Matter
Below is the essential part of https://github.com/project-chip/connectedhomeip/blob/master/docs/guides/BUILDING.md
- `git clone --depth=1 https://github.com/project-chip/connectedhomeip.git`
- `./connectedhomeip/scripts/checkout_submodules.py --shallow --platform linux`
- `source connectedhomeip/.environment/activate.sh`

### Clone Zephyr
- `python3 -m venv .venv`
- `source .venv/bin/activate`
- `pip install jsonschema patool requests semver tqdm pyelftools`
- `pip install west`
- `git clone https://github.com/kein0r/OpenHVAC.git`
- `west init -l OpenHVAC/`
- `west update`
- `west blobs fetch hal_infineon` to get [Wi-Fi Firmware Setup](https://docs.zephyrproject.org/latest/boards/raspberrypi/rpi_pico2/doc/index.html#wi-fi-firmware-setup)

### Install tools
:warning: **Note:** Install libncurses6-compat and `export LD_LIBRARY_PATH=/usr/lib64/ncurses6nt` to avoid `NCURSESW6_5.6.20061217' not found problem.
- `west sdk install -t arm-zephyr-eabi`

## Setup build environment
**Note:** Always activate Matter environment first, then the Zephyr .venv
- `source connectedhomeip/.environment/activate.sh`
- `source .venv/bin/activate`
- `code OpenHVAC`

### Build, flash, and debug
- `cd OpenHVAC`
- Raspberry pi pico2 `west build -b rpi_pico2/rp2350a/m33_0/w .`
- Raspberry pi pico `west build -b rpi_pico/rp2040/w .`
- `west flash`
- `west debug`

## Temp
pip install -r ../connectedhomeip/scripts/setup/requirements.build.txt 
pip install -r ../connectedhomeip/scripts/setup/requirements.zephyr.txt 