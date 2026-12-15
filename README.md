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
- `west sdk install -t arm-zephyr-eabi`

## Build
