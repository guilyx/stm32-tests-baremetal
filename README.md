# stm32-tests-baremetal

Five small STM32F4 exercises in C on the ST HAL: a button, a timer, UART interrupts and an I2C humidity sensor. Each folder is one program for the STM32F4-Discovery board.

[![CI](https://github.com/guilyx/stm32-tests-baremetal/actions/workflows/ci.yml/badge.svg)](https://github.com/guilyx/stm32-tests-baremetal/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/license-MIT-8b95f0?style=flat)](LICENSE)
![MCU](https://img.shields.io/badge/MCU-STM32F407-8b95f0?style=flat)
![C](https://img.shields.io/badge/C11-arm--none--eabi--gcc-8b95f0?style=flat)

Written in 2019 while I was building a virtual prototype of the STM32F4 at [Hiventive](https://www.hiventive.com/). Most programs also ran on a real Discovery board. The prototype didn't support everything yet, so some code polls where interrupts would be better.

## Learn from this project

A walk through the basics of a microcontroller: GPIO and clocks, timers (prescaler and ARR maths), interrupts and the NVIC, `volatile`, UART framing, ring buffers, debouncing and I2C. Flashcards, embedded-interview questions and exercises are in **[docs/LEARNING.md](docs/LEARNING.md)**.

## The projects

| Folder | What it does | Peripherals | Pure, host-tested logic |
| :--- | :--- | :--- | :--- |
| [`Button_to_Led`](Button_to_Led/main.c) | LED on PA9 follows the button on PA0, reports on UART | GPIO, USART2 | [`debounce.c`](Button_to_Led/debounce.c) |
| [`Timer_Helloworld`](Timer_Helloworld/main.c) | TIM6 ticks once a second; prints `hello` / `world` | TIM6 + IRQ, UART4 | [`timer_math.c`](Timer_Helloworld/timer_math.c) |
| [`Uart_IT`](Uart_IT/main.c) | Interrupt-driven RX, answers every 3 bytes | UART4 + IRQ | [`ringbuf.c`](common/src/ringbuf.c) |
| [`UART_IT_to_Led`](UART_IT_to_Led/main.c) | Every 3 bytes received toggle the LED | USART2 + IRQ, GPIO | [`ringbuf.c`](common/src/ringbuf.c) |
| [`Temp_Hum_Sensor`](Temp_Hum_Sensor/main.c) | Button press reads a Si7021, prints °C and %RH | I2C1, USART2, GPIO | [`si7021_conv.c`](Temp_Hum_Sensor/si7021_conv.c) |

## Pins (STM32F4-Discovery)

| Signal | Pin |
| :--- | :--- |
| User button | PA0 |
| LED | PA9 |
| USART2 TX / RX | PA2 / PA3 |
| UART4 TX / RX | PC10 / PC11 |
| I2C1 SCL / SDA (Si7021) | PB6 / PB7, with pull-ups |

All UARTs run at 115200 8N1. The clock is 168 MHz from the 8 MHz crystal (`_initialize_hardware.c`).

## Build and test

```bash
make test          # host unit tests: gcc, ASan + UBSan, no board needed
sudo apt-get install gcc-arm-none-eabi libnewlib-arm-none-eabi
make firmware      # cross-compile every .c for Cortex-M4 with -Wall -Wextra -Werror
```

`make firmware` first fetches the HAL and CMSIS headers into `third_party/` (git-ignored). They come from the copy vendored in [guilyx/stm32-rpi-com](https://github.com/guilyx/stm32-rpi-com), pinned to a commit. That copy has no I2C driver, so `Temp_Hum_Sensor/main.c` and `si7021.c` are skipped unless you point the build at a full STM32CubeF4 install:

```bash
make firmware HAL_DIR=/path/to/STM32Cube_FW_F4_V1.x/Drivers
```

### What is not here

Each folder was an Eclipse "GNU MCU" project, but the template's `system/` folder was never committed. That folder holds the startup code, linker script, `diag/Trace.h` and newlib glue. So the build stops at object files: it proves the code compiles for the target, not that it links. To flash a program, make a new STM32CubeIDE (or GNU MCU Eclipse) project for the STM32F407VG, then drop in the folder's files plus `common/`.

## Project structure

```
<Project>/        main.c, stm32f4xx_hal_msp.c (clocks, pins, NVIC), template glue, pure helpers
common/include/   stm32f4xx_hal_conf.h, ringbuf.h
common/src/       ringbuf.c
tests/            host unit tests (plain C, no framework)
scripts/          fetch-hal.sh
docs/             LEARNING.md
```

## License

MIT. `si7021.c` is based on Konstantin Belyalov's MIT-licensed driver. The template and ST files keep their own headers.
