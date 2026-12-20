# OpenHVAC

## Setup Workspace
In any workspace directory run:
- `python3 -m venv .venv`
- `source .venv/bin/activate`
- `pip install west`
- `git clone https://github.com/kein0r/OpenHVAC.git`
- `west init -l OpenHVAC/`
- `west update`
- `west blobs fetch hal_infineon` to get [Wi-Fi Firmware Setup](https://docs.zephyrproject.org/latest/boards/raspberrypi/rpi_pico2/doc/index.html#wi-fi-firmware-setup)
- `pip install jsonschema patool requests semver tqdm pyelftools`

## Install Tools
:warning: **Note:** Install libncurses6-compat and `export LD_LIBRARY_PATH=/usr/lib64/ncurses6nt` to avoid `NCURSESW6_5.6.20061217' not found problem.
- `source .venv/bin/activate`
- `west sdk install -t arm-zephyr-eabi`

## Program
- `source .venv/bin/activate`
- `code OpenHVAC`

## Build, Flash and, Debug
- `source .venv/bin/activate`
- `cd OpenHVAC`
- Raspberry pi pico2 `west build -b rpi_pico2/rp2350a/m33_0/w .`
- Raspberry pi pico `west build -b rpi_pico/rp2040/w .`
- `west flash`
- `west debug`