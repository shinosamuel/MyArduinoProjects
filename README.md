# rpc_DemoCall

A demo **Arduino App** for the **Arduino UNO Q** that showcases communication
between the board's two processors — the **MPU** (Linux side, C++) and the
**MCU** (Zephyr sketch) — over the **Router Bridge**. It also demonstrates
direct Linux-side control of the on-board user LEDs (sysfs) and GPIO lines
(libgpiod).

## What it does

1. The Linux app connects to the `arduino-router` Unix socket.
2. It drives the MCU's RGB LEDs via msgpack-RPC (`notify`) — a startup color
   sequence pinging the STM32.
3. It cycles the Linux-core user RGB LED through a color wheel (via sysfs).
4. It resets the MCU by pulsing **GPIO38** (via libgpiod).

On the MCU, the sketch registers RPC handlers so the Linux app can set LEDs
remotely, runs its own startup LED sequence, and plays a few 8×13 LED-matrix
demos (border / checkerboard / smiley). Its `loop()` is intentionally empty —
all activity is RPC-driven from the MPU.

## Project layout

```
rpc_DemoCall/
├── CMakeLists.txt              # Builds the MPU-side "MainApp" executable
├── mpu/                        # Linux side (C++)
│   ├── MainApp.cpp             # Entry point: orchestrates the demo
│   ├── led_controller.{hpp,cpp}# LED control: MCU RPC + Linux sysfs user LEDs
│   └── gpio_controller.{hpp,cpp}# Linux GPIO via libgpiod (pulse / write / read)
├── rpclib/
│   └── arduino_bridge.hpp      # Minimal msgpack-RPC client over the router socket
└── mcu/ledrpccalls/            # MCU side (Zephyr sketch) + Arduino App manifest
    ├── app.yaml                # App metadata
    ├── python/main.py
    └── sketch/                 # sketch.ino + LED / matrix / bridge helpers
```

## Architecture

```mermaid
flowchart LR
    subgraph MPU["MPU — Linux (C++)"]
        A[MainApp] --> B[LedController]
        A --> C[GpioController]
    end
    subgraph MCU["MCU — Zephyr sketch"]
        E[RPC handlers] --> F[RGB LEDs]
        E --> G[LED matrix]
    end
    B -- "msgpack RPC (notify)" --> R((arduino-router))
    R --> E
    B -- "sysfs" --> L[Linux user LEDs]
    C -- "libgpiod (gpioset/gpioget)" --> H[GPIO38 → MCU reset]
```

## Build & run (MPU side)

Run these on the board:

```bash
# Configure and build
cmake -S . -B build && cmake --build build

# Run the demo
./build/MainApp
```

> VS Code tasks are also provided: **UNOQ: Build**, **UNOQ: Clean and Build**,
> and **UNOQ: Run App**.

## MCU sketch

Compile / upload the sketch with `arduino-cli` (or the provided **UNOQ: MCU
Compile** / **UNOQ: MCU Upload** tasks):

```bash
arduino-cli compile --fqbn arduino:zephyr:unoq mcu/ledrpccalls/sketch
arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:zephyr:unoq mcu/ledrpccalls/sketch
```

## Requirements

- Arduino **UNO Q** with the `arduino-router` service running.
- A C++17 toolchain and CMake ≥ 3.16 for the MPU app.
- **libgpiod v2** CLI tools (`gpioset`, `gpioget`) available on the board; the
  running user must be in the `gpiod` group to access `/dev/gpiochipN`.

## Notes

- This kernel does not expose the legacy `/sys/class/gpio` interface, so
  `GpioController` drives GPIO through the libgpiod v2 command-line tools.
  GPIO38 maps to `gpiochip1` line 38.
- `pulse()` produces a momentary strobe; `write()` holds a level by keeping a
  background `gpioset` process alive until `release()` (or the controller is
  destroyed).
- The MCU reset is treated as **active-low**; flip the pulse level to `HIGH`
  in `ResetMCU` if your reset line is active-high.
